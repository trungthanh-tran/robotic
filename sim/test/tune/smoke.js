// Quick check, part of run_all.sh: the page runs in plain Node (headless.js) and one autopilot match
// plays through (match.js), so the tuner (tune.js) keeps working when the page changes. ~3 s.
'use strict';
const { load } = require('./headless.js');
const { play, profileKind } = require('./match.js');
let fails = 0;
const check = (ok, what) => { if (!ok) { fails++; console.log('FAIL ' + what); } };

const page = load({ seed: 3 });
check(page.errors.length === 0, 'page loads in Node without errors: ' + page.errors.join(' | '));
page.sim.step(0.5);
check(page.sim.state().status.matchState === 'wait', 'robot program flashed and waiting (' + page.sim.state().status.matchState + ')');
const def = page.sim.autoTune();
check(['climbAt', 'unloadS', 'roundS', 'load', 'flag'].every(k => typeof def[k] === 'number'), 'autoTune gives the plan numbers');
check(page.sim.autoTune({ load: 6 }).load === 6 && page.sim.autoTune({}).load === def.load && page.sim.autoTune(null).load === def.load, 'autoTune sets numbers, the rest from the defaults');
check(page.sim.autoTune(undefined, 'all').roundS !== undefined, 'a set of numbers for collect-all profiles too');

// rules V4: a ball left on the mountain's decorative tier (between Slot 1 and Slot 2) scores nothing, an orange
// there -3; the default chute puts it there from 127-172 mm, and the program's Slot 1 distance is past it
{
  const sim = page.sim, R = require('../../ramp.js');
  sim.emptyMountain(0);
  const before = sim.state().score.pts;
  check(sim.release(0, 'gr', 165) === R.DECOR && sim.release(0, 'or', 165) === R.DECOR, 'a ball released 165 mm away lands on the decorative tier');
  const st = sim.state();
  check(st.decor[0] === 'gror' && st.mountains[0].every(n => n === 0), 'both stay on the decorative tier (' + st.decor[0] + ')');
  check(st.score.pts === before - 3 && st.score.orMtn === 1, 'decorative tier: green 0, orange -3 (' + (st.score.pts - before) + ')');
  check(sim.release(0, 'gr', 204) === 1 && sim.state().score.pts === before - 3 + 5, 'released 204 mm away (APPROACH_SLOT1_MM): Slot 1, +5');
  sim.emptyMountain(0);
  check(sim.state().score.pts === before, 'emptyMountain clears the decorative tier too');
}

check(profileKind(1) === 'sort' && profileKind(2) === 'all', 'P1 sorts at the intake, P2 collects all (the autopilot picks its numbers by this)');
const r = play({ seed: 11, profile: 2 });
check(r.picked === 2, 'quick config picked P2 (' + r.picked + ')');
check(!r.crashed && r.errors.length === 0, 'no crash, no page error');
check(r.added > 100 && r.slots.some(n => n > 0), 'P2 autopilot put greens on a mountain (added ' + r.added + ', slots ' + r.slots.join('/') + ')');
check(r.climb === 'vùng Nước', 'P2 autopilot climbed into Water (' + r.climb + ')');
check(r.flights > 0, 'chute releases are recorded for the 3D replay, without opening the 3D tab (' + r.flights + ')');
// the time log covers the 3:00 with no gap, one segment after the other
{
  const segs = r.time.segs, acts = ['collect', 'fire', 'purge', 'mountain', 'flag', 'climb', 'lift', 'hang'];
  check(segs.length > 3 && segs.every(g => acts.includes(g.act)), 'time log: known activities (' + segs.map(g => g.act).join(' ') + ')');
  check(segs[0].t0 < 0.5 && Math.abs(segs[segs.length - 1].t1 - 180) < 0.1 && segs.every((g, i) => !i || Math.abs(g.t0 - segs[i - 1].t1) < 1e-9),
    'time log: from 0:00 to 3:00 without gaps');
  const sum = Object.values(r.time.times).reduce((a, t) => a + t.s, 0);
  check(Math.abs(sum - 180) < 0.6, 'time log: per-activity seconds add up to the 3:00 (' + sum.toFixed(1) + ')');
  check(r.time.times.lift && r.time.times.lift.s > 2 && r.time.times.lift.s < 10, 'time log: START at the bar to Water in ' + (r.time.times.lift && r.time.times.lift.s.toFixed(1)) + ' s');
}
// the points-per-second plan plays a match through, delivers and climbs in time
{
  const q = play({ seed: 11, profile: 2, tune: { plan: 'rate' } });
  check(!q.crashed && q.errors.length === 0 && q.added > 100 && q.slots.some(n => n > 0), 'plan rate: P2 put greens on a mountain (added ' + q.added + ')');
  check(q.climb === 'vùng Nước' && q.time.segs.some(g => g.act === 'lift'), 'plan rate: climbed into Water (' + q.climb + ')');
}
// the push-away approach plays a P1 match through and is used
{
  const q = play({ seed: 11, profile: 1, tune: { away: 1 } });
  check(!q.crashed && q.errors.length === 0 && q.fireOr > 0 && q.climb === 'vùng Nước', 'away: P1 match with the push-away approach scores and climbs (added ' + q.added + ')');
  check(q.time.away > 0 && r.time.away === 0, 'away: push-away approaches made only when asked (' + q.time.away + ')');
}
const again = play({ seed: 11, profile: 2 });
check(again.added === r.added && again.pts === r.pts, 'same seed, same match (deterministic)');
console.log(fails ? fails + ' FAILED' : 'headless match ok (P2 seed 11: added ' + r.added + ', ' + r.ms + ' ms)');
process.exit(fails ? 1 : 0);
