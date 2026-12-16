// Searches the autopilot's plan numbers (AUTO_TUNE in sim/simulator.html) over many simulated
// matches in plain Node (headless.js), several at once.
//   node sim/test/tune/tune.js                         P1, 16 layouts, 24 candidates, check on 16 new layouts
//   node sim/test/tune/tune.js --profile 2 --seeds 24 --budget 40 --check 24 --jobs 6
//   node sim/test/tune/tune.js --eval climbAt=140,load=8   only score these numbers against the defaults
//   node sim/test/tune/tune.js --plan rate --profile 2       the points-per-second plan's numbers, against the default plan
// Method:
//  - every candidate plays the same ball layouts (seeds 1..N), and is compared with the defaults layout by
//    layout ("paired"): a match swings by +-50 points on its own, the difference on the same layout far less
//  - first half of the budget: random numbers in the ranges below; second half: small changes around the best so far
//  - the best is then played on --check layouts it never saw (seeds 1001..), against the defaults again: a
//    candidate that only fits the tuning layouts shows up there
// Score of a match: the field's points x the climb multiplier (not floored at 0), the same for every candidate
// on a layout, so the differences are the robot's. Not part of run_all.sh (takes minutes).
'use strict';
const os = require('os'), path = require('path');
const { Worker, isMainThread, parentPort } = require('worker_threads');

// search ranges: [low, high, integer]; flag is 0/1. The fixed plan's numbers, or with --plan rate the
// points-per-second plan's (margin: s spare before 3:00 when it leaves for the bar; spitK / pushK: weight of
// the greens it would push into a Fire Zone). The defaults it is compared with stay the page's own plan.
const FIXED_SPACE = {
  climbAt: [110, 165, true],
  unloadS: [5, 25, true],
  roundS: [15, 70, true],
  load: [4, 12, true],
  flag: [0, 1, true],
  away: [0, 1, true],
  purgeFirst: [0, 1, true],
};
const RATE_SPACE = {
  margin: [2, 16, false],
  spitK: [0, 1.5, false],
  pushK: [0, 0.5, false],
  flag: [0, 1, true],
  away: [0, 1, true],
};

if (!isMainThread) {                                    // worker: play the matches it is sent
  const { play } = require('./match.js');
  parentPort.on('message', job => {
    let r;
    try { r = play(job); } catch (e) { r = { error: String(e && e.stack || e) }; }
    parentPort.postMessage(Object.assign({ id: job.id }, r));
  });
  return;
}

const argv = process.argv.slice(2), opt = (k, d) => { const i = argv.indexOf('--' + k); return i >= 0 ? argv[i + 1] : d; };
const PROFILE = +opt('profile', 1), NSEED = +opt('seeds', 16), BUDGET = +opt('budget', 24), NCHECK = +opt('check', 16);
const JOBS = +opt('jobs', Math.max(1, os.cpus().length - 1)), EVAL = opt('eval', null), PLAN = opt('plan', null);
const SPACE = PLAN === 'rate' ? RATE_SPACE : FIXED_SPACE;
const SEEDS = Array.from({ length: NSEED }, (_, i) => i + 1), CHECK = Array.from({ length: NCHECK }, (_, i) => 1001 + i);

// worker pool
const workers = [], idle = [], queue = [], waiting = new Map();
let nextId = 1;
for (let i = 0; i < JOBS; i++) {
  const w = new Worker(__filename);
  w.on('message', r => { const done = waiting.get(r.id); waiting.delete(r.id); idle.push(w); pump(); done(r); });
  w.on('error', e => { console.error('worker error', e); process.exit(1); });
  workers.push(w); idle.push(w);
}
function pump() { while (idle.length && queue.length) { const w = idle.pop(), j = queue.shift(); w.postMessage(j); } }
function playAsync(job) { return new Promise(res => { const id = nextId++; waiting.set(id, res); queue.push(Object.assign({ id }, job)); pump(); }); }

const score = r => r.error ? -1e4 : r.pts * (1 + (r.climb === 'vùng Nước' ? 0.2 : r.climb === 'vùng Đất' ? 0.1 : r.climb === 'chạm thanh' ? 0.05 : 0));
async function evaluate(t, seeds, asIs = false) {      // asIs: the page's defaults, its own plan
  const tune = asIs || !PLAN ? t : Object.assign({}, t, { plan: PLAN });
  const rs = await Promise.all(seeds.map(seed => playAsync({ seed, profile: PROFILE, tune })));
  const bad = rs.find(r => r.error || r.crashed || (r.errors && r.errors.length) || r.picked !== PROFILE);
  if (bad) console.log('  ! ' + JSON.stringify(tune) + ': ' + (bad.error || bad.errors.join(' ') || (bad.crashed ? 'robot program crashed' : 'profile not picked')).slice(0, 200));
  return rs.map(score);
}
const mean = a => a.reduce((s, x) => s + x, 0) / a.length;
const se = a => { const m = mean(a); return Math.sqrt(a.reduce((s, x) => s + (x - m) ** 2, 0) / Math.max(1, a.length - 1) / a.length); };
const diff = (a, b) => a.map((x, i) => x - b[i]);
const fmt = t => Object.keys(SPACE).map(k => k + '=' + t[k]).join(' ');
const clampT = t => { const o = {}; for (const [k, [lo, hi, int]] of Object.entries(SPACE)) { let v = Math.max(lo, Math.min(hi, t[k])); o[k] = int ? Math.round(v) : v; } return o; };
const randomT = () => clampT(Object.fromEntries(Object.entries(SPACE).map(([k, [lo, hi]]) => [k, lo + Math.random() * (hi - lo)])));
function nearT(t) {                                     // a small change: each number moves by ~15 % of its range
  const o = {};
  for (const [k, [lo, hi]] of Object.entries(SPACE)) {
    const g = Math.sqrt(-2 * Math.log(Math.random() + 1e-12)) * Math.cos(2 * Math.PI * Math.random());
    o[k] = k === 'flag' || k === 'away' ? (Math.random() < 0.15 ? 1 - t[k] : t[k]) : t[k] + g * 0.15 * (hi - lo);
  }
  return clampT(o);
}

(async () => {
  const t0 = Date.now();
  const { load } = require('./headless.js'), { profileKind } = require('./match.js');
  const KIND = profileKind(PROFILE), DEF = load({ seed: 1 }).sim.autoTune(undefined, KIND);   // the page's defaults (AUTO_TUNE_DEFAULT[KIND])
  console.log('profile P' + PROFILE + ' (' + KIND + '), ' + (PLAN ? 'plan ' + PLAN + ' vs the default plan (' + DEF.plan + '), ' : '') + NSEED + ' layouts, ' + (EVAL ? 'eval' : BUDGET + ' candidates') + ', ' + JOBS + ' at once; defaults: ' + fmt(DEF));
  const base = await evaluate(DEF, SEEDS, true);
  console.log('defaults: ' + mean(base).toFixed(1) + ' +- ' + se(base).toFixed(1) + ' per match');
  const tried = [];
  const report = (t, s) => {
    const d = diff(s, base);
    tried.push({ t, s, m: mean(s), d: mean(d), dse: se(d) });
    console.log((tried.length + '').padStart(3) + '  ' + fmt(t).padEnd(52) + mean(s).toFixed(1).padStart(7) + '   vs defaults ' + (mean(d) >= 0 ? '+' : '') + mean(d).toFixed(1) + ' +- ' + se(d).toFixed(1));
  };
  if (EVAL) {
    const t = clampT(Object.assign({}, DEF, Object.fromEntries(EVAL.split(',').map(kv => { const [k, v] = kv.split('='); return [k, +v]; }))));
    report(t, await evaluate(t, SEEDS));
  } else {
    // random half: all at once; then batches of changes around the best so far (enough to keep every worker busy)
    const nRand = Math.ceil(BUDGET / 2), batch = Math.max(2, Math.ceil(JOBS / NSEED));
    const rand = Array.from({ length: nRand }, randomT);
    (await Promise.all(rand.map(t => evaluate(t, SEEDS)))).forEach((s, i) => report(rand[i], s));
    for (let i = nRand; i < BUDGET; i += batch) {
      const best = tried.reduce((a, b) => (b.d > a.d ? b : a));
      const ts = Array.from({ length: Math.min(batch, BUDGET - i) }, () => nearT(best.t));
      (await Promise.all(ts.map(t => evaluate(t, SEEDS)))).forEach((s, j) => report(ts[j], s));
    }
  }
  const best = tried.reduce((a, b) => (b.d > a.d ? b : a));
  console.log('\nbest on the tuning layouts: ' + fmt(best.t) + '  ' + (best.d >= 0 ? '+' : '') + best.d.toFixed(1) + ' +- ' + best.dse.toFixed(1) + ' vs defaults');
  if (NCHECK > 0) {                                     // new layouts: does it hold?
    const [cb, cd] = await Promise.all([evaluate(best.t, CHECK), evaluate(DEF, CHECK, true)]);
    const d = diff(cb, cd), m = mean(d), s = se(d);
    console.log('on ' + NCHECK + ' new layouts:    ' + mean(cb).toFixed(1) + ' vs defaults ' + mean(cd).toFixed(1) + ' per match: ' + (m >= 0 ? '+' : '') + m.toFixed(1) + ' +- ' + s.toFixed(1) +
      (m > 2 * s ? '  -> better (more than 2 standard errors)' : m < -2 * s ? '  -> worse' : '  -> no clear difference'));
  }
  console.log('AUTO_TUNE numbers: { ' + (PLAN ? "plan: '" + PLAN + "', " : '') + Object.keys(SPACE).map(k => k + ': ' + best.t[k]).join(', ') + ' }   (' + ((Date.now() - t0) / 1000).toFixed(0) + ' s)');
  workers.forEach(w => w.terminate());
})();
