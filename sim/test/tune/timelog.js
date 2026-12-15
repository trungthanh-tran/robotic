// Where the autopilot's 3:00 goes: plays matches in plain Node (headless.js) and averages its time log
// (__sim.autoLog: one segment per activity) over the ball layouts.
//   node sim/test/tune/timelog.js                       P1, layouts 1..12
//   node sim/test/tune/timelog.js --profile 2 --seeds 24 --plan rate --tune '{"pushK":1}'
// Prints, per activity: seconds per match, share of the 3:00, segments, points gained, points per second,
// balls picked up, oranges and greens gained in the Fire Zones; then the numbers the points-per-second plan estimates its times from (seconds per ball
// collected, seconds per delivery trip). Not part of run_all.sh.
'use strict';
const os = require('os');
const { Worker, isMainThread, parentPort } = require('worker_threads');

if (!isMainThread) {
  const { play } = require('./match.js');
  parentPort.on('message', job => {
    let r; try { r = play(job); } catch (e) { r = { error: String(e && e.stack || e) }; }
    parentPort.postMessage(Object.assign({ id: job.id }, r));
  });
  return;
}
const argv = process.argv.slice(2), opt = (k, d) => { const i = argv.indexOf('--' + k); return i >= 0 ? argv[i + 1] : d; };
const PROFILE = +opt('profile', 1), N = +opt('seeds', 12), FIRST = +opt('first', 1), PLAN = opt('plan', null), TUNE = JSON.parse(opt('tune', 'null'));
const JOBS = Math.min(N, +opt('jobs', Math.max(1, os.cpus().length - 1)));

function summarise(rs) {
  const acts = {}, n = rs.length;
  for (const r of rs) for (const [k, v] of Object.entries(r.time.times)) {
    const a = acts[k] = acts[k] || { s: 0, n: 0, pts: 0, balls: 0, or: 0, gr: 0 };
    a.s += v.s; a.n += v.n; a.pts += v.pts; a.balls += v.balls; a.or += v.or; a.gr += v.gr;
  }
  const rows = Object.entries(acts).sort((a, b) => b[1].s - a[1].s).map(([k, a]) => ({
    act: k, s: a.s / n, share: a.s / n / 180, segs: a.n / n, pts: a.pts / n, ptsPerS: a.s ? a.pts / a.s : 0, balls: a.balls / n, or: a.or / n, gr: a.gr / n }));
  // a delivery trip's time and the time per ball collected
  const del = rs.flatMap(r => r.time.segs.filter(g => g.act === 'fire' || g.act === 'mountain' || g.act === 'purge'));
  const col = rs.flatMap(r => r.time.segs.filter(g => g.act === 'collect' && g.balls > 0));
  const sum = (a, f) => a.reduce((x, g) => x + f(g), 0);
  return { rows, n, added: sum(rs, r => r.added) / n, total: sum(rs, r => r.total) / n,
    perBall: sum(col, g => g.t1 - g.t0) / Math.max(1, sum(col, g => g.balls)),
    perTrip: del.length ? sum(del, g => g.t1 - g.t0) / del.length : 0, trips: del.length / n };
}
function print(s) {
  const pad = (v, w) => String(v).padStart(w);
  console.log('activity     s/match  share  segs   pts   pts/s  balls  fire+or  fire+gr');
  for (const r of s.rows) console.log(r.act.padEnd(10) + pad(r.s.toFixed(1), 9) + pad((r.share * 100).toFixed(0) + '%', 7) + pad(r.segs.toFixed(1), 6) +
    pad(r.pts.toFixed(0), 6) + pad(r.ptsPerS.toFixed(2), 8) + pad(r.balls.toFixed(1), 7) + pad(r.or.toFixed(1), 9) + pad(r.gr.toFixed(1), 9));
  console.log('robot added ' + s.added.toFixed(0) + ' pts, final score ' + s.total.toFixed(0) + ' (mean of ' + s.n + ')');
  console.log('collecting: ' + s.perBall.toFixed(2) + ' s per ball; delivery: ' + s.trips.toFixed(1) + ' trips per match, ' + s.perTrip.toFixed(1) + ' s each');
}
module.exports = { summarise, print };

const queue = Array.from({ length: N }, (_, i) => ({ id: i, seed: FIRST + i, profile: PROFILE, tune: Object.assign({}, TUNE, PLAN ? { plan: PLAN } : {}) }));
const out = []; let running = 0;
for (let w = 0; w < JOBS; w++) {
  const worker = new Worker(__filename);
  const next = () => { const j = queue.shift(); if (j) { running++; worker.postMessage(j); } else worker.terminate(); };
  worker.on('message', r => {
    running--; out.push(r);
    if (r.error || r.crashed) console.log('seed ' + r.seed + ': ' + (r.error || 'robot program crashed').slice(0, 200));
    next();
    if (out.length === N) { const ok = out.filter(r => !r.error); console.log('P' + PROFILE + (PLAN ? ' plan ' + PLAN : '') + (TUNE ? ' ' + JSON.stringify(TUNE) : '') + ', layouts ' + FIRST + '..' + (FIRST + N - 1)); print(summarise(ok)); }
  });
  next();
}
