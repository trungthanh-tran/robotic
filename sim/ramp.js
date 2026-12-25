// ===== elevated outlet ramp: page model (not robot code) =====
// Side view across the mountain's edge. x = mm ahead of the robot's front face, y = mm above the floor.
// The chute is a straight ramp that ends in a lip `over` mm ahead of the front face, `lipH` mm up, sloping
// down towards the lip at `slope` degrees; a released ball starts at rest `drop` mm (vertical) above the
// lip, rolls down (hollow plastic ball: v = sqrt(2 g h / (1 + 2/3))) and flies from the lip.
// Mountain cut from its edge (depth mm -> top of that tier): Slot 1 groove (15 mm), the 50 mm decorative
// tier, Slot 2 (95), Slot 3 (130), summit (160, rules V4). Depths measured on the organiser's 3D model
// (Onshape: the model of 2026-12-15 had square mountains; the version of 2026-12-17 has rounded, irregular ones, and the
// top view of its tiers gives the same depths from the base edge: Slot 1 groove 16-23, walls at ~55, ~80-95, ~130-139).
// The real mountains are rounded and a little irregular, so these are averages. A ball rests on the tier it first touches (a riser
// it hits stops it on the tier below). A ball on the decorative tier stays there (slot DECOR): rules V4 give
// a green there 0 points and an orange there -3. The summit rolls it down to Slot 3 (assumption).
const RampModel = (() => {
  let BALL_R = 20;                                                   // mm (setBallR: the field settings' ball size)
  const G = 9810, ROLL = 1 + 2 / 3;                                  // mm/s^2, hollow sphere
  const DECOR = 4;                                                   // slot code for the decorative tier
  const TIERS = [                                                    // [from depth, to depth, height, slot]
    [0, 53, 15, 1], [53, 83, 50, DECOR], [83, 133, 95, 2], [133, 180, 130, 3], [180, 230, 160, 3],
  ];                                                                 // summit: a 50 mm collar round the flag hole
  const DEFAULT = { lipH: 175, over: 140, slope: 20, drop: 30 };
  const LIMITS = { lipH: [100, 300], over: [40, 200], slope: [5, 45], drop: [10, 120] };
  const ROBOT_L = 280, ROBOT_MAX = 500, ROBOT_H_MAX = 850, CHUTE_T = 6;   // body length (sim), length limit in play, height limit (rules V4), chute floor thickness
  function heightAt(depth) {                                         // mountain top at this depth (0 outside)
    for (const t of TIERS) if (depth >= t[0] && depth < t[1]) return t[2];
    return 0;
  }
  function tierAt(depth) { return TIERS.find(t => depth >= t[0] && depth < t[1]) || null; }
  function exitSpeed(d) { return Math.sqrt(2 * G * d.drop / ROLL); }   // mm/s at the lip
  // Ball path for a robot whose front face is `dist` mm from the mountain wall (dist = Infinity: open floor).
  // Returns { x (landing, mm ahead of the front face), depth, slot (1..3, DECOR, 0 = floor), path [[x, y]...] }.
  // cosA: the robot faces the wall askew (1 = square): depth into the mountain = (x - dist) * cosA.
  // r: this ball's radius (default BALL_R; orange and green balls may differ).
  function land(d, dist, cosA = 1, r) {
    const br = r === undefined ? BALL_R : r;
    const a = d.slope * Math.PI / 180, v = exitSpeed(d);
    let x = d.over, y = d.lipH + br, vx = v * Math.cos(a), vy = -v * Math.sin(a);
    const path = [[x, y]], dt = 0.0002;
    for (let i = 0; i < 20000; i++) {
      const nx = x + vx * dt, ny = y + vy * dt - G * dt * dt / 2;
      vy -= G * dt;
      const front = heightAt((nx + br - dist) * cosA);           // riser ahead of the ball
      if (front > ny + 2) { const t = tierAt((x - dist) * cosA); return done(x, y, t); }   // hits a riser: rests on the tier below
      const under = heightAt((nx - dist) * cosA);
      if (ny - br <= under) { const t = tierAt((nx - dist) * cosA); return done(nx, under + br, t); }
      x = nx; y = ny;
      if (i % 25 === 0) path.push([x, y]);
    }
    return done(x, y, null);
    function done(px, py, t) { path.push([px, py]); return { x: px, depth: (px - dist) * cosA, slot: t ? t[3] : 0, path }; }
  }
  // Closest the robot can stand: the chute's underside must clear the mountain (the robot body itself stops at 10 mm).
  function minDist(d) {
    const tan = Math.tan(d.slope * Math.PI / 180);
    for (let dist = 10; dist < 400; dist++) {
      let ok = true;
      for (let x = Math.max(0, dist); x <= d.over && ok; x += 2) if (d.lipH + (d.over - x) * tan - CHUTE_T <= heightAt(x - dist)) ok = false;
      if (ok) return dist;
    }
    return 400;
  }
  // Slot by robot distance from the wall, 0..maxDist mm (1 mm steps): contiguous ranges per slot
  // (out[DECOR]: where it lands on the decorative tier, which scores nothing).
  function ranges(d, maxDist = 260) {
    const lo = minDist(d), out = { 1: null, 2: null, 3: null, [DECOR]: null, minDist: lo };
    for (let dist = lo; dist <= maxDist; dist++) {
      const s = land(d, dist).slot;
      if (!s) continue;
      if (!out[s]) out[s] = [dist, dist]; else out[s][1] = dist;
    }
    return out;
  }
  // Release distances to put in config.h: the middle of each slot's range (rounded).
  function suggest(d) {
    const r = ranges(d), mid = s => r[s] ? Math.round((r[s][0] + r[s][1]) / 2) : null;
    return { APPROACH_TARGET_MM: mid(3), APPROACH_SLOT2_MM: mid(2), APPROACH_SLOT1_MM: mid(1), ranges: r };
  }
  function size(d) {
    const gateX = d.over - d.drop / Math.tan(d.slope * Math.PI / 180);   // where the chute starts (may be inside the body)
    return { length: ROBOT_L + d.over, lengthOk: ROBOT_L + d.over <= ROBOT_MAX, gateH: d.lipH + d.drop, gateX,
             heightOk: d.lipH + d.drop + 2 * BALL_R <= ROBOT_H_MAX };
  }
  function clamp(d) {                                               // a design with every number inside LIMITS
    const o = {};
    for (const k of Object.keys(DEFAULT)) { const v = +d[k]; o[k] = isFinite(v) ? Math.max(LIMITS[k][0], Math.min(LIMITS[k][1], v)) : DEFAULT[k]; }
    return o;
  }
  function setBallR(r) { BALL_R = r; }
  // The chute tilted by `deg` (+ = steeper, lip lower and nearer) about the ball's start point (HAS_CHUTE_TILT: the
  // gate servo turns it through a link). Same rolling length, so a steeper chute also drops the ball from higher.
  function tilt(d, deg) {
    if (!deg) return d;
    const s = d.slope * Math.PI / 180, L = d.drop / Math.sin(s), px = d.over - L * Math.cos(s), py = d.lipH + d.drop;
    const a = Math.max(2, Math.min(80, d.slope + deg)) * Math.PI / 180;
    return { lipH: py - L * Math.sin(a), over: px + L * Math.cos(a), slope: a * 180 / Math.PI, drop: L * Math.sin(a) };
  }
  return { clamp, tilt, get BALL_R() { return BALL_R; }, setBallR, DECOR, TIERS, DEFAULT, LIMITS, ROBOT_L, ROBOT_MAX, ROBOT_H_MAX, heightAt, exitSpeed, land, minDist, ranges, suggest, size };
})();
if (typeof module !== 'undefined') module.exports = RampModel;
