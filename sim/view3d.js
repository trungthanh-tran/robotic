// 3D view (page only): the simulator's field view, a three.js scene drawn from the simulation state (the flat
// top view of the page is kept only for browsers without WebGL).
// Display only: the physics, the robot program and the tests never read it. The ball physics stays flat
// (balls roll on the floor); heights come from the rules and the 3D field model (mountain tiers 15/50/95/130/160,
// bars ~655 mm, walls ~300 mm). three.js (sim/vendor/three.min.js, r149, MIT) is embedded as text and only
// run when the page starts (V3.show); the headless tuner (sim/test/tune, Node) never loads it.
// Field (x, y) mm maps to three.js (x, height, y).
const V3 = (() => {
  const BAR_Y = 655, WALL_H = 300, POST_H = 690, MAST_H = 700;
  const BALL_MAX = 450;                                   // balls drawn per colour (field settings: at most 400 of each)
  const TIER_COL = ['#c99c63', '#d6ad78', '#c4955c', '#dcb886', '#b98a55'];   // wood, as the 3D model (light / dark: the steps show)
  // t: fixed target (null: on the robot, turning with it; dAz: angle from behind it, ahead: look this far in front)
  const PRESETS = {                                       // in the order of the buttons (V steps through them); az: around the target, 0 = from the driver side; el: up
    drive: { az: 0, el: 0.36, dist: 1700, t: null, ahead: 650 },        // behind the robot, low, looking ahead: driving
    follow: { az: 0, el: 0.55, dist: 1250, t: null },
    side: { az: 0, el: 0.22, dist: 1000, t: null, dAz: Math.PI / 2 },   // beside the robot, low: watch a release fly
    overview: { az: 0, el: 0.85, dist: 3800, t: [1200, 0, 1250] },
    top: { az: 0, el: 1.53, dist: 3700, t: [1200, 0, 1200] },
    bar: { az: Math.PI / 4, el: 0.32, dist: 1700, t: [430, 450, 430] },
  };
  const v = { on: false, state: 'off', mode: 'overview', frames: 0 };
  // three.js calls Math.random for every object it makes (ids). The simulation's own random numbers (ball dispenser;
  // seeded by the e2e runner) must not depend on drawing, so 3D work runs with its own generator.
  let seed3 = 0x9e3779b9;
  const rand3 = () => { seed3 = (seed3 * 1664525 + 1013904223) >>> 0; return seed3 / 4294967296; };
  function own(fn) { const r = Math.random; Math.random = rand3; try { return fn(); } finally { Math.random = r; } }
  let T, ren, scene, cam, cvs, robot = {}, balls = {}, flags = [], floorFlag, barMarks = [], rampKey = '', trails = [];
  const orb = { az: 0, el: 0.85, dist: 3800, t: [1200, 0, 1250], dAz: 0 };

  function loadThree() {
    if (window.THREE) return true;
    const src = document.getElementById('three-src');
    if (!src) return false;
    const s = document.createElement('script');
    s.textContent = src.textContent;
    document.head.appendChild(s);
    return !!window.THREE;
  }
  const mat = (c, o) => new T.MeshLambertMaterial(Object.assign({ color: c }, o || {}));
  function box(w, h, d, c, x, y, z, parent) {
    const m = new T.Mesh(new T.BoxGeometry(w, h, d), typeof c === 'string' ? mat(c) : c);
    m.position.set(x, y, z); m.castShadow = m.receiveShadow = true; (parent || scene).add(m); return m;
  }
  // a cylinder between two points (three.js cylinders run along +y)
  function rod(a, b, r, c, parent) {
    const A = new T.Vector3(...a), B = new T.Vector3(...b), d = B.clone().sub(A);
    const m = new T.Mesh(new T.CylinderGeometry(r, r, d.length(), 16), typeof c === 'string' ? mat(c) : c);
    m.position.copy(A).add(B).multiplyScalar(0.5);
    m.quaternion.setFromUnitVectors(new T.Vector3(0, 1, 0), d.normalize());
    m.castShadow = true; (parent || scene).add(m); return m;
  }
  function flagTexture() {
    const c = document.createElement('canvas'); c.width = 180; c.height = 120;
    const g = c.getContext('2d');
    g.fillStyle = '#da251d'; g.fillRect(0, 0, 180, 120);
    g.fillStyle = '#ffde00'; g.beginPath();
    for (let i = 0; i < 10; i++) { const a = -Math.PI / 2 + i * Math.PI / 5, rr = i % 2 ? 14 : 36; g.lineTo(90 + Math.cos(a) * rr, 60 + Math.sin(a) * rr); }
    g.fill();
    return new T.CanvasTexture(c);
  }
  // floor markings: the same zones as the top view, painted once into a texture
  function floorTexture() {
    const N = 2048, c = document.createElement('canvas'); c.width = c.height = N;
    const g = c.getContext('2d'), k = N / F;
    g.setTransform(k, 0, 0, k, 0, 0);
    g.fillStyle = '#6c6e75'; g.fillRect(0, 0, F, F);
    { const z = TAPED[0]; g.fillStyle = '#4f8f3a'; g.fillRect(z.x, z.y, z.w, z.h); }   // the green mat round the mountains (3D model)
    g.fillStyle = 'rgba(229,57,53,0.28)'; g.fillRect(START.red.x, START.red.y, START.red.w, START.red.h);
    g.fillStyle = 'rgba(59,123,255,0.28)'; g.fillRect(START.blue.x, START.blue.y, START.blue.w, START.blue.h);
    g.strokeStyle = '#5f6168'; g.lineWidth = 3;
    for (let i = 600; i < F; i += 600) { g.beginPath(); g.moveTo(i, 0); g.lineTo(i, F); g.moveTo(0, i); g.lineTo(F, i); g.stroke(); }
    FIRE.forEach(z => { g.fillStyle = '#2a1db0'; g.fillRect(z.x, z.y, z.w, z.h); });
    g.lineWidth = 14;
    const rect = (z, col) => { g.strokeStyle = col; g.strokeRect(z.x + 7, z.y + 7, z.w - 14, z.h - 14); };
    LADDER.forEach(z => rect(z, '#f6b81a'));
    rect(TAPED[0], '#3f7a2e');
    rect(START.red, '#e53935'); rect(START.blue, '#3b7bff');
    g.lineWidth = 24; rect(LOAD.red, '#c9cbd2'); rect(LOAD.blue, '#c9cbd2');
    const t = new T.CanvasTexture(c); t.anisotropy = 4; return t;
  }

  function build() {
    scene = new T.Scene();
    scene.background = new T.Color('#0b1238');
    scene.add(new T.HemisphereLight(0xffffff, 0x404660, 0.75));
    const sun = new T.DirectionalLight(0xffffff, 0.7);
    sun.position.set(1700, 4200, 3000); sun.target.position.set(1200, 0, 1200);
    sun.castShadow = true; sun.shadow.mapSize.set(2048, 2048); sun.shadow.bias = -0.0006; sun.shadow.normalBias = 2;
    Object.assign(sun.shadow.camera, { left: -2100, right: 2100, top: 2100, bottom: -2100, near: 1000, far: 9000 });
    scene.add(sun, sun.target);
    // floor, surround, walls
    const around = new T.Mesh(new T.PlaneGeometry(9000, 9000), mat('#1a2150'));
    around.rotation.x = -Math.PI / 2; around.position.set(1200, -2, 1200); scene.add(around);
    const floor = new T.Mesh(new T.PlaneGeometry(F, F), new T.MeshLambertMaterial({ map: floorTexture() }));
    floor.rotation.x = -Math.PI / 2; floor.position.set(F / 2, 0, F / 2); floor.receiveShadow = true; scene.add(floor);
    const wall = mat('#d9dde8', { transparent: true, opacity: 0.35, depthWrite: false });   // see-through: the robot stays visible behind it
    box(F + 40, WALL_H, 20, wall, F / 2, WALL_H / 2, -10); box(F + 40, WALL_H, 20, wall, F / 2, WALL_H / 2, F + 10);
    box(20, WALL_H, F, wall, -10, WALL_H / 2, F / 2); box(20, WALL_H, F, wall, F + 10, WALL_H / 2, F / 2);
    // dispenser: an orange stand (~490 mm) outside the far wall with a clear ball box on it (3D model: y -289..-28, ~755 mm tall)
    box(DISP.w + 30, 490, 261, '#c8700a', DISP.x + DISP.w / 2, 245, -158);
    box(DISP.w, 265, 240, mat('#bcd4e6', { transparent: true, opacity: 0.35, depthWrite: false }), DISP.x + DISP.w / 2, 490 + 132, -158);
    box(DISP.w, 18, 40, '#b5b9c4', DISP.x + DISP.w / 2, WALL_H + 9, 0);
    // mountains: one block per tier, each from the floor to its height, cut to the mountain's base edge moved in by
    // the tier's depth (MTN_R, sim/ramp.js TIERS); the summit is a collar round the flag hole
    MTN.forEach(m => {
      RampModel.TIERS.forEach(([d0, , h], i) => {
        if (i === RampModel.TIERS.length - 1) {
          const c = new T.Mesh(new T.CylinderGeometry(32, 34, h, 32), mat(TIER_COL[i]));
          c.position.set(m.x, h / 2, m.y); c.castShadow = c.receiveShadow = true; scene.add(c);
          const hole = new T.Mesh(new T.CircleGeometry(22.5, 24), mat('#1b3a1d'));
          hole.rotation.x = -Math.PI / 2; hole.position.set(m.x, h + 0.5, m.y); scene.add(hole);
          return;
        }
        const sh = new T.Shape(); (d0 ? mtnRing(m, d0).pts : m.P).forEach(([x, y], k) => k ? sh.lineTo(x, y) : sh.moveTo(x, y));
        const t = new T.Mesh(new T.ExtrudeGeometry(sh, { depth: h, bevelEnabled: false, curveSegments: 1 }), mat(TIER_COL[i]));
        t.rotation.x = Math.PI / 2; t.position.y = h; t.castShadow = t.receiveShadow = true; scene.add(t);
      });
      const g = new T.Group(); g.position.set(m.x, 160, m.y); g.visible = false;   // the planted flag, on the summit
      rod([0, 0, 0], [0, 220, 0], 3, '#eeeeee', g);
      const f = new T.Mesh(new T.PlaneGeometry(90, 60), new T.MeshLambertMaterial({ map: flagTexture(), side: T.DoubleSide }));
      f.position.set(45, 190, 0); g.add(f); scene.add(g); flags.push(g);
    });
    floorFlag = new T.Mesh(new T.PlaneGeometry(72, 48), new T.MeshLambertMaterial({ map: flagTexture(), side: T.DoubleSide }));
    floorFlag.rotation.x = -Math.PI / 2; floorFlag.visible = false; scene.add(floorFlag);
    // bars: posts at both clamps, the bar at ~655 mm, the Land/Water tape at TAPE
    BARS.forEach(B => {
      const at = s => [B.a[0] + B.u[0] * s, BAR_Y, B.a[1] + B.u[1] * s];
      rod([B.a[0], 0, B.a[1]], [B.a[0], POST_H, B.a[1]], 16, '#9aa0ad'); rod([B.b[0], 0, B.b[1]], [B.b[0], POST_H, B.b[1]], 16, '#9aa0ad');
      rod(at(0), at(B.L), 10, '#e9ecf3');
      rod(at(TAPE - 20), at(TAPE + 20), 12, B.c === 'red' ? '#e53935' : '#3b7bff');
      const mk = rod(at(BAR_MARK_S - 10), at(BAR_MARK_S + 10), 12, '#ffffff'); mk.visible = false; barMarks.push(mk);
    });
    buildRobot();
    const sph = new T.SphereGeometry(1, 16, 12);           // unit sphere, scaled to the ball size per instance
    ['or', 'gr'].forEach(c => {
      const im = new T.InstancedMesh(sph, mat(c === 'or' ? '#ff7a1a' : '#3cc24f'), BALL_MAX);
      im.castShadow = true; im.frustumCulled = false; scene.add(im); balls[c] = im;
    });
    for (let i = 0; i < 8; i++) {                         // trail lines for chute releases (drawTrails)
      const g = new T.BufferGeometry(); g.setAttribute('position', new T.BufferAttribute(new Float32Array(3 * 400), 3));
      const l = new T.Line(g, new T.LineBasicMaterial({ transparent: true, depthWrite: false })); l.frustumCulled = false; l.visible = false;
      scene.add(l); trails.push(l);
    }
    cam = new T.PerspectiveCamera(45, 1, 20, 30000);
  }

  // the robot, local frame: front at -z, as in the top view (front at -y); 280 mm square
  function buildRobot() {
    const g = new T.Group(); scene.add(g); robot.g = g;
    // underside designs (Cài đặt trận, docs/layout.md section 6): one group per design, the one in use shown. Square:
    // the old body, wheels at the corners. Others: the body cut to the footprint (baseShape), a low skirt (5-35 mm above
    // the floor) all round, a free roller in each cut corner, the wheels moved in to stay inside the skirt.
    robot.bases = {}; robot.wheelAt = {};                                         // wheel centres per design (mecanum rollers, buildParts)
    const wheel = (x, z, grp) => { (robot.wheelAt[grp.userData.kind] = robot.wheelAt[grp.userData.kind] || []).push([x, z]); const w = new T.Mesh(new T.CylinderGeometry(40, 40, 30, 20), mat('#22252c'));
      w.rotation.z = Math.PI / 2; w.position.set(x, 40, z); w.castShadow = true; grp.add(w); };
    const outline = (P, k) => { const sh = new T.Path(); P.forEach(([x, z], i) => { const m = (RH - k) / RH; i ? sh.lineTo(x * m, z * m) : sh.moveTo(x * m, z * m); }); return sh; };
    for (const kind of Object.keys(BASE_DESIGNS)) {
      const grp = new T.Group(); g.add(grp); grp.visible = false; grp.userData.kind = kind;
      const d = BASE_DESIGNS[kind], P = baseShape(kind);
      if (kind === 'square') {
        [[-1, -1], [1, -1], [-1, 1], [1, 1]].forEach(([sx, sz]) => wheel(sx * (RH - 15), sz * (RH - 50), grp));
        robot.bases[kind] = { g: grp, body: box(RH * 2, 90, RH * 2, '#e53935', 0, 90, 0, grp) };
        continue;
      }
      // the wheel's outer corner (x + 15, z + 40) must stay 8 mm inside the footprint: move the wheel in by ins
      const inside = (x, z) => d.round ? Math.hypot(x, z) <= RH - 8 : (x <= RH - 8 && z <= RH - 8 && x + z <= 2 * RH - d.cut - 8 * Math.SQRT2);
      let ins = 0; while (!inside(RH - ins, RH - 10 - ins) && ins < 80) ins++;
      [[-1, -1], [1, -1], [-1, 1], [1, 1]].forEach(([sx, sz]) => wheel(sx * (RH - 15 - ins), sz * (RH - 50 - ins), grp));
      const sh = new T.Shape(); P.forEach(([x, z], i) => i ? sh.lineTo(x, z) : sh.moveTo(x, z));
      const body = new T.Mesh(new T.ExtrudeGeometry(sh, { depth: 90, bevelEnabled: false }), new T.MeshLambertMaterial({ color: '#e53935' }));
      body.rotation.x = Math.PI / 2; body.position.y = 135; body.castShadow = true; grp.add(body);
      const ring = new T.Shape(); P.forEach(([x, z], i) => i ? ring.lineTo(x, z) : ring.moveTo(x, z));
      ring.holes.push(outline(P, 3));
      const skirt = new T.Mesh(new T.ExtrudeGeometry(ring, { depth: 30, bevelEnabled: false }), mat('#3a3f4b'));
      skirt.rotation.x = Math.PI / 2; skirt.position.y = 35; grp.add(skirt);
      if (d.cut) { const k = (2 * RH - d.cut) / 2 - 6;                          // roller in the middle of each cut, standing 2 mm proud
        [[1, 1], [1, -1], [-1, 1], [-1, -1]].forEach(([sx, sz]) => rod([sx * k, 5, sz * k], [sx * k, 38, sz * k], 13, '#f6b81a', grp)); }
      robot.bases[kind] = { g: grp, body };
    }
    robot.body = robot.bases[BASE_KIND].body;                                    // the drag-and-drop glow uses the shape shown
    box(RH * 2 - 44, 6, RH * 2 - 44, '#23262f', 0, 138, 0, g);
    robot.hopper = box(220, 80, 210, new T.MeshLambertMaterial({ color: '#b7c3e0', transparent: true, opacity: 0.28 }), 0, 180, 15, g);
    robot.roller = rod([-70, 30, -RH - 8], [70, 30, -RH - 8], 24, '#555a66', g);
    rod([0, 140, 30], [0, MAST_H, 30], 12, '#9aa0ad', g);                       // climb column
    box(24, 14, 90, '#d7dbe6', 0, MAST_H + 4, 0, g);                            // hook, over the bar
    box(24, 60, 14, '#d7dbe6', 0, MAST_H - 26, -38, g);
    robot.armPivot = new T.Group(); robot.armPivot.position.set(0, 150, -60); g.add(robot.armPivot);
    rod([0, 0, 0], [0, 300, 0], 8, '#d7dbe6', robot.armPivot);
    robot.flag = new T.Mesh(new T.PlaneGeometry(72, 48), new T.MeshLambertMaterial({ map: flagTexture(), side: T.DoubleSide }));
    robot.flag.position.set(0, 300, 0); robot.flag.rotation.y = Math.PI / 2; robot.armPivot.add(robot.flag);
    buildParts(g);
    buildChute();
  }
  // The optional parts (cfg.HAS_*), where docs/layout.md and docs/sensors.md mount them; each shows while the running
  // program has its flag on (fitting one in the parts list, or by dragging it onto the robot, makes it appear).
  // Modules are drawn about 1.5 x real size so they can be seen. Local frame: front -z, right +x, up +y.
  const PCB = { blue: '#1d4fbf', purple: '#6a2bb0', green: '#1f7a3a', black: '#16181d' };
  function buildParts(g) {
    robot.parts = {};
    const part = (flag, build) => { const p = new T.Group(); p.visible = false; build(p); g.add(p); robot.parts[flag] = p; };
    const lens = (p, x, y, z) => { const m = new T.Mesh(new T.SphereGeometry(4, 10, 8), mat('#111111', { emissive: '#3a0010' })); m.position.set(x, y, z); p.add(m); };
    // colour sensor TCS34725: over the top throat, where the lift meets the raised hopper, in a black hood;
    // built for a gate 205 mm up, moved with the chute (buildChute)
    part('HAS_COLOUR_SENSOR', p => {
      box(30, 6, 30, PCB.blue, 0, 270, -RH + 40, p);
      rod([0, 267, -RH + 40], [0, 252, -RH + 40], 9, PCB.black, p);
      const led = new T.Mesh(new T.SphereGeometry(3, 8, 6), mat('#ffffff', { emissive: '#ffffff' })); led.position.set(8, 267, -RH + 32); p.add(led);
    });
    // mecanum wheels (HAS_MECANUM): rollers across the tread at 45 deg, in an X seen from above. Off: plain rubber tyres
    part('HAS_MECANUM', p => {
      robot.mecanum = {};
      for (const kind in robot.wheelAt) {
        const sub = new T.Group(); p.add(sub); robot.mecanum[kind] = sub;
        for (const [x, z] of robot.wheelAt[kind]) {
          const s = Math.sign(x) * Math.sign(z);                                  // X pattern: front-left and rear-right parallel
          for (let i = 0; i < 8; i++) {
            const a = i * Math.PI / 4, y = 40 + 41 * Math.cos(a), zz = z + 41 * Math.sin(a), ty = -Math.sin(a) * 11 * s, tz = Math.cos(a) * 11 * s;
            rod([x - 13, y - ty, zz - tz], [x + 13, y + ty, zz + tz], 3.5, '#b8bdc8', sub);
          }
        }
      }
    });
    // hook switch: in the bottom of the hook (closes when the bar sits in it)
    part('HAS_HOOK_SWITCH', p => { box(18, 10, 22, PCB.black, 0, MAST_H - 6, -22, p); box(4, 8, 12, '#e53935', 0, MAST_H + 2, -22, p); });
    // hopper mouth beam: emitter and receiver either side of the hopper mouth, a faint red beam between
    part('HAS_HOPPER_BEAM', p => {
      box(10, 24, 10, PCB.black, -112, 200, -80, p); box(10, 24, 10, PCB.black, 112, 200, -80, p);
      rod([-106, 204, -80], [106, 204, -80], 1.5, new T.MeshBasicMaterial({ color: '#ff3030', transparent: true, opacity: 0.6 }), p);
    });
    // front distance sensors VL53L0X: on the front face, same height, 120 mm apart: first on the left, second on the right
    const tof = (x, p) => { box(26, 20, 5, PCB.purple, x, 115, -RH - 3, p); lens(p, x - 5, 115, -RH - 6); lens(p, x + 5, 115, -RH - 6); };
    part('HAS_DISTANCE', p => tof(-60, p));
    part('HAS_DISTANCE2', p => tof(60, p));
    // line sensors TCRT5000: under the two front corners, ~200 mm apart, ~10 mm above the floor, looking down
    part('HAS_LINE_SENSORS', p => { [-100, 100].forEach(x => { box(16, 5, 34, PCB.blue, x, 14, -RH + 40, p); lens(p, x, 10, -RH + 30); }); });
    // IMU MPU6050: flat, near the middle of the body, away from motors
    part('HAS_IMU', p => { box(24, 4, 20, PCB.blue, 60, 143, 40, p); box(6, 2, 6, PCB.black, 60, 146, 40, p); });
    // lift limit switch: top of the climb column, the hook assembly presses it at the top stop
    part('HAS_LIFT_LIMIT', p => { box(20, 14, 12, PCB.black, 0, MAST_H - 40, 48, p); box(3, 3, 22, '#c0c4cc', 0, MAST_H - 30, 40, p); });
    // bar-end switch: a lever ahead of the traverse wheel, on the hook assembly
    part('HAS_TRAVERSE_END', p => { box(14, 12, 18, PCB.black, 16, MAST_H + 4, 34, p); box(3, 3, 40, '#c0c4cc', 16, MAST_H + 12, 56, p); });
    // power monitor INA219: near the power switch at the back, on the battery's + wire
    part('HAS_POWER_MONITOR', p => { box(28, 4, 22, PCB.purple, -90, 143, RH - 34, p); rod([-104, 146, RH - 34], [-130, 146, RH - 10], 3, '#d32f2f', p); });
    // bar-mark sensor: on the hook assembly, looking at the bar
    part('HAS_BAR_MARK', p => { box(16, 5, 30, PCB.blue, 0, MAST_H + 15, 12, p); lens(p, 0, MAST_H + 12, 4); });
    // battery divider (Mega): a small board by the battery lead at the back
    part('HAS_BATTERY_SENSE', p => box(18, 4, 12, PCB.green, 100, 143, RH - 30, p));
    // chute tilt link (HAS_CHUTE_TILT): a rod from the gate servo's horn up to the underside of the chute
    part('HAS_CHUTE_TILT', p => { box(22, 12, 20, PCB.black, 0, 150, -RH + 60, p); rod([0, 156, -RH + 52], [0, 188, -RH - 30], 4, '#c0c4cc', p); });
    // status screen OLED: top, back, facing the driver; shows the robot's own screen
    part('HAS_DISPLAY', p => {
      const c = document.createElement('canvas'); c.width = 256; c.height = 128;
      robot.oled = { c, tex: new T.CanvasTexture(c), text: '' };
      const scr = new T.Group(); scr.position.set(0, 168, RH - 20); scr.rotation.x = -0.6; p.add(scr);
      box(84, 48, 6, PCB.black, 0, 0, 0, scr);
      const face = new T.Mesh(new T.PlaneGeometry(76, 38), new T.MeshBasicMaterial({ map: robot.oled.tex }));
      face.position.set(0, 0, 3.2); scr.add(face);
      rod([0, 140, RH - 24], [0, 152, RH - 20], 4, '#555a66', p);
    });
  }
  function drawOled() {
    const o = robot.oled, text = oled.join('\n');
    if (!o || o.text === text) return;
    o.text = text;
    const g = o.c.getContext('2d');
    g.fillStyle = '#000'; g.fillRect(0, 0, 256, 128);
    g.fillStyle = '#7fd7ff'; g.font = '20px ui-monospace,Consolas,monospace'; g.textBaseline = 'top';
    oled.forEach((l, i) => g.fillText(l.slice(0, 21), 4, 6 + i * 30));
    o.tex.needsUpdate = true;
  }
  // elevated chute (sim/ramp.js design on the "Máng nhả" tab): from the raised hopper's gate down to the lip;
  // and the ball lift (docs/layout.md section 5): a belt from the roller at the mouth up to the throat at the
  // gate, two side rails, leaning back a little; the colour sensor sits over the throat
  // The chute follows its tilt (HAS_CHUTE_TILT: rampNow() is the design turned by the gate servo's link), so it is
  // rebuilt whenever the design or the tilt changes; old meshes are freed.
  const free = o => { robot.g.remove(o); o.traverse(m => { if (m.geometry) m.geometry.dispose(); if (m.material && m.material.dispose) m.material.dispose(); }); };
  function buildChute() {
    if (robot.chute) free(robot.chute);
    if (robot.lift) free(robot.lift);
    const D = rampNow().d, lip = D.lipH, top = D.lipH + D.drop, z0 = -RH + 40, z1 = -RH - D.over;
    robot.chute = rod([0, top, z0], [0, lip, z1], 30, new T.MeshLambertMaterial({ color: '#7d869c' }), robot.g);
    robot.chute.scale.set(1, 1, 0.25);
    const lift = new T.Group(); robot.g.add(lift); robot.lift = lift;
    robot.liftPath = { y0: BR + 2, z0: -RH + 8, y1: top + BR, z1: z0 };       // ball centre: mouth -> throat
    const P = robot.liftPath, back = 24;                                       // the belt runs behind the balls
    [-26, 26].forEach(x => rod([x, 8, P.z0], [x, P.y1 + 26, P.z1], 5, '#9aa0ad', lift));
    robot.belt = rod([0, P.y0, P.z0 + back], [0, P.y1, P.z1 + back], 30, new T.MeshLambertMaterial({ color: '#2b2f38' }), lift);
    robot.belt.scale.set(1, 1, 0.2);
    rod([-30, P.y1 + 26, P.z1 + back], [30, P.y1 + 26, P.z1 + back], 14, '#555a66', lift);   // top pulley
    if (robot.parts) robot.parts.HAS_COLOUR_SENSOR.position.y = top - 205;
    rampKey = rampNow().key;
  }

  // Chute releases, played back in 3D. The page settles a release at once (outlet(): the ball is on its tier or
  // the floor straight away, so scoring and the tests do not wait for it); the 3D view replays it: the ball rolls
  // down the chute from the gate, flies the path sim/ramp.js computed (RampModel.land: same chute design, same
  // distance and angle to the mountain), then rolls to its place on the tier ring (or joins the floor ball).
  // The ball at its place stays hidden until the replay gets there. Sim time, so pausing freezes it.
  const FLY_STEP = 0.005;          // s between the points of RampModel.land's path (25 steps of 0.2 ms)
  const SETTLE_S = 0.3;            // landing point -> its place on the ring
  const TRAIL_S = 0.6;             // the trail stays this long after the ball lands
  const flights = [];
  let flightsTotal = 0, flyingNow = 0;
  // res: RampModel.land result; target: { m, k, i } (mountain index, 0..2 slot / 3 decorative tier, place on
  // its ring) or { b } (the floor ball it becomes)
  v.flight = (res, col, target) => {
    const r = S.r, h = r.h + (r.swing || 0), f = [Math.sin(h), -Math.cos(h)], up = Math.max(0, r.lift - LIFT_OFF);
    const at = (fx, y) => [r.x + f[0] * (RH + fx), y + up, r.y + f[1] * (RH + fx)];
    const D = rampNow().d, rc = ballR(col), top = [-40, D.lipH + D.drop + rc], lip = [D.over, D.lipH + rc];   // the chute as tilted now
    const rollS = 2 * Math.hypot(lip[0] - top[0], top[1] - lip[1]) / Math.max(100, RampModel.exitSpeed(D));   // from rest to exit speed
    const pts = [];
    for (let i = 0; i <= 12; i++) { const u = (i / 12) ** 2; pts.push(at(top[0] + (lip[0] - top[0]) * u, top[1] + (lip[1] - top[1]) * u)); }
    const air = res.path.map(([x, y]) => at(x, y));
    flights.push({ t0: S.clockMs / 1000, col, target, rollS, airS: Math.max(FLY_STEP, (air.length - 1) * FLY_STEP), roll: pts, air, trail: null });
    flightsTotal++;
    while (flights.length > 24) flights.shift();
  };
  const ringH = slot => RampModel.TIERS.find(t => t[3] === slot)[2];
  function ringPos(mi, k, i) {                          // k 0..2: Slot 1..3, 3: decorative tier; each ball its own size
    const m = MTN[mi], list = k === 3 ? m.decor : m.slots[k], h = ringH(k === 3 ? RampModel.DECOR : k + 1);
    const [x, y] = ringPoint(m, k === 3 ? DECOR_RING_D : SLOT_RING_D[k], ...ringIdx(list, i, k === 3 ? DECOR_LEN : SLOT_LEN[k]));
    return [x, h + ballR(list[i]), y];
  }
  const targetPos = t => t.b ? [t.b.x, ballR(t.b.c), t.b.y] : ringPos(t.m, t.k, t.i);
  const lerp3 = (a, b, u) => [a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, a[2] + (b[2] - a[2]) * u];
  function along(list, u) {                             // point at fraction u (0..1) of a list of evenly timed points
    const x = Math.max(0, Math.min(1, u)) * (list.length - 1), i = Math.min(list.length - 2, Math.floor(x));
    return list.length < 2 ? list[0] : lerp3(list[i], list[i + 1], x - i);
  }
  // where a flight's ball is now, or null once it is in its place
  function flightPos(fl, now) {
    let t = now - fl.t0;
    if (t < 0) return null;
    if (t < fl.rollS) return along(fl.roll, Math.sqrt(t / fl.rollS));   // roll pts are spaced for constant acceleration
    t -= fl.rollS;
    if (t < fl.airS) return along(fl.air, t / fl.airS);
    t -= fl.airS;
    if (t < SETTLE_S) { const u = t / SETTLE_S; return lerp3(fl.air[fl.air.length - 1], targetPos(fl.target), u * u * (3 - 2 * u)); }
    return null;
  }
  const flightEnd = fl => fl.t0 + fl.rollS + fl.airS + SETTLE_S;
  // trails: a thin line along each recent flight, fading out after the landing
  function drawTrails(now) {
    const pool = trails;
    pool.forEach(l => { l.visible = false; });
    let n = 0;
    for (const fl of flights) {
      const left = flightEnd(fl) + TRAIL_S - now;
      if (now < fl.t0 || left <= 0 || n >= pool.length) continue;
      const l = pool[n++], p = fl.roll.concat(fl.air), a = l.geometry.attributes.position;
      const k = Math.min(p.length, a.count);
      for (let i = 0; i < k; i++) a.setXYZ(i, p[i][0], p[i][1], p[i][2]);
      a.needsUpdate = true; l.geometry.setDrawRange(0, k);
      l.material.color.set(fl.col === 'or' ? '#ffb070' : '#9be8a6');
      l.material.opacity = 0.8 * Math.min(1, left / TRAIL_S);
      l.visible = true;
    }
  }

  // where each ball is, as [x, height, y, colour]: the floor, the mountain rings, the hopper, the throat and
  // the balls in flight from the chute
  function ballList() {
    const out = [], r = S.r, th = r.h + (r.swing || 0), cs = Math.cos(th), sn = Math.sin(th), up = Math.max(0, r.lift - LIFT_OFF);
    const local = (lx, ly, h, c) => out.push([r.x + lx * cs - ly * sn, h + up, r.y + lx * sn + ly * cs, c]);
    const now = S.clockMs / 1000, hideFloor = new Set(), hideRing = new Set();
    flyingNow = 0;
    for (const fl of flights) {
      const p = flightPos(fl, now);
      if (!p) continue;
      out.push([p[0], p[1], p[2], fl.col]); flyingNow++;
      if (fl.target.b) hideFloor.add(fl.target.b); else hideRing.add(fl.target.m + ':' + fl.target.k + ':' + fl.target.i);
    }
    for (const b of S.balls) if (!hideFloor.has(b)) out.push([b.x, ballR(b.c), b.y, b.c]);
    MTN.forEach((m, mi) => {
      m.slots.forEach((list, k) => list.forEach((c, i) => { if (!hideRing.has(mi + ':' + k + ':' + i)) out.push(ringPos(mi, k, i).concat(c)); }));
      m.decor.forEach((c, i) => { if (!hideRing.has(mi + ':3:' + i)) out.push(ringPos(mi, 3, i).concat(c)); });
    });
    r.hopper.forEach((c, i) => local(-75 + (i % 4) * 50, -40 + Math.floor(i / 4) * 45 + 20, 165 + ballR(c), c));
    const P = robot.liftPath, L = (fwCfg && fwCfg.BALL_LIFT_MM) || 0;
    if (L) for (const b of r.belt) { const k = Math.min(1, Math.max(0, b.s / L)); local(0, P.z0 + (P.z1 - P.z0) * k, P.y0 + (P.y1 - P.y0) * k, b.c); }
    if (r.throat) { if (L) local(0, P.z1, P.y1, r.throat); else local(0, -RH + 30, 110, r.throat); }
    return out;
  }
  function update() {
    const r = S.r, th = r.h + (r.swing || 0);
    robot.g.position.set(r.x, Math.max(0, r.lift - LIFT_OFF), r.y);
    robot.g.rotation.y = -th;
    robot.roller.material.color.set(r.roller > 0.2 ? '#f6b81a' : (r.roller < -0.2 ? '#ff5252' : '#555a66'));
    robot.chute.material.color.set(r.gate > 35 ? '#b7c3e0' : '#7d869c');
    robot.lift.visible = !!(fwCfg && fwCfg.BALL_LIFT_MM);
    robot.belt.material.color.set(r.roller > 0.2 ? '#5a4a1a' : (r.roller < -0.2 ? '#5a2020' : '#2b2f38'));
    robot.armPivot.rotation.x = (r.armDeg - 90) * Math.PI / 180;
    robot.flag.visible = r.flag === 'robot';
    if (rampNow().key !== rampKey) buildChute();
    for (const k in robot.bases) robot.bases[k].g.visible = k === BASE_KIND;
    if (robot.mecanum) for (const k in robot.mecanum) robot.mecanum[k].visible = k === BASE_KIND;
    robot.body = robot.bases[BASE_KIND].body;
    // chute aim (HAS_CHUTE_TILT): a ring where a ball would land now, in the colour of the slot it would reach
    if (!robot.aimRing) {
      robot.aimRing = new T.Mesh(new T.RingGeometry(BR - 2, BR + 6, 32), new T.MeshBasicMaterial({ color: '#8b93a7', transparent: true, opacity: 0.9, side: T.DoubleSide, depthTest: false }));
      robot.aimRing.rotation.x = -Math.PI / 2; robot.aimRing.renderOrder = 5; robot.g.add(robot.aimRing);
    }
    const ap = aimPreview();
    robot.aimRing.visible = !!ap;
    if (ap) { robot.aimRing.position.set(0, [2, 16, 96, 131, 51][ap.slot] || 2, -RH - ap.x); robot.aimRing.material.color.set(SLOT_COL[ap.slot] || '#8b93a7'); }
    MTN.forEach((m, i) => { flags[i].visible = !!m.flag; });
    floorFlag.visible = !!S.flagFloor;
    if (S.flagFloor) floorFlag.position.set(S.flagFloor.x, 2, S.flagFloor.y);
    barMarks.forEach(b => { b.visible = !!(fwCfg && fwCfg.HAS_BAR_MARK); });
    for (const f in robot.parts) robot.parts[f].visible = !!(fwCfg && fwCfg[f]);   // fitted parts on the robot
    if (robot.parts.HAS_DISPLAY.visible) drawOled();
    const n = { or: 0, gr: 0 }, m4 = new T.Matrix4();
    for (const [x, y, z, c] of ballList()) {
      if (n[c] >= BALL_MAX) continue;
      const rc = ballR(c); m4.makeScale(rc, rc, rc).setPosition(x, y, z); balls[c].setMatrixAt(n[c]++, m4);
    }
    ['or', 'gr'].forEach(c => { balls[c].count = n[c]; balls[c].instanceMatrix.needsUpdate = true; });
    drawTrails(S.clockMs / 1000);
  }
  function placeCamera() {
    let t = orb.t, az = orb.az;
    const p = PRESETS[v.mode];
    if (!p.t) {                                           // drive, follow, side: on the robot
      const r = S.r, ah = p.ahead || 0;
      t = [r.x + Math.sin(r.h) * ah, 200 + Math.max(0, r.lift - LIFT_OFF), r.y - Math.cos(r.h) * ah]; az = -r.h + orb.dAz;
    }
    const ce = Math.cos(orb.el);
    cam.position.set(t[0] + orb.dist * ce * Math.sin(az), t[1] + orb.dist * Math.sin(orb.el), t[2] + orb.dist * ce * Math.cos(az));
    cam.lookAt(t[0], t[1], t[2]);
  }
  function preset(name) {
    const p = PRESETS[name]; if (!p) return;
    v.mode = name; Object.assign(orb, { az: p.az, el: p.el, dist: p.dist, dAz: p.dAz || 0 }); if (p.t) orb.t = p.t.slice();
    document.querySelectorAll('#v3Cams button').forEach(b => b.setAttribute('aria-pressed', b.dataset.cam === name));
  }
  function wire() {
    let drag = null;
    cvs.addEventListener('pointerdown', e => { drag = { x: e.clientX, y: e.clientY }; cvs.setPointerCapture(e.pointerId); });
    cvs.addEventListener('pointermove', e => {
      if (!drag) return;
      const dx = e.clientX - drag.x, dy = e.clientY - drag.y; drag = { x: e.clientX, y: e.clientY };
      if (!PRESETS[v.mode].t) orb.dAz -= dx * 0.006; else orb.az -= dx * 0.006;
      orb.el = Math.max(0.05, Math.min(1.55, orb.el + dy * 0.005));
    });
    ['pointerup', 'pointercancel'].forEach(ev => cvs.addEventListener(ev, () => { drag = null; }));
    cvs.addEventListener('wheel', e => { e.preventDefault(); orb.dist = Math.max(350, Math.min(9000, orb.dist * Math.exp(e.deltaY * 0.001))); }, { passive: false });
    document.querySelectorAll('#v3Cams button').forEach(b => { b.onclick = () => preset(b.dataset.cam); });
  }
  function init() {
    cvs = document.getElementById('cv3');
    if (!loadThree()) { v.state = 'nolib'; return false; }
    T = window.THREE;
    try {
      ren = new T.WebGLRenderer({ canvas: cvs, antialias: true });
    } catch (e) { v.state = 'nogl'; return false; }
    ren.shadowMap.enabled = true; ren.shadowMap.type = T.PCFSoftShadowMap;
    ren.setPixelRatio(Math.min(2, devicePixelRatio || 1));
    build(); wire(); preset('overview');
    v.state = 'ok'; return true;
  }
  // dragging a part (the parts list): what is under the pointer, 'robot' or 'field'; the robot glows while a drop
  // on it would fit the part
  v.pick = (cx, cy) => {
    if (v.state !== 'ok') return null;
    const b = cvs.getBoundingClientRect(), ray = new T.Raycaster();
    ray.setFromCamera(new T.Vector2((cx - b.left) / b.width * 2 - 1, 1 - (cy - b.top) / b.height * 2), cam);
    if (ray.intersectObject(robot.g, true).length) return 'robot';
    const p = new T.Vector3();                            // near the robot counts too: it is small from far away
    if (ray.ray.intersectPlane(new T.Plane(new T.Vector3(0, 1, 0), -100), p) && Math.hypot(p.x - S.r.x, p.z - S.r.y) < RH * 1.4) return 'robot';
    return 'field';
  };
  v.highlight = over => { if (robot.body) robot.body.material.emissive.set(over === 'robot' ? '#1f6f2a' : '#000000'); };
  v.nextCam = () => { const k = Object.keys(PRESETS); preset(k[(k.indexOf(v.mode) + 1) % k.length]); };
  v.fit = (w, h) => {
    if (!cvs) cvs = document.getElementById('cv3');
    cvs.style.width = w + 'px'; cvs.style.height = h + 'px';
    if (ren) { ren.setSize(w, h, false); cam.aspect = w / h; cam.updateProjectionMatrix(); }
  };
  // show / hide: the 3D canvas takes the top view's place in the stage
  v.show = on => {
    v.on = on;
    document.getElementById('cv').hidden = on; document.getElementById('cv3').hidden = !on;
    document.getElementById('hud3').hidden = !on;           // heads-up display on the 3D field (clock, score, autopilot)
    if (on && v.state === 'off' && !own(init)) {
      document.getElementById('v3Msg').textContent = (v.state === 'nogl'
        ? 'Trình duyệt này không mở được WebGL nên không vẽ được 3D. Thử bật tăng tốc phần cứng, hoặc dùng Edge / Chrome bản mới.'
        : 'Không nạp được thư viện 3D (three.js).') + ' Tạm hiện sân nhìn từ trên.';
      document.getElementById('v3Msg').className = 'msg err';
    }
    if (on && v.state !== 'ok') {                         // no 3D in this browser: fall back to the top view
      v.on = false;
      document.getElementById('cv').hidden = false; document.getElementById('cv3').hidden = true; document.getElementById('hud3').hidden = true;
    }
    fit();
  };
  v.frame = () => {
    if (!v.on || v.state !== 'ok') return;
    own(() => { update(); placeCamera(); ren.render(scene, cam); }); v.frames++;
  };
  v.stats = () => ({ state: v.state, frames: v.frames, mode: v.mode, balls: balls.or ? balls.or.count + balls.gr.count : 0, flights: flightsTotal, flying: flyingNow,
    parts: robot.parts ? Object.keys(robot.parts).filter(f => robot.parts[f].visible) : [] });
  return v;
})();
