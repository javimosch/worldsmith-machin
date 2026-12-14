// From Worldsmith src/shaders/common.js, (c) 2026 Ovidiu Ionescu, MIT (see LICENSE).
// Noise after Inigo Quilez (MIT); pcg3d: Jarzynski & Olano, JCGT 9(3); hashU: Chris Wellons (Unlicense).
uint hashU(uint x) { x ^= x >> 16u; x *= 0x7feb352du; x ^= x >> 15u; x *= 0x846ca68bu; x ^= x >> 16u; return x; }
uvec3 pcg3d(uvec3 v) {
  v = v * 1664525u + 1013904223u;
  v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
  v ^= v >> 16u;
  v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
  return v;
}
vec3 hash3(ivec3 c, uint seed) { uvec3 h = pcg3d(uvec3(c) + uvec3(seed, seed * 1597334677u, seed * 3812015801u)); return vec3(h >> 8u) * (1.0 / 16777216.0); }
float hash1(ivec3 c, uint seed) { return hash3(c, seed ^ 0x5bd1e995u).x; }
vec3 hash31(float p, uint seed) { return hash3(ivec3(int(floor(p)), 17, 31), seed); }
float hash11(float p) { return float(hashU(floatBitsToUint(p)) >> 8u) * (1.0 / 16777216.0); }
float hash12(vec2 p) { uvec2 q = floatBitsToUint(p); return float(hashU(q.x ^ hashU(q.y)) >> 8u) * (1.0 / 16777216.0); }
