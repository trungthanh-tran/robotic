// Runs the simulator's JavaScript robot program through the same scenarios
// as firmware/test/host_test.cpp.   node test/fw_test.js
const fs = require('fs'), path = require('path');
const html = fs.readFileSync(path.join(__dirname, '..', 'index.html'), 'utf8');
const fwSrc = html.match(/<script type="text\/plain" id="fw-default">([\s\S]*?)<\/script>/)[1];
const main = html.match(/<script>\r?\n\{([\s\S]*)\}\r?\n<\/script>/)[1];
new Function(main);   // syntax check of the page script (not run)

const B = {SELECT:1,START:2,UP:4,RIGHT:8,DOWN:16,LEFT:32,L2:64,R2:128,L1:256,R1:512,TRI:1024,CIR:2048,CRO:4096,SQU:8192};
let now = 0, motor = [0,0,0,0], sA = [], sS = [], ball = 0, hook = false, logs = [];
let queue = [], mechOn = false, throatMs = 0, outOr = 0, outGr = 0;
const names = ['hal_millis','hal_motor','hal_servoAngle','hal_servoSpeed','hal_ballColour','hal_hookSwitch','hal_batteryVolts','hal_log','hal_rumble','B','M_FL','M_FR','M_RL','M_RR','S_ARM','S_INTAKE','S_GATE','S_WINCH','S_TRAVERSE','BALL_NONE','BALL_ORANGE','BALL_GREEN','BALL_UNKNOWN'];
const fw = new Function(...names, '"use strict";\n' + fwSrc + '\nreturn {begin:robot_begin, step:robot_step, status:robot_status, cfg};')(
  () => now, (i, p) => { motor[i] = p; }, (s, d) => { sA[s] = d; }, (s, v) => { sS[s] = v; }, () => ball, () => hook, () => -1,
  m => logs.push(m), () => {}, B, 0, 1, 2, 3, 0, 1, 2, 3, 4, 0, 1, 2, 3);
function mech() {
  if (!mechOn) return;
  if (!ball) { if (sA[2] > 35 && sS[1] < -0.1 && queue.length) { ball = queue.shift(); throatMs = 0; } return; }
  throatMs += 20; if (throatMs < 60) return;
  if (sS[1] < -0.1) { ball === 1 ? outOr++ : outGr++; ball = 0; } else if (sS[1] > 0.1) { queue.push(ball); ball = 0; }
}
const pad = (lx = 0, ly = 0, rx = 0, held = 0) => ({ lx, ly, rx, held });
const run = (p, ms, ok = true) => { for (let t = 0; t < ms; t += 20) { now += 20; fw.step(p, ok, now); mech(); } };
const tap = b => { run(pad(0, 0, 0, b), 40); run(pad(), 40); };
let fails = 0; const check = (c, m) => { if (!c) { fails++; console.log('  FAIL', m); } };
const st = () => fw.status();

fw.begin(); run(pad(), 400);
console.log('quick config');
run(pad(0,0,0,B.START), 40); run(pad(0,0,0,B.START|B.CIR), 40); run(pad(), 40);
check(st().profile === 1, 'profile 1'); run(pad(0,0,0,B.START), 40); run(pad(0,0,0,B.START|B.TRI), 40); run(pad(), 40);
console.log('drive');
run(pad(0, 1), 1000); check(motor.every(m => m > 0.9), 'forward');
run(pad(1, 0), 1000); check(motor[0] > .9 && motor[1] < -.9 && motor[2] < -.9 && motor[3] > .9, 'strafe');
console.log('failsafe');
run(pad(0, 1), 200, false); check(motor.every(m => m === 0) && st().failsafe, 'failsafe'); run(pad(), 100);
console.log('sorting at intake');
tap(B.R1); ball = 1; run(pad(), 60); ball = 0; run(pad(), 60); check(st().nOrange === 1, 'took orange');
ball = 2; run(pad(), 60); check(sS[1] === fw.cfg.INTAKE_REJECT, 'rejects green'); ball = 0; run(pad(), 400);
console.log('collect all, then selective release');
tap(B.LEFT); ball = 2; run(pad(), 60); ball = 0; run(pad(), 60); ball = 1; run(pad(), 60); ball = 0; run(pad(), 60); ball = 2; run(pad(), 60); ball = 0; run(pad(), 60);
check(st().nOrange === 2 && st().nGreen === 2, 'counts 2+2'); tap(B.R1);
queue = [1, 2, 1, 2]; mechOn = true;
run(pad(0,0,0,B.R2), 3000); check(outOr === 2 && outGr === 0 && queue.length === 2, 'released oranges only'); run(pad(), 100);
tap(B.SELECT); queue.push(1);
run(pad(0,0,0,B.L2), 3000); check(outOr === 3 && outGr === 0, 'purged stray orange'); run(pad(), 100);
run(pad(0,0,0,B.R2), 3000); check(outGr === 2 && queue.length === 0 && st().hopper === 0, 'released greens'); run(pad(), 100);
console.log('jam');
mechOn = false; tap(B.LEFT); tap(B.R1); ball = 1; run(pad(), 1700); check(sS[1] === fw.cfg.INTAKE_REJECT, 'jam reverse'); ball = 0; run(pad(), 600); tap(B.R1);
console.log('climb');
run(pad(0,0,0,B.L2|B.R2), 40); run(pad(), 40); check(st().climbMode, 'climb mode');
run(pad(0,0,0,B.UP), 500); check(sS[3] === 0, 'winch blocked without hook');
hook = true; run(pad(0,0,0,B.UP), 600); check(st().lifted, 'lifted'); run(pad(0,1,0,B.RIGHT), 200); check(motor[0] === 0, 'drive locked');
console.log(fails ? fails + ' FAILED' : 'all checks passed'); process.exit(fails ? 1 : 0);
