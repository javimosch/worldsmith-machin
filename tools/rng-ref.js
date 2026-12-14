// usage: node tools/rng-ref.js <upstream checkout>  > tests/rng.expected
const path = require('path');
global.window = { WS: { core: {} } };
require(path.resolve(process.argv[2], 'src/core/rng.js'));
const R = window.WS.core.rng;
const u = (x) => String(Math.round(x * 4294967296));
for (const seed of [0, 1, 7, 145237, 4294967295, 'terran']) {
  const r = R.create(seed), f = r.fork('terrain');
  const out = [String(r.seed)];
  for (let i = 0; i < 8; i++) out.push(u(r.next()));
  for (let i = 0; i < 4; i++) out.push(u(f.next()));
  out.push(String(r.int(3, 900)));
  console.log(out.join(' '));
}
