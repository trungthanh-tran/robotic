// End-to-end matches in the real simulator page (sim/index.html), headless Edge.
//   node sim/test/e2e/run.js                 every scenario in scenarios.js
//   node sim/test/e2e/run.js fire sower      only these
//   EDGE="C:/path/to/msedge.exe" node ...     other browser (Chrome works too)
//   E2E_SEED=42 node ...                      other ball layout (each scenario has its own default seed)
//   E2E_VERBOSE=1 (passed checks and notes) / 2 (also every log line)
// Each scenario runs in its own copy of index.html in a fresh temp folder, with
// pilot.js and the scenario injected after the page script. The page reports
// back through document.title ("E2E ok" / "E2E FAIL") and a <pre id="e2e-out">
// with JSON, read from --dump-dom. Not part of run_all.sh (needs a browser).
const fs = require('fs'), os = require('os'), path = require('path'), { spawnSync } = require('child_process');

const SIM = path.join(__dirname, '..', '..');
const EDGE = process.env.EDGE || [
  'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',
  'C:/Program Files/Microsoft/Edge/Application/msedge.exe',
  'C:/Program Files/Google/Chrome/Application/chrome.exe',
  '/usr/bin/microsoft-edge', '/usr/bin/google-chrome', '/usr/bin/chromium',
].find(p => fs.existsSync(p));
if (!EDGE) { console.error('no Edge / Chrome found: set EDGE=path'); process.exit(2); }

// rebuild index.html first, so the page matches simulator.html and firmware/
spawnSync(process.execPath, [path.join(SIM, 'build.js')], { stdio: 'ignore' });
const page = fs.readFileSync(path.join(SIM, 'index.html'), 'utf8');
const head = fs.readFileSync(path.join(__dirname, 'head.js'), 'utf8');
const pilot = fs.readFileSync(path.join(__dirname, 'pilot.js'), 'utf8');
const scenarios = require('./scenarios.js');
const want = process.argv.slice(2);
const names = Object.keys(scenarios).filter(n => !want.length || want.includes(n));
if (!names.length) { console.error('unknown scenario; have: ' + Object.keys(scenarios).join(', ')); process.exit(2); }

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'robot-e2e-'));
let failed = 0;
for (const name of names) {
  const sc = scenarios[name];
  let fn = sc.run.toString();
  if (!/^(function\b|\(|[\w$]+\s*=>)/.test(fn)) fn = 'function ' + fn;   // method shorthand "run(E) {...}"
  const html = page
    .replace('<head>', '<head>\n<script>window.__E2E_SEED = ' + ((process.env.E2E_SEED || sc.seed) | 0) + ';\n' + head + '\n</script>')
    .replace(/<\/body>/, () => '<script>\n' + pilot + '\nE2E.run(' + JSON.stringify(name) + ', ' + fn + ', ' + JSON.stringify({ profile: sc.profile, patch: sc.patch }) + ');\n</script>\n</body>');
  const file = path.join(tmp, name + '.html');
  fs.writeFileSync(file, html);
  const t0 = Date.now();
  const r = spawnSync(EDGE, ['--headless', '--disable-gpu', '--no-first-run', '--allow-file-access-from-files',
    '--user-data-dir=' + path.join(tmp, 'profile-' + name), '--virtual-time-budget=60000', '--dump-dom',
    'file:///' + file.split(path.sep).join('/')], { encoding: 'utf8', maxBuffer: 64 << 20, timeout: 600000 });
  const dom = r.stdout || '';
  const title = (dom.match(/<title>([^<]*)<\/title>/) || [, '?'])[1];
  const m = dom.match(/<pre id="e2e-out">([\s\S]*?)<\/pre>/);
  let out = null;
  try { out = m && JSON.parse(m[1].replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&quot;/g, '"').replace(/&amp;/g, '&')); } catch (e) { out = null; }
  const secs = ((Date.now() - t0) / 1000).toFixed(0);
  if (!out) {
    failed++;
    console.log('FAIL  ' + name.padEnd(10) + ' no result (title "' + title + '", ' + secs + ' s) ' + (r.error ? r.error.message : (r.stderr || '').slice(0, 300)));
    continue;
  }
  const bad = out.checks.filter(c => !c.ok);
  if (bad.length || out.errors.length) failed++;
  console.log((bad.length || out.errors.length ? 'FAIL  ' : 'ok    ') + name.padEnd(10) + ' ' + out.summary + '  (' + secs + ' s)');
  for (const c of bad) console.log('      FAIL ' + c.what + (c.info ? ': ' + c.info : ''));
  for (const e of out.errors) console.log('      JS error: ' + e);
  for (const k of out.notes.filter(n => n.startsWith('KNOWN'))) console.log('      ' + k);
  if (process.env.E2E_VERBOSE) {
    for (const c of out.checks.filter(c => c.ok)) console.log('      ok   ' + c.what + (c.info ? ': ' + c.info : ''));
    for (const l of out.notes.filter(n => !n.startsWith('KNOWN'))) console.log('      note ' + l);
    if (process.env.E2E_VERBOSE === '2') for (const l of out.logs) console.log('      log  ' + l);
  }
  fs.writeFileSync(path.join(tmp, name + '.json'), JSON.stringify(out, null, 1));
}
console.log(failed ? failed + ' scenario(s) FAILED' : 'all scenarios passed');
console.log('details (JSON per scenario): ' + tmp);
process.exit(failed ? 1 : 0);
