// Elevation bake, one cube face per draw. A first, much simpler stand-in for upstream's elevation shader
// (no plate tectonics, no erosion passes); only the noise and cube chunks are upstream's.
#include "noise"
#include "cube"
in vec2 vUv;
layout(location = 0) out vec4 oData;    // height, moisture, mountain mask, 0
layout(location = 1) out vec4 oNormal;  // object-space normal
uniform int uFace;
uniform float uFaceSize;
uniform int uSeed;
uniform float uContFreq, uWarp, uMountains, uSea, uRelief;

vec3 terrain(vec3 p) {
  uint s = uint(uSeed);
  vec3 off = hash3(ivec3(1, 2, 3), s) * 40.0;
  vec3 q = p * uContFreq + off;
  q += uWarp * fbmVec(q * 1.7, 4, s + 11u);
  float cont = fbm(q, 7, 0.55, s + 23u);
  float belt = smoothstep(0.02, 0.35, fbm(p * 2.3 + off, 4, 0.5, s + 37u));
  float mount = belt * smoothstep(-0.05, 0.2, cont);
  float h = cont + mount * uMountains * ridged(p * 7.0 + off, 8, 0.55, s + 41u);
  h += 0.09 * fbmEroded(p * 9.0 + off, 9, 0.52, 0.6, s + 53u);
  float moist = 0.5 + 0.9 * fbm(p * 2.8 + off.zxy + uWarp * fbmVec(p * 3.0, 3, s + 61u), 5, 0.55, s + 67u);
  // wet equator, dry subtropics, wet mid-latitudes
  float lat = abs(p.y);
  moist += 0.2 * exp(-lat * lat / 0.02) - 0.22 * exp(-pow(lat - 0.4, 2.0) / 0.014) + 0.1 * exp(-pow(lat - 0.72, 2.0) / 0.03);
  return vec3(h, clamp(moist, 0.0, 1.0), mount);
}

// surface point pushed out by the land height (the sea is flat)
vec3 surf(vec2 st) {
  vec3 d = cubeDir(uFace, st);
  return d * (1.0 + uRelief * max(terrain(d).x - uSea, 0.0));
}

void main() {
  vec2 st = gl_FragCoord.xy / uFaceSize;
  vec3 d = cubeDir(uFace, st);
  oData = vec4(terrain(d), 0.0);
  float e = 1.0 / uFaceSize;
  vec3 du = surf(st + vec2(e, 0.0)) - surf(st - vec2(e, 0.0));
  vec3 dv = surf(st + vec2(0.0, e)) - surf(st - vec2(0.0, e));
  vec3 n = normalize(cross(du, dv));
  oNormal = vec4(dot(n, d) < 0.0 ? -n : n, 0.0);
}
