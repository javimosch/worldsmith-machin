// usage: node tools/ref-spec.js <seed>   -> upstream's terran spec, one "dotted.key<TAB>value" per line, sorted.
// Booleans are 1/0. Arrays use .0 .1 ... keys. This is the flat format the MFL port uses.
const load = require('./upstream');
(async () => {
  const WS = await load();
  const spec = WS.gen.createSpec('terran', Number(process.argv[2] ?? 7));
  const out = [];
  const walk = (v, k) => {
    if (v === null || v === undefined || typeof v === 'function') return;
    if (typeof v === 'object') { for (const x of Object.keys(v)) walk(v[x], k ? `${k}.${x}` : x); return; }
    out.push(`${k}\t${typeof v === 'boolean' ? Number(v) : v}`);
  };
  walk(spec, '');
  console.log(out.sort().join('\n'));
})();
