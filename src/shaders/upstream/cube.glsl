// From Worldsmith src/shaders/common.js, (c) 2026 Ovidiu Ionescu, MIT (see LICENSE).
// Noise after Inigo Quilez (MIT); pcg3d: Jarzynski & Olano, JCGT 9(3); hashU: Chris Wellons (Unlicense).
vec3 cubeDir(int face, vec2 st) {
  vec2 c = st * 2.0 - 1.0; float u = c.x, v = c.y; vec3 d;
  if (face == 0) d = vec3(1.0, -v, -u);
  else if (face == 1) d = vec3(-1.0, -v, u);
  else if (face == 2) d = vec3(u, 1.0, v);
  else if (face == 3) d = vec3(u, -1.0, -v);
  else if (face == 4) d = vec3(u, -v, 1.0);
  else d = vec3(-u, -v, -1.0);
  return normalize(d);
}
// angular size of one texel (radians, centre of face)
float cubeTexelAngle(float faceSize) { return 2.0 / faceSize; }
