// The e2e "driver": helpers a scenario uses to play a match in the real page, plus
// checks that run on every control tick. Injected after the page script (run.js).
// Buttons go through keyboard events (the page's key map), sticks through a fake
// gamepad (head.js). Time: E.t() = seconds since the 3:00 started (page clock).
const E2E = (() => {
  const sim = window.__sim, pad = window.__e2ePad, F = 2400, RH = 140;
  const DT = 0.025;                                  // control period: 6 simulator steps
  const checks = [], notes = [];
  const held = new Set();
  const MTN = [[820, 817], [1570, 817], [820, 1567], [1570, 1567]];   // mountain centres (the page's MTN, measured field)
  const BAR = { a: [0, 897], u: [941 / 1300.3, -897 / 1300.3] };   // red bar (Land end -> Water end)
  const KEY = { L1: 'Shift', R1: ' ', R2: 'f', L2: 'j', L2R2: 't', SELECT: 'c', START: 'Enter', TRI: 'i', CRO: 'k', CIR: 'o', SQU: 'u',
    UP: 'ArrowUp', DOWN: 'ArrowDown', LEFT: 'ArrowLeft', RIGHT: 'ArrowRight', L3: 'z', R3: 'x' };
  const ev = (type, key) => window.dispatchEvent(new KeyboardEvent(type, { key }));

  // ---- monitor state (checked every tick) ----
  const M = { outAfterEnd: 0, outAfterEndAt: null, driveWhileHanging: 0, wheelsInAir: 0, winchDown: 0, failsafeOut: 0, unplugAt: null,
    hopMismatch: 0, hopMismatchInfo: '', lastHopChange: 0, lastHop: -1, timerDiffMax: 0, countErrMax: 0, countErrAt: null,
    battMin: 99, ticks: 0, crash: false, oledTimeMismatch: 0, oledInfo: '', lastStatus: null };

  const st = () => sim.state();
  const t = () => { const s = st(); return s.phase === 'run' ? s.phaseT : (s.phase === 'settle' ? 180 + s.phaseT : (s.phase === 'done' ? 185 : -1)); };
  function monitor() {
    const s = st(), r = s.robot, o = r.out, now = t(), S = s.status || {};
    M.ticks++;
    if (s.crashed) M.crash = true;
    const anyOut = o.motors.some(m => Math.abs(m) > 1e-6) || Math.abs(o.roller) > 1e-6 || Math.abs(o.winch) > 1e-6 || Math.abs(o.trav) > 1e-6;
    // the robot must stop at 3:00 (its own timer starts at the first stick input, which the pilot gives at once)
    if (now >= 180.1 && anyOut) { M.outAfterEnd++; if (M.outAfterEndAt === null) M.outAfterEndAt = now; }
    const wheels = o.motors.some(m => Math.abs(m) > 1e-6);
    if (S.lifted && wheels) M.driveWhileHanging++;                      // the robot's rule: locked once lifted()
    if (r.onBar && r.lift > 20 && wheels) M.wheelsInAir++;               // simulator: wheels off the floor (LIFT_OFF 20 mm) but driven
    if (o.winch < -1e-6) M.winchDown++;
    if (s.unplugged) { if (M.unplugAt === null) M.unplugAt = now; if (now - M.unplugAt > 0.15 && anyOut) M.failsafeOut++; } else M.unplugAt = null;
    // what the robot believes vs what is really in the hopper
    if (S.hopper !== undefined) {
      const real = r.hopper.length + (r.throat ? 1 : 0);
      const err = Math.abs(S.hopper - r.hopper.length);
      if (err > M.countErrMax && Math.abs(S.hopper - real) > 0) { M.countErrMax = err; M.countErrAt = now.toFixed(1) + ' s: counted ' + S.hopper + ' (or' + S.nOrange + ' gr' + S.nGreen + '), real ' + r.hopper.join('') + (r.throat ? ' + throat ' + r.throat : ''); }
      if (S.hopper !== M.lastHop) { M.lastHop = S.hopper; M.lastHopChange = now; }
      // status screen row 1 must show the same count once it had time to refresh (4 rows x DISPLAY_MS)
      if (now - M.lastHopChange > 0.6 && s.oled[1] && !s.oled[1].startsWith('hop ' + S.hopper + ' or' + S.nOrange + ' gr' + S.nGreen)) {
        M.hopMismatch++; M.hopMismatchInfo = 'screen "' + s.oled[1] + '" vs status ' + S.hopper + '/' + S.nOrange + '/' + S.nGreen;
      }
    }
    // the robot's own clock vs the page clock (it starts at the first input; 0..1 s ahead after a restart)
    if (s.phase === 'run' && S.matchState === 'run') {
      const d = (180 - s.phaseT) - S.secondsLeft;
      if (Math.abs(d) > Math.abs(M.timerDiffMax)) M.timerDiffMax = d;
      const m = /^(\d+):(\d\d)/.exec(s.oled[0] || '');
      if (m && Math.abs(+m[1] * 60 + +m[2] - S.secondsLeft) > 1.5) { M.oledTimeMismatch++; M.oledInfo = '"' + s.oled[0] + '" vs ' + S.secondsLeft.toFixed(1); }
    }
    if (s.battery < M.battMin) M.battMin = s.battery;
    M.lastStatus = S;
  }

  // ---- input ----
  function press(name) { const k = KEY[name] || name; if (!held.has(k)) { ev('keydown', k); held.add(k); } }
  function release(name) { const k = KEY[name] || name; if (held.has(k)) { ev('keyup', k); held.delete(k); } }
  function releaseAll() { for (const k of [...held]) { ev('keyup', k); held.delete(k); } stick(0, 0, 0); }
  function stick(lx, ly, rx) { pad.axes[0] = lx; pad.axes[1] = -ly; pad.axes[2] = rx; }
  function tick(n = 1) { for (let i = 0; i < n; i++) { sim.step(DT); monitor(); } }
  function wait(sec) { tick(Math.max(1, Math.round(sec / DT))); }
  function waitUntil(sec) { while (t() < sec && st().phase !== 'done') tick(); }
  function tap(name, sec = 0.1) { press(name); wait(sec); release(name); wait(0.1); }
  const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));
  const wrap = a => { while (a > 180) a -= 360; while (a < -180) a += 360; return a; };
  const logs = () => sim.logs;
  const logged = (s, from = 0) => sim.logs.slice(from).filter(l => l.indexOf(s) >= 0);

  // field direction of robot heading h (degrees): forward = (sin h, -cos h)
  function local(r, x, y) {
    const h = r.h * Math.PI / 180, f = [Math.sin(h), -Math.cos(h)], q = [Math.cos(h), Math.sin(h)], dx = x - r.x, dy = y - r.y;
    return [dx * f[0] + dy * f[1], dx * q[0] + dy * q[1]];
  }
  const headingTo = (r, x, y) => Math.atan2(x - r.x, -(y - r.y)) * 180 / Math.PI;

  // Drive to (x, y), optionally turning to heading h (degrees), strafing like a real mecanum driver.
  function driveTo(x, y, o = {}) {
    const tol = o.tol || 30, end = t() + (o.timeout || 8);
    let last = [st().robot.x, st().robot.y], lastT = t();
    while (t() < end && st().phase !== 'done') {
      const r = st().robot, [lf, lr] = local(r, x, y), d = Math.hypot(lf, lr);
      if (t() - lastT > 1.5) {                        // stuck against a mountain: back off a little, as a driver would
        if (Math.hypot(r.x - last[0], r.y - last[1]) < 25) { stick(-Math.sign(lr) * 0.4, -0.5, 0); for (let i = 0; i < 20; i++) tick(); }
        last = [st().robot.x, st().robot.y]; lastT = t();
      }
      const he = o.h === undefined ? 0 : wrap(o.h - r.h);
      if (d < tol && Math.abs(he) < (o.htol || 4)) { stick(0, 0, 0); return true; }
      const sp = clamp(d / (o.slow || 350), o.min || 0.16, o.max || 1) / Math.max(d, 1);
      stick(clamp(lr * sp, -1, 1), clamp(lf * sp, -1, 1), Math.abs(he) < 1.5 ? 0 : clamp(he / 45, -1, 1) || 0);
      if (Math.abs(he) >= 1.5 && Math.abs(he) / 45 < 0.15) stick(pad.axes[0], -pad.axes[1], Math.sign(he) * 0.15);
      tick();
    }
    stick(0, 0, 0);
    return false;
  }
  function path(points, o = {}) { let ok = true; for (const p of points) ok = driveTo(p[0], p[1], Object.assign({ tol: 60 }, o, p[2] || {})) && ok; return ok; }
  function turnTo(h, timeout = 3) {
    const end = t() + timeout;
    while (t() < end && st().phase !== 'done') { const e = wrap(h - st().robot.h); if (Math.abs(e) < 3) break; stick(0, 0, clamp(e / 45, -1, 1) || 0); if (Math.abs(e) / 45 < 0.15) stick(0, 0, Math.sign(e) * 0.15); tick(); }
    stick(0, 0, 0); wait(0.15);
  }
  // distance from (x, y) to the nearest mountain (0 inside)
  const mtnDist = (x, y) => Math.min(...MTN.map(([mx, my]) => Math.hypot(Math.max(0, Math.abs(x - mx) - 200), Math.max(0, Math.abs(y - my) - 200))));

  // Intake on: the roller pulls in (forward). A reversed roller (spitting a ball, jam) says
  // nothing about on/off, so wait for it to end first. Returns true if R1 had to be pressed.
  function ensureIntake() {
    waitFor(() => st().robot.out.roller >= 0, 1);
    if (st().robot.out.roller > 0.5) return false;
    tap('R1'); return true;
  }
  // Collect balls of `colour` ('or', 'gr' or 'any') inside `area` {x0,y0,x1,y1} until the
  // robot counts `count` (status.hopper) or the page clock reaches `until`.
  function collect(o) {
    const area = o.area || { x0: 0, y0: 0, x1: F, y1: F }, black = [];
    ensureIntake();
    let target = null, since = 0, idle = 0;
    while (t() < o.until && st().status.hopper < o.count && st().phase === 'run') {
      const r = st().robot;
      if (target) {   // follow the same ball (it may roll a little)
        const b = sim.balls().filter(b => b.c === target.c).sort((a, c) => Math.hypot(a.x - target.x, a.y - target.y) - Math.hypot(c.x - target.x, c.y - target.y))[0];
        if (!b || Math.hypot(b.x - target.x, b.y - target.y) > 80) target = null;
        else Object.assign(target, b);
        if (target && t() - since > 3.5) { black.push([target.x, target.y]); target = null; }
      }
      if (!target) {
        const c = sim.balls().filter(b => (o.colour === 'any' || b.c === o.colour) && b.v < 40 &&
          b.x > area.x0 && b.x < area.x1 && b.y > area.y0 && b.y < area.y1 &&
          b.x > 175 && b.x < F - 175 && b.y > 175 && b.y < F - 175 && mtnDist(b.x, b.y) > 175 &&
          !black.some(([x, y]) => Math.hypot(b.x - x, b.y - y) < 60));
        if (!c.length) { stick(0, 0, 0); wait(0.25); if ((idle += 0.25) >= 2) break; continue; }   // nothing left to pick up here
        idle = 0;
        c.sort((a, b) => Math.hypot(a.x - r.x, a.y - r.y) - Math.hypot(b.x - r.x, b.y - r.y));
        target = Object.assign({}, c[0]); since = t();
      }
      const [lf, lr] = local(r, target.x, target.y), e = Math.atan2(lr, lf) * 180 / Math.PI;
      const fwd = Math.abs(e) < 25 ? clamp(lf / 300, 0.3, 0.9) : 0.05;
      stick(clamp(lr / 400, -0.3, 0.3), fwd, clamp(e / 40, -1, 1));
      tick();
    }
    stick(0, 0, 0);
    return st().status.hopper >= o.count;
  }
  // Up to the lane above the mountains (y 480) through the nearest gap between them (x 480 / 1200 / 1920).
  function toTopLane() {
    const r = st().robot;
    if (r.y < 560) return true;
    const col = [480, 1200, 1920].sort((a, b) => Math.abs(a - r.x) - Math.abs(b - r.x))[0];
    return path([[col, r.y], [col, 480]]);
  }
  function waitFor(cond, sec) { const end = t() + sec; while (t() < end && !cond() && st().phase !== 'done') tick(); return cond(); }   // never past the match end (the clock stops there)
  // Hold a button until cond() is true or `sec` pass; returns whether cond() became true.
  function holdUntil(name, cond, sec) {
    const end = t() + sec; press(name);
    while (t() < end && !cond() && st().phase !== 'done') tick();
    const ok = cond(); release(name); wait(0.1); return ok;
  }
  // Push straight into a mountain from one side and plant the flag (CROSS lowers the arm).
  function plantFlag(m, side) {
    const [mx, my] = MTN[m], dirs = { S: [0, 1, 0], N: [0, -1, 180], W: [-1, 0, 90], E: [1, 0, -90] }, [dx, dy, h] = dirs[side];
    if (my < 1200) { toTopLane(); path([[mx + dx * 450, 480]]); }
    path([[mx + dx * 450, my + dy * 450, { h, tol: 15, htol: 2, timeout: 8, slow: 500 }]]);
    turnTo(h);
    driveTo(mx + dx * 450, my + dy * 450, { h, tol: 8, htol: 1.5, timeout: 3, slow: 600, min: 0.12 });
    stick(0, 0.35, 0); wait(0.8);                     // touch the mountain (stops at 350 mm from its centre)
    stick(0, 0.15, 0); tap('CRO');
    const end = t() + 3;
    while (t() < end && st().robot.flag === 'robot' && st().phase !== 'done') tick();
    stick(0, 0, 0); wait(0.2);
    const flag = st().robot.flag;
    tap('TRI'); wait(1.3);                            // arm back up (the approach macro needs it up)
    return flag;
  }
  // Hook onto the red bar at distance s from its Land end (s < 430: Land side).
  function goToBar(s) {
    const x = BAR.a[0] + BAR.u[0] * s, y = BAR.a[1] + BAR.u[1] * s;
    toTopLane();
    return driveTo(x, y, { tol: 15, timeout: 10, slow: 500 });
  }
  function check(what, ok, info) { checks.push({ what, ok: !!ok, info: info === undefined ? '' : String(info) }); return ok; }
  // a known issue (MEMORY.md Known issues): reported as KNOWN when it shows, never fails the run
  function known(what, ok, info) { if (!ok) notes.push('KNOWN ' + what + (info === undefined ? '' : ': ' + info)); return ok; }
  function note(s) { notes.push(s); }
  function click(id) { document.getElementById(id).click(); }

  function finish(name) {
    releaseAll();
    while (st().phase !== 'done') tick(8);
    const s = st(), sc = s.final || s.score;
    check('no JS error, program never crashed', !window.__e2eErrors.length && !M.crash, window.__e2eErrors.join(' | '));
    check('all outputs off after 3:00', M.outAfterEnd === 0, M.outAfterEnd + ' ticks with output, first at ' + M.outAfterEndAt);
    check('drive locked while hanging', M.driveWhileHanging === 0, M.driveWhileHanging + ' ticks');
    check('no wheel output once the wheels are off the floor (LIFT_LOCKOUT_MS before the simulated lift-off)', M.wheelsInAir === 0, M.wheelsInAir + ' ticks');
    check('winch never driven down', M.winchDown === 0, M.winchDown + ' ticks');
    check('controller unplugged: outputs off after 100 ms', M.failsafeOut === 0, M.failsafeOut + ' ticks');
    check('status screen row 1 matches the status', M.hopMismatch === 0, M.hopMismatch + ' ticks, last ' + M.hopMismatchInfo);
    check('status screen clock matches the robot timer', M.oledTimeMismatch === 0, M.oledTimeMismatch + ' ticks, last ' + M.oledInfo);
    const S = s.status;
    const summary = 'score ' + sc.total + ' (= ' + sc.pts + ' x ' + sc.mult.toFixed(2) + '; fire or ' + sc.fireOr + ' gr ' + sc.fireGr +
      ', slots ' + sc.slot.join('/') + ', flags ' + sc.flags + ', wrong ' + (sc.fireGr + sc.orMtn) + '), climb ' + sc.climbTxt +
      '; robot added ' + (sc.pts - (M.basePts || 0)) + ' pts';
    note('robot timer vs page clock, largest difference ' + M.timerDiffMax.toFixed(2) + ' s (+ = robot ahead)');
    note('largest count error ' + M.countErrMax + (M.countErrAt ? ' at ' + M.countErrAt : ''));
    note('lowest battery ' + M.battMin.toFixed(2) + ' V; final status ' + JSON.stringify({ state: S.matchState, hopper: S.hopper, or: S.nOrange, gr: S.nGreen, climb: S.climbPhase, lifted: S.lifted }));
    note('final screen: ' + s.oled.join(' | '));
    note('mountains: ' + JSON.stringify(s.mountainSlots) + ' flags ' + JSON.stringify(s.flags));
    const out = { name, summary, score: sc, checks, notes, errors: window.__e2eErrors, logs: sim.logs };
    const pre = document.createElement('pre'); pre.id = 'e2e-out'; pre.textContent = JSON.stringify(out); document.body.appendChild(pre);
    document.title = 'E2E ' + (checks.every(c => c.ok) && !window.__e2eErrors.length ? 'ok' : 'FAIL') + ' ' + name + ' ' + summary;
  }

  const api = { st, t, tick, wait, waitUntil, waitFor, press, release, releaseAll, stick, tap, holdUntil, driveTo, path, turnTo, toTopLane, collect, ensureIntake, plantFlag, goToBar,
    check, known, note, click, logs, logged, local, headingTo, mtnDist, MTN, BAR, monitorState: M };
  return {
    run(name, scenario, opts) {
      ev('keydown', 'p'); ev('keyup', 'p');            // pause the page's own frame loop: only the pilot advances time
      try {
        for (const [from, to] of (opts && opts.patch) || []) {   // change the robot program in the code tab and flash it
          const code = document.getElementById('code');
          if (code.value.indexOf(from) < 0) throw new Error('patch: "' + from + '" not in the program');
          code.value = code.value.split(from).join(to);
          click('btnFlash');
          check('patched program flashed: ' + to, sim.logs.some(l => l.indexOf('flashed new program') >= 0));
        }
        wait(0.5);
        if (opts && opts.profile !== undefined) {         // quick config before the match: hold START, press a face button
          press('START'); wait(0.1); tap(['TRI', 'CIR', 'CRO', 'SQU'][opts.profile]); release('START'); wait(0.2);
          check('quick config picked profile ' + opts.profile, st().status.profile === opts.profile && st().status.matchState === 'wait', 'profile ' + st().status.profile);
        }
        sim.start();
        while (st().phaseT < 9.8 || st().phase === 'ready') tick(8);   // 10 s setup: the dispenser throws the balls
        while (st().phase !== 'run') tick();             // the pilot's first input comes right at 3:00 (the robot's timer starts then)
        const b0 = sim.balls();
        M.basePts = st().score.pts;                      // balls the dispenser threw into the Fire Zones count too
        note('field after setup: ' + b0.length + ' balls, fingerprint ' + Math.round(b0.reduce((a, b) => a + b.x + 2 * b.y, 0)) + ', Fire Zone ' + st().score.fireOr + ' orange / ' + st().score.fireGr + ' green');
        scenario(api);
      } catch (e) { window.__e2eErrors.push('pilot: ' + e.message + ' ' + (e.stack || '').split('\n')[1]); }
      try { finish(name); } catch (e) {
        const pre = document.createElement('pre'); pre.id = 'e2e-out';
        pre.textContent = JSON.stringify({ name, summary: 'finish failed: ' + e.message, score: null, checks: [{ what: 'finish', ok: false, info: e.message }], notes, errors: window.__e2eErrors, logs: sim.logs });
        document.body.appendChild(pre);
      }
    },
  };
})();
