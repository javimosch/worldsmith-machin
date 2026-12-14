// The baked planet as a ray-traced sphere lit by one sun.
#include "noise"
in vec2 vUv;
out vec4 oColor;
uniform samplerCube uData, uNormal;
uniform vec3 uCamPos, uRight, uUp, uForward, uSunDir;
uniform float uTanHalfFov, uAspect, uSea;
uniform int uSeed;

vec3 landColor(float h, float moist, float temp, float mount) {
  vec3 desert = vec3(0.45, 0.31, 0.16), grass = vec3(0.11, 0.18, 0.04), forest = vec3(0.025, 0.08, 0.025);
  vec3 tundra = vec3(0.17, 0.15, 0.11), rock = vec3(0.16, 0.13, 0.11), snow = vec3(0.78, 0.81, 0.86);
  vec3 c = mix(desert, grass, smoothstep(0.34, 0.5, moist));
  c = mix(c, forest, smoothstep(0.52, 0.68, moist));
  c = mix(c, tundra, smoothstep(0.38, 0.22, temp));
  c = mix(c, rock, smoothstep(0.14, 0.34, h));
  c = mix(c, snow, smoothstep(0.2, 0.12, temp - h * 0.35 * mount));
  return c;
}

void main() {
  vec2 ndc = vUv * 2.0 - 1.0;
  vec3 rd = normalize(uForward + ndc.x * uAspect * uTanHalfFov * uRight + ndc.y * uTanHalfFov * uUp);
  vec3 col = vec3(0.0015, 0.002, 0.004);
  uvec3 sh = pcg3d(uvec3(ivec3(floor(rd * 500.0)) + 2000));
  if ((sh.x >> 22u) == 0u) col += vec3(float(sh.y >> 24u) / 255.0) * 0.5;
  float b = dot(uCamPos, rd);
  float disc = b * b - dot(uCamPos, uCamPos) + 1.0;
  if (disc > 0.0) {
    vec3 p = normalize(uCamPos + rd * (-b - sqrt(disc)));
    vec4 d = texture(uData, p);
    float h = d.x - uSea;
    float temp = clamp(1.05 - 1.05 * abs(p.y) - max(h, 0.0) * 0.6 + 0.08 * fbm(p * 6.0, 4, 0.5, uint(uSeed)), 0.0, 1.0);
    bool sea = h <= 0.0;
    vec3 n = sea ? p : normalize(texture(uNormal, p).xyz);
    vec3 albedo = sea ? mix(vec3(0.02, 0.16, 0.2), vec3(0.003, 0.014, 0.06), smoothstep(0.0, 0.16, -h))
                      : landColor(h, d.y, temp, d.z);
    if (sea && temp < 0.14) { albedo = vec3(0.62, 0.68, 0.74); sea = false; }
    float day = smoothstep(-0.08, 0.18, dot(p, uSunDir));
    float diff = max(dot(n, uSunDir), 0.0) * day;
    col = albedo * (diff * 2.4 + 0.006);
    if (sea) {
      vec3 hv = normalize(uSunDir - rd);
      col += vec3(0.9, 0.82, 0.68) * pow(max(dot(n, hv), 0.0), 120.0) * 0.6 * day;
    }
  }
  col = col / (1.0 + col * 0.35);
  oColor = vec4(pow(col, vec3(1.0 / 2.2)), 1.0);
}
