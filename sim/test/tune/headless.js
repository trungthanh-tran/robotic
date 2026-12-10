// The simulator page (sim/index.html) in plain Node, without a browser: a few hundred times
// less work per match than headless Edge, so the tuner can play hundreds of matches.
//   const { load } = require('./headless.js');
//   const page = load({ seed: 11 });   // page.sim = window.__sim, page.pad = the fake gamepad
// The page script runs with a stand-in DOM: elements keep the values written
// to them, a canvas draws nothing, there is no frame loop (time moves only on page.sim.step),
// Math.random is seeded like the e2e runner's (same ball layout per seed), and buttons go
// through a fake gamepad (page.press('START') / page.release('START')).
'use strict';
const fs = require('fs'), path = require('path');

const PAGE = path.join(__dirname, '..', '..', 'index.html');
let cache = null;
function pageParts() {
  if (cache) return cache;
  const html = fs.readFileSync(PAGE, 'utf8');
  const scripts = [], blocks = {}, attrs = {};
  // <script> blocks: plain ones run in order; typed ones (program text, files) are data read by id
  for (const m of html.matchAll(/<script([^>]*)>([\s\S]*?)<\/script>/g)) {
    const id = (m[1].match(/\bid="([^"]+)"/) || [])[1];
    if (/type=/.test(m[1])) { if (id) blocks[id] = m[2]; } else scripts.push(m[2]);
  }
  // initial value / checked / text of every element with an id (inputs, textareas, outputs)
  for (const m of html.matchAll(/<(\w+)((?:\s[^>]*)?)\bid="([^"]+)"([^>]*)>/g)) {
    const a = m[2] + ' ' + m[4], tag = m[1].toLowerCase();
    const v = (a.match(/\bvalue="([^"]*)"/) || [])[1];
    attrs[m[3]] = { tag, value: v, checked: /\bchecked\b/.test(a), hidden: /\bhidden\b/.test(a), disabled: /\bdisabled\b/.test(a) };
    if (tag === 'textarea' || tag === 'select') {
      const rest = html.slice(m.index + m[0].length);
      if (tag === 'textarea') attrs[m[3]].value = rest.slice(0, rest.indexOf('</textarea>'));
      else attrs[m[3]].value = ((rest.slice(0, rest.indexOf('</select>')).match(/<option[^>]*\bselected[^>]*value="([^"]*)"|<option[^>]*value="([^"]*)"/) || []).slice(1).find(x => x !== undefined)) || '';
    }
  }
  return (cache = { scripts, blocks, attrs });
}

// a value that accepts anything: any property is another sink, calling it returns a sink
function sink() {
  const store = {};
  const p = new Proxy(function () {}, {
    get(t, k) {
      if (k in store) return store[k];
      if (k === Symbol.toPrimitive) return () => 0;
      if (k === Symbol.iterator) return function* () {};
      if (k === 'length') return 0;
      if (k === 'then') return undefined;        // not a promise
      return (store[k] = sink());
    },
    set(t, k, v) { store[k] = v; return true; },
    apply() { return sink(); },
    construct() { return sink(); },
  });
  return p;
}
// canvas 2D context: drawing is ignored, measureText gives a width
function ctx2d() {
  const c = sink();
  c.measureText = s => ({ width: String(s).length * 8 });
  c.getImageData = (x, y, w, h) => ({ data: new Uint8ClampedArray(Math.max(0, w * h * 4)) });
  return c;
}
function element(id, init = {}) {
  const listeners = {};
  const el = {
    id, tagName: (init.tag || 'div').toUpperCase(), value: init.value !== undefined ? init.value : '', checked: !!init.checked,
    hidden: !!init.hidden, disabled: !!init.disabled, textContent: init.text || '', innerHTML: '', innerText: '', title: '',
    width: 640, height: 400, scrollTop: 0, scrollHeight: 0, clientWidth: 640, clientHeight: 400, offsetWidth: 640, offsetHeight: 400,
    style: {}, dataset: {}, children: [], options: [], files: [], selectedIndex: 0,
    classList: { _s: new Set(), add(...c) { c.forEach(x => this._s.add(x)); }, remove(...c) { c.forEach(x => this._s.delete(x)); },
      toggle(c, on) { const v = on === undefined ? !this._s.has(c) : !!on; v ? this._s.add(c) : this._s.delete(c); return v; }, contains(c) { return this._s.has(c); } },
    setAttribute(k, v) { this['attr_' + k] = String(v); }, getAttribute(k) { return this['attr_' + k] !== undefined ? this['attr_' + k] : null; },
    removeAttribute(k) { delete this['attr_' + k]; }, hasAttribute(k) { return this['attr_' + k] !== undefined; },
    addEventListener(t, f) { (listeners[t] = listeners[t] || []).push(f); }, removeEventListener() {},
    dispatchEvent(e) { (listeners[e.type] || []).forEach(f => f.call(el, e)); return true; },
    click() { if (typeof el.onclick === 'function') el.onclick({ target: el, preventDefault() {} }); el.dispatchEvent({ type: 'click', target: el, preventDefault() {} }); },
    focus() {}, blur() {}, select() {}, scrollIntoView() {}, appendChild(c) { el.children.push(c); return c; }, removeChild() {}, remove() {},
    insertAdjacentHTML() {}, append() {}, prepend() {}, replaceChildren() {},
    querySelector() { return null; }, querySelectorAll() { return []; }, closest() { return null; }, contains() { return false; },
    getBoundingClientRect() { return { left: 0, top: 0, right: 640, bottom: 400, width: 640, height: 400, x: 0, y: 0 }; },
    getContext() { return el._ctx || (el._ctx = ctx2d()); }, toDataURL() { return ''; },
    setPointerCapture() {}, releasePointerCapture() {}, animate() { return sink(); },
  };
  return el;
}

// mulberry32, as sim/test/e2e/head.js: the same seed gives the same ball layout as the e2e runner
function seeded(seed) {
  let s = (seed >>> 0) || 1;
  return function () {
    s = (s + 0x6D2B79F5) >>> 0;
    let t = s;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

const GP = { CRO: 0, CIR: 1, SQU: 2, TRI: 3, L1: 4, R1: 5, L2: 6, R2: 7, SELECT: 8, START: 9, L3: 10, R3: 11, UP: 12, DOWN: 13, LEFT: 14, RIGHT: 15 };

function load(opts = {}) {
  const { scripts, blocks, attrs } = pageParts();
  const els = {}, errors = [], storage = {};
  const getEl = id => {
    if (els[id]) return els[id];
    const a = attrs[id] || {};
    const e = element(id, Object.assign({}, a, { text: blocks[id] }));
    if (blocks[id] !== undefined) e.textContent = e.innerHTML = blocks[id];
    return (els[id] = e);
  };
  const pad = { id: 'node pad', connected: true, axes: [0, 0, 0, 0], buttons: [] };
  for (let i = 0; i < 16; i++) pad.buttons.push({ pressed: false, value: 0 });
  const winListeners = {};
  const document = {
    getElementById: getEl, querySelector: () => null, querySelectorAll: () => [], createElement: t => element('', { tag: t }),
    createElementNS: (n, t) => element('', { tag: t }), createTextNode: () => element(''), body: element('body'), documentElement: element('html'),
    head: element('head'), addEventListener() {}, removeEventListener() {}, hidden: false, visibilityState: 'visible', title: '',
    fonts: { ready: Promise.resolve(), load: () => Promise.resolve() },
  };
  const Mth = Object.create(Math);
  Mth.random = seeded(opts.seed === undefined ? 1 : opts.seed);
  const win = {
    document, Math: Mth, console: opts.quiet === false ? console : { log() {}, warn() {}, error() {}, info() {}, debug() {} },
    navigator: { getGamepads: () => [pad], userAgent: 'node', clipboard: { writeText: () => Promise.resolve() }, vibrate() {} },
    localStorage: { getItem: k => (k in storage ? storage[k] : null), setItem: (k, v) => { storage[k] = String(v); }, removeItem: k => { delete storage[k]; }, clear() {} },
    sessionStorage: { getItem: () => null, setItem() {}, removeItem() {} },
    location: { href: 'file:///index.html', search: '', hash: '', protocol: 'file:', reload() {} },
    performance: { now: () => 0 }, requestAnimationFrame: () => 0, cancelAnimationFrame() {},
    setTimeout: () => 0, clearTimeout() {}, setInterval: () => 0, clearInterval() {}, queueMicrotask() {},
    addEventListener(t, f) { (winListeners[t] = winListeners[t] || []).push(f); }, removeEventListener() {},
    dispatchEvent(e) { (winListeners[e.type] || []).forEach(f => f(e)); return true; },
    matchMedia: () => ({ matches: false, addEventListener() {}, addListener() {} }), getComputedStyle: () => sink(),
    ResizeObserver: function () { return { observe() {}, disconnect() {} }; }, MutationObserver: function () { return { observe() {}, disconnect() {} }; },
    AbortController, Blob: function () {}, URL: { createObjectURL: () => '', revokeObjectURL() {} }, fetch: () => Promise.reject(new Error('no fetch')),
    KeyboardEvent: function (type, o) { return Object.assign({ type, preventDefault() {} }, o); }, Event: function (type) { return { type }; },
    Image: function () { return element('', { tag: 'img' }); }, alert() {}, confirm: () => false, prompt: () => null,
    __noDraw: !process.env.TUNE_DRAW,                                  // __sim.step skips render()/hud(): nothing to look at here
    innerWidth: 1280, innerHeight: 800, devicePixelRatio: 1, isSecureContext: false,
    TextEncoder, TextDecoder, Uint8Array, Uint8ClampedArray, Float32Array, Int16Array, Uint16Array, Int32Array, Uint32Array, ArrayBuffer, DataView,
  };
  win.window = win.self = win.globalThis = win;
  // The page's globals are handed to its code as function parameters, in the main V8 context: a vm
  // context would be the cleaner sandbox, but every global lookup (Math, window ...) there goes through
  // an interceptor and a match takes ~10 times longer.
  const names = Object.keys(win).filter(k => /^[A-Za-z_$][\w$]*$/.test(k)), values = names.map(k => win[k]);
  const run = (src, where) => new Function(...names, src).apply(win, values);
  // an added <script> runs at once, as in a browser (the page flashes the robot program this way);
  // an error goes to the window's 'error' listeners
  document.body.appendChild = c => {
    if (c && c.tagName === 'SCRIPT') {
      try { run(c.textContent, 'flashed program'); }
      catch (e) { win.dispatchEvent({ type: 'error', message: e.message, lineno: 0, error: e, preventDefault() {} }); }
    }
    return c;
  };
  // the page's plain <script> blocks share their top-level names, as in a browser: one function body
  try { run(scripts.join('\n;\n'), 'page'); }
  catch (e) { errors.push('page script: ' + (e && e.stack || e)); }
  const sim = win.__sim;
  if (!sim) throw new Error('the page did not set window.__sim: ' + errors.join(' | '));
  return {
    sim, pad, errors, window: win,
    press(name) { pad.buttons[GP[name]].pressed = true; }, release(name) { pad.buttons[GP[name]].pressed = false; },
    stick(lx, ly, rx) { pad.axes[0] = lx; pad.axes[1] = -ly; pad.axes[2] = rx; },
  };
}
module.exports = { load };
