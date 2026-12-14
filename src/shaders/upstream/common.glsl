// From Worldsmith src/shaders/common.js, (c) 2026 Ovidiu Ionescu, MIT (see LICENSE).
// Noise after Inigo Quilez (MIT); pcg3d: Jarzynski & Olano, JCGT 9(3); hashU: Chris Wellons (Unlicense).
#ifndef PI
#define PI 3.14159265358979
#define TAU 6.28318530717959
#endif
float saturate(float x) { return clamp(x, 0.0, 1.0); }
vec2 saturate(vec2 x) { return clamp(x, 0.0, 1.0); }
vec3 saturate(vec3 x) { return clamp(x, 0.0, 1.0); }
float remap(float x, float a, float b, float c, float d) { return c + (d - c) * (x - a) / (b - a); }
float linstep(float a, float b, float x) { return clamp((x - a) / (b - a), 0.0, 1.0); }
float smin(float a, float b, float k) { float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0); return mix(b, a, h) - k * h * (1.0 - h); }
float smax(float a, float b, float k) { return -smin(-a, -b, k); }
float pow2(float x) { return x * x; }
float pow5(float x) { float x2 = x * x; return x2 * x2 * x; }
