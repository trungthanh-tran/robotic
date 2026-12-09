// Injected into <head> before the page script (run.js):
//  - a seeded Math.random, so the dispenser throws the balls the same way every run
//  - no requestAnimationFrame loop (deterministic: time moves only when the pilot steps)
//  - JS errors collected for the report
//  - a fake gamepad: the pilot sets its analog sticks (buttons go through keyboard events)
(function () {
  let seed = (window.__E2E_SEED >>> 0) || 1;
  Math.random = function () {               // mulberry32
    seed = (seed + 0x6D2B79F5) >>> 0;
    let t = seed;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
  // no frame loop: only the pilot advances the simulator (__sim.step), so a run never
  // depends on when the browser happens to draw a frame
  window.requestAnimationFrame = () => 0;
  window.__e2eErrors = [];
  addEventListener('error', e => { window.__e2eErrors.push(String(e.message) + (e.lineno ? ' (line ' + e.lineno + ')' : '')); });
  const pad = { id: 'e2e pad', connected: true, axes: [0, 0, 0, 0], buttons: [] };
  for (let i = 0; i < 16; i++) pad.buttons.push({ pressed: false, value: 0 });
  window.__e2ePad = pad;
  Object.defineProperty(navigator, 'getGamepads', { value: () => [pad], configurable: true });
})();
