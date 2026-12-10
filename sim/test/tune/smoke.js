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

check(profileKind(1) === 'sort' && profileKind(2) === 'all', 'P1 sorts at the intake, P2 collects all (the autopilot picks its numbers by this)');
const r = play({ seed: 11, profile: 2 });
check(r.picked === 2, 'quick config picked P2 (' + r.picked + ')');
check(!r.crashed && r.errors.length === 0, 'no crash, no page error');
check(r.added > 100 && r.slots.some(n => n > 0), 'P2 autopilot put greens on a mountain (added ' + r.added + ', slots ' + r.slots.join('/') + ')');
check(r.climb === 'vùng Nước', 'P2 autopilot climbed into Water (' + r.climb + ')');
const again = play({ seed: 11, profile: 2 });
check(again.added === r.added && again.pts === r.pts, 'same seed, same match (deterministic)');
console.log(fails ? fails + ' FAILED' : 'headless match ok (P2 seed 11: added ' + r.added + ', ' + r.ms + ' ms)');
process.exit(fails ? 1 : 0);
