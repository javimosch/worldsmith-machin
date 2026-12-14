// The baked planet: surface, rivers, clouds with shadows, single-scattering atmosphere, ACES tone mapping.
#include "noise"
#include "terra-sample"
in vec2 vUv;
out vec4 oColor;
uniform samplerCube uData, uNormal, uRiver, uCloud, uClimateMap, uMask;
uniform vec3 uCamPos, uRight, uUp, uForward, uSunDir;
uniform float uTanHalfFov, uAspect, uSpin, uLapse;
uniform int uSeed;

const float R_ATMO = 1.045, R_CLOUD = 1.009;
const vec3 BETA_R = vec3(2.2, 5.1, 12.0);    // Rayleigh, per planet radius
const float BETA_M = 1.6, H_R = 0.0085, H_M = 0.0035;
const vec3 SUN = vec3(1.0, 0.96, 0.9) * 3.2;

vec2 sphere(vec3 ro, vec3 rd, float r) {
  float b = dot(ro, rd), h = b * b - dot(ro, ro) + r * r;
  if (h < 0.0) return vec2(1e9, -1e9);
  h = sqrt(h);
  return vec2(-b - h, -b + h);
}
vec2 density(vec3 p) { float h = max(length(p) - 1.0, 0.0); return exp(-h / vec2(H_R, H_M)); }
// transmittance from p to the sun; 0 in the planet's shadow (softened)
vec3 sunlight(vec3 p) {
  float mu = dot(p, uSunDir), r = length(p);
  float horizon = -sqrt(max(1.0 - 1.0 / (r * r), 0.0));
  float vis = smoothstep(horizon - 0.04, horizon + 0.04, mu / r);
  float len = sphere(p, uSunDir, R_ATMO).y;
  vec2 od = vec2(0.0);
  float prev = 0.0;
  for (int i = 1; i <= 6; i++) {
    float t = len * float(i * i) / 36.0;
    od += density(p + uSunDir * (prev + t) * 0.5) * (t - prev);
    prev = t;
  }
  return vis * exp(-(BETA_R * od.x + vec3(BETA_M * 1.1 * od.y)));
}

vec3 rotY(vec3 p, float a) { return vec3(p.x * cos(a) + p.z * sin(a), p.y, p.z * cos(a) - p.x * sin(a)); }

float cloudAt(vec3 p) {
  float c = texture(uCloud, rotY(p, uSpin)).r;
  if (c <= 0.0) return 0.0;
  vec3 q = rotY(p, uSpin);
  c *= 1.0 + 1.5 * fbm(q * 95.0, 5, 0.65, uint(uSeed) + 5u);
  return clamp(c, 0.0, 1.0);
}

vec3 landColor(vec3 p, float h, float moist, float temp, float mount) {
  uint s = uint(uSeed);
  float a = fbm(p * 34.0, 5, 0.6, s + 1u), b = fbm(p * 140.0, 4, 0.6, s + 2u);
  moist = clamp(moist + 0.3 * a + 0.1 * b, 0.0, 1.0);
  temp += 0.05 * b;
  vec3 sand = vec3(0.42, 0.29, 0.15), redsand = vec3(0.27, 0.13, 0.06), steppe = vec3(0.19, 0.16, 0.075);
  vec3 grass = vec3(0.07, 0.125, 0.028), forest = vec3(0.018, 0.058, 0.018), jungle = vec3(0.012, 0.072, 0.022);
  vec3 taiga = vec3(0.022, 0.05, 0.032), tundra = vec3(0.14, 0.125, 0.095), rock = vec3(0.13, 0.105, 0.085), snow = vec3(0.72, 0.76, 0.82);
  vec3 c = mix(mix(sand, redsand, smoothstep(-0.05, 0.2, fbm(p * 9.0, 4, 0.55, s + 3u))), steppe, smoothstep(0.24, 0.4, moist));
  c = mix(c, grass, smoothstep(0.38, 0.52, moist));
  vec3 woods = mix(taiga, mix(forest, jungle, smoothstep(0.6, 0.8, temp)), smoothstep(0.32, 0.52, temp));
  c = mix(c, woods, smoothstep(0.52, 0.66, moist));
  c = mix(c, tundra, smoothstep(0.3, 0.18, temp));
  c = mix(c, rock, smoothstep(0.1, 0.3, h + 0.08 * a) * 0.9);
  c = mix(c, snow, smoothstep(0.17, 0.1, temp - max(h - 0.18, 0.0) * mount + 0.06 * a));
  return mix(vec3(dot(c, vec3(0.21, 0.72, 0.07))), c, 0.85) * 0.72 * (1.0 + 0.45 * a + 0.45 * b);
}

vec3 surface(vec3 p, vec3 rd) {
  float h = texture(uData, p).r;                       // upstream's final elevation, relative to sea level
  uint s = uint(uSeed);
  vec4 cl = texture(uClimateMap, p);                   // upstream's hydrology: temperature (C), moisture
  float temp = clamp((cl.r - uLapse * max(h, 0.0) + 14.0) / 42.0 + 0.07 * fbm(p * 6.0, 4, 0.5, s), 0.0, 1.0);
  bool sea = h <= 0.0;
  vec3 n = p, albedo;
  float gloss = 0.0;
  if (sea) {
    albedo = mix(vec3(0.014, 0.085, 0.11), vec3(0.002, 0.011, 0.042), smoothstep(0.0, 0.07, -h));
    albedo = mix(albedo, vec3(0.002, 0.007, 0.028), smoothstep(0.08, 0.3, -h));
    gloss = 1.0;
    float ice = smoothstep(0.13, 0.08, temp + 0.07 * fbm(p * 40.0, 5, 0.6, s + 9u));
    albedo = mix(albedo, vec3(0.6, 0.66, 0.74), ice);
    gloss *= 1.0 - ice;
  } else {
    n = normalize(texture(uNormal, p).xyz * 2.0 - 1.0);
    albedo = landColor(p, h, cl.g, temp, texture(uMask, p).r);
    vec3 q = riverWarp(p, s);
    float river = smoothstep(0.1, 0.6, texture(uRiver, q).r);
    if (temp > 0.16) {
      albedo = mix(albedo, albedo * vec3(0.55, 0.9, 0.45), texture(uRiver, q).g * 0.45);
      albedo = mix(albedo, vec3(0.008, 0.05, 0.075), river * 0.85);
      gloss = river * 0.6;
    }
  }
  float shadow = 1.0 - 0.6 * cloudAt(normalize(p + uSunDir * (R_CLOUD - 1.0) * 1.4));
  vec3 sun = SUN * sunlight(p * 1.0008) * shadow;
  float diff = max(dot(n, uSunDir), 0.0) * smoothstep(-0.05, 0.12, dot(p, uSunDir));
  vec3 sky = vec3(0.05, 0.1, 0.2) * smoothstep(-0.2, 0.5, dot(p, uSunDir));
  vec3 col = albedo * (diff * sun + sky);
  if (gloss > 0.0) {
    vec3 hv = normalize(uSunDir - rd);
    float nh = max(dot(n, hv), 0.0), fr = 0.02 + 0.98 * pow(1.0 - max(dot(-rd, hv), 0.0), 5.0);
    col += gloss * sun * fr * (pow(nh, 300.0) * 6.0 + pow(nh, 30.0) * 0.5) * step(0.0, dot(p, uSunDir));
    col += gloss * sky * 0.25 * pow(1.0 - max(dot(n, -rd), 0.0), 4.0);
  }
  return col;
}

vec3 aces(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }

void main() {
  vec2 ndc = vUv * 2.0 - 1.0;
  vec3 rd = normalize(uForward + ndc.x * uAspect * uTanHalfFov * uRight + ndc.y * uTanHalfFov * uUp);
  vec3 col = vec3(0.0);
  uvec3 sh = pcg3d(uvec3(ivec3(floor(rd * 600.0)) + 2000));
  if ((sh.x >> 22u) == 0u) col = vec3(float(sh.y >> 24u) / 255.0) * 0.45;
  vec2 ta = sphere(uCamPos, rd, R_ATMO);
  if (ta.x < ta.y && ta.y > 0.0) {
    vec2 tg = sphere(uCamPos, rd, 1.0);
    bool ground = tg.x < tg.y && tg.x > 0.0;
    float t0 = max(ta.x, 0.0), t1 = ground ? tg.x : ta.y;
    if (ground) col = surface(normalize(uCamPos + rd * tg.x), rd);
    // cloud shell
    vec2 tc = sphere(uCamPos, rd, R_CLOUD);
    if (tc.x < tc.y && tc.x > 0.0) {
      vec3 cp = normalize(uCamPos + rd * tc.x);
      float c = cloudAt(cp);
      if (c > 0.0) {
        float thick = cloudAt(normalize(cp + uSunDir * 0.006));
        vec3 sun = SUN * sunlight(cp * R_CLOUD);
        float lit = max(dot(cp, uSunDir) * 0.85 + 0.15, 0.0) * (1.0 - 0.5 * thick * c);
        vec3 cc = vec3(0.82) * (sun * lit * 0.55 + vec3(0.04, 0.07, 0.13) * smoothstep(-0.2, 0.4, dot(cp, uSunDir)));
        col = mix(col, cc, min(c * 1.05, 0.96));
      }
    }
    // in-scattering along the view ray
    const int N = 14;
    float dt = (t1 - t0) / float(N);
    vec2 od = vec2(0.0);
    vec3 sumR = vec3(0.0), sumM = vec3(0.0);
    for (int i = 0; i < N; i++) {
      vec3 p = uCamPos + rd * (t0 + (float(i) + 0.5) * dt);
      vec2 den = density(p) * dt;
      od += den * 0.5;
      vec3 t = exp(-(BETA_R * od.x + vec3(BETA_M * 1.1 * od.y))) * sunlight(p);
      sumR += t * den.x; sumM += t * den.y;
      od += den * 0.5;
    }
    float mu = dot(rd, uSunDir), g = 0.76;
    float phaseR = 0.0597 * (1.0 + mu * mu);
    float phaseM = 0.0796 * (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * mu, 1.5);
    col = col * exp(-(BETA_R * od.x + vec3(BETA_M * 1.1 * od.y))) + SUN * 1.5 * (sumR * BETA_R * phaseR + sumM * BETA_M * phaseM);
  }
  col = aces(col * 0.8);
  oColor = vec4(pow(col, vec3(1.0 / 2.2)) + (float(sh.z >> 24u) / 255.0 - 0.5) / 255.0, 1.0);
}
