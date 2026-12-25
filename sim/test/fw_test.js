// Runs the simulator's JavaScript robot program through the same scenarios
// as firmware/test/host_test.cpp.   node test/fw_test.js
const fs = require('fs'), path = require('path');
const html = fs.readFileSync(path.join(__dirname, '..', 'index.html'), 'utf8');
const fwSrc = html.match(/<script type="text\/plain" id="fw-default">([\s\S]*?)<\/script>/)[1];
const main = html.match(/<script>\r?\n\{([\s\S]*)\}\r?\n<\/script>/)[1];
new Function(main);   // syntax check of the page script (not run)

const B = {SELECT:1,START:2,UP:4,RIGHT:8,DOWN:16,LEFT:32,L2:64,R2:128,L1:256,R1:512,TRI:1024,CIR:2048,CRO:4096,SQU:8192,L3:16384,R3:32768};
let now = 0, motor = [0,0,0,0], sA = [], sS = [], ball = 0, hook = false, logs = [];
let screen = ['', '', '', ''], screenWrites = 0;   // status screen (hal_display)
let heading = NaN, dist = -1;   // IMU yaw (NaN = none), front distance mm (-1 = none)
let lineBits = 0;               // front line sensors: bit0 left, bit1 right
let batt = -1, rumbleV = 0;     // battery volts (-1 = not measured), last rumble strength
let menuBtn = false;            // the board's settings button held
let raw = null;                 // colour sensor raw counts {r, g, b, c} (null: the board has none)
let liftTop = false;            // top-of-lift switch closed (HAS_LIFT_LIMIT)
let barEndSw = false;           // bar-end switch closed (HAS_TRAVERSE_END)
let colourOk = true;            // colour sensor healthy (false: lost at run time)
let dist2 = -1;                 // second front distance sensor (right), mm (-1 = none)
let amps = NaN;                 // power monitor current, A (NaN = not fitted)
let markV = false;              // bar-mark sensor sees the tape mark
let queue = [], mechOn = false, throatMs = 0, outOr = 0, outGr = 0;
const names = ['hal_millis','hal_motor','hal_servoAngle','hal_servoSpeed','hal_ballColour','hal_hookSwitch','hal_hopperBeam','hal_batteryVolts','hal_headingDeg','hal_distanceMm','hal_log','hal_display','hal_rumble','hal_nvRead','hal_nvWrite','B','M_FL','M_FR','M_RL','M_RR','S_ARM','S_INTAKE','S_GATE','S_WINCH','S_TRAVERSE','BALL_NONE','BALL_ORANGE','BALL_GREEN','BALL_UNKNOWN','hal_lineSensors','hal_menuButton','hal_colourRaw','hal_liftLimit','hal_traverseEnd','hal_colourOk','hal_distance2Mm','hal_currentA','hal_barMark'];
const nv = new Uint8Array(64); let nvWrites = 0;      // fake EEPROM: survives a restart
const nvCalls = new Array(64).fill(0);                  // hal_nvWrite calls per start address
const boot = () => new Function(...names, '"use strict";\n' + fwSrc + '\nreturn {begin:robot_begin, step:robot_step, status:robot_status, cfg, FEATURES, drive, controls, approach, climb, intake, chute, statusLine};')(
  () => now, (i, p) => { motor[i] = p; }, (s, d) => { sA[s] = d; }, (s, v) => { sS[s] = v; }, () => ball, () => hook, () => false, () => batt, () => heading, () => dist,
  m => logs.push(m), (r, t) => { if (r >= 0 && r < 4) { screen[r] = String(t); screenWrites++; } }, v => { rumbleV = v; }, (a, n) => Array.from(nv.slice(a, a + n)),
  (a, b) => { nvCalls[a]++; b.forEach((v, i) => { if (nv[a + i] !== v) { nv[a + i] = v; nvWrites++; } }); },
  B, 0, 1, 2, 3, 0, 1, 2, 3, 4, 0, 1, 2, 3, () => lineBits, () => menuBtn, () => raw, () => liftTop, () => barEndSw, () => colourOk, () => dist2, () => amps, () => markV);
let fw = boot();
function mech() {
  if (!mechOn) return;
  if (!ball) { if (sA[2] > 35 && sS[1] < -0.1 && queue.length) { ball = queue.shift(); throatMs = 0; } return; }
  throatMs += 20; if (throatMs < 60) return;
  if (sS[1] < -0.1) { ball === 1 ? outOr++ : outGr++; ball = 0; } else if (sS[1] > 0.1) { queue.push(ball); ball = 0; }
}
const pad = (lx = 0, ly = 0, rx = 0, held = 0, ry = 0) => ({ lx, ly, rx, held, ry });
const run = (p, ms, ok = true) => { for (let t = 0; t < ms; t += 20) { now += 20; fw.step(p, ok, now); mech(); } };
const tap = b => { run(pad(0, 0, 0, b), 40); run(pad(), 40); };
let fails = 0; const check = (c, m) => { if (!c) { fails++; console.log('  FAIL', m); } };
const st = () => fw.status();

// feature registry: every feature has reset/update/stop, drive runs last
check(fw.FEATURES.length >= 4 && fw.FEATURES.every(f => typeof f.reset === 'function' && typeof f.update === 'function' && typeof f.stop === 'function'), 'feature registry shape');
check(fw.FEATURES[fw.FEATURES.length - 1] === fw.drive, 'drive runs last');
fw.begin(); run(pad(), 400);
console.log('quick config');
run(pad(0,0,0,B.START), 40); run(pad(0,0,0,B.START|B.CIR), 40); run(pad(), 40);
check(st().profile === 1, 'profile 1'); run(pad(0,0,0,B.START), 40); run(pad(0,0,0,B.START|B.TRI), 40); run(pad(), 40);
console.log('drive');
run(pad(0, 1), 1000); check(motor.every(m => m > 0.9), 'forward');
check(fw.cfg.HAS_MECANUM === false, 'drive: plain wheels by default (config.h HAS_MECANUM 0)');
fw.cfg.HAS_MECANUM = true;
run(pad(1, 0), 1000); check(motor[0] > .9 && motor[1] < -.9 && motor[2] < -.9 && motor[3] > .9, 'mecanum (HAS_MECANUM true): strafe');
console.log('drive: plain wheels (HAS_MECANUM false)');
{
  fw.cfg.HAS_MECANUM = false;
  run(pad(1, 0), 1000); check(motor[0] > .9 && motor[2] > .9 && motor[1] < -.9 && motor[3] < -.9, 'plain wheels: left stick X turns clockwise on the spot');
  run(pad(0, 0, 1), 1000); check(motor[0] > .9 && motor[2] > .9 && motor[1] < -.9 && motor[3] < -.9, 'plain wheels: right stick X, the same turn');
  run(pad(1, 0, -1), 1000); check(motor[0] < -.9 && motor[2] < -.9 && motor[1] > .9 && motor[3] > .9, 'plain wheels: both sticks, the right stick wins');
  run(pad(0, 1, 0.5), 1000); check(Math.abs(motor[0] - motor[2]) < .01 && Math.abs(motor[1] - motor[3]) < .01 && motor[0] > motor[1], 'plain wheels: forward and turning, each side as one');
  logs = []; run(pad(0, 0, 0, B.L3), 40); run(pad(), 40);
  check(logs.some(l => l.includes('field-oriented drive: plain wheels')), 'plain wheels: no field-oriented drive (L3 says why)');
  run(pad(), 500);                                   // back to the default: plain wheels
}
console.log('failsafe');
run(pad(0, 1), 200, false); check(motor.every(m => m === 0) && st().failsafe, 'failsafe'); run(pad(), 100);
console.log('chute aim (HAS_CHUTE_TILT)');
{
  const C = fw.cfg;
  check(C.HAS_CHUTE_TILT === true && st().chuteAim === C.GATE_OPEN, 'chute: starts as designed (GATE_OPEN)');
  run(pad(0, 0, 0, 0, 1), 250);
  check(Math.abs(st().chuteAim - (C.GATE_OPEN - C.CHUTE_AIM_DPS * 0.25)) < 2, 'chute: right stick up aims it flatter (further) while standing still');
  const a = st().chuteAim;
  run(pad(0, 1, 0, 0, 1), 300); check(st().chuteAim === a, 'chute: no aiming while driving (the right stick only turns)');
  run(pad(0, 0, 0, B.L2), 100); check(sA[2] === a, 'chute: a release opens the gate at the aim'); run(pad(), 100);
  check(sA[2] === C.GATE_CLOSED, 'chute: gate closed again');
  run(pad(0, 0, 0, 0, -1), 4000); check(st().chuteAim === C.CHUTE_AIM_MAX, 'chute: stick down, aim stops at CHUTE_AIM_MAX (steepest)');
  run(pad(0, 0, 0, 0, 1), 4000); check(st().chuteAim === C.CHUTE_AIM_MIN, 'chute: stick up, aim stops at CHUTE_AIM_MIN (flattest)');
  const sc = { secondsLeft: 100, imuOk: false, fieldOriented: false, headingHold: false, approachPhase: 0, chuteAim: C.GATE_OPEN + 10 };
  check(fw.statusLine(sc, 3) === 'imu -- -- - ap - c+10', 'chute: aim on screen row 3: ' + fw.statusLine(sc, 3));
  sc.approachPhase = 2; check(fw.statusLine(sc, 3) === 'imu -- -- - ap HOLD', 'chute: aim left off row 3 when it does not fit');
  C.HAS_CHUTE_TILT = false;                       // no link: the stick does nothing, releases open at GATE_OPEN
  run(pad(0, 0, 0, 0, 1), 300); check(st().chuteAim === C.CHUTE_AIM_MIN, 'chute: no link, the stick does not aim');
  run(pad(0, 0, 0, B.L2), 100); check(sA[2] === C.GATE_OPEN, 'chute: no link, the gate opens at GATE_OPEN'); run(pad(), 100);
  check(fw.statusLine(sc, 3) === 'imu -- -- - ap HOLD' && fw.statusLine(Object.assign({}, sc, { approachPhase: 0 }), 3) === 'imu -- -- - ap -', 'chute: no link, nothing on screen');
  C.HAS_CHUTE_TILT = true; fw.chute.reset(); run(pad(), 40);
  check(st().chuteAim === C.GATE_OPEN, 'chute: reset to the design');
}
console.log('sorting at intake');
tap(B.R1); ball = 1; run(pad(), 60); ball = 0; run(pad(), 60); check(st().nOrange === 1, 'took orange');
ball = 2; run(pad(), 60); check(sS[1] === fw.cfg.INTAKE_SORT_REJECT, 'rejects green'); ball = 0;
{ // ball lift: the reject lasts until the green has ridden the belt back down and out of the mouth
  const C = fw.cfg, R = fw.intake.sortRejectMs();
  check(R === Math.round(C.REJECT_MS + C.BALL_LIFT_MM * 1000 / (C.BALL_LIFT_MM_S * -C.INTAKE_SORT_REJECT)), 'lift: reject = REJECT_MS + ride down the lift');
  check(C.BALL_LIFT_MM === 0 || R > C.REJECT_MS, 'lift: reject longer than at the mouth');
  run(pad(), R - 120); check(sS[1] === C.INTAKE_SORT_REJECT, 'lift: still reversing while the green rides down');
  run(pad(), 200); check(sS[1] === C.INTAKE_IN && st().nGreen === 0, 'lift: pulls in again after the ride down');
  const keepL = C.BALL_LIFT_MM; C.BALL_LIFT_MM = 0;
  check(fw.intake.sortRejectMs() === C.REJECT_MS, 'lift: no lift (0) = REJECT_MS');
  C.BALL_LIFT_MM = keepL;
}
{ // a gentler automatic reject: only the sorting reject changes, the manual spit (square) stays at INTAKE_REJECT
  const keep = fw.cfg.INTAKE_SORT_REJECT; fw.cfg.INTAKE_SORT_REJECT = -0.5;
  ball = 2; run(pad(), 60); check(sS[1] === -0.5, 'gentle reject: green spat at INTAKE_SORT_REJECT'); ball = 0; run(pad(), fw.intake.sortRejectMs() + 100);
  check(st().nGreen === 0 && sS[1] === fw.cfg.INTAKE_IN, 'gentle reject: green not counted, intake pulls in again');
  run(pad(0, 0, 0, B.SQU), 60); check(sS[1] === fw.cfg.INTAKE_REJECT, 'gentle reject: manual spit still at INTAKE_REJECT'); run(pad(), 100);
  fw.cfg.INTAKE_SORT_REJECT = keep;
}
console.log('collect all, then selective release');
tap(B.LEFT); ball = 2; run(pad(), 60); ball = 0; run(pad(), 60); ball = 1; run(pad(), 60); ball = 0; run(pad(), 60); ball = 2; run(pad(), 60); ball = 0; run(pad(), 60);
check(st().nOrange === 2 && st().nGreen === 2, 'counts 2+2'); tap(B.R1);
queue = [1, 2, 1, 2]; mechOn = true;
run(pad(0,0,0,B.R2), 3000); check(outOr === 2 && outGr === 0 && queue.length === 2, 'released oranges only'); run(pad(), 100);
tap(B.SELECT); queue.push(1);
run(pad(0,0,0,B.L2), 3000); check(outOr === 3 && outGr === 0, 'purged stray orange'); run(pad(), 100);
run(pad(0,0,0,B.R2), 3000); check(outGr === 2 && queue.length === 0 && st().hopper === 0, 'released greens'); run(pad(), 100);
console.log('counting');
mechOn = false; tap(B.R1);                       // still collect-all from above
{ const h = st().hopper; ball = 2; run(pad(), 40); run(pad(0,0,0,B.SQU), 100); ball = 0; run(pad(), 60); check(st().hopper === h, 'spat ball not counted'); }
{ const o = st().nOrange, g = st().nGreen; ball = 2; run(pad(), 60); ball = 1; run(pad(), 60); ball = 0; run(pad(), 60);
  check(st().nOrange === o + 1 && st().nGreen === g + 1, 'touching balls of two colours count as two'); }
tap(B.R1);
run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
console.log('jam');
mechOn = false; tap(B.LEFT); tap(B.R1); ball = 1; run(pad(), 1700); check(sS[1] === fw.cfg.INTAKE_REJECT, 'jam reverse'); ball = 0; run(pad(), 600); tap(B.R1);
console.log('climb');
run(pad(0,0,0,B.L2|B.R2), 40); run(pad(), 40); check(st().climbMode, 'climb mode');
run(pad(0,0,0,B.UP), 500); check(sS[3] === 0, 'winch blocked without hook');
hook = true; run(pad(0,0,0,B.UP), 600); check(st().lifted, 'lifted'); run(pad(0,1,0,B.RIGHT), 200); check(motor[0] === 0, 'drive locked');
console.log('match over, reset');
run(pad(0,0,0,B.L2|B.R2), 40); run(pad(), 40); hook = false;
run(pad(), 181000); check(st().matchState === 'over' && motor[0] === 0, 'stops at 3:00');
run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 100); check(st().matchState === 'wait', 'reset after match');
console.log('restart mid-match resumes the timer');
const restart = gap => { now += gap; fw = boot(); fw.begin(); };
nvWrites = 0; run(pad(0, 1), 500); check(st().matchState === 'run', 'match started');
run(pad(0, 1), 50000); restart(fw.cfg.RESUME_GAP_MS); run(pad(), 400);
check(st().matchState === 'run' && st().resumed, 'resumed');
check(Math.abs(st().secondsLeft - (180 - 52.4)) < 1.2, 'seconds left after resume');
run(pad(0, 1), 127000); check(st().matchState === 'run', 'still running before real end');
run(pad(0, 1), 1500); check(st().matchState === 'over' && motor[0] === 0 && nv[0] === 0, 'stops at real 3:00, record erased');
check(nvWrites <= 2 * 180 + 16, 'EEPROM writes per match (+ settings and hopper records written and erased once)');
restart(0); run(pad(), 400); check(st().matchState === 'wait', 'nothing to resume after the match');
console.log('SELECT+START mid-match resets and erases the saved timer');
run(pad(0, 1), 5000); check(nv[0] === 0xA5, 'saved'); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 100);
check(st().matchState === 'wait' && nv[0] === 0, 'reset mid-match'); restart(0); run(pad(), 400); check(st().matchState === 'wait', 'no resume after reset');
console.log('restart when the match ended while off');
run(pad(0, 1), 179500); restart(fw.cfg.RESUME_GAP_MS); run(pad(0, 1), 400); check(st().matchState === 'over' && motor[0] === 0, 'stays stopped');
console.log('stick buttons');
{
  let c = fw.controls.decode(pad(0, 0, 0, B.L3 | B.R3 | B.RIGHT), 0, false);
  check(c.fieldToggle && c.approach && c.headingZero, 'L3 / R3 / RIGHT decode');
  c = fw.controls.decode(pad(0, 0, 0, B.L3 | B.R3), B.L3 | B.R3, false);
  check(!c.fieldToggle && c.approach, 'L3 is a press, R3 is held');
  c = fw.controls.decode(pad(0, 0, 0, B.RIGHT), 0, true);
  check(!c.headingZero && c.traverse === 1, 'climb mode: RIGHT = traverse');
}

// ---- heading feature tests (field-oriented drive + heading hold) go here ----
console.log('heading: field-oriented drive + heading hold (HAS_IMU on)');
{
  const h = fw.FEATURES[0], pf = fw.cfg.PROFILES[0];
  check(typeof h.assist === 'function' && typeof h.fieldOriented === 'function', 'heading registered first, with an assist');
  heading = 30; check(fw.cfg.HAS_IMU === false, 'HAS_IMU off by default (as config.h)');
  h.reset(pf); let c = { vx: 1, vy: 0, w: 0, fieldToggle: true, anyInput: true }; h.assist(c, { now: 0, dtMs: 20, dt: 0.02, profile: pf });
  check(c.vx === 1 && !h.fieldOriented(), 'no IMU: command unchanged, field-oriented stays off');
  fw.cfg.HAS_IMU = true; fw.cfg.HAS_MECANUM = true;   // field-oriented drive needs mecanum wheels
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);          // fresh match (the last one ended)
  let tk = { now: now, dtMs: 20, dt: 0.02, profile: pf };
  const step = (vx, vy, w, toggle = false, zero = false) => {
    c = { vx, vy, w, fieldToggle: toggle, headingZero: zero, anyInput: !!(vx || vy || w || toggle || zero) };
    tk.now += 20; h.assist(c, tk);
  };
  const near = (a, b) => Math.abs(a - b) < 0.02;
  heading = 30; h.reset(pf);
  check(h.ok() && !h.fieldOriented(), 'IMU ok, field-oriented off at start');
  step(1, 0, 0); check(c.vx === 1 && c.vy === 0, 'robot-oriented by default');
  step(0, 0, 0, true); check(h.fieldOriented() && near(h.relDeg(), 0), 'L3: on, zero at the first input');
  heading = 120; step(1, 0, 0.5); check(near(c.vx, 0) && near(c.vy, -1) && c.w === 0.5, '90 deg: stick forward -> strafe left');
  step(0, 1, 0.5); check(near(c.vx, 1) && near(c.vy, 0), '90 deg: stick right -> forward');
  heading = -150; step(1, 0, 0.5); check(near(c.vx, -1) && near(c.vy, 0), '180 deg: reversed');
  heading = 120; step(0, 0, 0, false, true); step(1, 0, 0.5); check(near(c.vx, 1) && near(c.vy, 0), 'D-pad RIGHT re-zeroes');
  heading = -150; step(0, 0, 0, true); check(!h.fieldOriented(), 'L3: off'); step(1, 0, 0.5); check(c.vx === 1 && c.vy === 0, 'robot-oriented again');
  heading = 100; step(0, 0, 0.5); step(1, 0, 0); check(c.w === 0 && !h.holding(), 'settling after a turn');
  for (let i = 0; i < 20; i++) step(1, 0, 0); check(h.holding() && c.w === 0, 'heading captured');
  heading = 90; step(1, 0, 0); step(1, 0, 0); check(c.w > 0.1 && c.w <= fw.cfg.HOLD_MAX_W, 'hold turns clockwise back');
  heading = 110; step(1, 0, 0); step(1, 0, 0); check(c.w < -0.1 && c.w >= -fw.cfg.HOLD_MAX_W, 'hold turns anticlockwise back');
  heading = 160; step(0, 1, 0); step(0, 1, 0); check(c.w === -fw.cfg.HOLD_MAX_W, 'hold clamped');
  heading = 100.5; step(1, 0, 0); step(1, 0, 0); check(c.w === 0, 'deadband');
  heading = 140; step(1, 0, 0.3); check(c.w === 0.3 && !h.holding(), 'driver rotation releases the hold');
  step(1, 0, 0); check(c.w === 0, 'no snap back after a turn');
  for (let i = 0; i < 20; i++) step(1, 0, 0);
  heading = 120; step(0, 0, 0); step(0, 0, 0); check(c.vx === 0 && c.vy === 0 && c.w === 0 && !h.holding(), 'no creep with the stick centred');

  console.log('heading: through the robot loop');
  run(pad(0,0,0,B.L1), 40); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // start, then reset: a new match (before a match SELECT+START is quick config)
  heading = 0; tap(B.L3); check(st().fieldOriented, 'L3 through the loop');
  heading = 90; run(pad(0, 1), 1000); check(motor[0] < -0.5 && motor[1] > 0.5 && motor[2] > 0.5 && motor[3] < -0.5, 'wheels strafe left at 90 deg');
  heading = 60; run(pad(), 1500); check(motor.every(m => Math.abs(m) < 0.001), 'no creep at rest');
  tap(B.RIGHT); run(pad(0, 1), 1000); check(motor[0] > 0.9 && motor[1] > 0.9 && st().headingHold, 'D-pad RIGHT re-zero, hold on');
  heading = 45; run(pad(0, 1), 300); check(motor[0] + motor[2] - motor[1] - motor[3] > 0.3, 'wheels turn it back clockwise');
  run(pad(0,0,0,B.L2|B.R2), 40); run(pad(), 40); run(pad(0, 1), 500); heading = 40; run(pad(0, 1), 200);
  check(st().climbMode && !st().headingHold, 'no hold in climb mode'); tap(B.SELECT);
  logs = []; heading = NaN; run(pad(0, 1), 1000);
  check(!st().fieldOriented && motor.every(m => m > 0.9), 'IMU lost: plain forward');
  check(logs.filter(m => /IMU lost/.test(m)).length === 1, 'IMU lost logged once');
  heading = 90; run(pad(0, 1), 500); check(!st().fieldOriented && motor.every(m => m > 0.9), 'IMU back but not trusted');
  tap(B.RIGHT); check(st().fieldOriented, 're-zero: trusted again');
  heading = NaN; fw.cfg.HAS_IMU = false; fw.cfg.HAS_MECANUM = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

console.log('(separator)');

// ---- approach feature tests (mountain release macro) go here ----
{
  console.log('approach feature');
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match
  check(fw.cfg.HAS_DISTANCE === true, 'simulator has the distance sensor');
  check(fw.FEATURES.indexOf(fw.approach) >= 0 && fw.FEATURES.indexOf(fw.approach) < fw.FEATURES.indexOf(fw.drive), 'approach registered before drive');
  // fake world: a wall `wall` mm in front of the sensor; the robot moves 680 mm/s at full power
  let wall = -1, frozen = false;
  const runD = (p, ms) => {
    for (let t = 0; t < ms; t += 20) {
      dist = wall < 0 ? -1 : Math.min(fw.cfg.DIST_MAX_MM, Math.floor(wall));
      now += 20; fw.step(p, true, now); mech();
      if (!frozen && wall >= 0) { wall -= (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680 * 0.02; if (wall < 5) wall = 5; }
    }
  };
  const r3 = pad(0, 0, 0, B.R3), A = fw.cfg, ph = () => st().approachPhase;
  const logged = s => logs.some(m => m.indexOf(s) >= 0);
  tap(B.LEFT); tap(B.R1);                          // collect all, intake on
  for (const b of [1, 2, 1]) { ball = b; run(pad(), 60); ball = 0; run(pad(), 60); }
  tap(B.R1); tap(B.LEFT);
  check(st().nOrange === 2 && st().nGreen === 1, 'approach: hopper counted 2+1');
  queue = [1, 2, 1]; mechOn = true; outOr = outGr = 0; logs = [];

  run(pad(0, 0, 0, 0, 1), 400);                    // chute aimed away from the design: the macro still releases at GATE_OPEN
  wall = 500; runD(r3, 400);
  check(ph() === 1 && motor.every(m => m > 0.2), 'approach: drives forward when far');
  let maxP = 0, nearP = 1;
  for (let i = 0; i < 150 && ph() === 1; i++) { runD(r3, 20); maxP = Math.max(maxP, motor[0]); if (wall < 110 && ph() === 1) nearP = motor[0]; }
  check(maxP <= A.APPROACH_MAX + 0.01, 'approach: speed capped');
  check(nearP < 0.3 && nearP > 0.05, 'approach: slows down near the target');
  check(ph() === 2, 'approach: holds at the target');
  runD(r3, 200); check(Math.abs(wall - A.APPROACH_TARGET_MM) <= A.APPROACH_TOL_MM + 10, 'approach: at the release distance');
  const gates = new Set();
  for (let i = 0; i < 250; i++) { runD(r3, 20); if (sA[2] > 35) gates.add(sA[2]); }
  check(gates.size === 1 && gates.has(A.GATE_OPEN), 'approach: releases at GATE_OPEN whatever the chute aim (' + [...gates].join(',') + ')');
  fw.chute.reset();
  check(outOr === 2 && outGr === 0 && queue.length === 1, 'approach: releases the target colour only');
  check(ph() === 4 && sA[2] === A.GATE_CLOSED && Math.abs(motor[0]) < 0.05, 'approach: done, gate closed, stopped');
  check(logged('approach: done'), 'approach: done is logged');
  runD(r3, 500); check(ph() === 4 && outGr === 0, 'approach: does not restart while R3 is still held');
  runD(pad(), 100); check(ph() === 0, 'approach: idle after R3 is let go');
  mechOn = false;

  wall = 10; runD(r3, 200); check(motor[0] < 0, 'approach: too close backs off'); runD(pad(), 1000);

  wall = 400; runD(r3, 300); check(ph() === 1 && motor[0] > 0.1, 'approach: running');
  runD(pad(), 40); check(ph() === 0, 'approach: R3 let go aborts at once');
  runD(pad(), 1000); check(Math.abs(motor[0]) < 0.02, 'approach: stopped after abort');

  wall = 400; runD(r3, 300); runD(pad(1, 0, 0, B.R3), 1000);
  check(ph() === 0 && motor[0] > 0.4 && motor[1] < -0.4, 'approach: hard stick move = driver override');
  runD(r3, 1000); check(ph() === 0 && Math.abs(motor[0]) < 0.02, 'approach: no restart while R3 stays held');
  runD(pad(), 100);

  logs = [];
  wall = -1; runD(r3, 500); check(ph() === 0 && Math.abs(motor[0]) < 0.02 && logged('no distance sensor'), 'approach: no sensor -> nothing'); runD(pad(), 100);
  wall = 1500; runD(r3, 500); check(ph() === 0 && Math.abs(motor[0]) < 0.02 && logged('nothing in range'), 'approach: out of range -> nothing'); runD(pad(), 100);
  wall = 5000; runD(r3, 500); check(ph() === 0 && Math.abs(motor[0]) < 0.02, 'approach: nothing seen -> nothing'); runD(pad(), 100);
  fw.cfg.HAS_DISTANCE = false; wall = 300; runD(r3, 500);
  check(ph() === 0 && Math.abs(motor[0]) < 0.02, 'approach: HAS_DISTANCE false -> nothing'); runD(pad(), 100); fw.cfg.HAS_DISTANCE = true;

  wall = 400; runD(r3, 300); wall = -1; runD(r3, A.APPROACH_LOST_MS + 100);
  check(ph() === 0 && logged('target lost'), 'approach: reading lost aborts'); runD(pad(), 100);

  wall = 400; frozen = true; runD(r3, A.APPROACH_TIMEOUT_MS - 200); check(ph() === 1, 'approach: still trying before the timeout');
  runD(r3, 500); check(ph() === 0 && logged('timeout'), 'approach: timeout');
  runD(r3, 1000); check(Math.abs(motor[0]) < 0.02, 'approach: stopped after timeout'); frozen = false; runD(pad(), 100);

  run(pad(0,0,0,B.L2|B.R2), 40); run(pad(), 40); check(st().climbMode, 'climb mode on');
  wall = 400; runD(r3, 500); check(ph() === 0 && Math.abs(motor[0]) < 0.02 && logged('blocked in climb mode'), 'approach: blocked in climb mode');
  runD(pad(), 100); tap(B.SELECT); check(!st().climbMode, 'climb mode off');
  tap(B.CRO); run(pad(), 1500);
  wall = 400; runD(r3, 500); check(ph() === 0 && Math.abs(motor[0]) < 0.02 && logged('arm is lowered'), 'approach: blocked with the arm lowered');
  runD(pad(), 100); tap(B.TRI); run(pad(), 2000);
  dist = -1;
}

// ---- ball count tests (touching balls of the same colour) ----
{
  const C = fw.cfg;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match
  mechOn = false; tap(B.LEFT); tap(B.R1);                    // collect all, intake on
  check(st().hopper === 0 && sS[1] === C.INTAKE_IN, 'count: start empty, intake on');
  console.log('count: touching balls of the same colour');
  ball = 2; run(pad(), C.BALL_PASS_MS + 20); ball = 0; run(pad(), 60);
  check(st().nGreen === 1 && st().hopper === 1, 'count: one slow ball is one ball');
  ball = 2; run(pad(), 2 * C.BALL_PASS_MS); ball = 0; run(pad(), 60);
  check(st().nGreen === 3 && st().hopper === 3, 'count: two touching greens count as two');
  ball = 1; run(pad(), 3 * C.BALL_PASS_MS); ball = 0; run(pad(), 60);
  check(st().nOrange === 3 && st().hopper === 6, 'count: three touching oranges count as three');
  logs = []; ball = 2; run(pad(), C.JAM_MS + 100);
  check(sS[1] === C.INTAKE_REJECT && st().hopper === 6 && logs.some(m => /split balls not counted/.test(m)), 'count: stuck ball, jam undoes the splits');
  ball = 0; run(pad(), 600);
  check(st().hopper === 6 && st().nGreen === 3 && sS[1] === C.INTAKE_IN, 'count: after the jam');
  tap(B.R1); ball = 1; run(pad(), 3 * C.BALL_PASS_MS); ball = 0; run(pad(), 60);
  check(st().hopper === 6, 'count: no split while the roller is not pulling in');
  tap(B.R1);
  for (let i = 0; i < 5; i++) { ball = 1; run(pad(), 60); ball = 0; run(pad(), 60); }
  check(st().hopper === C.HOPPER_CAP - 1, 'count: one below full');
  ball = 2; run(pad(), 3 * C.BALL_PASS_MS); check(st().hopper === C.HOPPER_CAP - 1, 'count: splits never fill the hopper');
  ball = 0; run(pad(), 60); check(st().hopper === C.HOPPER_CAP && sS[1] === 0, 'count: full when the last ball goes in');
  ball = 2; run(pad(), 200); run(pad(0,0,0,B.R2), 20);       // target orange; a green waits at the sensor
  check(sS[1] === C.INTAKE_KEEP && sA[2] === C.GATE_OPEN, 'release: a waiting wrong ball is pulled back, not pushed out');
  ball = 0; run(pad(), 100);
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- approach slot steps tests (one ball each to Slot 1 and Slot 2) ----
{
  let c = fw.controls.decode(pad(0, 0, 0, B.R3 | B.DOWN), B.R3, false);
  check(c.slotSteps && c.approach && c.armTrim === 0, 'slot steps: R3 + D-pad DOWN, no arm trim');
  c = fw.controls.decode(pad(0, 0, 0, B.DOWN), 0, false);
  check(!c.slotSteps && c.armTrim === -1, 'slot steps: D-pad DOWN alone is arm trim');
  console.log('approach slot steps');
  const C = fw.cfg, ph = () => st().approachPhase, sl = () => st().approachSlot;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match
  tap(B.SELECT); tap(B.LEFT); tap(B.R1);                      // target green, collect all, intake on
  const balls = [2, 1, 2, 2, 2];
  for (const b of balls) { ball = b; run(pad(), 60); ball = 0; run(pad(), 60); }
  tap(B.R1); tap(B.LEFT);
  check(st().nGreen === 4 && st().nOrange === 1 && !st().targetOrange, 'slot steps: hopper 4 green + 1 orange');
  queue = balls.slice(); mechOn = true; outOr = outGr = 0;
  let wall = 400, at = [], slotAt = [];
  const runS = (p, ms) => {
    for (let t = 0; t < ms; t += 20) {
      dist = Math.floor(wall); now += 20; fw.step(p, true, now);
      const before = outGr; mech();
      if (outGr > before) { at.push(wall); slotAt.push(sl()); }
      wall -= (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680 * 0.02; if (wall < 5) wall = 5;
    }
  };
  const r3 = pad(0, 0, 0, B.R3);
  runS(r3, 100); check(ph() === 1 && sl() === 3, 'slot steps: a normal run aims at Slot 3');
  runS(pad(0, 0, 0, B.R3 | B.DOWN), 40); check(sl() === 1, 'slot steps: D-pad DOWN switches to Slot 1 first');
  runS(r3, 12000);
  check(at.length === 4 && outOr === 0 && queue.length === 1, 'slot steps: 4 greens out, orange kept');
  // simulator landing bands (default ramp, 3D-model mountain): Slot 1 173-234 mm (127-172 is the decorative tier), Slot 2 62-126 mm, Slot 3 <= 61 mm
  check(at[0] >= 173 && at[0] <= 234 && slotAt[0] === 1, 'slot steps: first ball from the Slot 1 distance');
  check(at[1] >= 62 && at[1] <= 126 && slotAt[1] === 2, 'slot steps: second ball from the Slot 2 distance');
  check(at[2] <= 61 && at[3] <= 61 && slotAt[2] === 3 && slotAt[3] === 3, 'slot steps: the rest from the Slot 3 distance');
  check(ph() === 4 && sA[2] === C.GATE_CLOSED, 'slot steps: done, gate closed');
  runS(pad(), 100); check(ph() === 0 && sl() === 0, 'slot steps: idle after R3 is let go');

  queue = [2]; mechOn = false; tap(B.LEFT); tap(B.R1); ball = 2; run(pad(), 60); ball = 0; run(pad(), 60); tap(B.R1); tap(B.LEFT); mechOn = true;
  wall = 400; at = []; outGr = 0;
  runS(pad(0, 0, 0, B.R3 | B.DOWN), 40); runS(r3, 6000);
  check(at.length === 1 && at[0] >= 173 && at[0] <= 234 && ph() === 4, 'slot steps: one ball only -> done after Slot 1');
  runS(pad(), 100);

  queue = [2, 2]; mechOn = false; tap(B.LEFT); tap(B.R1);
  for (let i = 0; i < 2; i++) { ball = 2; run(pad(), 60); ball = 0; run(pad(), 60); }
  tap(B.R1); tap(B.LEFT); mechOn = true;
  wall = 300; at = []; outGr = 0;
  for (let i = 0; i < 400 && ph() !== 3; i++) runS(r3, 20);
  runS(pad(0, 0, 0, B.R3 | B.DOWN), 40); runS(r3, 5000);
  check(at.length === 2 && at[0] <= 61 && at[1] <= 61 && ph() === 4, 'slot steps: D-pad DOWN after the release started is ignored');
  runS(pad(), 100);
  mechOn = false; dist = -1;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- line sensor tests (square up on a line) ----
{
  const C = fw.cfg, ph = () => st().approachPhase;
  check(C.HAS_LINE_SENSORS === false, 'line: HAS_LINE_SENSORS off by default (as config.h)');
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match
  // fake world: the line (14 mm tape) is yL / yR mm ahead of the left / right sensor; mecanum kinematics
  // as in the page: sensors 100 mm left/right of the centre, (half wheelbase + half track) 198 mm, 680 mm/s
  let yL = 0, yR = 0, rightDead = false, useDist = false;
  const runL = (p, ms) => {
    for (let t = 0; t < ms; t += 20) {
      lineBits = (yL <= 0 && yL > -14 ? 1 : 0) | (!rightDead && yR <= 0 && yR > -14 ? 2 : 0);
      dist = useDist ? Math.floor((yL + yR) / 2 + 70) : -1;   // line 70 mm in front of the mountain
      now += 20; fw.step(p, true, now); mech();
      const vf = (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680, om = (motor[0] - motor[1] + motor[2] - motor[3]) / 4 * 680 / 198;
      yL -= (vf + om * 100) * 0.02;
      yR -= (vf - om * 100) * 0.02;
    }
  };
  const load2 = () => {                             // two oranges in the hopper (target orange)
    mechOn = false; tap(B.R1);
    for (let i = 0; i < 2; i++) { ball = 1; run(pad(), 60); ball = 0; run(pad(), 60); }
    tap(B.R1); queue = [1, 1]; mechOn = true; outOr = outGr = 0;
  };
  const r3 = pad(0, 0, 0, B.R3);
  console.log('line: off -> R3 without a distance target does nothing');
  dist = -1; runL(r3, 300); check(ph() === 0 && Math.abs(motor[0]) < 0.02, 'line: off, nothing happens'); runL(pad(), 100);

  C.HAS_LINE_SENSORS = true;
  console.log('line: no distance target -> creep to the line, square up, release');
  load2(); check(st().nOrange === 2, 'line: hopper 2 oranges');
  yL = 60; yR = 110; runL(r3, 200);
  check(fw.approach.onLine() && motor[0] > 0.05 && motor[1] > 0.05, 'line: creeping forward');
  runL(pad(0, 0, 0, B.R3 | B.DOWN), 40); check(st().approachSlot === 3, 'line: slot steps ignored without distance');
  for (let i = 0; i < 300 && yL > 0; i++) runL(r3, 20);
  runL(r3, 200); check(motor[0] < 0.05 && motor[2] < 0.05 && motor[1] > motor[0] + 0.2, 'line: pivot about the left sensor');
  runL(r3, 5000);
  check(outOr === 2 && ph() === 4, 'line: released at the line');
  check(Math.abs(yL - yR) < 12 && yL <= 0 && yR <= 0 && yL > -45 && yR > -45, 'line: square on the line');
  runL(pad(), 100); check(ph() === 0, 'line: idle after R3');

  console.log('line: only one sensor ever sees the line -> abort');
  load2(); rightDead = true; yL = 60; yR = 60; logs = [];
  runL(r3, 3000 + C.LINE_SQUARE_MS);
  check(ph() === 0 && outOr === 0 && Math.abs(motor[0]) < 0.05 && logs.some(m => /only one line sensor/.test(m)), 'line: one-sided line aborts, nothing released');
  runL(pad(), 100); rightDead = false; mechOn = false; queue = [];

  console.log('line: distance approach squares up on the line, then goes on');
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  load2(); useDist = true; yL = 180; yR = 240;
  runL(r3, 200); check(!fw.approach.onLine() && ph() === 1, 'line: distance mode');
  runL(r3, 6000);
  check(outOr === 2 && ph() === 4, 'line: distance mode released');
  check(Math.abs(yL - yR) < 12, 'line: distance mode squared up');   // needs the LINE_CREEP cap near the line (askew ~15 mm without it)
  check(Math.abs((yL + yR) / 2 + 70 - C.APPROACH_TARGET_MM) <= C.APPROACH_TOL_MM + 10, 'line: then at the release distance');
  runL(pad(), 100);
  useDist = false; mechOn = false; queue = []; lineBits = 0; dist = -1; C.HAS_LINE_SENSORS = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- climb tests (closed-loop auto-climb: hook switch, swing) ----
{
  console.log('auto-climb: closed loop');
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match
  const C = fw.cfg, ph = () => fw.climb.phase, none = pad();
  const logged = s => logs.some(m => m.indexOf(s) >= 0);
  const enterClimb = () => { run(pad(0,0,0,B.L2|B.R2), 40); run(pad(), 40); };
  hook = false; heading = NaN; logs = [];
  enterClimb(); check(st().climbMode && st().matchState === 'run', 'climb: mode on, match running');
  tap(B.START); check(ph() === 1 && sS[3] === 0, 'auto-climb: waits for the hook (SEAT)');
  run(none, C.AUTO_SEAT_TIMEOUT_MS);
  check(ph() === 0 && sS[3] === 0 && !st().lifted && logged('hook not on the bar'), 'auto-climb: never seated -> abort');
  check(fw.climb.rumble(now) === 255, 'auto-climb: abort rumble'); run(none, 700); check(fw.climb.rumble(now) === 0, 'abort rumble ends');
  tap(B.START); run(none, 200); hook = true; run(none, C.AUTO_SEAT_MS - 40);
  check(ph() === 1 && sS[3] === 0, 'auto-climb: seat not confirmed yet');
  hook = false; run(none, 20); hook = true; run(none, C.AUTO_SEAT_MS - 40); check(ph() === 1, 'auto-climb: switch bounce restarts the seat count');
  run(none, 60); check(ph() === 2 && sS[3] === C.WINCH_UP, 'auto-climb: seated -> LIFT');
  run(none, 100); hook = false; run(none, 40); check(ph() === 2 && sS[3] === 0, 'auto-climb: winch pauses while the switch is open');
  hook = true; run(none, 40); check(ph() === 2 && sS[3] === C.WINCH_UP, 'auto-climb: short bounce continues');
  hook = false; run(none, C.AUTO_HOOK_LOST_MS + 20);
  check(ph() === 0 && sS[3] === 0 && !st().lifted && logged('hook slipped off the bar'), 'auto-climb: hook slipped -> abort');
  hook = true; tap(B.START); run(none, 300); check(ph() === 2, 'auto-climb: lifting again');
  run(pad(0,0,0,B.UP), 40); check(ph() === 0 && sS[3] === C.WINCH_UP && logged('manual input'), 'auto-climb: manual input cancels');
  run(none, 40); tap(B.START); run(none, 200); run(none, 200, false);
  check(ph() === 0 && sS[3] === 0 && st().failsafe, 'auto-climb: failsafe stops it'); run(none, 100);

  const fullRun = imu => {
    restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // robot back on the floor
    fw.cfg.HAS_IMU = imu; heading = imu ? 0 : NaN; hook = true;
    enterClimb(); check(!st().lifted && st().climbMode, 'climb: on the floor');
    tap(B.START); run(none, C.AUTO_LIFT_MS + C.AUTO_SEAT_MS + 40);
    check(st().lifted && ph() === 3 && st().climbPhase === 3 && sS[3] === 0 && sS[4] === 0, 'auto-climb: lifted -> SETTLE (imu ' + imu + ')');
    run(pad(0, 1), 100); check(motor[0] === 0, 'auto-climb: drive locked while hanging');
    if (imu) {
      for (let i = 0; i < 40; i++) { heading = (i & 1) ? 5 : -5; run(none, 20); }
      check(ph() === 3 && sS[4] === 0, 'auto-climb (IMU): swinging -> keep waiting');
      heading = 0; run(none, C.SETTLE_STILL_MS + 40);
      check(ph() === 4 && sS[4] === C.TRAVERSE_SPEED, 'auto-climb (IMU): still -> TRAVERSE');
      for (let i = 0; i < 10; i++) { heading = (i & 1) ? 3 : -3; run(none, 20); }
      check(ph() === 4 && sS[4] === 0, 'auto-climb (IMU): twisting pauses the traverse');
      heading = 0; run(none, 40); check(sS[4] === C.TRAVERSE_SPEED, 'auto-climb (IMU): traverse resumes');
      run(none, C.AUTO_TRAVERSE_MS - 300); check(ph() === 4, 'auto-climb (IMU): pause not counted');
      run(none, 400);
    } else {
      run(none, C.AUTO_SETTLE_MS - 400); check(ph() === 3 && sS[4] === 0, 'auto-climb: timed settle');
      run(none, 300); check(ph() === 4 && sS[4] === C.TRAVERSE_SPEED, 'auto-climb: TRAVERSE');
      hook = false; run(none, 40); check(ph() === 4 && sS[4] === 0, 'auto-climb: switch open pauses the traverse'); hook = true;
      run(none, C.AUTO_TRAVERSE_MS);
    }
    check(ph() === 5 && sS[4] === 0 && sS[3] === 0 && logged('auto-climb: done'), 'auto-climb: DONE (imu ' + imu + ')');
    check(fw.climb.rumble(now) === 200 && st().lifted, 'auto-climb: done rumble, still hanging');
  };
  fullRun(false);
  tap(B.START); check(ph() !== 1 && ph() !== 0, 'auto-climb: START while hanging skips SEAT');
  hook = false; run(none, C.AUTO_HOOK_LOST_MS + 40);
  check(ph() === 0 && sS[4] === 0 && sS[3] === 0 && logged('open while hanging'), 'auto-climb: switch open while hanging -> abort');
  run(pad(0,0,0,B.RIGHT), 100); check(sS[4] === C.TRAVERSE_SPEED, 'manual traverse after abort'); run(none, 40); hook = true;
  run(none, Math.floor((st().secondsLeft - 1) * 1000)); tap(B.START); run(none, 2000);
  check(st().matchState === 'over' && !fw.climb.running() && sS[3] === 0 && sS[4] === 0, 'auto-climb: match end stops it');
  fullRun(true);
  fw.cfg.HAS_IMU = false; heading = NaN; hook = false;
}

// ---- status display tests (HAS_DISPLAY) ----
{
  console.log('status screen');
  const s = { secondsLeft: 151.2, matchState: 'run', failsafe: false, profile: 2, targetOrange: false, sortAtIntake: false,
    hopper: 5, nOrange: 3, nGreen: 2, climbMode: true, climbPhase: 3, lifted: true, imuOk: true, fieldOriented: true, headingHold: false, approachPhase: 2 };
  check(fw.statusLine(s, 0) === '2:32 RUN  P2 GR all', 'screen row 0: ' + fw.statusLine(s, 0));
  check(fw.statusLine(s, 1) === 'hop 5 or3 gr2', 'screen row 1');
  check(fw.statusLine(s, 2) === 'climb ON SETTLE hang', 'screen row 2');
  check(fw.statusLine(s, 3) === 'imu ok FO - ap HOLD', 'screen row 3');
  Object.assign(s, { failsafe: true, secondsLeft: 0, climbMode: false, climbPhase: 0, lifted: false, imuOk: false, fieldOriented: false });
  check(fw.statusLine(s, 0) === '0:00 FAIL P2 GR all' && fw.statusLine(s, 2) === 'climb off -' && fw.statusLine(s, 3) === 'imu -- -- - ap HOLD', 'screen rows, failsafe');
  check([0, 1, 2, 3].every(r => fw.statusLine(s, r).length <= 21), 'screen rows fit 21 characters');
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  check(fw.cfg.HAS_DISPLAY === true, 'simulator has the status screen');
  screen = ['', '', '', '']; screenWrites = 0; run(pad(), 1000);
  check(screenWrites >= 1000 / fw.cfg.DISPLAY_MS - 1 && screenWrites <= 1000 / fw.cfg.DISPLAY_MS + 1, 'one row per DISPLAY_MS');
  check(screen[0] === '3:00 WAIT P0 OR sort' && screen[1] === 'hop 0 or0 gr0' && screen[2] === 'climb off -', 'screen before the match: ' + screen.join('|'));
  run(pad(0, 1), 2000); check(screen[0].startsWith('2:5') && screen[0].includes('RUN'), 'screen while running: ' + screen[0]);
  run(pad(0, 1), 500, false); check(screen[0].includes('FAIL'), 'screen shows the failsafe');
  run(pad(), 200); fw.cfg.HAS_DISPLAY = false; screenWrites = 0; run(pad(), 500); check(screenWrites === 0, 'HAS_DISPLAY false: no screen writes');
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- hanging across a restart tests (brown-out on the bar) ----
{
  console.log('hanging survives a restart');
  const C = fw.cfg, A = C.NV_CLIMB_ADDR;
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // fresh match
  check(A === 3 && nv[A] === 0 && !st().lifted, 'hang: no record before the climb');
  run(pad(0, 1), 500); tap(B.L2|B.R2); hook = true;
  const watch = () => { const before = Array.from(nv.slice(A, A + 3)); return () => before.some((v, i) => v !== nv[A + i]); };
  run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + 200);
  check(st().lifted && nv[A] === 0x5A && nv[A + 1] === 1 && nv[A + 2] === ((0x5A ^ 1 ^ 0xFF) & 0xFF), 'hang: record written when lifted');
  const changed = watch(); const logsBefore = logs.length;
  run(pad(0,0,0,B.UP), 1500); run(pad(), 1000);
  check(!changed(), 'hang: written once');
  restart(C.RESUME_GAP_MS); run(pad(), 400);
  check(st().matchState === 'run' && st().resumed && st().lifted && st().climbMode, 'hang: restored after a restart');
  check(logs.slice(logsBefore).includes('climb: still hanging after a restart, drive locked'), 'hang: log line');
  run(pad(0, 1, 0.5), 300); check(motor.every(m => m === 0), 'hang: drive stays locked after a restart');
  hook = false; run(pad(0,0,0,B.UP), 200); check(sS[3] === fw.cfg.WINCH_UP, 'hang: winch still lifts by hand');
  run(pad(), 100); check(sS[3] === 0, 'hang: winch stops');
  check(fw.cfg.HAS_LIFT_LIMIT === true, 'hang: simulator has the top switch');
  hook = true; tap(B.START); run(pad(), 100);
  check(st().climbPhase === 2 && sS[3] === fw.cfg.WINCH_UP, 'hang: top switch fitted, auto-climb lifts on to it');
  liftTop = true; run(pad(), 40); check(st().climbPhase === 3 && sS[3] === 0, 'hang: lift ends on the top switch'); liftTop = false;
  run(pad(), C.AUTO_SETTLE_MAX_MS + C.AUTO_TRAVERSE_MS + 2000); check(st().climbPhase === 5 && st().lifted, 'hang: auto-climb finishes');
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 100);
  check(nv[A] === 0 && !st().lifted && !st().climbMode, 'hang: SELECT+START erases the record');
  restart(0); run(pad(), 400); check(!st().lifted && !st().climbMode, 'hang: next restart on the floor');
  run(pad(0, 1), 500); tap(B.L2|B.R2); run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + 200); check(nv[A] === 0x5A, 'hang: saved again');
  run(pad(), C.MATCH_S * 1000); check(st().matchState === 'over' && nv[A] === 0 && nv[0] === 0, 'hang: match end erases the record');
  restart(0); run(pad(), 400); check(!st().lifted && st().matchState === 'wait', 'hang: nothing restored after the match');
  run(pad(0, 1), 500); nv[A] = 0x5A; nv[A + 1] = 1; nv[A + 2] = 0;
  restart(C.RESUME_GAP_MS); run(pad(), 400); check(st().resumed && !st().lifted && !st().climbMode, 'hang: damaged record ignored');
  hook = false; run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  // no top switch: the lift is counted as done after a restart (never winches into the top stop)
  run(pad(0, 1), 500); fw.cfg.HAS_LIFT_LIMIT = false; tap(B.L2|B.R2); hook = true; run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + 200);
  now += C.RESUME_GAP_MS; fw = boot(); fw.cfg.HAS_LIFT_LIMIT = false; fw.begin(); run(pad(), 400);
  check(st().lifted && st().climbMode, 'hang (no top switch): restored');
  tap(B.START); run(pad(), 100); check(st().climbPhase === 3 && sS[3] === 0, 'hang (no top switch): auto-climb counts the lift as done');
  hook = false; run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  restart(0); run(pad(), 400);
}

// ---- driver settings across a restart tests (brown-out) ----
{
  console.log('driver settings survive a restart');
  const C = fw.cfg, A = C.NV_SETTINGS_ADDR;
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // fresh match
  check(A === 6 && nv[A] === 0, 'settings: no record before the match');
  run(pad(0,0,0,B.START), 40); run(pad(0,0,0,B.START|B.CRO), 40); run(pad(), 40);       // profile 2: green, collect all
  check(st().profile === 2 && !st().targetOrange && !st().sortAtIntake, 'settings: profile 2 picked');
  let writes = 0; const w0 = nvWrites;
  run(pad(0, 1), 300);
  check(nv[A] === 0xC3 && nv[A + 1] === 2 && nv[A + 2] === ((0xC3 ^ 2 ^ 0xFF) & 0xFF), 'settings: written when the match starts');
  tap(B.LEFT); check(nv[A + 1] === (2 | 8), 'settings: written again when sorting changes');
  writes = nvWrites; run(pad(), 1500); check(nvWrites - writes <= 4 && w0 >= 0, 'settings: not written every tick');
  const l0 = logs.length;
  restart(C.RESUME_GAP_MS); run(pad(), 400);   // brown-out: a fresh program starts at profile 0
  check(st().resumed && st().profile === 2 && !st().targetOrange && st().sortAtIntake, 'settings: profile, target and sorting restored');
  check(logs.slice(l0).includes('settings restored: P2 target GR sort ON'), 'settings: log line');
  nv[A + 2] ^= 0x55; restart(C.RESUME_GAP_MS); run(pad(), 400);
  check(st().resumed && st().profile === 0 && st().targetOrange, 'settings: damaged record ignored (profile 0)');
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  check(nv[A] === 0 && st().matchState === 'wait', 'settings: SELECT+START erases the record');
  restart(0); run(pad(), 400);
}

// ---- battery on the status screen tests ----
{
  console.log('battery on the status screen');
  const s = { hopper: 5, nOrange: 3, nGreen: 2 };
  check(fw.statusLine(s, 1) === 'hop 5 or3 gr2', 'battery: none measured');
  s.battVolts = 7.36; check(fw.statusLine(s, 1) === 'hop 5 or3 gr2 7.4V', 'battery: volts ' + fw.statusLine(s, 1));
  s.battVolts = 6.84; s.battLow = true; check(fw.statusLine(s, 1) === 'hop 5 or3 gr2 6.8V!', 'battery: low marker');
  Object.assign(s, { hopper: 12, nOrange: 12, nGreen: 0, battVolts: 10.06 }); check(fw.statusLine(s, 1) === 'hop 12 or12 gr0 10.1V', 'battery: fits 21');
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  check(st().battVolts < 0 && !st().battLow, 'battery: not measured');
  batt = 8.1; run(pad(), 100); check(Math.abs(st().battVolts - 8.1) < 0.01 && !st().battLow, 'battery: measured');
  batt = fw.cfg.BATT_WARN_V - 0.2; run(pad(), 4 * fw.cfg.BATT_FILTER_MS); check(st().battLow, 'battery: low');
  run(pad(), 400); check(screen[1].includes('6.8V!'), 'battery: low on screen ' + screen[1]);
  run(pad(0, 1), 500);
  let buzz = 0; for (let t = 0; t < 10000; t += 20) { run(pad(0, 1), 20); if (rumbleV === 160) buzz++; }
  check(buzz >= 150 / 20 && buzz <= 250 / 20, 'battery: low rumble every 10 s (' + buzz + ')');
  batt = 8.0; run(pad(0, 1), 4 * fw.cfg.BATT_FILTER_MS); buzz = 0; for (let t = 0; t < 10000; t += 20) { run(pad(0, 1), 20); if (rumbleV === 160) buzz++; }
  check(buzz === 0, 'battery: no rumble when fine');
  batt = -1; run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- battery smoothing tests ----
{
  console.log('battery smoothing');
  const C = fw.cfg;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  batt = -1; run(pad(), 40); check(st().battVolts < 0 && !st().battLow, 'battery: not measured at once');
  batt = 7.6; run(pad(), 40); check(Math.abs(st().battVolts - 7.6) < 0.01, 'battery: first reading, no ramp');
  let lo = 99, hi = 0, low = false;
  for (let t = 0; t < 10000; t += 20) {
    batt = (t % 1000) < 300 ? 6.4 : 7.6; run(pad(), 20);
    const v = st().battVolts; if (t >= 5000) { lo = Math.min(lo, v); hi = Math.max(hi, v); }
    low = low || st().battLow;
  }
  check(!low && lo > 7.1 && hi - lo < 0.15, 'battery: load sags smoothed (' + lo.toFixed(2) + '..' + hi.toFixed(2) + ')');
  batt = 6.6; run(pad(), C.BATT_FILTER_MS / 2); check(!st().battLow, 'battery: a drop is not low at once');
  run(pad(), 4 * C.BATT_FILTER_MS); check(st().battLow && Math.abs(st().battVolts - 6.6) < 0.05, 'battery: real drop reported');
  batt = C.BATT_WARN_V + C.BATT_HYST_V / 2; run(pad(), 6 * C.BATT_FILTER_MS); check(st().battLow, 'battery: hysteresis keeps low');
  let flips = 0, was = st().battLow;
  for (let t = 0; t < 10000; t += 20) {
    batt = C.BATT_WARN_V + (Math.floor(t / 200) % 2 ? 0.06 : -0.04); run(pad(), 20);
    if (st().battLow !== was) { flips++; was = st().battLow; }
  }
  check(flips === 0, 'battery: no flicker around the threshold');
  batt = C.BATT_WARN_V + 3 * C.BATT_HYST_V; run(pad(), 6 * C.BATT_FILTER_MS); check(!st().battLow, 'battery: recovered');
  batt = -1; run(pad(), 40); check(st().battVolts < 0 && !st().battLow, 'battery: unplugged divider');
}

// ---- settings menu tests (board button, before the match) ----
{
  console.log('settings menu');
  const C = fw.cfg;
  const s = { imuOk: true, approachPhase: 0, menuItem: 0 };
  check(fw.statusLine(s, 3).startsWith('imu ok'), 'menu: closed shows the IMU row');
  Object.assign(s, { menuItem: 1, profile: 2 }); check(fw.statusLine(s, 3) === '> P2 mountain sower', 'menu row profile: ' + fw.statusLine(s, 3));
  Object.assign(s, { menuItem: 2, targetOrange: false }); check(fw.statusLine(s, 3) === '> target GR', 'menu row target');
  Object.assign(s, { menuItem: 3, sortAtIntake: true }); check(fw.statusLine(s, 3) === '> sort ON', 'menu row sort');
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  const press = (ms, ok = true) => { menuBtn = true; run(pad(), ms, ok); menuBtn = false; run(pad(), 100, ok); };
  check(st().profile === 0 && st().menuItem === 0, 'menu: closed at start');
  press(C.MENU_DEBOUNCE_MS / 2); check(st().menuItem === 0, 'menu: bounce ignored');
  press(200); check(st().menuItem === 1 && st().profile === 0, 'menu: first press opens on profile');
  press(C.MENU_LONG_MS + 200); check(st().profile === 1 && st().targetOrange && st().sortAtIntake, 'menu: long press = next profile');
  press(C.MENU_LONG_MS + 200); check(st().profile === 2 && !st().targetOrange && !st().sortAtIntake, 'menu: profile sets target and sorting');
  check(st().matchState === 'wait', 'menu: never starts the timer');
  press(200); check(st().menuItem === 2, 'menu: next item target');
  press(C.MENU_LONG_MS + 200); check(st().targetOrange && st().profile === 2, 'menu: target changed');
  press(200); check(st().menuItem === 3, 'menu: next item sort');
  press(C.MENU_LONG_MS + 200); check(st().sortAtIntake, 'menu: sort changed');
  press(3 * C.MENU_LONG_MS); check(!st().sortAtIntake, 'menu: held long = one change');
  check(C.HAS_DISTANCE === true, 'menu: the simulator program has the distance sensor');
  press(200); check(st().menuItem === 4, 'menu: next item release distance');
  press(200); check(st().menuItem === 5, 'menu: next item lift time');
  press(200); check(st().menuItem === 1, 'menu: wraps round');
  run(pad(), 4 * C.DISPLAY_MS); check(screen[3] === '> P2 mountain sower', 'menu on the screen: ' + screen[3]);
  run(pad(), C.MENU_SHOW_MS); check(st().menuItem === 0, 'menu: closes by itself');
  run(pad(), 200, false);
  press(200, false); press(C.MENU_LONG_MS + 200, false); run(pad(), 200);
  check(st().profile === 3 && st().menuItem === 1, 'menu: works without a controller');
  run(pad(0,0,0,B.START), 40); run(pad(0,0,0,B.START|B.CIR), 40); run(pad(), 40);
  check(st().profile === 1 && st().targetOrange && st().sortAtIntake, 'menu: PS2 quick config still works');
  press(200); press(C.MENU_LONG_MS + 200); check(!st().targetOrange, 'menu: target green');
  run(pad(0, 1), 500); check(st().matchState === 'run' && !st().targetOrange && st().menuItem === 0, 'menu: choice carries into the match');
  press(200); press(C.MENU_LONG_MS + 200); press(C.MENU_LONG_MS + 200);
  check(st().menuItem === 0 && st().profile === 1 && !st().targetOrange, 'menu: does nothing during the match');
  menuBtn = true; run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), C.MENU_LONG_MS + 400);
  check(st().matchState === 'wait' && st().menuItem === 0, 'menu: button held through a reset ignored');
  menuBtn = false; run(pad(), 100); check(st().menuItem === 0, 'menu: release after reset does nothing');
  press(200); check(st().menuItem === 1, 'menu: works again');
  run(pad(0,0,0,B.START), 40); run(pad(0,0,0,B.START|B.TRI), 40); run(pad(), 40); run(pad(), C.MENU_SHOW_MS);
}

// ---- count check tests (release finds the hopper empty, beam correction) ----
{
  console.log('count check');
  const n = s => logs.filter(m => m.includes(s)).length, feedIn = (col, k) => { for (let i = 0; i < k; i++) { ball = col; run(pad(), 60); ball = 0; run(pad(), 60); } };
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  mechOn = false; hook = false; tap(B.LEFT); tap(B.R1);     // collect all, intake on
  feedIn(1, 3); tap(B.R1);
  check(st().nOrange === 3 && st().countOff === 0, 'count check: 3 oranges counted');
  queue = [1, 1]; mechOn = true; outOr = outGr = 0; logs = [];
  run(pad(0,0,0,B.R2), 3000);
  check(outOr === 2 && queue.length === 0 && st().hopper === 0 && st().countOff === 1, 'count check: 1 too many, counts corrected');
  check(n('count was 1 off (or+1 gr+0)') === 1 && n('count was') === 1, 'count check: logged once: ' + logs.join(' | '));
  run(pad(), 100);
  tap(B.SELECT); mechOn = false; tap(B.R1); feedIn(1, 1); feedIn(2, 1); tap(B.R1);   // target green; counts or1 gr1
  queue = [1, 1, 1]; mechOn = true; outOr = outGr = 0; logs = [];
  run(pad(0,0,0,B.L2), 4000);
  check(outOr === 3 && outGr === 0 && queue.length === 0 && st().hopper === 0, 'count check: purge empties the hopper');
  check(n('count was 1 off (or-2 gr+1)') === 1 && st().countOff === -1, 'count check: or-2 gr+1: ' + logs.join(' | '));
  run(pad(), 100);
  mechOn = false; tap(B.R1); feedIn(1, 2); tap(B.R1);
  queue = [1, 1]; mechOn = true; outOr = outGr = 0; logs = [];
  run(pad(0,0,0,B.L2), 3000);
  check(outOr === 2 && n('count was') === 0 && n('release: hopper empty') === 1 && st().countOff === 0, 'count check: right count, nothing logged');
  run(pad(), 100);
  logs = []; run(pad(0,0,0,B.R2), 1500); run(pad(), 100);
  check(n('count was') === 0 && st().countOff === 0, 'count check: empty hopper, empty count: silent');
  mechOn = false;
  // beam correction (the test board has no beam: drive the beam count by hand)
  const ik = fw.FEATURES.find(f => f.countCheck);
  fw.cfg.HAS_HOPPER_BEAM = true; logs = [];
  Object.assign(ik, { beamSeen: true, beamFailed: false, nOr: 0, nGr: 1, lastSeen: 2, inHopper: 2 });   // the sensor saw 1 green, the beam 2
  run(pad(), 500);
  check(st().nGreen === 2 && st().hopper === 2 && n('count was 1 off (or+0 gr-1)') === 1 && st().countOff === -1, 'count check: beam correction logged: ' + logs.join(' | '));
  fw.cfg.HAS_HOPPER_BEAM = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  check(st().countOff === 0, 'count check: reset clears it');
}

// ---- ball pass measurement tests (LOG_BALL_PASS) ----
{
  console.log('ball pass measurement');
  const n = s => logs.filter(m => m.includes(s)).length, lone = (col, ms) => { ball = col; run(pad(), ms); ball = 0; run(pad(), 60); };
  const C = fw.cfg;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  mechOn = false; tap(B.LEFT); tap(B.R1); logs = [];       // collect all, intake on
  check(C.LOG_BALL_PASS === false && C.BALL_PASS_LOG_N === 9, 'ball pass: off by default (as config.h)');
  lone(1, 120); check(n('ball pass') === 0 && st().hopper === 1, 'ball pass: nothing logged when off');
  C.LOG_BALL_PASS = true; tap(B.R1);
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400); tap(B.LEFT); tap(B.R1); logs = [];
  lone(1, 120); check(n('ball pass 120 ms (last 1: median 120 min 120 max 120)') === 1, 'ball pass: first sample: ' + logs.join(' | '));
  for (let i = 0; i < 8; i++) lone(1, 80);
  check(n('ball pass 80 ms (last 9: median 80 min 80 max 120)') === 1 && n('ball pass') === 9 && st().hopper === 9, 'ball pass: ring full: ' + logs.slice(-1));
  lone(1, 80);                                             // the 120 drops out of the ring
  check(n('ball pass 80 ms (last 9: median 80 min 80 max 80)') === 1, 'ball pass: oldest sample dropped');
  tap(B.R1);
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // samples survive a match reset
  tap(B.LEFT); tap(B.R1); logs = [];
  lone(2, 100); lone(1, 140); lone(2, 120); lone(1, 120); lone(2, 160);
  check(n('ball pass 100 ms (last 9: median 80 min 80 max 100)') === 1 && n('ball pass 160 ms (last 9: median 100 min 80 max 160)') === 1 && n('ball pass') === 5,
    'ball pass: median / min / max of the last 9: ' + logs.join(' | '));
  logs = [];
  ball = 2; run(pad(), 60); ball = 1; run(pad(), 60); ball = 0; run(pad(), 60);
  ball = 2; run(pad(), 40); run(pad(0,0,0,B.SQU), 100); ball = 0; run(pad(), 60);
  tap(B.R1); lone(1, 100); tap(B.R1);
  check(n('ball pass') === 0 && st().hopper === 7, 'ball pass: touching balls, spat ball, roller off: not logged');
  C.LOG_BALL_PASS = false; tap(B.R1);
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- colour calibration tests (LOG_COLOUR_RAW, hal_colourRaw) ----
{
  console.log('colour raw');
  const n = s => logs.filter(m => m.includes(s)).length, C = fw.cfg;
  check(C.LOG_COLOUR_RAW === false && C.COLOUR_LOG_MS === 500, 'colour raw: off by default (as config.h)');
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);  // new match, intake off
  mechOn = false; raw = { r: 412, g: 203, b: 95, c: 702 }; ball = 1; logs = []; run(pad(), 1000);
  check(n('colour r') === 0, 'colour raw: nothing logged when off');
  C.LOG_COLOUR_RAW = true; logs = []; run(pad(), 1000);
  check(n('colour r412 g203 b95 c702 r/g 2.02 g/r 0.49 orange') === 1000 / C.COLOUR_LOG_MS, 'colour raw: orange every COLOUR_LOG_MS: ' + logs.join(' | '));
  logs = []; raw = { r: 148, g: 262, b: 131, c: 548 }; ball = 2; run(pad(), 500);
  check(n('colour r148 g262 b131 c548 r/g 0.56 g/r 1.77 green') === 1, 'colour raw: green');
  logs = []; raw = { r: 31, g: 28, b: 22, c: 84 }; ball = 0; run(pad(), 500);
  check(n('colour r31 g28 b22 c84 r/g 1.10 g/r 0.90 none') === 1, 'colour raw: empty throat logged too');
  logs = []; raw = { r: 0, g: 0, b: 0, c: 0 }; run(pad(), 500);
  check(n('colour r0 g0 b0 c0 r/g 0.00 g/r 0.00 none') === 1, 'colour raw: zero counts');
  logs = []; raw = null; run(pad(), 1000);
  check(n('colour r') === 0, 'colour raw: board without raw values: nothing logged');
  C.LOG_COLOUR_RAW = false; ball = 0;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- no colour sensor tests (HAS_COLOUR_SENSOR false: collect all, timed release) ----
{
  console.log('no colour sensor');
  const C = fw.cfg, FULL_MS = C.HOPPER_CAP * C.RELEASE_MS_PER_BALL, n = s => logs.filter(m => m.includes(s)).length;
  check(C.HAS_COLOUR_SENSOR === true, 'no sensor: HAS_COLOUR_SENSOR on by default (as config.h)');
  C.HAS_COLOUR_SENSOR = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match
  mechOn = false; logs = []; tap(B.R1);
  check(sS[1] === C.INTAKE_IN && st().sortAtIntake, 'no sensor: intake on, sort ON in the profile');
  ball = 2; run(pad(), 100); check(sS[1] === C.INTAKE_IN, 'no sensor: a colour from the board is ignored, nothing spat');
  run(pad(), C.JAM_MS + 200); check(sS[1] === C.INTAKE_IN && n('intake jam') === 0, 'no sensor: no jam detection');
  ball = 0; run(pad(), 60);
  check(st().hopper === 0 && st().nOrange === 0 && st().nGreen === 0, 'no sensor, no beam: nothing counted');
  tap(B.R1);
  queue = [1, 2, 1, 2]; mechOn = true; outOr = outGr = 0; logs = [];
  run(pad(0,0,0,B.R2), FULL_MS - 100);
  check(sA[2] === C.GATE_OPEN && sS[1] === C.INTAKE_RELEASE && outOr === 2 && outGr === 2 && queue.length === 0, 'no sensor: R2 pushes everything out, keeps going (no count)');
  run(pad(0,0,0,B.R2), 200);
  check(sA[2] === C.GATE_CLOSED && sS[1] === 0 && n('release: timed release done (no colour sensor)') === 1, 'no sensor: done after HOPPER_CAP x RELEASE_MS_PER_BALL');
  run(pad(0,0,0,B.R2), 1000); check(sA[2] === C.GATE_CLOSED && n('timed release done') === 1, 'no sensor: held, stays closed');
  run(pad(), 100);
  queue = [2, 1]; outOr = outGr = 0;
  run(pad(0,0,0,B.L2), FULL_MS + 200); check(outOr === 1 && outGr === 1 && queue.length === 0 && sA[2] === C.GATE_CLOSED, 'no sensor: L2 also releases everything');
  run(pad(), 100);
  queue = [2, 2, 1]; outOr = outGr = 0; logs = [];
  tap(B.START); check(sA[2] === C.GATE_OPEN, 'no sensor: START releases with no count');
  run(pad(), FULL_MS + 200);
  check(outOr === 1 && outGr === 2 && queue.length === 0 && sA[2] === C.GATE_CLOSED && n('timed release done') === 1, 'no sensor: START release finished');
  run(pad(), 200); check(sA[2] === C.GATE_CLOSED && sS[1] === 0, 'no sensor: not restarted');
  // beam fitted: the timed release ends when the beam count is 0 (driven by hand: the test board has no beam)
  const ik = fw.FEATURES.find(f => f.countCheck);
  C.HAS_HOPPER_BEAM = true; Object.assign(ik, { beamSeen: true, beamFailed: false, inHopper: 0 }); logs = [];
  tap(B.START); run(pad(), 200); check(sA[2] === C.GATE_CLOSED && n('timed release') === 0, 'no sensor, beam 0: START does nothing');
  ik.inHopper = 2; queue = [1, 2]; outOr = outGr = 0;
  run(pad(0,0,0,B.R2), 400); check(sA[2] === C.GATE_OPEN, 'no sensor, beam 2: releasing');
  ik.inHopper = 0; run(pad(0,0,0,B.R2), C.RELEASE_MS_PER_BALL - 60); check(sA[2] === C.GATE_OPEN, 'no sensor, beam 0: one more ball time');
  run(pad(0,0,0,B.R2), 100); check(sA[2] === C.GATE_CLOSED && n('timed release done') === 1, 'no sensor, beam 0: done');
  run(pad(), 100); C.HAS_HOPPER_BEAM = false;
  // approach macro: releases for the full time, not "done" at once
  let wall = 300; queue = [1, 2]; outOr = outGr = 0;
  const runN = (p, ms) => { for (let t = 0; t < ms; t += 20) { dist = Math.floor(wall); now += 20; fw.step(p, true, now); mech();
    wall -= (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680 * 0.02; if (wall < 5) wall = 5; } };
  const r3 = pad(0, 0, 0, B.R3), ph = () => st().approachPhase;
  for (let i = 0; i < 400 && ph() !== 3; i++) runN(r3, 20);
  runN(r3, 200); check(ph() === 3 && sA[2] === C.GATE_OPEN, 'no sensor: approach still releasing');
  runN(r3, FULL_MS + 200); check(outOr === 1 && outGr === 1 && ph() === 4 && sA[2] === C.GATE_CLOSED, 'no sensor: approach done after the timed release');
  runN(pad(), 100); mechOn = false; dist = -1;
  C.HAS_COLOUR_SENSOR = true;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- count error on the status screen tests ----
{
  console.log('count error on the status screen');
  const s = { hopper: 5, nOrange: 3, nGreen: 2, battVolts: -1, countOff: 0 }, L = () => fw.statusLine(s, 1);
  check(L() === 'hop 5 or3 gr2', 'count error: none');
  s.countOff = 1; check(L() === 'hop 5 or3 gr2 +1', 'count error: +1 ' + L());
  s.countOff = -2; check(L() === 'hop 5 or3 gr2 -2', 'count error: -2');
  s.battVolts = 7.36; check(L() === 'hop 5 or3 gr2 7.4V -2', 'count error: with the battery, 21 fits: ' + L());
  Object.assign(s, { battVolts: 6.84, battLow: true }); check(L() === 'hop 5 or3 gr2 6.8V!', 'count error: no room, battery wins: ' + L());
  Object.assign(s, { battLow: false, hopper: 12, nOrange: 12, nGreen: 0, battVolts: -1, countOff: -127 }); check(L() === 'hop 12 or12 gr0 -127', 'count error: -127');
  s.battVolts = 8.0; check(L() === 'hop 12 or12 gr0 8.0V', 'count error: dropped when it does not fit');
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match
  mechOn = false; tap(B.LEFT); tap(B.R1);
  for (let i = 0; i < 3; i++) { ball = 1; run(pad(), 60); ball = 0; run(pad(), 60); }
  tap(B.R1); queue = [1, 1]; mechOn = true;
  run(pad(0,0,0,B.R2), 3000); run(pad(), 4 * fw.cfg.DISPLAY_MS);
  check(st().countOff === 1 && screen[1] === 'hop 0 or0 gr0 +1', 'count error on the screen after a release: ' + screen[1]);
  mechOn = false; run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 4 * fw.cfg.DISPLAY_MS + 100);
  check(st().countOff === 0 && screen[1] === 'hop 0 or0 gr0', 'count error cleared by a reset: ' + screen[1]);
}

// ---- reset combo before the match tests (SELECT + START while WAIT) ----
{
  console.log('reset combo before the match');
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match (WAIT)
  check(st().matchState === 'wait', 'reset combo: waiting');
  const tgt = st().targetOrange, prof = st().profile, n = s => logs.filter(m => m === s).length;
  logs = [];
  run(pad(0,0,0,B.START), 40); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 100);
  check(st().matchState === 'wait' && n('reset') === 0 && st().targetOrange === tgt && st().profile === prof, 'reset combo: before the timer it does nothing');
  run(pad(0,0,0,B.SELECT), 40); check(st().matchState === 'run', 'reset combo: SELECT first starts the timer');
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 100);
  check(st().matchState === 'wait' && n('reset') === 1 && st().targetOrange === tgt, 'reset combo: then the held combo resets');
}

// ---- top-of-lift switch tests (HAS_LIFT_LIMIT) ----
{
  console.log('top-of-lift switch');
  const C = fw.cfg, ph = () => fw.climb.phase, none = pad();
  const logged = s => logs.some(m => m.indexOf(s) >= 0);
  check(fw.statusLine({ climbMode: true, climbPhase: 2, lifted: true, liftTop: true }, 2) === 'climb ON LIFT top', 'top: screen row 2');
  const fresh = () => { restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400); run(pad(0, 1), 500); tap(B.L2|B.R2); };
  check(C.HAS_LIFT_LIMIT === true, 'top: the simulator has the switch');
  fresh(); hook = true; heading = NaN; liftTop = true; logs = [];
  run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + 200);
  check(sS[3] === C.WINCH_UP && st().lifted && !fw.climb.atTop() && logged('top switch closed on the floor') && !logged('top of the lift'), 'top: stuck closed on the floor is ignored');
  liftTop = false; run(pad(0,0,0,B.UP), 200); check(sS[3] === C.WINCH_UP, 'top: switch opened, winch runs');
  liftTop = true; logs = []; run(pad(0,0,0,B.UP), 40);
  check(sS[3] === 0 && fw.climb.atTop() && st().liftTop && logged('climb: top of the lift, winch stopped'), 'top: manual winch stops at the top');
  logs = []; run(pad(0,0,0,B.UP), 500); run(pad(), 40); run(pad(0,0,0,B.UP), 200);
  check(sS[3] === 0 && !logged('top of the lift'), 'top: UP again stays stopped, logged once');
  liftTop = false; run(pad(0,0,0,B.UP), 40); check(sS[3] === C.WINCH_UP && !fw.climb.atTop(), 'top: below the top lifts again'); run(pad(), 40);
  fresh(); liftTop = false; logs = [];
  tap(B.START); run(none, C.AUTO_SEAT_MS + 800); check(ph() === 2 && sS[3] === C.WINCH_UP, 'top: auto LIFT running');
  liftTop = true; run(none, 40); check(ph() === 3 && sS[3] === 0 && logged('auto-climb: top switch, lift done'), 'top: auto LIFT ends on the switch');
  run(none, C.AUTO_SETTLE_MAX_MS + C.AUTO_TRAVERSE_MS + 400); check(ph() === 5 && sS[3] === 0 && st().lifted, 'top: auto-climb finishes');
  fresh(); liftTop = false; logs = [];
  tap(B.START); run(none, C.AUTO_SEAT_MS + C.AUTO_LIFT_MS + 100);
  check(ph() === 3 && sS[3] === 0 && logged('top switch not reached, lift stopped by time'), 'top: never closes -> AUTO_LIFT_MS');
  fresh(); fw.cfg.HAS_LIFT_LIMIT = false; liftTop = false;
  run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + 200); liftTop = true; run(pad(0,0,0,B.UP), 200);
  check(sS[3] === C.WINCH_UP && st().lifted && !fw.climb.atTop() && !st().liftTop, 'top: not fitted, input ignored');
  fw.cfg.HAS_LIFT_LIMIT = true; liftTop = false; hook = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- bar-end switch tests (HAS_TRAVERSE_END) ----
{
  console.log('bar-end switch');
  const C = fw.cfg, ph = () => fw.climb.phase, none = pad();
  const logged = s => logs.some(m => m.indexOf(s) >= 0);
  check(fw.statusLine({ climbMode: true, climbPhase: 5, lifted: true, liftTop: true, barEnd: true }, 2) === 'climb ON DONE end', 'end: screen row 2');
  const fresh = () => { restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400); run(pad(0, 1), 500); tap(B.L2|B.R2); };
  check(C.HAS_TRAVERSE_END === true, 'end: the simulator has the switch');
  fresh(); hook = true; heading = NaN; liftTop = false; barEndSw = true; logs = [];
  run(pad(0,0,0,B.RIGHT), 200);
  check(sS[4] === C.TRAVERSE_SPEED && !fw.climb.atEnd() && logged('bar-end switch closed on the floor'), 'end: stuck closed on the floor is ignored');
  run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + 200); run(pad(0,0,0,B.RIGHT), 100);
  check(st().lifted && sS[4] === C.TRAVERSE_SPEED && !fw.climb.atEnd(), 'end: still stuck after lifting: ignored');
  barEndSw = false; run(pad(0,0,0,B.RIGHT), 100); check(sS[4] === C.TRAVERSE_SPEED, 'end: switch opened, traverse runs');
  barEndSw = true; logs = []; run(pad(0,0,0,B.RIGHT), 40);
  check(sS[4] === 0 && fw.climb.atEnd() && st().barEnd && logged('climb: end of the bar, traverse stopped'), 'end: RIGHT stops at the end');
  logs = []; run(pad(0,0,0,B.RIGHT), 500); check(sS[4] === 0 && !logged('end of the bar'), 'end: held, stays stopped, logged once');
  run(pad(0,0,0,B.LEFT), 40); check(sS[4] === -C.TRAVERSE_SPEED, 'end: LEFT backs off');
  barEndSw = false; run(pad(0,0,0,B.RIGHT), 40); check(sS[4] === C.TRAVERSE_SPEED && !fw.climb.atEnd(), 'end: off the switch, RIGHT works'); run(pad(), 40);
  fresh(); barEndSw = false; logs = [];
  tap(B.START); run(none, C.AUTO_SEAT_MS + C.AUTO_LIFT_MS + C.AUTO_SETTLE_MAX_MS + 200);
  check(ph() === 4 && sS[4] === C.TRAVERSE_SPEED, 'end: auto TRAVERSE running');
  barEndSw = true; run(none, 40);
  check(ph() === 5 && sS[4] === 0 && logged('auto-climb: done, end of the bar') && fw.climb.rumble(now) === 200, 'end: auto TRAVERSE ends at the end (done)');
  tap(B.START); run(none, C.AUTO_SETTLE_MAX_MS + 200); check(ph() === 5 && sS[4] === 0, 'end: START again at the end finishes at once');
  fresh(); fw.cfg.HAS_TRAVERSE_END = false; barEndSw = false;
  run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + 200); barEndSw = true; run(pad(0,0,0,B.RIGHT), 100);
  check(st().lifted && sS[4] === C.TRAVERSE_SPEED && !fw.climb.atEnd() && !st().barEnd, 'end: not fitted, input ignored');
  fw.cfg.HAS_TRAVERSE_END = true; barEndSw = false; hook = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- colour sensor lost tests (hal_colourOk: timed release, hysteresis) ----
{
  console.log('colour sensor lost');
  const C = fw.cfg, FULL_MS = C.HOPPER_CAP * C.RELEASE_MS_PER_BALL, GOOD_MS = C.COLOUR_RECOVER_MS, n = s => logs.filter(m => m.includes(s)).length;
  check(C.COLOUR_RECOVER_MS === 2000, 'colour lost: COLOUR_RECOVER_MS as config.h');
  colourOk = true; run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match
  mechOn = false; logs = []; tap(B.LEFT); tap(B.R1);                           // collect all, intake on
  ball = 1; run(pad(), 60); ball = 0; run(pad(), 60); ball = 2; run(pad(), 60); ball = 0; run(pad(), 60);
  check(st().hopper === 2 && st().nOrange === 1 && st().nGreen === 1, 'colour lost: 2 counted before');
  colourOk = false; run(pad(), 100);
  check(n('colour sensor lost: no sorting, timed release of everything') === 1, 'colour lost: one log line');
  tap(B.LEFT); check(st().sortAtIntake, 'colour lost: sorting asked for');
  ball = 2; run(pad(), 100); check(sS[1] === C.INTAKE_IN, 'colour lost: nothing read, green not spat');
  run(pad(), C.JAM_MS + 200); check(sS[1] === C.INTAKE_IN && n('intake jam') === 0, 'colour lost: no jam detection');
  ball = 0; run(pad(), 60);
  check(st().hopper === 2 && st().nOrange + st().nGreen === 2, 'colour lost: not counted, old counts kept');
  tap(B.R1);
  for (let i = 0; i < 3; i++) { colourOk = true; run(pad(), GOOD_MS + 200); colourOk = false; run(pad(), 40); }
  colourOk = true; run(pad(), GOOD_MS + 200);
  check(n('colour sensor lost') === 1 && n('colour sensor back') === 0, 'colour lost: flicker does not switch back while balls are in');
  colourOk = false; queue = [1, 2]; outOr = outGr = 0; mechOn = true;
  run(pad(0,0,0,B.R2), 100); check(sA[2] === C.GATE_OPEN && sS[1] === C.INTAKE_RELEASE, 'colour lost: R2 timed release');
  run(pad(0,0,0,B.R2), FULL_MS);
  check(outOr === 1 && outGr === 1 && queue.length === 0 && sA[2] === C.GATE_CLOSED && n('release: timed release done (no colour sensor)') === 1 && st().hopper === 0,
    'colour lost: timed release of everything done');
  run(pad(), 100); mechOn = false;
  colourOk = true; run(pad(), GOOD_MS - 200); check(n('colour sensor back') === 0, 'colour lost: not back before COLOUR_RECOVER_MS');
  run(pad(), 400); check(n('colour sensor back: sorting on') === 1, 'colour lost: back after COLOUR_RECOVER_MS with the hopper empty');
  tap(B.R1); ball = 2; run(pad(), 60); check(sS[1] === C.INTAKE_SORT_REJECT, 'colour lost: sorting again');
  ball = 0; run(pad(), fw.intake.sortRejectMs() + 100); tap(B.R1);
  colourOk = false; run(pad(), 100); check(n('colour sensor lost') === 2, 'colour lost: lost again');
  tap(B.R1); run(pad(), 200); tap(B.R1);
  colourOk = true; run(pad(), GOOD_MS + 500); check(n('colour sensor back') === 1, 'colour lost: a ball pulled in blocks the return');
  run(pad(0,0,0,B.R2), FULL_MS + 200); run(pad(), 100); check(n('colour sensor back') === 2, 'colour lost: back after the next timed release');
  colourOk = false; run(pad(), 100); tap(B.R1); run(pad(), 200); tap(B.R1);
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  check(n('colour sensor lost') === 3 && n('colour sensor back') === 2, 'colour lost: kept across a reset');
  colourOk = true; run(pad(), GOOD_MS + 100); check(n('colour sensor back') === 3, 'colour lost: a reset counts as an empty hopper');
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- hop ? tests (status when the robot cannot count) ----
{
  console.log('hop ?');
  const s = { hopper: 0, battVolts: -1, countOff: 0, countUnknown: true }, L = () => fw.statusLine(s, 1), C = fw.cfg;
  check(L() === 'hop ?', 'hop ?: cannot count');
  Object.assign(s, { battVolts: 7.36, countOff: 2 }); check(L() === 'hop ? 7.4V +2', 'hop ?: with battery and count error: ' + L());
  Object.assign(s, { countUnknown: false, colourUnknown: true, hopper: 12, nOrange: 12, countOff: 0 }); check(L() === 'hop 12 or? gr? 7.4V', 'hop ?: beam total only: ' + L());
  s.battVolts = -1; check(L() === 'hop 12 or? gr?', 'hop ?: beam total only, no battery');
  colourOk = true; run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);   // new match
  check(!st().countUnknown && !st().colourUnknown, 'hop ?: sensor fitted, counts known');
  colourOk = false; run(pad(), 100 + 4 * C.DISPLAY_MS);
  check(st().countUnknown && st().colourUnknown && screen[1] === 'hop ?', 'hop ?: colour sensor lost: ' + screen[1]);
  colourOk = true; run(pad(), C.COLOUR_RECOVER_MS + 100 + 4 * C.DISPLAY_MS);
  check(!st().countUnknown && screen[1] === 'hop 0 or0 gr0', 'hop ?: back to numbers: ' + screen[1]);
  C.HAS_COLOUR_SENSOR = false; run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400 + 4 * C.DISPLAY_MS);
  check(st().countUnknown && screen[1] === 'hop ?', 'hop ?: no colour sensor, no beam');
  C.HAS_HOPPER_BEAM = true; run(pad(), 4 * C.DISPLAY_MS);
  check(!st().countUnknown && st().colourUnknown && screen[1] === 'hop 0 or? gr?', 'hop ?: no colour sensor, beam: ' + screen[1]);
  C.HAS_HOPPER_BEAM = false; C.HAS_COLOUR_SENSOR = true;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- manual lift soft cap tests (no top switch) ----
{
  console.log('manual lift soft cap');
  const C = fw.cfg, ph = () => fw.climb.phase, none = pad(), up = pad(0,0,0,B.UP);
  const n = s => logs.filter(m => m.indexOf(s) >= 0).length;
  check(C.MANUAL_LIFT_CAP_MS === C.AUTO_LIFT_MS + 1000 && C.MANUAL_LIFT_BURST_MS === 300, 'cap: settings as config.h');
  check(fw.statusLine({ climbMode: true, climbPhase: 0, lifted: true, liftCap: true }, 2) === 'climb ON - cap', 'cap: screen row 2');
  check(fw.statusLine({ climbMode: true, climbPhase: 0, lifted: true, liftCap: true, liftTop: true }, 2) === 'climb ON - top', 'cap: top wins on the screen');
  const fresh = () => { restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400); run(pad(0, 1), 500); tap(B.L2|B.R2); };
  fresh(); fw.cfg.HAS_LIFT_LIMIT = false; hook = true; heading = NaN; liftTop = false; barEndSw = false; logs = [];
  run(up, C.MANUAL_LIFT_CAP_MS - 100); check(sS[3] === C.WINCH_UP && !fw.climb.capped() && !st().liftCap, 'cap: winches up to the cap');
  run(up, 200); check(sS[3] === 0 && fw.climb.capped() && st().liftCap && n('lift time cap') === 1, 'cap: UP held stops at the cap, logged');
  run(up, 1000); check(sS[3] === 0, 'cap: still held, stays stopped');
  run(none, 40); run(up, C.MANUAL_LIFT_BURST_MS - 60); check(sS[3] === C.WINCH_UP, 'cap: new press, burst runs');
  run(up, 100); check(sS[3] === 0, 'cap: burst ends after MANUAL_LIFT_BURST_MS');
  run(none, 40); run(up, 40); check(sS[3] === C.WINCH_UP && n('lift time cap') === 1, 'cap: another press, another burst; logged once');
  run(none, 40); run(pad(0,0,0,B.RIGHT), 40); check(sS[4] === C.TRAVERSE_SPEED && st().lifted, 'cap: traverse not affected'); run(none, 40);
  fresh(); fw.cfg.HAS_LIFT_LIMIT = false; logs = [];
  check(!fw.climb.capped(), 'cap: a reset clears it');
  tap(B.START); run(none, C.AUTO_SEAT_MS + C.AUTO_LIFT_MS + C.AUTO_SETTLE_MS + C.AUTO_TRAVERSE_MS + 600);
  check(ph() === 5 && !fw.climb.capped(), 'cap: auto-climb done below the cap');
  run(up, C.MANUAL_LIFT_CAP_MS - C.AUTO_LIFT_MS - 100); check(sS[3] === C.WINCH_UP, 'cap: auto time counts, the rest by hand');
  run(up, 200); check(sS[3] === 0 && fw.climb.capped() && n('lift time cap') === 1, 'cap: then stops');
  fresh(); fw.cfg.HAS_LIFT_LIMIT = true; liftTop = false; logs = [];
  run(up, C.MANUAL_LIFT_CAP_MS + 1000);
  check(sS[3] === C.WINCH_UP && !fw.climb.capped() && !st().liftCap && n('lift time cap') === 0, 'cap: not used with the top switch');
  run(none, 40); hook = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- hopper count across a restart tests ----
{
  console.log('hopper count across a restart');
  const n = s => logs.filter(m => m.includes(s)).length, A = fw.cfg.NV_HOPPER_ADDR;
  const ik = () => fw.FEATURES.find(f => f.countCheck);
  const rec = () => Array.from(nv.slice(A, A + 6)), chk = r => (r[0] ^ r[1] ^ r[2] ^ r[3] ^ r[4] ^ 0xFF) & 0xFF;
  const feedIn = (col, k) => { for (let i = 0; i < k; i++) { ball = col; run(pad(), 60); ball = 0; run(pad(), 60); } };
  const fresh = () => { restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
    run(pad(0,0,0,B.START), 40); run(pad(0,0,0,B.START|B.TRI), 40); run(pad(), 40); };   // profile 0: target orange
  mechOn = false; hook = false; ball = 0; queue = []; colourOk = true;
  fresh();
  check(A === 9 && fw.cfg.HOPPER_SAVE_MS === 0 && nv[A] === 0 && st().matchState === 'wait', 'hopper restart: settings as config.h, no record before the match');
  let w = nvCalls[A];
  tap(B.LEFT);                                     // match starts; sort off: collect all
  check(st().matchState === 'run' && rec().join() === [0x69, 0, 0, 0, 0, chk([0x69, 0, 0, 0, 0])].join(), 'hopper restart: written when the match starts: ' + rec());
  tap(B.R1); feedIn(1, 1); feedIn(2, 2); run(pad(), 400);
  check(st().hopper === 3 && st().nOrange === 1 && st().nGreen === 2, 'hopper restart: 1 orange 2 greens counted');
  check(rec().join() === [0x69, 1, 2, 3, 1, chk([0x69, 1, 2, 3, 1])].join(), 'hopper restart: record or1 gr2, total 3, intake on: ' + rec());
  check(nvCalls[A] - w >= 2 && nvCalls[A] - w <= 5, 'hopper restart: written at the start, R1, at most once per ball (' + (nvCalls[A] - w) + ')');
  w = nvCalls[A]; run(pad(), 2000); check(nvCalls[A] === w, 'hopper restart: nothing changed, nothing written');
  // HOPPER_SAVE_MS raised: two changes inside it give one write after the window
  { fw.cfg.HOPPER_SAVE_MS = 250; run(pad(), 300); const t = ik(); t.nOr = 2; run(pad(), 20); const r1 = rec()[1]; t.nOr = 3; run(pad(), 20); const r2 = rec()[1]; run(pad(), 300);
    check(r1 === 2 && r2 === 2 && rec()[1] === 3, 'hopper restart: at most one write per HOPPER_SAVE_MS, the last change written after it: ' + [r1, r2, rec()[1]]);
    t.nOr = 1; run(pad(), 400); fw.cfg.HOPPER_SAVE_MS = 0; }

  queue = [2, 1, 2]; logs = [];
  restart(fw.cfg.RESUME_GAP_MS); w = nvCalls[A]; run(pad(), 400);
  check(st().resumed && st().hopper === 3 && st().nOrange === 1 && st().nGreen === 2 && !st().countUnknown, 'hopper restart: counts restored');
  check(sS[1] === fw.cfg.INTAKE_IN, 'hopper restart: intake still on');
  check(n('hopper restored: 3 balls (or1 gr2), intake on') === 1 && n('hopper count lost') === 0 && nvCalls[A] === w, 'hopper restart: logged, no write back: ' + logs.join(' | '));
  tap(B.R1); mechOn = true; outOr = outGr = 0;
  run(pad(0,0,0,B.R2), 3000);
  check(outOr === 1 && outGr === 0 && queue.length === 2 && st().nOrange === 0 && st().nGreen === 2, 'hopper restart: R2 releases the restored orange only');
  run(pad(), 100); run(pad(0,0,0,B.L2), 3000);
  check(outGr === 2 && queue.length === 0 && st().hopper === 0 && st().countOff === 0, 'hopper restart: L2 purges the restored greens');
  run(pad(), 100);

  // damaged record: count unknown
  mechOn = false; tap(B.R1); feedIn(1, 1); tap(B.R1); run(pad(), 400);
  nv[A + 5] ^= 0x5A; queue = [1, 2, 1]; logs = [];
  restart(fw.cfg.RESUME_GAP_MS); run(pad(), 400 + 4 * fw.cfg.DISPLAY_MS);
  check(st().resumed && st().countUnknown && st().hopper === 0 && screen[1].startsWith('hop ?'), 'hopper restart: damaged record: hop ? ' + screen[1]);
  check(n('hopper count lost at the restart: releases run until the hopper is empty') === 1 && n('hopper restored') === 0, 'hopper restart: lost logged');
  check(sS[1] === 0 && (nv[A + 4] & 2) === 2, 'hopper restart: roller off, written back as unknown');
  mechOn = true; outOr = outGr = 0; logs = [];
  tap(B.START); check(sA[2] === fw.cfg.GATE_OPEN, 'hopper restart: START releases with the count unknown');
  run(pad(), 2000); check(outOr === 2 && outGr === 0 && queue.length === 1, 'hopper restart: both oranges out, no early end');
  run(pad(), (fw.cfg.HOPPER_CAP + 2) * (fw.cfg.KEEP_MS + 200));
  check(sA[2] === fw.cfg.GATE_CLOSED && queue.length === 1 && st().countUnknown, 'hopper restart: stops after a full hopper kept, still unknown');
  run(pad(0,0,0,B.L2), 3000);
  check(outGr === 1 && queue.length === 0 && n('release: hopper empty') === 1 && n('count was') === 0 && !st().countUnknown && st().hopper === 0, 'hopper restart: L2 empties it, known again');
  run(pad(), 400); check((nv[A + 4] & 2) === 0, 'hopper restart: saved as known again');
  run(pad(), 100); mechOn = false;

  // beam fitted (driven by hand: the test board has no beam): the total comes back; unknown = full-hopper timer
  const beamOn = () => { fw.cfg.HAS_HOPPER_BEAM = true; Object.assign(ik(), { beamSeen: true, beamFailed: false }); };
  fresh(); beamOn(); tap(B.LEFT); Object.assign(ik(), { nOr: 2, nGr: 2, inHopper: 4 }); run(pad(), 400);
  check(rec().join() === [0x69, 2, 2, 4, 0, chk([0x69, 2, 2, 4, 0])].join(), 'hopper restart, beam: record with the beam total: ' + rec());
  logs = []; restart(fw.cfg.RESUME_GAP_MS); beamOn(); run(pad(), 400);
  check(st().hopper === 4 && st().nOrange === 2 && st().nGreen === 2 && !st().countUnknown && sS[1] === 0, 'hopper restart, beam: total restored, intake off');
  check(n('hopper restored: 4 balls (or2 gr2), intake off') === 1, 'hopper restart, beam: logged');
  nv[A] = 0; logs = []; fw.cfg.HAS_COLOUR_SENSOR = false;
  restart(fw.cfg.RESUME_GAP_MS); beamOn(); fw.cfg.HAS_COLOUR_SENSOR = false; run(pad(), 400);
  check(st().countUnknown && n('hopper count lost') === 1, 'hopper restart, beam, no sensor: no record: unknown');
  queue = [1, 2]; mechOn = true; outOr = outGr = 0; logs = [];
  const FULL_MS = fw.cfg.HOPPER_CAP * fw.cfg.RELEASE_MS_PER_BALL;
  run(pad(0,0,0,B.R2), FULL_MS - 300);
  check(sA[2] === fw.cfg.GATE_OPEN && outOr === 1 && outGr === 1, 'hopper restart, beam, no sensor: beam 0 is not trusted, the full-hopper timer runs');
  run(pad(0,0,0,B.R2), 500);
  check(sA[2] === fw.cfg.GATE_CLOSED && n('timed release done') === 1 && !st().countUnknown && st().hopper === 0, 'hopper restart, beam, no sensor: done, known again');
  run(pad(), 100); mechOn = false;

  // erased at a reset; a normal boot restores nothing
  fw.cfg.HAS_HOPPER_BEAM = false; fw.cfg.HAS_COLOUR_SENSOR = true;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  check(nv[A] === 0 && nv[A + 5] === 0, 'hopper restart: erased at a reset');
  logs = []; restart(fw.cfg.RESUME_GAP_MS); run(pad(), 400);
  check(!st().resumed && n('hopper') === 0 && st().hopper === 0 && !st().countUnknown && sS[1] === 0, 'hopper restart: a normal boot restores nothing');
  restart(0); run(pad(), 400);
}

// ---- climb switch logs after a restart tests ----
{
  console.log('climb switch logs after a restart');
  const C = fw.cfg, up = pad(0,0,0,B.UP), right = pad(0,0,0,B.RIGHT), none = pad();
  const n = s => logs.filter(m => m.indexOf(s) >= 0).length;
  restart(0); run(none, 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(none, 400); run(pad(0, 1), 500); tap(B.L2|B.R2);
  hook = true; heading = NaN; liftTop = false; barEndSw = false; logs = [];
  run(up, C.LIFT_LOCKOUT_MS + 200); liftTop = true; run(up, 40);
  check(sS[3] === 0 && n('climb: top of the lift, winch stopped') === 1, 'switch logs: the top switch stops a running winch, logged');
  run(none, 40); liftTop = true; logs = [];
  restart(C.RESUME_GAP_MS); run(none, 400);     // brown-out while hanging at the top
  check(st().lifted && fw.climb.atTop() && st().liftTop && n('still hanging after a restart') === 1 && n('top of the lift') === 0,
    'switch logs: restart at the top, switch closed, no "winch stopped" (the winch was not running)');
  run(up, 200); check(sS[3] === 0 && n('top of the lift') === 0, 'switch logs: UP at the top stays stopped, nothing logged');
  liftTop = false; run(up, 100); check(sS[3] === C.WINCH_UP, 'switch logs: slipped below the top, UP lifts');
  liftTop = true; run(up, 40); check(sS[3] === 0 && n('climb: top of the lift, winch stopped') === 1, 'switch logs: ... and the switch stopping it is logged');
  run(none, 40); run(right, 200); barEndSw = true; run(right, 40);
  check(sS[4] === 0 && n('climb: end of the bar, traverse stopped') === 1, 'switch logs: the bar-end switch stops a running traverse, logged');
  run(none, 40); logs = [];
  restart(C.RESUME_GAP_MS); run(none, 400);     // brown-out at the bar end
  check(fw.climb.atEnd() && st().barEnd && n('end of the bar') === 0, 'switch logs: restart at the bar end, no "traverse stopped"');
  run(right, 200); check(sS[4] === 0 && n('end of the bar') === 0, 'switch logs: RIGHT at the end stays stopped, nothing logged');
  run(none, 40); liftTop = false; barEndSw = false; hook = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(none, 400);
}

// ---- lift time story tests (page physics vs AUTO_LIFT_MS / MANUAL_LIFT_CAP_MS) ----
{
  console.log('lift time: simulator lift vs config');
  const C = fw.cfg, num = n => +main.match(new RegExp('const ' + n + ' = ([0-9.]+)'))[1];
  const top = num('LIFT_TOP'), speed = num('WINCH_MM_S'), tTop = top / speed * 1000;   // ms of winching to the top stop
  check(Math.abs(tTop - C.AUTO_LIFT_MS) <= 50, 'lift time: the simulated lift reaches the top in AUTO_LIFT_MS (' + tTop + ' ms)');
  check(C.MANUAL_LIFT_CAP_MS === C.AUTO_LIFT_MS + 1000, 'lift time: soft cap = AUTO_LIFT_MS + 1 s (at most ~1 s of stall by hand)');
  check((top - 3) / speed * 1000 < C.AUTO_LIFT_MS, 'lift time: the simulated top switch closes before AUTO_LIFT_MS');
  // auto-climb without the top switch winches exactly AUTO_LIFT_MS: never into the top stop of the simulator
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400); run(pad(0, 1), 500); tap(B.L2|B.R2);
  fw.cfg.HAS_LIFT_LIMIT = false; hook = true; heading = NaN; liftTop = false; barEndSw = false;
  tap(B.START); let winchMs = 0;
  for (let t = 0; t < C.AUTO_SEAT_MS + C.AUTO_LIFT_MS + 600; t += 20) { run(pad(), 20); if (sS[3] > 0) winchMs += 20; }
  check(winchMs === C.AUTO_LIFT_MS && winchMs / 1000 * speed <= top + 1e-9, 'lift time: auto LIFT winches AUTO_LIFT_MS, the robot just reaches the top (' + winchMs + ' ms)');
  run(pad(), 40); hook = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- menu trim tests (release distance, lift time; kept in EEPROM) ----
{
  console.log('menu trims');
  let C = fw.cfg;
  const s = { menuItem: 4, releaseMm: 55, distTrim: 5 };
  check(fw.statusLine(s, 3) === '> dist 55mm (+5)', 'trims row dist: ' + fw.statusLine(s, 3));
  Object.assign(s, { releaseMm: 30, distTrim: -20 }); check(fw.statusLine(s, 3) === '> dist 30mm (-20)', 'trims row dist negative');
  Object.assign(s, { menuItem: 5, liftMs: 2750, liftTrim: 250 }); check(fw.statusLine(s, 3) === '> lift 2.75s (+0.25)', 'trims row lift: ' + fw.statusLine(s, 3));
  Object.assign(s, { liftMs: 1500, liftTrim: -1000 }); check(fw.statusLine(s, 3) === '> lift 1.50s (-1.00)', 'trims row lift negative');
  check(C.NV_TUNE_ADDR === 15 && C.MENU_DIST_STEP_MM === 5 && C.MENU_DIST_MAX_MM === 25 && C.MENU_LIFT_STEP_MS === 250 && C.MENU_LIFT_MAX_MS === 1500, 'trims: settings as config.h');
  check(C.APPROACH_TARGET_MM - C.MENU_DIST_MAX_MM > 0 && C.AUTO_LIFT_MS - C.MENU_LIFT_MAX_MS >= C.LIFT_LOCKOUT_MS, 'trims: limits keep the release distance above 0 and the lift past the lock');

  nv.fill(0); restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), C.MENU_SHOW_MS);
  check(st().distTrim === 0 && st().liftTrim === 0 && st().releaseMm === C.APPROACH_TARGET_MM && st().liftMs === C.AUTO_LIFT_MS, 'trims: none by default');
  const press = ms => { menuBtn = true; run(pad(), ms); menuBtn = false; run(pad(), 100); };
  const long = () => press(C.MENU_LONG_MS + 200);
  press(200); press(200); press(200); press(200); check(st().menuItem === 4, 'trims: on the dist item');
  logs = []; const w0 = nvCalls[C.NV_TUNE_ADDR];
  long();
  check(st().distTrim === 5 && st().releaseMm === C.APPROACH_TARGET_MM + 5, 'trims: long press = +5 mm');
  check(nvCalls[C.NV_TUNE_ADDR] === w0 + 1 && nv[C.NV_TUNE_ADDR] === 0x7E, 'trims: saved in EEPROM');
  check(logs.some(m => m.startsWith('menu: release ' + (C.APPROACH_TARGET_MM + 5) + ' mm (+5), lift ')), 'trims: logged: ' + logs.join(' | '));
  for (let v = 5; v < 25; v += 5) long();
  check(st().distTrim === 25, 'trims: dist up to +max');
  long(); check(st().distTrim === -25, 'trims: dist wraps to -max');
  for (let v = -25; v < 0; v += 5) long();
  check(st().distTrim === 0, 'trims: dist back to 0');
  long(); long(); long(); check(st().distTrim === 15, 'trims: dist +15');
  press(200); check(st().menuItem === 5, 'trims: on the lift item');
  long(); check(st().liftTrim === 250 && st().liftMs === C.AUTO_LIFT_MS + 250 && nv[C.NV_TUNE_ADDR + 2] === 1, 'trims: lift +0.25 s, saved');
  for (let v = 250; v <= 1500; v += 250) long();
  check(st().liftTrim === -1500, 'trims: lift wraps to -max');
  for (let v = -1500; v < 250; v += 250) long();
  check(st().liftTrim === 250, 'trims: lift back round to +0.25 s');
  run(pad(), 4 * C.DISPLAY_MS); check(screen[3] === '> lift ' + ((C.AUTO_LIFT_MS + 250) / 1000).toFixed(2) + 's (+0.25)', 'trims on the screen: ' + screen[3]);
  run(pad(), C.MENU_SHOW_MS);

  logs = []; nv.fill(0, 0, C.NV_TUNE_ADDR); restart(0); run(pad(), 600);
  check(st().distTrim === 15 && st().liftTrim === 250 && logs.some(m => m.startsWith('menu trims loaded: release ')), 'trims: kept through a power cycle, logged: ' + logs.join(' | '));
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  check(st().distTrim === 15 && st().liftTrim === 250 && nv[C.NV_TUNE_ADDR] === 0x7E, 'trims: kept through SELECT + START');
  run(pad(0, 1), 500); run(pad(0, 1), 5000); restart(fw.cfg.RESUME_GAP_MS); run(pad(), 600);
  check(st().resumed && st().distTrim === 15 && st().liftTrim === 250, 'trims: kept through a restart mid-match');
  press(200); press(200); press(200); press(200); long();
  check(st().distTrim === 15 && st().liftTrim === 250, 'trims: the menu does nothing during the match');
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);

  // auto LIFT and the manual cap move with the lift trim
  C = fw.cfg; C.HAS_LIFT_LIMIT = false;
  run(pad(0, 1), 500); tap(B.L2|B.R2);
  hook = true; heading = NaN; liftTop = false; barEndSw = false;
  tap(B.START); let winchMs = 0;
  for (let t = 0; t < C.AUTO_SEAT_MS + C.AUTO_LIFT_MS + 250 + 600; t += 20) { run(pad(), 20); if (sS[3] > 0) winchMs += 20; }
  check(winchMs >= C.AUTO_LIFT_MS + 250 && winchMs < C.AUTO_LIFT_MS + 270 && fw.climb.phase !== 2, 'trims: auto LIFT winches AUTO_LIFT_MS + trim (' + winchMs + ' ms)');
  check(!fw.climb.capped(), 'trims: not capped yet');
  let upMs = 0;
  for (let t = 0; t < C.MANUAL_LIFT_CAP_MS + 600; t += 20) { run(pad(0,0,0,B.UP), 20); if (sS[3] > 0) upMs += 20; }
  check(fw.climb.capped() && winchMs + upMs >= C.MANUAL_LIFT_CAP_MS + 250 && winchMs + upMs < C.MANUAL_LIFT_CAP_MS + 270, 'trims: manual cap = MANUAL_LIFT_CAP_MS + trim (' + (winchMs + upMs) + ' ms)');
  run(pad(), 40); hook = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);

  // the approach releases at APPROACH_TARGET_MM + the distance trim (15 mm)
  restart(0); run(pad(), 600); C = fw.cfg;
  let wall = 400; mechOn = false;
  const runW = (p, ms) => { for (let t = 0; t < ms; t += 20) { dist = Math.round(wall); now += 20; fw.step(p, true, now);
    wall -= (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680 * 0.02; if (wall < 5) wall = 5; } };
  const r3 = pad(0,0,0,B.R3);
  runW(r3, 400);
  for (let i = 0; i < 200 && st().approachPhase === 1; i++) runW(r3, 20);
  runW(r3, 200);
  check(st().approachPhase !== 1 && Math.abs(wall - (C.APPROACH_TARGET_MM + 15)) <= C.APPROACH_TOL_MM + 5, 'trims: approach holds at target + trim (' + wall.toFixed(0) + ' mm)');
  runW(pad(), 100); dist = -1;

  nv[C.NV_TUNE_ADDR + 3] ^= 1; restart(0); run(pad(), 600);
  check(st().distTrim === 0 && st().liftTrim === 0, 'trims: damaged record = no trim');
  nv.set([0x7E, 100, 0, (0x7E ^ 100 ^ 0 ^ 0xFF) & 0xFF], C.NV_TUNE_ADDR); restart(0); run(pad(), 600);
  check(st().distTrim === 0 && st().liftTrim === 0, 'trims: out-of-range record = no trim');
  nv.fill(0, C.NV_TUNE_ADDR, C.NV_TUNE_ADDR + 4); restart(0); run(pad(), 600);
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- drive locked before lift-off tests (page physics: LIFT_OFF, WINCH_MM_S) ----
{
  console.log('drive locked before the wheels leave the floor');
  const C = fw.cfg, num = n => +main.match(new RegExp('const ' + n + ' = ([0-9.]+)'))[1];
  const liftOff = num('LIFT_OFF'), speed = num('WINCH_MM_S'), offMs = liftOff / speed * 1000;
  check(C.LIFT_LOCKOUT_MS + 20 < offMs, 'lift-off: LIFT_LOCKOUT_MS (+ one tick) comes before the simulated lift-off (' + offMs.toFixed(0) + ' ms)');
  // the driver holds the stick while winching (by hand, then auto-climb): integrate the lift like the page
  for (const auto of [false, true]) {
    restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400); run(pad(0, 1), 500); tap(B.L2|B.R2);
    hook = true; heading = NaN; liftTop = false; barEndSw = false;
    if (auto) tap(B.START);
    let lift = 0, inAir = 0, driven = 0;
    for (let t = 0; t < 1500; t += 20) {
      run(pad(0.5, 1, 0.3, auto ? 0 : B.UP), 20);
      lift += Math.max(0, sS[3]) * speed * 0.02;
      const wheels = motor.some(v => Math.abs(v) > 1e-6);
      if (!auto && t < 200 && wheels) driven++;
      if (lift > liftOff) { inAir++; if (wheels) driven = -1000; }
    }
    check(inAir > 0 && driven >= 0, 'lift-off: no wheel output once the wheels are off the floor (' + (auto ? 'auto-climb' : 'UP by hand') + ')');
    run(pad(), 40); hook = false;
    run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  }
}

// ---- resume gap tests (restart at any point of a second: never late) ----
{
  console.log('resume gap: never late after a restart');
  const C = fw.cfg;
  check(C.RESUME_GAP_MS === 1000, 'resume gap: RESUME_GAP_MS as config.h (no IMU)');
  const bootMs = +main.match(/const SIM_BOOT_MS = (\d+)/)[1];
  check(bootMs <= C.RESUME_GAP_MS, 'resume gap: the simulated restart is not longer than RESUME_GAP_MS');
  for (const frac of [20, 500, 980]) {
    restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
    run(pad(0, 1), 20); const fieldStart = now;
    run(pad(), 60000 - 20 + frac);
    restart(C.RESUME_GAP_MS); run(pad(), 400);
    const ahead = (180 - (now - fieldStart) / 1000) - st().secondsLeft;
    check(st().resumed && ahead >= 0 && ahead <= 1.02, 'resume gap: ' + frac + ' ms into a second, robot ' + ahead.toFixed(2) + ' s ahead (0..1)');
    run(pad(), (180 - 64) * 1000);
    while (st().matchState !== 'over' && now - fieldStart < 182000) run(pad(), 20);
    check(st().matchState === 'over' && now - fieldStart <= 180000 && motor[0] === 0, 'resume gap: stops before the field 3:00 (' + frac + ' ms)');
  }
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- winch stall tests (HAS_POWER_MONITOR) ----
{
  console.log('winch stall (power monitor)');
  const C = fw.cfg, ph = () => fw.climb.phase, none = pad();
  const logged = s => logs.some(m => m.indexOf(s) >= 0), count = s => logs.filter(m => m.indexOf(s) >= 0).length;
  check(C.HAS_POWER_MONITOR === false && C.HAS_BAR_MARK === false && C.HAS_DISTANCE2 === false, 'new sensors: off by default (as config.h)');
  check(fw.statusLine({ climbMode: true, climbPhase: 3, lifted: true, winchStall: true, inWater: true }, 2) === 'climb ON SETTLE stl W', 'stall: screen row 2');
  check(fw.statusLine({ climbMode: true, climbPhase: 4, lifted: true, inWater: true }, 2) === 'climb ON TRAV hang W', 'bar mark: screen row 2');
  const fresh = () => { restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400); run(pad(0, 1), 500); tap(B.L2|B.R2); };
  fresh(); fw.cfg.HAS_POWER_MONITOR = true; hook = true; heading = NaN; liftTop = false; barEndSw = false;
  amps = 3.0; logs = [];
  run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS - 60);
  check(sS[3] === C.WINCH_UP && !st().lifted && !fw.climb.stalled(), 'stall: high current on the floor ignored');
  run(pad(0,0,0,B.UP), 60 + C.WINCH_STALL_MS / 2);
  check(sS[3] === C.WINCH_UP && st().lifted && !fw.climb.stalled(), 'stall: not yet WINCH_STALL_MS');
  run(pad(0,0,0,B.UP), C.WINCH_STALL_MS);
  check(sS[3] === 0 && fw.climb.stalled() && st().winchStall && logged('climb: winch stalled (3.0 A), stopped'), 'stall: winch stops, logged');
  run(pad(0,0,0,B.UP), 500); check(sS[3] === 0 && count('winch stalled') === 1, 'stall: held, stays stopped, logged once');
  run(pad(), 40); run(pad(0,0,0,B.UP), 40); check(sS[3] === C.WINCH_UP && !fw.climb.stalled(), 'stall: new UP press tries again');
  run(pad(0,0,0,B.UP), C.WINCH_STALL_MS + 40); check(sS[3] === 0 && fw.climb.stalled(), 'stall: stops again while stalled');
  amps = 1.0; run(pad(), 40); run(pad(0,0,0,B.UP), C.WINCH_STALL_MS * 2);
  check(sS[3] === C.WINCH_UP && !fw.climb.stalled(), 'stall: normal current keeps lifting'); run(pad(), 40);
  fresh(); fw.cfg.HAS_POWER_MONITOR = true; fw.cfg.HAS_LIFT_LIMIT = false; amps = 0.6; logs = [];
  tap(B.START); run(none, C.AUTO_SEAT_MS + 800);
  check(ph() === 2 && sS[3] === C.WINCH_UP && st().lifted, 'stall: auto LIFT running');
  amps = 3.0; run(none, C.WINCH_STALL_MS + 60);
  check(ph() === 3 && sS[3] === 0 && logged('auto-climb: winch stalled, lift done'), 'stall: auto LIFT ends on a stall');
  fresh(); amps = 3.0;                               // not fitted: current ignored
  run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + C.WINCH_STALL_MS * 2);
  check(sS[3] === C.WINCH_UP && st().lifted && !fw.climb.stalled() && !st().winchStall, 'stall: no power monitor, current ignored');
  amps = NaN; hook = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- bar mark tests (HAS_BAR_MARK) ----
{
  console.log('bar mark');
  const C = fw.cfg, ph = () => fw.climb.phase, none = pad();
  const logged = s => logs.some(m => m.indexOf(s) >= 0), count = s => logs.filter(m => m.indexOf(s) >= 0).length;
  const fresh = () => { restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400); run(pad(0, 1), 500); tap(B.L2|B.R2); };
  fresh(); fw.cfg.HAS_BAR_MARK = true; hook = true; heading = NaN; liftTop = false; barEndSw = false; amps = NaN; markV = false;
  markV = true; run(pad(0,0,0,B.RIGHT), 100); check(!fw.climb.inWater(), 'mark: ignored on the floor');
  markV = false; run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + 200); run(pad(), 40);
  logs = []; run(pad(0,0,0,B.RIGHT), 200); markV = true; run(pad(0,0,0,B.RIGHT), 40);
  check(fw.climb.inWater() && st().inWater && logged('climb: bar mark, hook in Water') && rumbleV > 0, 'mark: traversing to the end -> in Water, buzz');
  check(sS[4] === C.TRAVERSE_SPEED, 'mark: by hand it keeps going');
  markV = false; run(pad(0,0,0,B.RIGHT), 300); run(pad(), 40);
  check(fw.climb.inWater() && count('bar mark') === 1, 'mark: logged once');
  run(pad(0,0,0,B.LEFT), 100); markV = true; run(pad(0,0,0,B.LEFT), 40);
  check(!fw.climb.inWater() && logged('climb: bar mark, hook back in Land'), 'mark: backing off over it -> back in Land');
  markV = false; run(pad(0,0,0,B.LEFT), 100); run(pad(), 40);
  logs = []; tap(B.START); run(none, C.AUTO_LIFT_MS + C.AUTO_SETTLE_MAX_MS + 400);
  check(ph() === 4 && sS[4] === C.TRAVERSE_SPEED, 'mark: auto TRAVERSE running');
  markV = true; run(none, 40);
  check(ph() === 5 && sS[4] === 0 && fw.climb.inWater() && logged('auto-climb: done, in Water (bar mark)'), 'mark: auto TRAVERSE ends at the mark');
  fresh(); markV = false;                            // not fitted: input ignored
  run(pad(0,0,0,B.UP), C.LIFT_LOCKOUT_MS + 200); run(pad(), 40);
  run(pad(0,0,0,B.RIGHT), 100); markV = true; run(pad(0,0,0,B.RIGHT), 100);
  check(st().lifted && !fw.climb.inWater() && sS[4] === C.TRAVERSE_SPEED && !st().inWater, 'mark: not fitted, input ignored');
  markV = false; hook = false;
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- second distance sensor tests (HAS_DISTANCE2: square up to the mountain) ----
{
  console.log('second distance sensor');
  const ph = () => st().approachPhase;
  restart(0); run(pad(), 400); run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
  const C = fw.cfg;
  // fake world: dL / dR = left / right sensor to the mountain face, 60 mm either side of the centre
  let dL = 0, dR = 0, rightDead = false;
  const runD = (p, ms) => {
    for (let t = 0; t < ms; t += 20) {
      dist = Math.trunc(dL); dist2 = rightDead ? -1 : Math.trunc(dR);
      now += 20; fw.step(p, true, now); mech();
      const vf = (motor[0] + motor[1] + motor[2] + motor[3]) / 4 * 680, om = (motor[0] - motor[1] + motor[2] - motor[3]) / 4 * 680 / 198;
      dL -= (vf + om * 60) * 0.02;
      dR -= (vf - om * 60) * 0.02;
    }
  };
  const load2 = () => {                             // two oranges in the hopper (target orange)
    mechOn = false; tap(B.R1);
    for (let i = 0; i < 2; i++) { ball = 1; run(pad(), 60); ball = 0; run(pad(), 60); }
    tap(B.R1); queue = [1, 1]; mechOn = true; outOr = outGr = 0;
  };
  const r3 = pad(0, 0, 0, B.R3);
  dist2 = 50; dist = -1; run(r3, 200);
  check(ph() === 0 && Math.abs(motor[0]) < 0.02, 'pair: not fitted, the second reading is ignored'); run(pad(), 100);
  C.HAS_DISTANCE = true; C.HAS_DISTANCE2 = true;
  load2(); dL = 300; dR = 270;
  runD(r3, 200);
  check(ph() === 1 && motor[0] > motor[1] + 0.1, 'pair: askew robot turns while it approaches');
  for (let i = 0; i < 400 && ph() !== 3; i++) runD(r3, 20);
  check(ph() === 3 && Math.abs(dL - dR) <= C.DIST2_TOL_MM + 1, 'pair: releases only when square');
  check(Math.abs((dL + dR) / 2 - C.APPROACH_TARGET_MM) <= C.APPROACH_TOL_MM + 5, 'pair: at the release distance');
  runD(r3, 5000); check(outOr === 2 && ph() === 4, 'pair: released'); runD(pad(), 100);
  load2(); dL = 62; dR = 38; runD(r3, 100);
  check(ph() === 1 && Math.abs(motor[0] + motor[1]) < 0.02 && motor[0] > 0.03, 'pair: at the distance but askew -> turns on the spot');
  runD(r3, 5000); check(outOr === 2 && Math.abs(dL - dR) <= C.DIST2_TOL_MM + 1, 'pair: then releases square'); runD(pad(), 100);
  load2(); dL = 200; dR = 200 + C.DIST2_MAX_SKEW_MM + 100; runD(r3, 300);
  check(ph() === 1 && Math.abs(motor[0] - motor[1]) < 0.02 && motor[0] > 0.1, 'pair: past the edge -> no turning'); runD(pad(), 100);
  load2(); rightDead = true; dL = 250; dR = 300; runD(r3, 5000);
  check(outOr === 2 && ph() === 4 && Math.abs(dL - C.APPROACH_TARGET_MM) <= C.APPROACH_TOL_MM + 5, 'pair: second sensor dead -> first alone'); runD(pad(), 100);
  dist = -1; dist2 = -1; mechOn = false; queue = [];
  run(pad(0,0,0,B.SELECT|B.START), 2100); run(pad(), 400);
}

// ---- suggested sensors: page models (sim/simulator.html) ----
{
  console.log('suggested sensors: simulator models');
  const C = fw.cfg, num = n => +main.match(new RegExp('const ' + n + ' = ([0-9.]+)'))[1];
  const tape = num('TAPE'), markOff = +main.match(/const BAR_MARK_S = TAPE \+ ([0-9.]+)/)[1];
  check(markOff > 20 + 10, 'bar mark: the simulated mark is inside Water (counts past TAPE + 20 mm), ' + (tape + markOff) + ' mm');
  check(num('DIST2_HALF') * 2 >= 80, 'pair: simulated sensors far enough apart to see a few degrees');
  // simulated current: free winch + roller well under WINCH_STALL_A; winch against the top stop over it
  check(0.15 + 0.8 + 0.3 < C.WINCH_STALL_A && 0.15 + 0.8 + 2 > C.WINCH_STALL_A, 'stall: simulated currents straddle WINCH_STALL_A');
}

// ---- elevated outlet ramp (sim/ramp.js, page model behind the "Máng nhả" tab and every release) ----
{
  console.log('outlet ramp model');
  const R = require('../ramp.js'), C = fw.cfg, D = R.DEFAULT;
  check(html.includes('<script>// ===== elevated outlet ramp') && !main.includes('LAND_REACH'), 'ramp: the page embeds sim/ramp.js and no longer uses a fixed reach');
  const rg = R.ranges(D);
  check(rg.minDist === 10 && rg[3][0] === 10 && rg[3][1] < rg[2][0] && rg[2][1] < rg[1][0], 'ramp: default design, Slot 3 nearest, then 2, then 1: ' + JSON.stringify(rg));
  // the program's release distances (+- their tolerances) land in the slot they aim at, with the default design
  const inSlot = (d, tol, slot) => [d - tol, d, d + tol].every(x => R.land(D, x).slot === slot);
  check(inSlot(C.APPROACH_TARGET_MM, C.APPROACH_TOL_MM, 3), 'ramp: APPROACH_TARGET_MM +- tol lands in Slot 3');
  check(inSlot(C.APPROACH_SLOT2_MM, C.APPROACH_STEP_TOL_MM, 2), 'ramp: APPROACH_SLOT2_MM +- tol lands in Slot 2');
  check(inSlot(C.APPROACH_SLOT1_MM, C.APPROACH_STEP_TOL_MM, 1), 'ramp: APPROACH_SLOT1_MM +- tol lands in Slot 1');
  check(R.land(D, 300).slot === 0 && R.land(D, Infinity).slot === 0, 'ramp: too far / open floor = floor');
  // rules V4: tiers 15 / 50 (decorative) / 95 / 130 / 160 mm; a ball stays on the decorative tier and scores nothing
  check(R.TIERS.map(t => t[2]).join() === '15,50,95,130,160' && R.TIERS[1][3] === R.DECOR, 'ramp: mountain heights from rules V4, the 50 mm tier is the decorative one');
  check(R.TIERS.map(t => t[1]).join() === '53,83,133,180,230', 'ramp: tier depths from the 3D field model (Slot 1 53 mm wide, decorative 30, Slot 2 50, Slot 3 47)');
  check(rg[R.DECOR] && rg[2][1] < rg[R.DECOR][0] && rg[R.DECOR][1] < rg[1][0] && R.land(D, 165).slot === R.DECOR,
    'ramp: default design, the decorative tier lies between Slot 2 and Slot 1: ' + JSON.stringify(rg[R.DECOR]));
  check(Math.abs(R.suggest(D).APPROACH_SLOT1_MM - C.APPROACH_SLOT1_MM) <= 5, 'ramp: APPROACH_SLOT1_MM is the middle of Slot 1, past the decorative tier');
  check(R.land(D, 50, Math.cos(8 * Math.PI / 180)).slot === 3, 'ramp: 8 degrees askew at 50 mm still Slot 3');
  const sz = R.size(D);
  check(sz.lengthOk && sz.heightOk && sz.length === R.ROBOT_L + D.over, 'ramp: default design inside 500 mm long, 850 mm high (' + sz.length + ' long, gate ' + sz.gateH + ' high)');
  check(R.ROBOT_MAX === 500 && R.ROBOT_H_MAX === 850 && R.size(Object.assign({}, D, { lipH: 300, drop: 120 })).heightOk, 'ramp: height limit 850 mm (rules V4), not the length limit');
  // physics directions: more drop = faster = further; a longer chute reaches further; a low lip hits the summit
  check(R.land({ ...D, drop: 60 }, 120).x > R.land(D, 120).x, 'ramp: a higher drop throws further');
  check(R.ranges({ ...D, over: 180 })[3][1] > rg[3][1], 'ramp: a longer chute moves Slot 3 further out');
  check(R.minDist({ ...D, lipH: 140, over: 190 }) > 10, 'ramp: a lip below the summit stops the robot before the wall');
  check(R.ranges({ ...D, lipH: 100, over: 40, slope: 45, drop: 10 })[3] === null, 'ramp: a low, short chute cannot reach Slot 3');
  const cl = R.clamp({ lipH: 9999, over: 'x', slope: -5, drop: 30 });
  check(cl.lipH === R.LIMITS.lipH[1] && cl.over === D.over && cl.slope === R.LIMITS.slope[0] && cl.drop === 30, 'ramp: clamp keeps designs inside the limits');
  const sg = R.suggest(D);
  check(sg.APPROACH_TARGET_MM >= rg[3][0] && sg.APPROACH_TARGET_MM <= rg[3][1] && sg.APPROACH_SLOT1_MM >= rg[1][0], 'ramp: suggestions are inside their ranges');
}

// ---- parts panel (sim/simulator.html): every HAS_* part of config.h, chosen = config.h 1 ----
{
  console.log('parts panel: every part of config.h');
  const cfgH = fs.readFileSync(path.join(__dirname, '..', '..', 'firmware', 'robot', 'config.h'), 'utf8');
  const flags = [...cfgH.matchAll(/#define (HAS_[A-Z0-9_]+)\s+(\d)/g)].map(m => [m[1], +m[2]]);
  const list = main.match(/const PARTS = \[([\s\S]*?)\n\];/)[1];
  const parts = {};
  for (const m of list.matchAll(/\['(HAS_[A-Z0-9_]+)'(.*)\],?$/gm)) {
    const nums = (m[2].match(/'\s*((?:,\s*\d\s*)*)$/) || [, ''])[1].split(',').map(x => x.trim()).filter(Boolean);
    parts[m[1]] = +(nums[1] || 0);   // [flag, name, what, new, config.h default]
  }
  check(flags.length >= 13, 'parts: config.h flags found (' + flags.length + ')');
  for (const [k, def] of flags) {
    check(k in parts, 'parts: ' + k + ' is in the parts panel');
    check(parts[k] === def, 'parts: ' + k + ' marked ' + (def ? 'chosen' : 'pending') + ' as config.h (' + def + ')');
    check(typeof fw.cfg[k] === 'boolean', 'parts: ' + k + ' is a true/false setting in the program (the panel can switch it)');
  }
  check(Object.keys(parts).length === flags.length, 'parts: no part the firmware does not have');
}

// ---- "Tự chơi" autopilot (sim/simulator.html): a page feature only, the robot program is not changed ----
{
  console.log('autopilot button');
  check(/<button[^>]*id="btnAuto"/.test(html), 'auto: the page has the autopilot button');
  check(/AUTO\.on \? autoPad\(\) : readPad\(\)/.test(main), 'auto: while on, the autopilot gives the pad instead of keys/gamepad');
  check(/function\* autoPlan\(\) \{\s*while \(S\.phase !== 'run'\)[^\n]*\n\s*aAct\('collect'\);\s*yield\* aIntakeOn\(\);/.test(main), 'auto: first input at once, so the robot 3:00 timer matches the page clock');
  check(/if \(T\.plan === 'rate'\) yield\* aRatePlan\(T\);\s*else while/.test(main) && /plan: 'fixed'[^\n]*\n\s*all: \{ plan: 'fixed'/.test(main), 'auto: the fixed plan by default, the points-per-second plan on request');
  check(/function resetField[^{]*\{\s*if \(typeof AUTO !== 'undefined' && AUTO\.on\) setAuto\(false\)/.test(main), 'auto: a new field turns the autopilot off');
  check(!/autoPad|AUTO\./.test(fwSrc), 'auto: nothing of the autopilot is inside the robot program');
}

console.log(fails ? fails + ' FAILED' : 'all checks passed'); process.exit(fails ? 1 : 0);
