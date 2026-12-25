// Match scenarios for run.js. Each `run(E)` is copied into the page as source text,
// so it may use only the pilot API `E` (pilot.js) and the page, nothing from this file.
// `profile` is picked with START + face button before the match; `patch` edits the
// robot program in the page's code tab (from -> to) and flashes it before the match.
//
// Field (mm, y down): red start zone x 500-1200 at the bottom, Fire Zones in both top
// corners (0-586), mountains: one rounded irregular shape (base edge 188-254 mm from the flag hole), turned, flag
// holes at (825, 805), (1577, 832), (820, 1578), (1578, 1576); narrowest gap between two 316 mm (bottom pair),
// red bar from (-27, 893) to (893, -27), Land/Water mark 477 mm along it (measured on the 3D field model).
// the robot program with mecanum wheels (config.h default: plain wheels), for scripts that drive sideways
const MECANUM = ['HAS_MECANUM: false,', 'HAS_MECANUM: true,'];
module.exports = {
  dbg: {
    seed: 11, profile: 1,
    run(E) {
      E.tap('R1');
      E.path([[480, 2000], [480, 900]]);
      E.note('at ' + JSON.stringify(E.st().robot) + ' t ' + E.t());
      const bs = window.__sim.balls().filter(b => b.c === 'or' && b.v < 40 && b.y > 250 && b.y < 1300 && b.x < 1400 && b.x > 175 && b.y > 175 && E.mtnDist(b.x, b.y) > 175);
      E.note('candidates ' + bs.length + ' e.g. ' + JSON.stringify(bs.slice(0, 3)));
      for (let i = 0; i < 6; i++) {
        E.collect({ colour: 'or', count: 8, until: E.t() + 3, area: { x0: 0, y0: 250, x1: 1400, y1: 1300 } });
        const s = E.st();
        E.note(E.t().toFixed(1) + ' robot ' + s.robot.x + ',' + s.robot.y + ' h' + s.robot.h.toFixed(0) + ' hop ' + s.robot.hopper.join('') + ' st ' + s.status.hopper + ' roller ' + s.robot.out.roller + ' m ' + s.robot.out.motors.map(m => m.toFixed(2)));
      }
      E.note(E.logs().slice(-15).join(' | '));
    },
  },
  // P1 fire runner: oranges only, three trips to the top-left Fire Zone, the controller
  // is unplugged for 1.5 s while driving, flag on the top-left mountain, auto-climb.
  fire: {
    seed: 11, profile: 1, patch: [MECANUM],   // the script drives sideways (mecanum wheels)
    run(E) {
      const upper = { x0: 0, y0: 250, x1: 1400, y1: 1300 };
      const fire = () => {                              // release every orange in the top-left Fire Zone
        E.toTopLane(); E.path([[460, 480], [330, 330, { h: -45, tol: 30, htol: 5 }]]);
        const before = E.st().status.nOrange, out0 = E.st().score.fireOr;
        const ok = E.holdUntil('R2', () => E.st().status.nOrange === 0 && E.st().robot.hopper.indexOf('or') < 0, 10);
        E.stick(0, -0.4, 0); E.wait(0.6); E.stick(0, 0, 0); E.wait(0.5);
        const s = E.st();
        E.check('Fire Zone trip at ' + E.t().toFixed(0) + ' s: every orange released, count 0', ok && s.status.nOrange === 0,
          'counted ' + before + ' before, real hopper now ' + s.robot.hopper.join(''));
        E.note('trip: ' + before + ' counted, Fire Zone oranges ' + out0 + ' -> ' + s.score.fireOr);
      };
      E.tap('R1');                                      // intake on (also starts the robot's timer)
      E.path([[480, 2000], [480, 900]]);
      E.collect({ colour: 'or', count: 8, until: 45, area: upper });
      fire();
      // trip 2, with the controller unplugged for 1.5 s on the way
      E.path([[480, 700]]);
      E.stick(0, 0.8, 0); E.wait(0.3); E.click('btnUnplug'); E.wait(0.3);
      const s1 = E.st();
      E.check('unplugged: failsafe on, wheels stopped', s1.status.failsafe && s1.robot.out.motors.every(m => m === 0) && s1.robot.out.roller === 0, JSON.stringify(s1.robot.out));
      E.wait(1.2); E.click('btnUnplug'); E.stick(0, 0, 0); E.wait(0.3);
      const s2 = E.st();
      E.check('plugged in again: driving and intake work again', !s2.status.failsafe, 'failsafe ' + s2.status.failsafe);
      if (E.ensureIntake()) E.note('intake was off after the failsafe: R1 pressed again');
      E.collect({ colour: 'or', count: 8, until: 85, area: upper });
      fire();
      // flag on the top-left mountain from its west side
      const flag = E.plantFlag(0, 'W');
      E.check('flag planted on the top-left mountain', flag === 'planted' && E.st().flags[0], 'flag ' + flag);
      // trip 3 until it is time to climb
      E.collect({ colour: 'or', count: 6, until: 128, area: upper });
      if (E.st().status.nOrange > 0) fire();
      // climb: hook on the red bar on the Land side, auto-climb into Water
      E.waitUntil(138);                                 // climb at about 0:40 left
      E.check('reached the bar', E.goToBar(300), JSON.stringify(E.st().robot));
      E.tap('L2R2'); E.wait(0.2);
      E.check('climb mode on', E.st().status.climbMode);
      const from = E.logs().length;
      E.tap('START');
      const done = E.waitFor(() => E.st().status.climbPhase === 5 || (E.st().status.climbPhase === 0 && E.logged('auto-climb:', from).length > 1), 12);
      const s = E.st();
      E.note('auto-climb: ' + E.logged('auto-climb', from).join(' | ') + ' | bar ' + s.robot.barS + ' mm, lift ' + s.robot.lift + ' mm');
      E.check('auto-climb done, robot in Water', done && s.status.climbPhase === 5 && s.score.climbTxt === 'vùng Nước', s.score.climbTxt);
      E.waitUntil(185);
      E.check('log: match over', E.logged('match over: outputs stopped').length === 1);
    },
  },

  // P2 mountain sower: collect everything, approach macro with slot steps (one green per
  // slot) on the top-left mountain, flag there (40), oranges purged into the Fire Zone,
  // a brown-out while carrying balls, second mountain, auto-climb.
  sower: {
    seed: 23, profile: 2, patch: [MECANUM],   // the script drives sideways (mecanum wheels)
    run(E) {
      const upper = { x0: 0, y0: 250, x1: 2400, y1: 1300 };
      const approach = (m, steps) => {                   // R3 at the mountain's north side (facing south)
        const [mx] = E.MTN[m];
        E.toTopLane(); E.path([[mx, 480], [mx, 420], [mx, 380, { h: 180, tol: 15, htol: 3 }]]);
        E.turnTo(180);
        const from = E.logs().length;
        E.press('R3'); E.wait(0.1);
        if (steps) { E.tap('DOWN'); }
        const ok = (() => { const end = E.t() + 20; while (E.t() < end) { if (E.logged('approach: done', from).length || E.logged('approach: release timeout', from).length || (E.st().status.approachPhase === 0 && E.logged('approach:', from).length && !E.logged('approach: started', from).length)) break; E.tick(); } return E.logged('approach: done', from).length > 0; })();
        E.release('R3'); E.wait(0.2);
        E.note('approach ' + m + ': ' + E.logged('approach', from).join(' | '));
        return ok;
      };
      // greens left on board after a green release: only allowed when the robot counted fewer than it had
      const greensLeft = (what, realGr, countedGr) => {
        const s = E.st(), left = s.robot.hopper.filter(c => c === 'gr').length;
        const info = 'had ' + realGr + ' greens, counted ' + countedGr + ', left ' + left + ' (hopper ' + s.robot.hopper.join('') + ')';
        E.check(what + ': every counted green released', left <= Math.max(0, realGr - countedGr), info);
        E.known(what + ': greens the count missed stay in the hopper (count drift)', left === 0, info);
      };
      const greens = () => E.st().robot.hopper.filter(c => c === 'gr').length;
      E.tap('R1');
      E.path([[480, 2000], [480, 900]]);
      E.collect({ colour: 'any', count: 12, until: 45, area: upper });
      let s = E.st();
      E.note('trip 1 hopper real ' + s.robot.hopper.join('') + ', counted or' + s.status.nOrange + ' gr' + s.status.nGreen);
      const g1 = greens(), c1 = s.status.nGreen;
      E.check('slot steps release done', approach(0, true));
      s = E.st();
      E.note('mountain 0 slots ' + JSON.stringify(s.mountainSlots[0]) + ', hopper real ' + s.robot.hopper.join('') + ' counted or' + s.status.nOrange + ' gr' + s.status.nGreen);
      E.check('a green in every slot of mountain 0, no orange on it', s.mountainSlots[0].every(x => x.indexOf('g') >= 0) && s.mountainSlots[0].every(x => x.indexOf('o') < 0), JSON.stringify(s.mountainSlots[0]));
      greensLeft('mountain 0', g1, c1);
      E.stick(0, -0.5, 0); E.wait(0.5); E.stick(0, 0, 0);
      const flag = E.plantFlag(0, 'N');
      s = E.st();
      E.check('flag planted on mountain 0 (worth 40)', flag === 'planted' && s.score.flags === 40, 'flag ' + flag + ', flag points ' + s.score.flags);
      // purge the oranges into the top-left Fire Zone (L2 = wrong colour only)
      E.toTopLane(); E.path([[460, 480], [330, 330, { h: -45, tol: 30, htol: 5 }]]);
      const or0 = E.st().score.fireOr;
      const purged = E.holdUntil('L2', () => E.st().status.nOrange === 0 && E.st().robot.hopper.indexOf('or') < 0, 10);
      E.stick(0, -0.4, 0); E.wait(0.6); E.stick(0, 0, 0); E.wait(0.5);
      E.check('L2 purged every orange into the Fire Zone', purged && E.st().score.fireOr > or0, 'Fire Zone oranges ' + or0 + ' -> ' + E.st().score.fireOr);
      // trip 2, brown-out with balls on board
      E.collect({ colour: 'any', count: 7, until: 95, area: upper });
      s = E.st();
      const real = s.robot.hopper.slice(), before = s.status, rollerBefore = s.robot.out.roller;
      E.click('btnBrownout'); E.wait(1.6);   // board off 1 s (SIM_BOOT_MS), then soft start
      s = E.st();
      E.check('brown-out: timer resumed', s.status.resumed && s.status.matchState === 'run' && E.logged('match resumed after a restart').length === 1);
      E.check('brown-out: profile 2 (green, collect all) restored', s.status.profile === 2 && !s.status.targetOrange && !s.status.sortAtIntake && E.logged('settings restored: P2 target GR sort off').length === 1,
        'P' + s.status.profile + ' target ' + (s.status.targetOrange ? 'OR' : 'GR') + ' sort ' + s.status.sortAtIntake);
      E.check('brown-out: hopper count restored (as counted before it)', s.status.hopper === before.hopper && s.status.nOrange === before.nOrange && s.status.nGreen === before.nGreen && !s.status.countUnknown && E.logged('hopper restored:').length === 1,
        'before or' + before.nOrange + ' gr' + before.nGreen + ' (' + before.hopper + '), after or' + s.status.nOrange + ' gr' + s.status.nGreen + ' (' + s.status.hopper + '), real ' + real.length);
      E.check('brown-out: intake roller as before', (s.robot.out.roller > 0.1) === (rollerBefore > 0.1), 'before ' + rollerBefore + ', after ' + s.robot.out.roller);
      E.note('after the brown-out: real hopper ' + real.join('') + ', robot believes or' + s.status.nOrange + ' gr' + s.status.nGreen + ', intake roller ' + s.robot.out.roller);
      if (E.ensureIntake()) E.note('intake was off after the brown-out: R1 pressed again');
      E.collect({ colour: 'any', count: 12, until: 118, area: upper });
      s = E.st();
      E.note('trip 2 hopper real ' + s.robot.hopper.join('') + ', counted or' + s.status.nOrange + ' gr' + s.status.nGreen);
      const g2 = greens(), c2 = s.status.nGreen;
      approach(1, false);
      s = E.st();
      E.note('mountain 1 slots ' + JSON.stringify(s.mountainSlots[1]) + ', hopper now ' + s.robot.hopper.join(''));
      greensLeft('mountain 1', g2, c2);
      E.check('no orange on any mountain (P2 releases green only)', s.score.orMtn === 0, JSON.stringify(s.mountainSlots));
      E.stick(0, -0.5, 0); E.wait(0.5); E.stick(0, 0, 0);
      // climb
      E.check('reached the bar', E.goToBar(320), JSON.stringify(E.st().robot));
      E.tap('L2R2'); E.wait(0.2);
      const from = E.logs().length;
      E.tap('START');
      E.waitFor(() => E.st().status.climbPhase === 5 || (E.st().status.climbPhase === 0 && E.logged('auto-climb:', from).length > 1), 12);
      s = E.st();
      E.note('auto-climb: ' + E.logged('auto-climb', from).join(' | '));
      E.check('auto-climb done, robot in Water', s.status.climbPhase === 5 && s.score.climbTxt === 'vùng Nước', s.score.climbTxt);
      E.waitUntil(185);
    },
  },

  // P0 balanced: oranges to the top-right Fire Zone, START (release all), controller
  // unplugged during auto-climb (failsafe cancels it, START continues), then a
  // brown-out while hanging in Water.
  balanced: {
    seed: 5, profile: 0, patch: [MECANUM],   // the script drives sideways (mecanum wheels)
    run(E) {
      const right = { x0: 1000, y0: 250, x1: 2400, y1: 1300 };
      E.tap('R1');
      E.path([[1200, 2000], [1200, 1200], [1920, 1200], [1920, 900]]);
      E.collect({ colour: 'or', count: 10, until: 50, area: right });
      E.toTopLane(); E.path([[1940, 480], [2070, 330, { h: 45, tol: 30, htol: 5 }]]);
      let s = E.st();
      const before = s.status.nOrange, fz = s.score.fireOr;
      E.tap('START');                                   // release all target balls, no holding
      const end = E.t() + 10;
      while (E.t() < end && (E.st().status.nOrange > 0 || E.st().robot.hopper.indexOf('or') >= 0)) E.tick();
      E.wait(1);
      s = E.st();
      E.check('START released every orange', s.status.nOrange === 0 && s.robot.hopper.indexOf('or') < 0, before + ' counted, hopper now ' + s.robot.hopper.join(''));
      E.note('Fire Zone oranges ' + fz + ' -> ' + s.score.fireOr);
      E.stick(0, -0.4, 0); E.wait(0.6); E.stick(0, 0, 0);
      for (let trip = 2; trip <= 3 && E.t() < 100; trip++) {
        E.collect({ colour: 'or', count: 10, until: 50 + trip * 25, area: trip === 2 ? right : { x0: 0, y0: 250, x1: 2400, y1: 2000 } });
        E.toTopLane(); E.path([[1940, 480], [2070, 330, { h: 45, tol: 30, htol: 5 }]]);
        const n = E.st().status.nOrange, real = E.st().robot.hopper.join('');
        const ok = E.holdUntil('R2', () => E.st().status.nOrange === 0 && E.st().robot.hopper.indexOf('or') < 0, 10);
        E.check('trip ' + trip + ': R2 released every orange', ok, n + ' counted, real ' + real + ' -> ' + E.st().robot.hopper.join(''));
        E.stick(0, -0.4, 0); E.wait(0.6); E.stick(0, 0, 0);
      }
      // flag on the top-right mountain from its east side
      const flag = E.plantFlag(1, 'E');
      E.check('flag planted on the top-right mountain', flag === 'planted', flag);
      // to the red bar along the top lane
      E.path([[1950, 480], [1200, 480], [600, 480]]);
      E.waitUntil(138);                                 // climb at about 0:40 left
      E.check('reached the bar', E.goToBar(280), JSON.stringify(E.st().robot));
      E.tap('L2R2'); E.wait(0.2);
      let from = E.logs().length;
      E.tap('START');
      E.waitFor(() => E.st().status.climbPhase === 2 && E.st().robot.lift > 60, 6);
      E.click('btnUnplug'); E.wait(0.5);
      s = E.st();
      E.check('unplugged during the lift: winch stopped, auto-climb cancelled', s.robot.out.winch === 0 && s.status.climbPhase === 0 && E.logged('auto-climb: stopped', from).length === 1, 'phase ' + s.status.climbPhase + ', winch ' + s.robot.out.winch);
      E.check('drive still locked while hanging', s.status.lifted);
      E.click('btnUnplug'); E.wait(0.5);
      s = E.st();
      E.check('plugged in again: auto-climb does not restart by itself', s.status.climbPhase === 0 && s.robot.out.winch === 0);
      from = E.logs().length;
      E.tap('START');
      E.waitFor(() => E.st().status.climbPhase === 5 || (E.st().status.climbPhase === 0 && E.logged('auto-climb:', from).length > 1), 12);
      s = E.st();
      E.note('auto-climb: ' + E.logged('auto-climb', from).join(' | ') + ' | bar ' + s.robot.barS + ' mm');
      E.check('auto-climb continued and done, robot in Water', s.status.climbPhase === 5 && s.score.climbTxt === 'vùng Nước', s.score.climbTxt);
      E.waitUntil(170);
      const bar = E.st().robot.barS;
      const fromBo = E.logs().length;
      E.click('btnBrownout'); E.wait(1.6);   // board off 1 s (SIM_BOOT_MS), then soft start
      s = E.st();
      E.check('brown-out while hanging: still hanging, climb mode on, drive locked', s.status.lifted && s.status.climbMode && E.logged('climb: still hanging after a restart').length === 1);
      E.wait(0.5);
      E.check('brown-out at the top: no "winch stopped" log (the winch was not running)', E.st().status.liftTop && !E.logged('top of the lift', fromBo).length && !E.logged('end of the bar', fromBo).length,
        E.logs().slice(fromBo).join(' | '));
      E.stick(0.8, 0.8, 0); E.wait(1); E.stick(0, 0, 0);
      E.check('stick after the brown-out does not move the robot on the bar', E.st().robot.barS === bar && E.st().robot.out.motors.every(m => m === 0));
      E.waitUntil(185);
      E.check('still in Water at the end', E.st().score.climbTxt === 'vùng Nước', E.st().score.climbTxt);
    },
  },

  // P2 mountain sower with the suggested sensors switched on in the program (HAS_DISTANCE2,
  // HAS_POWER_MONITOR, HAS_BAR_MARK) and no top switch: R3 from a robot turned 8 degrees
  // squares up before it releases; holding UP at the top stops on the winch stall (current),
  // not on the time cap; auto-climb stops at the tape mark just inside Water.
  sensors: {
    seed: 23, profile: 2,
    patch: [MECANUM, ['HAS_DISTANCE2: false', 'HAS_DISTANCE2: true'], ['HAS_POWER_MONITOR: false', 'HAS_POWER_MONITOR: true'],
      ['HAS_BAR_MARK: false', 'HAS_BAR_MARK: true'], ['HAS_LIFT_LIMIT: true', 'HAS_LIFT_LIMIT: false']],
    run(E) {
      const upper = { x0: 0, y0: 250, x1: 2400, y1: 1300 };
      E.tap('R1');
      E.path([[480, 2000], [480, 900]]);
      E.collect({ colour: 'gr', count: 4, until: 60, area: upper });
      let s = E.st();
      // mountain 0, north side, robot turned 8 degrees off the field's axis
      const [mx] = E.MTN[0];
      E.toTopLane(); E.path([[mx, 480], [mx, 380, { h: 188, tol: 15, htol: 2 }]]);
      E.turnTo(188);
      s = E.st();                                       // (the intake may have picked up more on the way)
      const greens = s.robot.hopper.filter(c => c === 'gr').length + (s.robot.throat === 'gr' ? 1 : 0), before = s.mountains[0].slice();
      E.note('hopper before the approach: ' + s.robot.hopper.join('') + ', counted gr ' + s.status.nGreen);
      const from = E.logs().length, h0 = E.st().robot.h;
      E.press('R3');
      let hRel = null, faceH = null;
      const end = E.t() + 15;
      while (E.t() < end) {
        E.tick();
        const st = E.st();
        if (hRel === null && st.status.approachPhase === 3) { hRel = st.robot.h; const w = window.__sim.wall(); faceH = w ? w.faceH : null; }
        if (E.logged('approach: done', from).length || E.logged('approach: release timeout', from).length || (st.status.approachPhase === 0 && E.logged('approach:', from).some(l => !/started/.test(l)))) break;
      }
      E.release('R3'); E.wait(0.2);
      s = E.st();
      const added = s.mountains[0].map((n, i) => n - before[i]);
      E.note('approach: ' + E.logged('approach', from).join(' | ') + ' | heading ' + h0.toFixed(1) + ' -> ' + (hRel === null ? '?' : hRel.toFixed(1)) + ' at the release, slots +' + added.join('/'));
      const wrap = a => { while (a > 180) a -= 360; while (a < -180) a += 360; return a; };
      // square to the face it stands at (the mountains are rounded and turned: that face is not exactly east-west)
      E.check('second distance sensor: the robot turned square to the mountain face before releasing', hRel !== null && faceH !== null && Math.abs(wrap(hRel - faceH)) <= 3,
        'heading at release ' + hRel + ', face square at ' + faceH);
      E.check('second distance sensor: every green landed in Slot 3', E.logged('approach: done', from).length === 1 && added[2] === greens && added[0] === 0 && added[1] === 0,
        greens + ' greens, slots +' + added.join('/'));
      // climb: hold UP past the top stop -> the power monitor sees the stall
      E.waitUntil(130);
      E.check('reached the bar', E.goToBar(300), JSON.stringify(E.st().robot));
      E.tap('L2R2'); E.wait(0.2);
      const fromC = E.logs().length;
      E.press('UP');
      let topAt = null, stopAt = null, maxA = 0;
      const endC = E.t() + 6;
      while (E.t() < endC) {
        E.tick();
        const st = E.st();
        if (st.status.amps > maxA) maxA = st.status.amps;
        if (topAt === null && st.robot.lift >= 150) topAt = E.t();
        if (stopAt === null && topAt !== null && st.robot.out.winch === 0) stopAt = E.t();
      }
      E.release('UP'); E.wait(0.2);
      s = E.st();
      E.note('UP held: top at ' + (topAt && topAt.toFixed(2)) + ' s, winch stopped at ' + (stopAt && stopAt.toFixed(2)) + ' s, highest current ' + maxA.toFixed(2) + ' A; ' + E.logged('climb:', fromC).join(' | '));
      E.check('power monitor: the winch stops on the stall within about WINCH_STALL_MS of the top stop', topAt !== null && stopAt !== null && stopAt - topAt <= 0.45 &&
        E.logged('climb: winch stalled', fromC).length === 1 && !E.logged('lift time cap', fromC).length && s.status.winchStall,
        'stall ' + (topAt && stopAt ? (stopAt - topAt).toFixed(2) : '?') + ' s, screen ' + s.oled[2]);
      // auto-climb: traverse stops at the tape mark (inside Water, well before the bar end)
      const fromA = E.logs().length;
      E.tap('START');
      E.waitFor(() => E.st().status.climbPhase === 5 || (E.st().status.climbPhase === 0 && E.logged('auto-climb:', fromA).length > 1), 12);
      s = E.st();
      E.note('auto-climb: ' + E.logged('auto-climb', fromA).join(' | ') + ' | bar ' + s.robot.barS + ' mm, screen ' + s.oled[2]);
      E.check('bar mark: auto-climb stops at the mark, in Water, before the bar end', s.status.climbPhase === 5 && s.status.inWater &&
        E.logged('auto-climb: done, in Water (bar mark)', fromA).length === 1 && s.score.climbTxt === 'vùng Nước' && !s.status.barEnd && s.robot.barS < 600,
        'bar ' + s.robot.barS + ' mm, ' + s.score.climbTxt);
      E.waitUntil(185);
    },
  },
  // P3 rookie driver on a robot WITHOUT the top switch (program patched in the page):
  // manual climb holding UP (soft cap), traverse by hand to the bar end.
  // "Tự chơi" button: the page's own autopilot plays the whole match (P1 = oranges to the Fire Zone).
  auto: {
    seed: 11, profile: 1,
    run(E) {
      const pts0 = E.st().score.pts, or0 = E.st().score.fireOr;
      E.click('btnAuto');
      E.check('autopilot on', window.__sim.auto().on);
      E.waitUntil(130);
      const mid = E.st().score;
      // released, not the Fire Zone count: collecting pushes balls in and out of the zones too
      const rel0 = window.__sim.releasedToFire();
      E.check('autopilot brought oranges to the Fire Zones by 2:10', rel0.or > 5, rel0.or + ' oranges released; oranges in the Fire Zones ' + or0 + ' -> ' + mid.fireOr + ' (field points ' + pts0 + ' -> ' + mid.pts + ')');
      E.waitUntil(185);
      const s = E.st();
      E.check('autopilot climbed into Water', s.score.climbTxt === 'vùng Nước', s.score.climbTxt);
      // the oranges it released there (the Fire Zone count also moves when collecting pushes balls in or out)
      const rel = window.__sim.releasedToFire();
      E.check('autopilot brought at least 15 oranges to the Fire Zones', rel.or >= 15, rel.or + ' oranges released into a Fire Zone (' + rel.gr + ' green); Fire Zone oranges ' + or0 + ' -> ' + s.score.fireOr);
      E.check('autopilot said what it did', E.logged('auto: gom bóng cam').length > 0 && E.logged('auto: đi tới thanh leo').length === 1);
      E.click('btnAuto');
      E.check('autopilot off again', !window.__sim.auto().on);
    },
  },
  // the same with P2 (collect all, greens onto a mountain with R3, oranges purged with L2)
  autogreen: {
    seed: 23, profile: 2,
    run(E) {
      E.click('btnAuto');
      E.waitUntil(130);
      const mid = E.st();
      E.check('autopilot put greens on a mountain', mid.score.slot.reduce((a, b) => a + b, 0) > 0, 'slots ' + mid.score.slot.join('/'));
      E.check('no orange on a mountain', mid.score.orMtn === 0, mid.score.orMtn + ' oranges');
      E.waitUntil(185);
      E.check('autopilot climbed into Water', E.st().score.climbTxt === 'vùng Nước', E.st().score.climbTxt);
    },
  },
  // P2 autopilot on a robot with neither the distance sensor nor the line sensors: R3 cannot work, so the page
  // stands at the Slot 3 release distance by eye and holds R2 (as a driver would)
  autogreen_nosensor: {
    seed: 23, profile: 2, patch: [['HAS_DISTANCE: true', 'HAS_DISTANCE: false']],   // the line sensors are off in the simulator's program already
    run(E) {
      E.click('btnAuto');
      E.waitUntil(130);
      const mid = E.st();
      E.check('no sensor for R3: autopilot still put greens on a mountain (R2 by eye)', mid.score.slot.reduce((a, b) => a + b, 0) > 0, 'slots ' + mid.score.slot.join('/'));
      E.check('no orange on a mountain', mid.score.orMtn === 0, mid.score.orMtn + ' oranges');
      E.waitUntil(185);
    },
  },
  // Robot underside (tab Cài đặt trận, docs/layout.md section 6): driving up past the corner of a mountain's bottom tier,
  // pushing a little into it. The old rectangular body catches on the corner and stays there; the chamfered body
  // with the skirt and corner rollers slides off the corner and carries on along the side.
  basecorner: {
    seed: 11, profile: 0, patch: [MECANUM],   // the script drives sideways (mecanum wheels)
    run(E) {
      E.tap('R1'); E.tap('R1');                         // first input at once; intake off again
      const sim = window.__sim, R = () => E.st().robot;
      function run(kind) {
        sim.base(kind); E.wait(0.1);
        sim.place(820 - 210 - 140 + 25, 817 + 210 + 140 + 40, 0); sim.clearBalls(700, 900, 500);   // below mountain 0, overlapping its left edge by 25 mm
        let snag = 0;
        E.stick(0.3, 0.8, 0);
        for (let i = 0; i < 150; i++) { E.tick(); if (sim.base().snag) snag++; }   // 3 s
        E.stick(0, 0, 0); E.wait(0.6);
        return { y: R().y, x: R().x, snag };
      }
      const sq = run('square'), ch = run('chamfer');
      E.check('rectangular body: caught on the tier corner (made < 150 mm, stuck most of the time)', sq.y > 1180 - 150 && sq.snag > 60, JSON.stringify(sq));
      E.check('chamfered body with skirt and rollers: slides off the corner and drives on past it', ch.y < 817 - 210 - 140 && ch.snag < 5, JSON.stringify(ch));   // past the mountain's top edge (then it strafes on, as asked)
      for (const kind of sim.base().kinds.filter(k => k !== 'square' && k !== 'chamfer')) {
        const o = run(kind);
        E.check(kind + ' with skirt: slides off the corner too', o.y < 817 - 210 - 140 && o.snag < 5, JSON.stringify(o));
      }
      sim.base('chamfer60');
      E.check('the setting shows the design in use', document.querySelector('#setBase [data-v=chamfer60]').getAttribute('aria-pressed') === 'true');
    },
  },
  basegap: {
    seed: 11, profile: 0, patch: [MECANUM],   // the script drives sideways (mecanum wheels)
    run(E) {
      E.tap('R1'); E.tap('R1');                         // first input at once; intake off again
      const sim = window.__sim, R = () => E.st().robot;
      // the narrowest gap: between the bottom mountains 2 and 3 (316 mm at x ~1025..1338, y ~1600): drive up through it turned 45 deg
      function run(kind) {
        sim.base(kind); E.wait(0.1);
        sim.place(1182, 1960, 45); sim.clearBalls(1182, 1600, 700);
        E.stick(-0.6, 0.6, 0);                          // straight up the field (world -y) while turned 45 deg
        for (let i = 0; i < 300; i++) E.tick();         // 6 s
        E.stick(0, 0, 0); E.wait(0.6);
        return { kind, y: Math.round(R().y), widest: Math.round(sim.base().widest), at45: Math.round(sim.base().width45) };
      }
      const res = sim.base().kinds.map(run);
      E.note('turned 45 deg through the 316 mm gap: ' + JSON.stringify(res));
      for (const r of res) {
        if (r.at45 > 316) E.check(r.kind + ' (' + r.at45 + ' mm across at 45 deg): stuck at the 316 mm gap', r.y > 1500, JSON.stringify(r));
        else E.check(r.kind + ' (' + r.at45 + ' mm across at 45 deg): passes the 316 mm gap', r.y < 1250, JSON.stringify(r));
      }
      const w = Object.fromEntries(res.map(r => [r.kind, r.widest]));
      E.check('widest at any heading as in docs/layout.md (396, 344, 322, 303, 280 mm)', Math.abs(w.square - 396) <= 1 && Math.abs(w.chamfer - 344) <= 1 && Math.abs(w.chamfer60 - 322) <= 1 && Math.abs(w.octagon - 303) <= 2 && Math.abs(w.round - 280) <= 1, JSON.stringify(w));
      sim.base('chamfer60');
    },
  },
  // Plain wheels (the default, HAS_MECANUM false: 4 driven rubber tyres, skid steer): left stick X turns the robot on the spot
  // instead of moving it sideways, the left stick Y drives along the heading, and the 3D robot has no rollers.
  plainwheels: {
    seed: 11, profile: 0,
    run(E) {
      E.tap('R1'); E.tap('R1');                         // first input at once; intake off again
      const sim = window.__sim, R = () => E.st().robot;
      sim.place(1190, 1195, 0); sim.clearBalls(1190, 1195, 500); E.wait(0.3);
      let a = R(); E.stick(0.8, 0, 0); E.wait(1); E.stick(0, 0, 0); E.wait(0.5);
      let b = R(), dh = Math.abs(((b.h - a.h + 540) % 360) - 180), moved = Math.hypot(b.x - a.x, b.y - a.y);
      E.check('left stick X: turns on the spot, no sideways drive', dh > 60 && moved < 30, JSON.stringify({ dh: Math.round(dh), moved: Math.round(moved) }));
      a = R(); E.stick(0, 0.6, 0); E.wait(1); E.stick(0, 0, 0); E.wait(0.5); b = R();
      const hr = a.h * Math.PI / 180, fwdMm = (b.x - a.x) * Math.sin(hr) - (b.y - a.y) * Math.cos(hr), side = Math.abs((b.x - a.x) * Math.cos(hr) + (b.y - a.y) * Math.sin(hr));
      E.check('left stick Y: drives along the heading', fwdMm > 100 && side < 15, JSON.stringify({ fwd: Math.round(fwdMm), side: Math.round(side) }));
      E.check('L3 (field-oriented drive) refused with plain wheels', (E.tap('L3'), E.logs().some(l => l.indexOf('field-oriented drive: plain wheels') >= 0)));
      if (sim.view3d().state === 'ok') E.check('3D robot: plain tyres (no mecanum rollers)', !sim.view3d().parts.includes('HAS_MECANUM'), JSON.stringify(sim.view3d().parts));
    },
  },
  manual: {
    seed: 3, profile: 3, patch: [['HAS_LIFT_LIMIT: true', 'HAS_LIFT_LIMIT: false']],
    run(E) {
      E.tap('R1');
      E.path([[480, 2000], [480, 900]]);
      E.collect({ colour: 'or', count: 5, until: 60, area: { x0: 0, y0: 250, x1: 1400, y1: 1300 } });
      E.toTopLane(); E.path([[460, 480], [330, 330, { h: -45, tol: 30, htol: 5 }]]);
      E.holdUntil('R2', () => E.st().status.nOrange === 0, 8);
      E.stick(0, -0.4, 0); E.wait(0.6); E.stick(0, 0, 0);
      E.check('reached the bar', E.goToBar(300), JSON.stringify(E.st().robot));
      E.tap('L2R2'); E.wait(0.2);
      const from = E.logs().length;
      E.press('UP');
      let topAt = null, stopAt = null;
      const end = E.t() + 6;
      while (E.t() < end) { E.tick(); const s = E.st(); if (topAt === null && s.robot.lift >= 150) topAt = E.t(); if (stopAt === null && topAt !== null && s.robot.out.winch === 0) stopAt = E.t(); }
      E.release('UP'); E.wait(0.2);
      let s = E.st();
      E.note('manual lift: top stop reached at ' + (topAt && topAt.toFixed(2)) + ' s, winch stopped at ' + (stopAt && stopAt.toFixed(2)) + ' s (stall ' + (topAt && stopAt ? (stopAt - topAt).toFixed(2) : '?') + ' s)');
      E.check('UP held: the winch stalls at the top stop for at most about 1 s (MANUAL_LIFT_CAP_MS - time to the top)', topAt !== null && stopAt !== null && stopAt - topAt <= 1.1,
        'stall ' + (topAt && stopAt ? (stopAt - topAt).toFixed(2) : '?') + ' s');
      E.check('UP held: soft cap stops the winch, logged once, screen shows cap', stopAt !== null && E.logged('lift time cap', from).length === 1 && s.status.liftCap,
        'stopped ' + stopAt + ', screen ' + s.oled[2]);
      E.press('UP'); E.wait(0.6); E.release('UP'); E.wait(0.1);
      E.check('a new UP press after the cap: one short burst, still logged once', E.logged('lift time cap', from).length === 1 && E.st().robot.out.winch === 0);
      E.press('RIGHT');
      const t0 = E.t();
      while (E.t() < t0 + 12 && !E.st().status.barEnd) E.tick();
      E.wait(0.3);
      s = E.st();
      E.release('RIGHT');
      E.check('traverse by hand stops at the bar-end switch', s.status.barEnd && s.robot.out.trav === 0 && s.score.climbTxt === 'vùng Nước', 'bar ' + s.robot.barS + ' mm, ' + s.score.climbTxt);
      E.waitUntil(185);
    },
  },
  // Parts by drag and drop (tab Cài đặt trận): drag a part from the parts list onto the robot on the 3D field to
  // fit it, onto the field away from the robot to take it off. Real pointer events, dropped where the robot is drawn.
  partsdrag: {
    seed: 11, profile: 0,
    run(E) {
      E.tap('R1');                                      // first input at once: the robot's 3:00 timer starts with it
      const $ = id => document.getElementById(id), sim = window.__sim;
      E.click('t-set'); E.wait(0.2);
      const on = k => $('partList').querySelector('input[data-k=' + k + ']').checked;
      const k = [...$('partList').querySelectorAll('input')].map(i => i.dataset.k).find(k => !on(k) && !$('partList').querySelector('input[data-k=' + k + ']').disabled);
      const pe = (type, el, x, y) => el.dispatchEvent(new PointerEvent(type, { clientX: x, clientY: y, pointerId: 7, bubbles: true, button: 0 }));
      function drag(k, x, y) {                          // press on the part's name, move in steps, release over (x, y)
        const lab = $('partList').querySelector('input[data-k=' + k + ']').closest('label').querySelector('span');
        const b = lab.getBoundingClientRect(), x0 = b.left + 10, y0 = b.top + 5;
        pe('pointerdown', lab, x0, y0);
        for (let i = 1; i <= 5; i++) pe('pointermove', document.body, x0 + (x - x0) * i / 5, y0 + (y - y0) * i / 5);
        const ghost = !!$('partGhost'), over = document.getElementById('partGhost') && $('partGhost').textContent;
        pe('pointerup', document.body, x, y); E.wait(0.3);
        return { ghost, over };
      }
      if (sim.view3d().state === 'ok') {
        // the "Theo robot" camera looks at the robot, so the canvas centre is on it
        document.querySelector('#v3Cams [data-cam=follow]').click(); E.wait(0.2);
        const c3 = $('cv3'); window.scrollTo(0, c3.getBoundingClientRect().top + window.scrollY - 10);
        const b3 = c3.getBoundingClientRect();
        const flashes0 = sim.logs.filter(l => l.indexOf('flashed new program') >= 0).length;
        let d = drag(k, b3.left + b3.width / 2, b3.top + b3.height / 2);
        E.check('drag ' + k + ' onto the robot in 3D: fitted, program flashed', d.ghost && on(k) &&
          sim.logs.filter(l => l.indexOf('flashed new program') >= 0).length > flashes0, JSON.stringify(d) + ' ' + $('partMsg').textContent);
        E.wait(0.2);
        E.check(k + ' now drawn on the 3D robot', sim.view3d().parts.includes(k), JSON.stringify(sim.view3d().parts));
        d = drag(k, b3.left + 30, b3.top + 30);
        E.check('drag ' + k + ' onto the 3D field: taken off', !on(k), JSON.stringify(d) + ' ' + $('partMsg').textContent);
        E.wait(0.2);
        E.check(k + ' gone from the 3D robot', !sim.view3d().parts.includes(k), JSON.stringify(sim.view3d().parts));
        // a short drag that never reaches the field changes nothing
        d = drag(k, $('partList').getBoundingClientRect().left + 40, $('partList').getBoundingClientRect().top + 40);
        E.check('drop back on the list: nothing changes', !on(k), JSON.stringify(d));
        document.querySelector('#partPresets [data-p=all]').click(); E.wait(0.3);
        E.check('every part on: all 15 drawn on the 3D robot', sim.view3d().parts.length === 15, JSON.stringify(sim.view3d().parts));
        E.check('match tab summary counts the parts', /15\/15 linh kiện/.test($('matchSet').textContent), $('matchSet').textContent);
      } else E.note('KNOWN no WebGL: 3D drop not tested');
      E.click('t-match'); E.wait(0.2);
      E.check('no drag left over', !$('partGhost'));
    },
  },
  // The 3D tab: three.js loads from the embedded text, the scene draws every ball, the camera presets work, and
  // closing the tab gives the top view back. Without WebGL (some headless browsers) the tab says so, no JS error.
  balllift: {
    seed: 11, profile: 0,
    run(E) {
      E.tap('R1');                                      // first input at once; intake on, target orange, sorting at intake
      const sim = window.__sim, R = () => E.st().robot;
      sim.place(1200, 1200, 0); sim.clearBalls(1200, 1200, 450);   // facing up (-y): the mouth is at y 1060
      const L = 210, V = 200;                            // BALL_LIFT_MM, BALL_LIFT_MM_S of the default program
      E.check('intake on', R().out.roller > 0.9, JSON.stringify(R().out));
      sim.addBall(1200, 1052, 'or'); E.wait(0.15);
      E.check('orange picked up: on the bottom of the lift belt, not yet at the sensor', R().belt.length === 1 && R().belt[0][0] === 'o' && !R().throat, JSON.stringify(R()));
      E.wait(0.4);
      const mid = R().belt.length ? +R().belt[0].split(':')[1] : -1;
      E.check('orange rides up the lift', mid > 60 && mid < L, JSON.stringify(R().belt));
      E.wait(L / V + 0.4);
      E.check('orange reached the sensor at the top and went into the hopper', R().hopper.join() === 'or' && !R().belt.length && E.st().status.nOrange === 1, JSON.stringify(R()));
      const ahead = () => sim.balls().filter(b => b.c === 'gr' && Math.abs(b.x - 1200) < 80 && b.y < 1060 && b.y > 300).length, n0 = ahead();
      sim.addBall(1200, 1052, 'gr'); E.wait(0.15);
      E.check('green picked up onto the belt', R().belt.length === 1 && R().belt[0][0] === 'g', JSON.stringify(R()));
      let t = 0; while (R().out.roller >= 0 && t < 2) { E.wait(0.05); t += 0.05; }
      E.check('green read at the top: roller reversed', R().out.roller < 0, 'after ' + t.toFixed(2) + ' s');
      E.wait(0.4);
      E.check('green rides back down the lift', !R().throat && R().belt.length === 1 && R().belt[0][0] === 'g' && R().out.roller < 0, JSON.stringify(R()));
      E.wait(L / V + 0.3);
      E.check('green spat out of the mouth onto the floor ahead, hopper unchanged', !R().belt.length && ahead() === n0 + 1 && R().hopper.join() === 'or' && E.st().status.nGreen === 0,
        JSON.stringify(R()) + ' greens ahead ' + n0 + ' -> ' + ahead());
      E.check('roller pulls in again after the ride down', R().out.roller > 0.9, JSON.stringify(R().out));
    },
  },
  fieldset: {
    seed: 11, profile: 0,
    run(E) {
      E.tap('R1');                                      // first input at once
      const sim = window.__sim, $ = id => document.getElementById(id);
      let f = sim.field();
      E.check('field settings start at the rules: 100 orange, 200 green, both 40 mm', f.orange === 100 && f.green === 200 && f.orD === 40 && f.grD === 40 && f.slotCap.join() === '22,12,8' && f.decorCap === 20, JSON.stringify(f));
      E.click('t-set'); $('fieldSet').open = true;
      $('fsOrange').value = 60; $('fsGreen').value = 90; $('fsOrD').value = 36; $('fsGrD').value = 48; $('fsApply').click(); E.wait(0.2);
      f = sim.field();
      E.check('Apply: saved and used (60 / 90, orange 36 mm, green 48 mm, capacities per colour)', f.orange === 60 && f.green === 90 && f.orD === 36 && f.grD === 48 &&
        f.ballROr === 18 && f.ballRGr === 24 && f.ballR === 24 && f.slotCap.join() === '18,10,6' && f.decorCap === 16 && f.slotCapOr.join() === '24,13,8' && f.decorCapOr === 22, JSON.stringify(f));
      E.check('Apply reset the field', E.st().phase === 'ready' && E.st().balls === 0, JSON.stringify({ phase: E.st().phase, balls: E.st().balls }));
      E.check('info line shows both sizes', /60 cam, 90 xanh \(150 bóng\), cam Ø 36 mm, xanh Ø 48 mm/.test($('fsInfo').textContent), $('fsInfo').textContent);
      E.check('match tab summary shows both sizes', /cam Ø36 \/ xanh Ø48 mm/.test($('matchSet').textContent), $('matchSet').textContent);
      // a tier holds balls while their diameters fit its ring: Slot 3 = 320 mm: 3 greens (144) + 4 oranges (144) = 288, a 5th orange rolls down
      sim.emptyMountain(0);
      for (const c of ['gr', 'gr', 'gr', 'or', 'or', 'or', 'or', 'or']) sim.dropOn(0, c, 2);
      const ms = E.st().mountainSlots[0];
      E.check('mixed sizes on Slot 3: 3 greens + 4 oranges fit, the 5th orange goes to Slot 2', ms[2] === 'grgrgrorororor' && ms[1] === 'or', JSON.stringify(ms));
      sim.emptyMountain(0);
      sim.start(); E.wait(11);
      const b = sim.balls(), or = b.filter(x => x.c === 'or').length, gr = b.filter(x => x.c === 'gr').length, hp = E.st().hpStock;
      E.check('the dispenser poured exactly 60 orange + 90 green', or + hp.or === 60 && gr + hp.gr === 90, JSON.stringify({ or, gr, hp }));
      const rOf = c => c === 'or' ? 18 : 24;
      E.check('no two balls overlap (each its own size, contact grid resized)', (() => { let bad = 0; for (let i = 0; i < b.length; i++) for (let j = i + 1; j < b.length; j++) if (Math.hypot(b[i].x - b[j].x, b[i].y - b[j].y) < rOf(b[i].c) + rOf(b[j].c) - 6) bad++; return bad === 0; })());
      E.check('chute model uses the green ball (the mountain ball)', sim.ramp() && sim.field().ballRGr === 24);
      if (sim.view3d().state === 'ok') E.check('3D draws the balls', sim.view3d().balls >= 140, JSON.stringify(sim.view3d()));
      sim.field({ orange: 9999, green: -5, ballD: 10 }); f = sim.field();
      E.check('out-of-range values are clamped (400 / 0 / 30 mm), one size sets both', f.orange === 400 && f.green === 0 && f.orD === 30 && f.grD === 30, JSON.stringify(f));
      $('fsDefault').click(); E.wait(0.2); f = sim.field();
      E.check('Default: back to 100 / 200 / 40 mm', f.orange === 100 && f.green === 200 && f.orD === 40 && f.grD === 40 && f.slotCap.join() === '22,12,8', JSON.stringify(f));
      E.click('t-match');
      sim.start();                                      // play the match out (the runner waits for its end)
    },
  },
  videorec: {
    seed: 11, profile: 0,
    run(E) {
      E.tap('R1');                                      // first input at once
      const sim = window.__sim, $ = id => document.getElementById(id), rec = () => sim.recording();
      $('btnRec').click(); E.wait(1);
      let r = rec();
      if (r.error) { E.check('recording: this browser cannot record (' + r.error + ')', /không quay được/.test(r.error)); return; }
      E.check('Quay video: recording, frames drawn from the field view', r.on && r.state === 'recording' && r.frames > 5, JSON.stringify(r));
      E.check('button shows Dừng quay with the time, pressed', /^⏹ Dừng quay \d+:\d\d$/.test($('btnRec').textContent) && $('btnRec').getAttribute('aria-pressed') === 'true', $('btnRec').textContent);
      const f0 = r.frames;
      E.click('t-set'); E.wait(1);
      r = rec();
      E.check('keeps recording on another tab', r.on && r.frames > f0, JSON.stringify(r));
      E.click('t-match');
      document.dispatchEvent(new KeyboardEvent('keydown', { key: 'b', bubbles: true })); E.wait(0.2);
      r = rec();
      E.check('key B stops the recording', !r.on && r.state !== 'recording' && $('btnRec').textContent === '⏺ Quay video' && $('btnRec').getAttribute('aria-pressed') === 'false', JSON.stringify(r) + ' ' + $('btnRec').textContent);
      $('btnRec').click(); E.wait(0.5);
      E.check('the button starts it again', rec().on, JSON.stringify(rec()));
      $('btnRec').click(); E.wait(0.2);
      E.check('... and stops it', !rec().on, JSON.stringify(rec()));
    },
  },
  chuteaim: {
    seed: 11, profile: 2,                              // P2: target green, collect all
    run(E) {
      E.tap('R1');                                      // first input at once; intake on
      const sim = window.__sim, $ = id => document.getElementById(id), R = () => E.st();
      // facing mountain 0 from the south, front face 60 mm from its base: as designed the chute puts a ball in Slot 3
      sim.place(820, 1022 + 60 + sim.robotHalf, 0); sim.clearBalls(820, 1250, 300); sim.emptyMountain(0);
      sim.feed('gr'); E.wait(0.6);
      E.check('a green in the hopper', R().status.nGreen === 1, JSON.stringify(R().status.hopper));
      E.check('chip: chute as designed, ball would go to Slot 3', /như thiết kế → Slot 3/.test($('chuteAim').textContent), $('chuteAim').textContent);
      E.press('R2'); E.wait(1.5); E.release('R2'); E.wait(0.3);
      E.check('released as designed: Slot 3', R().mountainSlots[0][2] === 'gr' && R().mountainSlots[0][1] === '', JSON.stringify(R().mountainSlots[0]));
      sim.feed('gr'); E.wait(0.6);
      E.press('h'); E.wait(0.6); E.release('h'); E.wait(0.1);   // right stick down 0.6 s while still: chute steeper
      const aim = R().status.chuteAim;
      E.check('right stick down aims the chute steeper (gate ~ +36 deg)', aim > 95 && aim < 112, 'aim ' + aim);
      E.check('chip: steeper, ball would go to Slot 2', /dốc thêm \d+° → Slot 2/.test($('chuteAim').textContent), $('chuteAim').textContent);
      E.press('R2'); E.wait(1.5); E.release('R2'); E.wait(0.3);
      E.check('released with the chute tilted: Slot 2', R().mountainSlots[0][1] === 'gr' && R().mountainSlots[0][2] === 'gr', JSON.stringify(R().mountainSlots[0]));
      E.stick(0, 0.5, 0); E.press('y'); E.wait(0.5); E.release('y'); E.stick(0, 0, 0); E.wait(0.2);
      E.check('driving: the right stick does not aim', R().status.chuteAim === aim, 'aim ' + R().status.chuteAim);
    },
  },
  view3d: {
    seed: 11, profile: 2,
    run(E) {
      E.tap('R1');                                      // first input at once: the robot's 3:00 timer starts with it
      E.wait(0.5);
      let s = window.__sim.view3d();
      const top = document.getElementById('cv'), v3 = document.getElementById('cv3');
      E.check('3D view at start: three.js loaded (' + s.state + ')', s.state === 'ok' || s.state === 'nogl', JSON.stringify(s));
      const shown = el => getComputedStyle(el).display !== 'none';
      E.check(s.state === 'ok' ? 'the 3D field is the view, no top view' : 'no WebGL: the top view stands in', s.state === 'ok' ? !shown(top) && shown(v3) : shown(top) && !shown(v3));
      E.check('no 3D tab any more', !document.getElementById('t-3d') && !document.getElementById('p-3d'));
      if (s.state === 'ok') {
        E.check('3D scene drawn with every ball on the field', s.frames > 10 && s.balls >= 250, JSON.stringify(s));
        E.stick(0, 0.6, 0); E.wait(2); E.stick(0, 0, 0);
        const f0 = s.frames;
        for (const c of ['top', 'drive', 'follow', 'side', 'bar', 'overview']) {
          document.querySelector('#v3Cams [data-cam=' + c + ']').click(); E.wait(0.3);
          E.check('camera preset ' + c, window.__sim.view3d().mode === c);
        }
        s = window.__sim.view3d();
        E.check('3D keeps drawing while the robot drives', s.frames > f0, JSON.stringify(s));
        // a HUD sits on the field, V changes the camera
        const $ = id => document.getElementById(id);
        E.check('HUD on the 3D field: clock and score', shown($('hud3')) && $('hudScore').textContent === $('score').textContent && $('hudClock').textContent === $('clock').textContent);
        const key = k => { dispatchEvent(new KeyboardEvent('keydown', { key: k })); dispatchEvent(new KeyboardEvent('keyup', { key: k })); };
        key('v'); E.wait(0.1);
        E.check('V: next camera angle (overview -> top)', window.__sim.view3d().mode === 'top', window.__sim.view3d().mode);
        key('v'); key('v'); key('v'); E.wait(0.1);                       // top -> bar -> drive -> follow (wraps round)
        E.check('V wraps round the camera list', window.__sim.view3d().mode === 'follow', window.__sim.view3d().mode);
        // a release from the chute flies in 3D: the ball is drawn in the air, then joins the floor
        E.collect({ colour: 'gr', count: 2, until: E.t() + 20 });
        const n0 = window.__sim.view3d().flights, before = E.st().status.hopper;
        let flying = 0;
        E.press('R2');
        for (let i = 0; i < 160 && !(window.__sim.view3d().flights > n0 && flying); i++) { E.tick(); flying = Math.max(flying, window.__sim.view3d().flying); }
        E.release('R2'); E.wait(1.5);
        s = window.__sim.view3d();
        E.check('a chute release flies in 3D (hopper ' + before + ')', s.flights > n0 && flying > 0, JSON.stringify(s) + ', flying seen ' + flying);
        E.check('the flight ends: no ball left in the air', s.flying === 0, JSON.stringify(s));
      } else E.note('KNOWN no WebGL in this browser: ' + document.getElementById('v3Msg').textContent);
    },
  },
  // The on-screen PS2 pad: shown in manual driving, hidden while the page drives ("Tự chơi"); its buttons and sticks
  // reach the robot like the real controller. Real pointer events on the pad's own elements.
  ps2pad: {
    seed: 11, profile: 0,
    run(E) {
      E.tap('R1');                                      // first input at once: intake on
      const sim = window.__sim, $ = id => document.getElementById(id), R = () => E.st().robot;
      const shown = el => getComputedStyle(el).display !== 'none';
      const pe = (type, el, x, y) => el.dispatchEvent(new PointerEvent(type, { clientX: x, clientY: y, pointerId: 9, bubbles: true, button: 0 }));
      const btn = b => document.querySelector('#ps2 [data-b=' + b + ']');
      const tapPad = (b, s = 0.15) => { const el = btn(b), r = el.getBoundingClientRect(); pe('pointerdown', el, r.left + 5, r.top + 5); E.wait(s); pe('pointerup', el, r.left + 5, r.top + 5); E.wait(0.1); };
      E.check('manual driving: the PS2 pad is on the field', shown($('ps2')) && !shown($('ps2Show')));
      E.check('intake on (keyboard R1)', R().out.roller > 0.9, JSON.stringify(R().out));
      tapPad('R1');
      E.check('pad R1: intake off', Math.abs(R().out.roller) < 0.1, JSON.stringify(R().out));
      tapPad('R1');
      E.check('pad R1 again: intake on', R().out.roller > 0.9, JSON.stringify(R().out));
      sim.place(1200, 1500, 0); sim.clearBalls(1200, 1300, 400);
      const stickTo = (id, fx, fy) => { const el = $(id), b = el.getBoundingClientRect(), cx = b.left + b.width / 2, cy = b.top + b.height / 2;
        pe('pointerdown', el, cx, cy); pe('pointermove', el, cx + fx * b.width / 2, cy + fy * b.height / 2); return () => pe('pointerup', el, cx, cy); };
      let y0 = R().y, up = stickTo('stickL', 0, -1); E.wait(0.8);
      E.check('left stick pushed up: the robot drives forward', R().y < y0 - 100, 'y ' + y0 + ' -> ' + R().y);
      up(); E.wait(1.5);                                // soft start: the wheels wind down over ~0.5 s
      E.check('stick let go: wheels stop', R().out.motors.every(m => Math.abs(m) < 0.01), JSON.stringify(R().out.motors));
      const h0 = R().h; up = stickTo('stickR', 1, 0); E.wait(0.6); up(); E.wait(0.3);
      E.check('right stick right: the robot turns clockwise', R().h - h0 > 20, 'h ' + h0.toFixed(1) + ' -> ' + R().h.toFixed(1));
      const L = btn('L1'), lb = L.getBoundingClientRect(); pe('pointerdown', L, lb.left + 5, lb.top + 5); E.wait(0.05);
      E.check('a held pad button lights up', L.classList.contains('on'));
      pe('pointerup', L, lb.left + 5, lb.top + 5);
      E.check('... and goes dark when let go', !L.classList.contains('on'));
      sim.auto(true); E.wait(0.1);
      E.check('Tự chơi: the pad is hidden', !shown($('ps2')) && !shown($('ps2Show')));
      sim.auto(false); E.wait(0.1);
      E.check('Tự chơi off: the pad is back', shown($('ps2')));
      $('ps2Hide').click(); E.wait(0.1);
      E.check('Ẩn: pad hidden, a button to bring it back', !shown($('ps2')) && shown($('ps2Show')));
      $('ps2Show').click(); E.wait(0.1);
      E.check('Tay PS2: pad shown again', shown($('ps2')) && !shown($('ps2Show')));
    },
  },
  // Match settings tab: before the match the page presses the board's SW button (the settings menu) until the robot
  // has the chosen profile, target colour and sorting; after the match starts they are locked.
  matchset: {
    seed: 11, profile: 0,
    run(E) {
      E.tap('R1');                                      // first input at once (the pilot's match)
      const sim = window.__sim, $ = id => document.getElementById(id), S = () => E.st().status;
      $('btnReset').click(); E.wait(0.2);               // a new field: the robot waits for its match again
      E.click('t-set'); E.wait(0.2);
      E.check('before the match: settings open, one button per profile', S().matchState === 'wait' && $('setProfile').querySelectorAll('button').length === 4 &&
        !$('setProfile').querySelector('button').disabled, S().matchState + ' ' + $('setProfile').children.length);
      $('setProfile').querySelector('[data-p="2"]').click(); E.wait(3);
      E.check('profile 2 chosen through the SW menu: its colour (green) and collect-all come with it', S().profile === 2 && S().targetOrange === false && S().sortAtIntake === false, JSON.stringify(S()));
      E.check('the robot did not start its timer', S().matchState === 'wait', S().matchState);
      E.check('profile 2 button pressed', $('setProfile').querySelector('[data-p="2"]').getAttribute('aria-pressed') === 'true');
      $('setTarget').querySelector('[data-v=or]').click(); E.wait(3);
      E.check('target orange, profile kept', S().targetOrange === true && S().profile === 2 && S().sortAtIntake === false, JSON.stringify(S()));
      $('setSort').querySelector('[data-v="1"]').click(); E.wait(3);
      E.check('sorting on', S().sortAtIntake === true && S().targetOrange === true && S().profile === 2, JSON.stringify(S()));
      E.check('match tab summary', /P2 mountain sower · mục tiêu Cam · lọc màu/.test($('matchSet').textContent), $('matchSet').textContent);
      E.check('robot screen shows the profile', /P2/.test(E.st().oled.join('|')), E.st().oled.join('|'));
      sim.start();
      while (E.st().phaseT < 9.8 || E.st().phase === 'ready') E.tick(8);   // as the pilot: the first input right at 3:00
      while (E.st().phase !== 'run') E.tick();
      E.tap('R1');                                      // the first input: the robot's 3:00 starts
      E.check('after the start: settings locked, robot kept them', $('setProfile').querySelector('button').disabled && S().profile === 2 && S().targetOrange === true,
        JSON.stringify({ dis: $('setProfile').querySelector('button').disabled, p: S().profile }));
      E.click('t-match');
    },
  },
};
