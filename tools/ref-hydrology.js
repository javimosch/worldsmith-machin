// usage: node tools/ref-hydrology.js <outdir> [case ...]
// Runs upstream's runHydrology on a deterministic synthetic elevation and dumps inputs and outputs for
// tests/hydrology_test.src. One directory per case; numbers are written with JS shortest round-trip formatting.
const fs = require('fs'), path = require('path');
const load = require('./upstream');

// [name, size, spec type, seed, spec overrides, drainage size, drainage minCells]
const CASES = [
  ['terran32', 32, 'terran', 7, {}, 64, 4],
  ['terran64', 64, 'terran', 1, {}, 64, 4],
  ['tidal64', 64, 'terran', 2, { 'display.tidallyLocked': true }, 128, 4],
  ['dry64', 64, 'terran', 3, { 'terrain.canyons.strength': 0.5 }, 96, 4],
  ['lava64', 64, 'terran', 4, { 'ocean.enabled': false, 'terrain.lava.enabled': true, 'hydrology.rivers.liquid': false }, 64, 4],
  ['nosea64', 64, 'terran', 5, { 'ocean.enabled': false }, 128, 4],
  ['talus64', 64, 'terran', 6, { 'hydrology.erosion.talus': 1.5, 'hydrology.lakes.minCells': 1 }, 64, 0],
  ['terran160', 160, 'terran', 8, {}, 256, 4],
  ['terran256', 256, 'terran', 7, {}, 512, 4],
];

// value noise on the cube directions: + - * / sqrt and integer hashing only
function elevation(size, seed) {
  const hash = (a, b, c) => {
    let h = Math.imul(a, 0x1f123bb5) ^ Math.imul(b, 0x5f356495) ^ Math.imul(c, 0x2c1b3c6d) ^ seed;
    h = Math.imul(h ^ (h >>> 16), 0x45d9f3b);
    h = Math.imul(h ^ (h >>> 16), 0x45d9f3b);
    return ((h ^ (h >>> 16)) >>> 0) / 4294967296;
  };
  const lerp = (a, b, t) => a + (b - a) * t;
  const noise = (x, y, z) => {
    const i = Math.floor(x), j = Math.floor(y), k = Math.floor(z), u = x - i, v = y - j, w = z - k;
    const e = (dj, dk) => lerp(hash(i, j + dj, k + dk), hash(i + 1, j + dj, k + dk), u);
    return lerp(lerp(e(0, 0), e(1, 0), v), lerp(e(0, 1), e(1, 1), v), w) - 0.5;
  };
  const out = new Float32Array(6 * size * size);
  for (let f = 0; f < 6; f++) for (let j = 0; j < size; j++) for (let i = 0; i < size; i++) {
    const u = (i + 0.5) / size * 2 - 1, v = (j + 0.5) / size * 2 - 1;
    const d = [[1, -v, -u], [-1, -v, u], [u, 1, v], [u, -1, -v], [u, -v, 1], [-u, -v, -1]][f];
    const l = Math.sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    let s = 0, a = 0.5, q = 2;
    for (let o = 0; o < 6; o++) { s += a * noise(d[0] / l * q, d[1] / l * q, d[2] / l * q); a *= 0.55; q *= 2.1; }
    out[f * size * size + j * size + i] = s;
  }
  return out;
}

(async () => {
  const [outdir, ...only] = process.argv.slice(2);
  const WS = await load();
  // the worker body, rebuilt outside the vm context: the same code, several times faster than through vm globals
  const core = new Function(`return (${WS.gen.terrain.hydrologyCore.toString()})()`)();
  for (const [name, size, type, seed, over, dsize, minCells] of CASES) {
    if (only.length && !only.includes(name)) continue;
    const spec = WS.gen.createSpec(type, seed);
    for (const [k, v] of Object.entries(over)) {
      const keys = k.split('.'), last = keys.pop();
      keys.reduce((o, x) => (o[x] = o[x] || {}), spec)[last] = v;
    }
    const flat = [];
    const walk = (v, k) => {
      if (v === null || v === undefined || typeof v === 'function') return;
      if (typeof v === 'object') { for (const x of Object.keys(v)) walk(v[x], k ? `${k}.${x}` : x); return; }
      flat.push(`${k}\t${typeof v === 'boolean' ? Number(v) : v}`);
    };
    walk(spec, '');

    // same as baker.js runWorld
    const hp = spec.hydrology, wet = hp.enabled;
    const lava = spec.terrain.lava.enabled && spec.terrain.lava.seas > 0;
    const dry = spec.terrain.canyons.strength > 0.4 || !hp.rivers.liquid;
    const cl = spec.climate;
    const params = {
      seed: spec.noiseSeed & 0x7fffffff,
      oceanCoverage: spec.ocean.enabled ? Math.max(0.001, spec.ocean.coverage) : (lava ? spec.terrain.lava.seas : null),
      seaLevelBias: hp.seaLevelBias,
      erosion: wet ? Object.assign({}, hp.erosion) : { iterations: 0, strength: 0, thermal: 0, deposition: 0 },
      rivers: { enabled: wet && hp.rivers.enabled, density: hp.rivers.density, minMoisture: dry ? -1 : 0.02, rainFloor: dry ? 0.7 : 0.08 },
      lakes: { enabled: wet && hp.lakes.enabled && !dry, minCells: hp.lakes.minCells },
      climate: {
        tidallyLocked: !!spec.display.tidallyLocked, substellar: [1, 0, 0], axialTilt: spec.display.axialTilt,
        equatorTemp: cl.equatorTemp, poleTemp: cl.poleTemp, lapseRate: cl.lapseRate, humidity: cl.humidity,
        windStrength: cl.windStrength, itczWidth: cl.itczWidth, orographic: cl.orographic, noise: cl.noise,
      },
    };
    const elev = elevation(size, seed * 7919);
    const t0 = performance.now();
    const o = core.run({ size, elevation: elev.slice(), params });
    const ms = performance.now() - t0;

    const dir = path.join(outdir, name);
    fs.mkdirSync(dir, { recursive: true });
    const put = (file, a) => fs.writeFileSync(path.join(dir, file), Array.from(a, String).join('\n'));
    fs.writeFileSync(path.join(dir, 'spec.tsv'), flat.sort().join('\n'));
    put('elevation.txt', elev);
    for (const f of ['delta', 'lake', 'flow', 'temperature', 'moisture', 'playa', 'rivers']) put(`${f}.txt`, o[f]);
    put('scalars.txt', [o.seaLevel, o.datum, o.stats.landFraction, o.stats.lakeFraction, o.stats.meanTemperature, o.stats.riverSegments]);
    put('size.txt', [size]);
    // runDrainage as baker.js calls it, on a synthetic final height; talus64 is all land (no outlets)
    const height = elevation(dsize, seed * 7919);
    for (let i = 0; i < height.length; i++) height[i] += (name === 'talus64' ? 2 : 0) - o.seaLevel;
    const t1 = performance.now();
    const d = core.drainage({ size: dsize, height, hydroSize: size, moisture: o.moisture, seed: spec.noiseSeed & 0x7fffffff, dry: !hp.rivers.liquid, minCells });
    console.log(`${name}: drainage ${dsize} js ${(performance.now() - t1).toFixed(0)} ms, ${d.count} segments`);
    put('d_height.txt', height);
    for (const f of ['flow', 'fan', 'prov', 'basin', 'segA', 'segB']) put(`d_${f}.txt`, d[f]);
    put('d_scalars.txt', [dsize, minCells, d.count]);
    let lakes = 0, playas = 0;
    for (let i = 0; i < o.lake.length; i++) { if (o.lake[i] > -9) lakes++; if (o.playa[i] > 0) playas++; }
    console.log(`${name}: js ${ms.toFixed(0)} ms, ${o.stats.riverSegments} segments, ${lakes} lake cells, ${playas} playa cells, sea ${o.seaLevel.toFixed(4)}`);
  }
})();
