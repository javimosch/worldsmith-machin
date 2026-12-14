// usage: node tools/ref-layout.js <seed> <outdir>  -> upstream's terran layout for tests/layout_test.src:
// faces_<k>_<f>.f32 and list.f32 (raw little-endian float32), meta.txt ("key<TAB>value").
// The spec itself comes from tools/ref-spec.js.
const fs = require('fs'), path = require('path');
const load = require('./upstream');
(async () => {
  const WS = await load();
  const out = process.argv[3];
  fs.mkdirSync(out, { recursive: true });
  const l = WS.gen.terrain.buildLayout(WS.gen.createSpec('terran', Number(process.argv[2] ?? 7)));
  const raw = (name, a) => fs.writeFileSync(path.join(out, name), Buffer.from(a.buffer, a.byteOffset, a.byteLength));
  l.faces.forEach((set, k) => set.forEach((a, f) => raw(`faces_${k}_${f}.f32`, a)));
  raw('list.f32', l.listData);
  const meta = [['size', l.size], ['listWidth', l.listWidth], ['listHeight', l.listHeight], ['plates', l.plates]];
  for (const k in l.starts) meta.push([`starts.${k}`, l.starts[k]], [`counts.${k}`, l.counts[k]]);
  fs.writeFileSync(path.join(out, 'meta.txt'), meta.map((m) => m.join('\t')).join('\n') + '\n');
})();
