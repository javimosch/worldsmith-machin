// From Worldsmith src/shaders/common.js, (c) 2026 Ovidiu Ionescu, MIT (see LICENSE).
// Noise after Inigo Quilez (MIT); pcg3d: Jarzynski & Olano, JCGT 9(3); hashU: Chris Wellons (Unlicense).
#include "common"
#include "hash"
const mat3 NOISE_ROT = mat3(0.00, 0.80, 0.60, -0.80, 0.36, -0.48, -0.60, -0.48, 0.64);
vec3 gradAt(ivec3 c, uint seed) { return hash3(c, seed) * 2.0 - 1.0; }
#ifdef NOISE_LOOP
// The eight corners are a loop with a uniform bound (uZero), not written out: noise is inlined at every call site and
// eight copies of the hash at each made the D3D compiler on Windows take minutes. The operations per corner and the
// blend are the written-out ones.
float gnoise(vec3 x, uint seed) {
  vec3 p = floor(x), w = x - p; ivec3 i = ivec3(p);
  vec3 u = w * w * w * (w * (w * 6.0 - 15.0) + 10.0);
  float v[8];
  for (int c = uZero; c < 8; c++) {
    ivec3 o = ivec3(c & 1, (c >> 1) & 1, c >> 2);
    v[c] = dot(gradAt(i + o, seed), w - vec3(o));
  }
  return mix(mix(mix(v[0], v[1], u.x), mix(v[2], v[3], u.x), u.y), mix(mix(v[4], v[5], u.x), mix(v[6], v[7], u.x), u.y), u.z);
}
// returns vec4(value, gradient)
vec4 gnoised(vec3 x, uint seed) {
  vec3 p = floor(x), w = x - p; ivec3 i = ivec3(p);
  vec3 u = w * w * w * (w * (w * 6.0 - 15.0) + 10.0);
  vec3 du = 30.0 * w * w * (w * (w - 2.0) + 1.0);
  vec3 G[8]; float V[8];
  for (int c = uZero; c < 8; c++) {
    ivec3 o = ivec3(c & 1, (c >> 1) & 1, c >> 2);
    G[c] = gradAt(i + o, seed);
    V[c] = dot(G[c], w - vec3(o));
  }
  vec3 ga = G[0], gb = G[1], gc = G[2], gd = G[3], ge = G[4], gf = G[5], gg = G[6], gh = G[7];
  float va = V[0], vb = V[1], vc = V[2], vd = V[3], ve = V[4], vf = V[5], vg = V[6], vh = V[7];
#else
float gnoise(vec3 x, uint seed) {
  vec3 p = floor(x), w = x - p; ivec3 i = ivec3(p);
  vec3 u = w * w * w * (w * (w * 6.0 - 15.0) + 10.0);
  float va = dot(gradAt(i, seed), w);
  float vb = dot(gradAt(i + ivec3(1, 0, 0), seed), w - vec3(1, 0, 0));
  float vc = dot(gradAt(i + ivec3(0, 1, 0), seed), w - vec3(0, 1, 0));
  float vd = dot(gradAt(i + ivec3(1, 1, 0), seed), w - vec3(1, 1, 0));
  float ve = dot(gradAt(i + ivec3(0, 0, 1), seed), w - vec3(0, 0, 1));
  float vf = dot(gradAt(i + ivec3(1, 0, 1), seed), w - vec3(1, 0, 1));
  float vg = dot(gradAt(i + ivec3(0, 1, 1), seed), w - vec3(0, 1, 1));
  float vh = dot(gradAt(i + ivec3(1, 1, 1), seed), w - vec3(1, 1, 1));
  return mix(mix(mix(va, vb, u.x), mix(vc, vd, u.x), u.y), mix(mix(ve, vf, u.x), mix(vg, vh, u.x), u.y), u.z);
}
// returns vec4(value, gradient)
vec4 gnoised(vec3 x, uint seed) {
  vec3 p = floor(x), w = x - p; ivec3 i = ivec3(p);
  vec3 u = w * w * w * (w * (w * 6.0 - 15.0) + 10.0);
  vec3 du = 30.0 * w * w * (w * (w - 2.0) + 1.0);
  vec3 ga = gradAt(i, seed), gb = gradAt(i + ivec3(1, 0, 0), seed), gc = gradAt(i + ivec3(0, 1, 0), seed), gd = gradAt(i + ivec3(1, 1, 0), seed);
  vec3 ge = gradAt(i + ivec3(0, 0, 1), seed), gf = gradAt(i + ivec3(1, 0, 1), seed), gg = gradAt(i + ivec3(0, 1, 1), seed), gh = gradAt(i + ivec3(1, 1, 1), seed);
  float va = dot(ga, w), vb = dot(gb, w - vec3(1, 0, 0)), vc = dot(gc, w - vec3(0, 1, 0)), vd = dot(gd, w - vec3(1, 1, 0));
  float ve = dot(ge, w - vec3(0, 0, 1)), vf = dot(gf, w - vec3(1, 0, 1)), vg = dot(gg, w - vec3(0, 1, 1)), vh = dot(gh, w - vec3(1, 1, 1));
#endif
  float k1 = vb - va, k2 = vc - va, k3 = ve - va, k4 = va - vb - vc + vd, k5 = va - vc - ve + vg, k6 = va - vb - ve + vf, k7 = -va + vb + vc - vd + ve - vf - vg + vh;
  float v = va + u.x * k1 + u.y * k2 + u.z * k3 + u.x * u.y * k4 + u.y * u.z * k5 + u.z * u.x * k6 + u.x * u.y * u.z * k7;
  vec3 g = ga + u.x * (gb - ga) + u.y * (gc - ga) + u.z * (ge - ga) + u.x * u.y * (ga - gb - gc + gd) + u.y * u.z * (ga - gc - ge + gg)
    + u.z * u.x * (ga - gb - ge + gf) + u.x * u.y * u.z * (-ga + gb + gc - gd + ge - gf - gg + gh)
    + du * vec3(k1 + u.y * k4 + u.z * k6 + u.y * u.z * k7, k2 + u.z * k5 + u.x * k4 + u.z * u.x * k7, k3 + u.x * k6 + u.y * k5 + u.x * u.y * k7);
  return vec4(v, g);
}
float fbm(vec3 p, int oct, float gain, uint seed) {
  float s = 0.0, a = 0.5;
  for (int i = uZero; i < oct; i++) { s += a * gnoise(p, seed + uint(i) * 131u); p = NOISE_ROT * p * 2.03; a *= gain; }
  return s;
}
// fbm whose octaves fade out once their feature size drops below 'footprint' (in noise space) -> no aliasing
float fbmAA(vec3 p, int oct, float gain, uint seed, float footprint) {
  float s = 0.0, a = 0.5, f = 1.0;
  for (int i = uZero; i < oct; i++) {
    float w = 1.0 - smoothstep(0.35, 0.9, footprint * f);
    if (w <= 0.0) break;
    s += a * w * gnoise(p, seed + uint(i) * 131u); p = NOISE_ROT * p * 2.03; a *= gain; f *= 2.03;
  }
  return s;
}
// ridged multifractal, ~[0,1]
float ridged(vec3 p, int oct, float gain, uint seed) {
  float s = 0.0, a = 0.5, prev = 1.0;
  for (int i = uZero; i < oct; i++) {
    float n = 1.0 - abs(gnoise(p, seed + uint(i) * 131u)); n *= n;
    s += a * n * prev; prev = clamp(n * 1.8, 0.0, 1.0); p = NOISE_ROT * p * 2.07; a *= gain;
  }
  return s;
}
// derivative-damped fbm: flat valleys, sharp ridges, erosion-like (after I. Quilez's idea)
float fbmEroded(vec3 p, int oct, float gain, float damp, uint seed) {
  float s = 0.0, a = 0.5; vec3 d = vec3(0.0); mat3 acc = mat3(1.0);
  for (int i = uZero; i < oct; i++) {
    vec4 n = gnoised(p, seed + uint(i) * 131u);
    d += transpose(acc) * n.yzw;
    s += a * n.x / (1.0 + damp * dot(d, d));
    p = NOISE_ROT * p * 2.01; acc = NOISE_ROT * acc; a *= gain;
  }
  return s;
}
float billow(vec3 p, int oct, float gain, uint seed) {
  float s = 0.0, a = 0.5;
  for (int i = uZero; i < oct; i++) { s += a * (abs(gnoise(p, seed + uint(i) * 131u)) * 2.0 - 0.6); p = NOISE_ROT * p * 2.03; a *= gain; }
  return s;
}
vec3 noiseVec(vec3 p, uint seed) { return vec3(gnoise(p, seed), gnoise(p + vec3(19.1, 7.3, 3.7), seed + 7u), gnoise(p + vec3(5.2, 31.7, 11.9), seed + 13u)); }
vec3 fbmVec(vec3 p, int oct, uint seed) { return vec3(fbm(p, oct, 0.5, seed), fbm(p + vec3(19.1, 7.3, 3.7), oct, 0.5, seed + 7u), fbm(p + vec3(5.2, 31.7, 11.9), oct, 0.5, seed + 13u)); }
// divergence-free tangential flow on the unit sphere: p x grad(psi)
vec3 curlSphere(vec3 p, float freq, uint seed) { vec4 n = gnoised(p * freq, seed); return cross(p, n.yzw); }
// cellular noise: x = F1, y = F2, z = random id [0,1) of nearest cell, w = second id
vec4 worley(vec3 x, uint seed, float jitter) {
  vec3 p = floor(x), f = x - p; ivec3 ip = ivec3(p);
  float f1 = 64.0, f2 = 64.0; ivec3 best = ip; ivec3 second = ip;
  for (int k = -1 + uZero; k <= 1; k++) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    ivec3 o = ivec3(i, j, k);
    vec3 r = vec3(o) + 0.5 + (hash3(ip + o, seed) - 0.5) * jitter - f;
    float d = dot(r, r);
    if (d < f1) { f2 = f1; second = best; f1 = d; best = ip + o; } else if (d < f2) { f2 = d; second = ip + o; }
  }
  return vec4(sqrt(f1), sqrt(f2), hash1(best, seed), hash1(second, seed));
}
// distance to Voronoi cell border (accurate), x = border distance, y = id, z = F1
vec3 voronoiBorder(vec3 x, uint seed, float jitter) {
  vec3 p = floor(x), f = x - p; ivec3 ip = ivec3(p);
  ivec3 mg = ivec3(0); vec3 mr = vec3(0.0); float md = 64.0;
  for (int k = -1 + uZero; k <= 1; k++) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    ivec3 g = ivec3(i, j, k);
    vec3 r = vec3(g) + 0.5 + (hash3(ip + g, seed) - 0.5) * jitter - f;
    float d = dot(r, r);
    if (d < md) { md = d; mr = r; mg = g; }
  }
  float F1 = sqrt(md); md = 64.0;
  for (int k = -1 + uZero; k <= 1; k++) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    ivec3 g = mg + ivec3(i, j, k);
    vec3 r = vec3(g) + 0.5 + (hash3(ip + g, seed) - 0.5) * jitter - f;
    vec3 d = r - mr;
    if (dot(d, d) > 1e-5) md = min(md, dot(0.5 * (mr + r), normalize(d)));
  }
  return vec3(md, hash1(ip + mg, seed), F1);
}
