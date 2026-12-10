// Setting sweeps in the real simulator page (headless Edge), like the e2e runner.
//   node sim/test/bench/run.js                                   default grid (below)
//   node sim/test/bench/run.js APPROACH_KP=0.002,0.004 APPROACH_MAX=0.45   own grid (every combination)
//   node sim/test/bench/run.js HAS_LINE_SENSORS=false,true                 on/off settings too
//   BENCH_JOBS=4 (browsers at once)  BENCH_SEEDS=23,7 (ball layouts; each set runs once per seed)
// Every set of values is patched into the robot program in the page's code tab (cfg), then
// approach.js runs its trials; the table ranks the sets: balls in the wanted slot first,
// then failed approaches, then time to the release point. Only the page is changed: nothing
// in the repo. Not part of run_all.sh (needs a browser, takes minutes).
const fs = require('fs'), os = require('os'), path = require('path'), { spawn, spawnSync } = require('child_process');

const SIM = path.join(__dirname, '..', '..'), E2E = path.join(__dirname, '..', 'e2e');
const EDGE = process.env.EDGE || [
  'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',
  'C:/Program Files/Microsoft/Edge/Application/msedge.exe',
  'C:/Program Files/Google/Chrome/Application/chrome.exe',
  '/usr/bin/microsoft-edge', '/usr/bin/google-chrome', '/usr/bin/chromium',
].find(p => fs.existsSync(p));
if (!EDGE) { console.error('no Edge / Chrome found: set EDGE=path'); process.exit(2); }

// default grid. APPROACH_MIN is not swept: the simulator's wheels have no dead band, so it
// cannot tell the least power that moves a real TT motor (measure it on the robot).
const DEFAULT_GRID = {
  APPROACH_KP: [0.0015, 0.002, 0.003, 0.004, 0.006],
  APPROACH_MAX: [0.35, 0.45, 0.6],
  APPROACH_SETTLE_MS: [150, 300],
};
const args = process.argv.slice(2).filter(a => a.includes('='));
const val = x => x === 'true' ? true : x === 'false' ? false : Number(x);   // numbers and on/off flags (HAS_*)
const grid = args.length ? Object.fromEntries(args.map(a => { const [k, v] = a.split('='); return [k, v.split(',').map(val)]; })) : DEFAULT_GRID;
const seeds = (process.env.BENCH_SEEDS || '23').split(',').map(Number);
const JOBS = +(process.env.BENCH_JOBS || 4);

spawnSync(process.execPath, [path.join(SIM, 'build.js')], { stdio: 'ignore' });
const page = fs.readFileSync(path.join(SIM, 'index.html'), 'utf8');
const head = fs.readFileSync(path.join(E2E, 'head.js'), 'utf8');
const pilot = fs.readFileSync(path.join(E2E, 'pilot.js'), 'utf8');
const bench = require('./approach.js').toString();

// current values in the page program: "NAME: value," inside cfg
const cur = {};
for (const k of Object.keys(grid)) {
  const m = new RegExp('\\b' + k + ': (true|false|-?[\\d.]+)([,\\s])').exec(page);
  if (!m) { console.error('setting ' + k + ' not found in the simulator cfg'); process.exit(2); }
  cur[k] = { text: m[0], value: val(m[1]), sep: m[2] };
}
let sets = [{}];
for (const [k, vs] of Object.entries(grid)) sets = sets.flatMap(s => vs.map(v => Object.assign({}, s, { [k]: v })));
const jobs = [];
for (const set of sets) for (const seed of seeds) jobs.push({ set, seed });
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'robot-bench-'));
console.log(sets.length + ' sets x ' + seeds.length + ' seed(s), ' + JOBS + ' browsers at once; current: ' +
  Object.keys(grid).map(k => k + '=' + cur[k].value).join(' '));

function runJob(job, i) {
  const patch = Object.entries(job.set).filter(([k, v]) => v !== cur[k].value).map(([k, v]) => [cur[k].text, k + ': ' + v + cur[k].sep]);
  const html = page
    .replace('<head>', '<head>\n<script>window.__E2E_SEED = ' + job.seed + ';\n' + head + '\n</script>')
    .replace(/<\/body>/, () => '<script>\n' + pilot + '\nE2E.run("bench", ' + bench + ', ' + JSON.stringify({ profile: 2, patch }) + ');\n</script>\n</body>');
  const file = path.join(tmp, 'job' + i + '.html');
  fs.writeFileSync(file, html);
  return new Promise(resolve => {
    const p = spawn(EDGE, ['--headless', '--disable-gpu', '--no-first-run', '--allow-file-access-from-files',
      '--user-data-dir=' + path.join(tmp, 'profile' + i), '--virtual-time-budget=60000', '--dump-dom',
      'file:///' + file.split(path.sep).join('/')]);
    let dom = '';
    p.stdout.on('data', d => { dom += d; });
    const timer = setTimeout(() => p.kill(), 600000);
    p.on('close', () => {
      clearTimeout(timer);
      const m = dom.match(/<pre id="e2e-out">([\s\S]*?)<\/pre>/);
      let out = null;
      try { out = m && JSON.parse(m[1].replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&quot;/g, '"').replace(/&amp;/g, '&')); } catch (e) { out = null; }
      const note = out && out.notes.find(n => n.startsWith('BENCH '));
      job.trials = note ? JSON.parse(note.slice(6)) : null;
      job.errors = out ? out.errors.concat(out.checks.filter(c => !c.ok).map(c => c.what + ': ' + c.info)) : ['no result'];
      resolve();
    });
  });
}

(async () => {
  let next = 0, doneN = 0;
  await Promise.all(Array.from({ length: Math.min(JOBS, jobs.length) }, async () => {
    while (next < jobs.length) {
      const i = next++;
      await runJob(jobs[i], i);
      process.stdout.write('\r' + (++doneN) + '/' + jobs.length + ' runs');
    }
  }));
  console.log('');
  const avg = a => a.length ? a.reduce((x, y) => x + y, 0) / a.length : NaN;
  const rows = sets.map(set => {
    const js = jobs.filter(j => j.set === set), tr = js.flatMap(j => j.trials || []);
    const balls = tr.reduce((a, t) => a + (t.steps ? 3 : t.n), 0), correct = tr.reduce((a, t) => a + t.correct, 0);
    const fails = tr.filter(t => !t.done).length, plain = tr.filter(t => !t.steps && t.reach !== null);
    return { set, trials: tr.length, broken: js.filter(j => !j.trials || j.errors.length).length, errors: js.flatMap(j => j.errors),
      acc: balls ? correct / balls : 0, fails,
      reach: avg(plain.map(t => t.reach)),                                   // R3 to the release point, plain approach
      total: avg(tr.map(t => t.time)),                                       // R3 to done, every trial
      err: avg(plain.map(t => Math.abs(t.dReach[0] - 50))),                  // distance error when the release starts
      over: Math.max(0, ...plain.map(t => t.minD === null ? 0 : 50 - t.minD)) };   // plain approach: worst overshoot past APPROACH_TARGET_MM
  });
  rows.sort((a, b) => (b.trials - a.trials) || (b.acc - a.acc) || (a.fails - b.fails) || (a.total - b.total));
  const keys = Object.keys(grid);
  console.log(keys.map(k => k.padEnd(20)).join('') + 'trials  in slot  failed  reach s  total s  err mm  overshoot mm');
  for (const r of rows) {
    const mark = keys.every(k => r.set[k] === cur[k].value) ? '  <- current' : '';
    console.log(keys.map(k => String(r.set[k]).padEnd(20)).join('') + String(r.trials).padEnd(8) + ((r.acc * 100).toFixed(0) + '%').padEnd(9) +
      String(r.fails).padEnd(8) + r.reach.toFixed(2).padEnd(9) + r.total.toFixed(2).padEnd(9) + r.err.toFixed(1).padEnd(8) + r.over.toFixed(0) + mark +
      (r.broken ? '  (' + r.broken + ' broken run: ' + r.errors.slice(0, 2).join(' | ') + ')' : ''));
  }
  fs.writeFileSync(path.join(tmp, 'results.json'), JSON.stringify(jobs.map(j => ({ set: j.set, seed: j.seed, trials: j.trials, errors: j.errors })), null, 1));
  console.log('details: ' + path.join(tmp, 'results.json'));
})();
