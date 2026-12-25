// Approach macro benchmark (R3), run inside the simulator page by bench/run.js.
// Each trial puts the robot in front of a mountain face (distance, sideways offset and
// heading error vary), loads green balls through the intake sensor, holds R3 (or R3 + DOWN:
// slot steps) and measures: time to the release point, distance error there, the nearest the
// robot got to the mountain (overshoot), and where the balls landed.
// Trials place the robot directly (window.__sim.place) instead of driving there, so every
// parameter set sees the same starting poses.
// Profile 2 (mountain sower: target green, no colour sorting), the profile that uses this macro.
module.exports = function approachBench(E) {
  const sim = window.__sim, out = [];
  const faces = [[0, 'N'], [1, 'N'], [0, 'W'], [1, 'E'], [2, 'S'], [3, 'S']];
  const DIST = [110, 240, 360];                         // front sensor to mountain face, mm (more does not fit on the field)
  const SIDE = [0, 60, -60], HERR = [0, 5, -5];         // sideways offset (mm) and heading error (degrees)
  const dirs = { N: [0, -1, 180], S: [0, 1, 0], W: [-1, 0, 90], E: [1, 0, -90] };   // side of the mountain, robot heading facing it
  E.tap('R1');                                          // intake on: fed balls are pulled into the hopper
  let k = 0;
  for (const [m, side] of faces) for (const d of DIST) {
    const steps = k % 2 === 1, n = steps ? 3 : 2, sideOff = SIDE[k % 3], herr = HERR[(k >> 1) % 3];
    k++;
    if (E.st().phaseT > 165 || E.st().phase !== 'run') break;
    const [dx, dy, h] = dirs[side], [mx, my] = E.MTN[m], RH = sim.robotHalf;
    const reachM = sim.mtnReach(m, dx, dy);              // flag hole to the base edge on that side (rounded, irregular mountains)
    const cx = mx + dx * (reachM + d + RH) + (dy !== 0 ? sideOff : 0), cy = my + dy * (reachM + d + RH) + (dx !== 0 ? sideOff : 0);
    sim.clearBalls(cx, cy, 650); sim.clearBalls(mx, my, 450);
    sim.emptyMountain(m);
    sim.place(cx, cy, h + herr);
    // load the balls the way the real robot gets them: through the intake sensor
    E.ensureIntake();
    for (let i = 0; i < n; i++) { sim.feed('gr'); E.waitFor(() => !E.st().robot.throat, 2); E.wait(0.15); }
    sim.place(cx, cy, h + herr);
    E.wait(0.3);
    const counted = E.st().status.hopper, d0 = E.st().robot.dist;
    const from = E.logs().length, t0 = E.t();
    E.press('R3'); E.wait(0.04);
    if (steps) E.tap('DOWN', 0.06);
    let reach = null, dReach = [], minD = 1e9, prev = E.st().status.approachPhase, done = false;
    const end = E.t() + 16;
    while (E.t() < end) {
      E.tick();
      const s = E.st(), ph = s.status.approachPhase;
      if (ph === 1 || ph === 2) minD = Math.min(minD, s.robot.dist);
      if (ph === 3 && prev !== 3) { dReach.push(s.robot.dist); if (reach === null) reach = E.t() - t0; }
      prev = ph;
      if (E.logged('approach: done', from).length || E.logged('approach: release timeout', from).length) { done = true; break; }
      if (ph === 0 && E.logged('approach:', from).some(l => !/started/.test(l))) break;
    }
    E.release('R3'); E.wait(0.2);
    const landed = E.st().mountains[m], want = steps ? [1, 1, 1] : [0, 0, n];
    const correct = want.reduce((a, w, i) => a + Math.min(w, landed[i]), 0);
    out.push({ m, side, d, sideOff, herr, steps, n, counted, d0, reach, dReach, minD: minD === 1e9 ? null : minD,
      time: E.t() - t0, done, landed, correct, log: E.logged('approach', from).map(l => l.replace(/^[\d.]+ /, '')) });
    E.stick(0, 0, 0);
    // empty anything left (a ball that did not leave) so the next trial starts the same
    if (E.st().robot.hopper.length) { E.holdUntil('R2', () => E.st().robot.hopper.length === 0, 4); }
  }
  E.note('BENCH ' + JSON.stringify(out));
};
