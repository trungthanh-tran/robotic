// Build sim/index.html from simulator.html, embedding the real firmware so the
// page's "Arduino C++" export always matches firmware/robot/.
//   node build.js
//   {{FILE:path}}     -> the file's text
//   {{FILESET:dir}}   -> JSON {relative path: text} of every .ino/.h/.cpp under dir
const fs = require('fs'), path = require('path');
const walk = d => fs.readdirSync(d, { withFileTypes: true }).flatMap(e =>
  e.isDirectory() ? walk(path.join(d, e.name)) : /\.(ino|h|cpp)$/.test(e.name) ? [path.join(d, e.name)] : []);
const src = fs.readFileSync(path.join(__dirname, 'simulator.html'), 'utf8');
let out = src.replace(/\{\{FILE:([^}]+)\}\}/g, (_, f) => {
  const text = fs.readFileSync(path.join(__dirname, f), 'utf8');
  if (/<\/script/i.test(text)) throw new Error(f + ' contains </script');
  return text;
});
out = out.replace(/\{\{FILESET:([^}]+)\}\}/g, (_, d) => {
  const root = path.join(__dirname, d), map = {};
  for (const f of walk(root).sort()) map[path.relative(root, f).split(path.sep).join('/')] = fs.readFileSync(f, 'utf8');
  return JSON.stringify(map).replace(/<\//g, '<\/');
});
fs.writeFileSync(path.join(__dirname, 'index.html'), out);
console.log('wrote index.html', out.length, 'bytes');
