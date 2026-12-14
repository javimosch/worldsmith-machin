#!/bin/sh
# Compares sp_spec (src/spec*.src) with upstream's createSpec('terran', seed). usage: tools/ref-spec-test.sh [seed...]
set -e
cd "$(dirname "$0")/.."
[ $# -gt 0 ] || set -- 0 1 7 42 145237
mkdir -p build
timeout 30 machin encode src/rng.src src/spec*.src tests/spec_test.src > build/spec_test.mfl
timeout 30 machin build build/spec_test.mfl -o build/spec_test >/dev/null
timeout 30 ./build/spec_test "$@" > build/spec_test.out
timeout 30 node -e '
const fs = require("fs");
const walk = (v, k, out) => {   // same flattening as tools/ref-spec.js
  if (v === null || v === undefined || typeof v === "function") return out;
  if (typeof v === "object") { for (const x of Object.keys(v)) walk(v[x], k ? `${k}.${x}` : x, out); return out; }
  return out.set(k, String(typeof v === "boolean" ? Number(v) : v));
};
const got = {}; let cur;
for (const line of fs.readFileSync("build/spec_test.out", "utf8").split("\n")) {
  if (line.startsWith("# ")) cur = got[line.slice(2)] = new Map();
  else if (line) { const i = line.indexOf("\t"); cur.set(line.slice(0, i), line.slice(i + 1)); }
}
const skipped = /^(name$|physical\.|game\.)/;
(async () => {
const WS = await require("./tools/upstream")();
let bad = 0;
for (const seed of process.argv.slice(1)) {
  const ref = walk(WS.gen.createSpec("terran", Number(seed)), "", new Map());
  for (const k of ref.keys()) if (skipped.test(k)) ref.delete(k);
  const mine = got[seed], miss = [];
  for (const [k, v] of ref) {
    const m = mine.get(k);
    if (m === undefined) { miss.push(`${k}: missing (upstream ${v})`); continue; }
    const a = Number(v), b = Number(m);
    const same = v !== "" && !Number.isNaN(a) ? Math.abs(a - b) <= 1e-9 * Math.max(1, Math.abs(a)) : v === m;
    if (!same) miss.push(`${k}: upstream ${v} got ${m}`);
  }
  for (const k of mine.keys()) if (!ref.has(k)) miss.push(`${k}: extra (${mine.get(k)})`);
  if (miss.length || process.argv.length <= 11) console.log(`seed ${seed}: ${ref.size} keys, ${miss.length} mismatches`);
  for (const line of miss.slice(0, 60)) console.log("  " + line);
  bad += miss.length;
}
console.log(`${process.argv.length - 1} seeds, ${bad} mismatching keys`);
process.exit(bad ? 1 : 0);
})();
' "$@"
