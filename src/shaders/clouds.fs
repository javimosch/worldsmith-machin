// Cloud cover bake: warped fbm stretched along latitude, wound up by a few cyclones.
#include "noise"
#include "cube"
in vec2 vUv;
layout(location = 0) out vec4 oData;    // cover, height variation
layout(location = 1) out vec4 oUnused;
uniform int uFace, uSeed;
uniform float uFaceSize, uCover;

vec3 rotateAround(vec3 p, vec3 a, float ang) { return p * cos(ang) + cross(a, p) * sin(ang) + a * dot(a, p) * (1.0 - cos(ang)); }

void main() {
  uint s = uint(uSeed) + 977u;
  vec3 p = cubeDir(uFace, gl_FragCoord.xy / uFaceSize);
  vec3 q = p;
  float eye = 0.0;
  for (int i = 0; i < 7; i++) {
    vec3 c = normalize(hash3(ivec3(i, 5, 9), s) * 2.0 - 1.0);
    c.y *= 0.75; c = normalize(c);
    float d = length(p - c), r = 0.22 + 0.2 * hash1(ivec3(i, 1, 1), s);
    float w = exp(-d * d / (r * r));
    q = rotateAround(q, c, sign(c.y) * 3.2 * w * w);
    eye = max(eye, w * w);
  }
  vec3 st = q * vec3(1.0, 2.1, 1.0);
  st += 0.55 * fbmVec(q * 2.2, 4, s + 3u);
  float big = fbm(st * 1.7, 5, 0.55, s + 5u);
  float fine = fbm(st * 7.0 + 0.6 * fbmVec(q * 9.0, 3, s + 7u), 6, 0.6, s + 11u);
  float lat = p.y;
  float bands = 0.11 * exp(-lat * lat / 0.012) - 0.13 * exp(-pow(abs(lat) - 0.42, 2.0) / 0.02) + 0.09 * exp(-pow(abs(lat) - 0.75, 2.0) / 0.04);
  float v = big * 1.15 + fine * 0.85 + bands + eye * 0.22 + (uCover - 0.5);
  float cover = smoothstep(-0.12, 0.45, v);
  oData = vec4(cover, fine, 0.0, 0.0);
  oUnused = vec4(0.0);
}
