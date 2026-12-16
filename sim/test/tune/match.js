// One autopilot match ("Tự chơi") in the headless page: profile picked by quick config, the
// setup played out, then the autopilot drives the whole 3:00.
//   const { play } = require('./match.js');
//   play({ seed: 11, profile: 1, tune: { climbAt: 135 } })
//     -> { seed, profile, added, total, pts, fireOr, fireGr, slots, flags, climb, crashed, errors, ms, time }
// The steps follow the e2e pilot (sim/test/e2e/pilot.js: 25 ms control period, same quick config
// and start), so a seed gives the same match as `node sim/test/e2e/run.js auto` in Edge.
// "added" = points the robot added: the field's points at 3:00 minus those right after the setup
// (the dispenser throws balls into the Fire Zones too), before the climb multiplier.
'use strict';
const { load } = require('./headless.js');

const DT = 0.025;
// quick config before the match, as the e2e pilot: hold START, tap the profile's face button; returns the status
function quickConfig(page, profile) {
  const wait = sec => { for (let n = Math.max(1, Math.round(sec / DT)); n > 0; n--) page.sim.step(DT); };
  wait(0.5);
  page.press('START'); wait(0.1);
  const face = ['TRI', 'CIR', 'CRO', 'SQU'][profile];
  page.press(face); wait(0.1); page.release(face); wait(0.1);
  page.release('START'); wait(0.2);
  return page.sim.state().status || {};
}
// the autopilot's kind of plan for a profile: 'sort' (sorts at the intake) or 'all' (collects all)
function profileKind(profile) { return quickConfig(load({ seed: 1 }), profile).sortAtIntake === false ? 'all' : 'sort'; }
function play({ seed = 11, profile = 1, tune = null, patch = null } = {}) {
  const t0 = Date.now();
  const page = load({ seed });
  const { sim } = page;
  const st = () => sim.state();
  const wait = sec => { for (let n = Math.max(1, Math.round(sec / DT)); n > 0; n--) sim.step(DT); };
  if (patch) {                                         // [[from, to], ...] in the robot program (like the e2e runner)
    const code = page.window.document.getElementById('code');
    for (const [from, to] of patch) {
      if (code.value.indexOf(from) < 0) throw new Error('patch: "' + from + '" not in the program');
      code.value = code.value.split(from).join(to);
    }
    page.window.document.getElementById('btnFlash').click();
  }
  if (tune) sim.autoTune(tune);
  const key = (type, k) => page.window.dispatchEvent({ type, key: k, target: page.window.document.body, preventDefault() {} });
  key('keydown', 'p'); key('keyup', 'p');              // pause the page's own clock, as the e2e pilot does (auto unpauses)
  const picked = quickConfig(page, profile).profile;
  sim.start();
  while (st().phaseT < 9.8 || st().phase === 'ready') wait(DT * 8);
  while (st().phase !== 'run') wait(DT);
  const base = st().score.pts;
  sim.auto(true);
  while (st().phase !== 'done') wait(DT);
  const s = st(), sc = s.score;
  return {
    seed, profile, picked, added: sc.pts - base, total: sc.total, pts: sc.pts, fireOr: sc.fireOr, fireGr: sc.fireGr,
    slots: sc.slot, flags: sc.flags, climb: sc.climbTxt, crashed: !!s.crashed, errors: page.errors.slice(), ms: Date.now() - t0,
    time: sim.autoLog(),                               // the autopilot's time log: { segs, times } (timelog.js)
    flights: sim.view3d().flights,                     // chute releases recorded for the 3D view's replay (3D never opened here)
  };
}
module.exports = { play, profileKind };

if (require.main === module) {                         // node sim/test/tune/match.js [seed] [profile]
  const r = play({ seed: +(process.argv[2] || 11), profile: +(process.argv[3] || 1) });
  console.log(JSON.stringify(r));
}
