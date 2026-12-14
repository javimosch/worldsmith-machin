# Roadmap

## M0: prove the risks (done)
- [x] Window via raylib, fullscreen GLSL 330 passes
- [x] Direct GL from FFI: render into a float cubemap with multiple render targets, read it back
- [x] Port `rng.js` to MFL, test against upstream output
- [x] `--shot` renders to PNG and exits

## M1: one bare planet (done)
- [x] Shader loading with upstream's `#include` chunks
- [x] Elevation bake on the GPU for `terran` (a simplified stand-in, not upstream's shader)
- [x] Sphere rendering, orbit camera, one sun

## M2: a terran world
- [ ] Spec and preset for `terran`
- [ ] Upstream elevation: plate tectonics, features, the real shader
- [ ] Surface and biome bake, hydrology
- [ ] Atmosphere, clouds, tone mapping
- [ ] Side-by-side comparison with upstream

## M3: breadth
- [ ] More solid world types
- [ ] Gas giants, rings, moons

## Later, maybe
Atlas and survey map, tune controls, megastructures, cinema, audio.
