# Roadmap

## M0: prove the risks
- [ ] Window via raylib, one fullscreen GLSL 330 pass
- [ ] Direct GL from FFI: render into a float cubemap with multiple render targets, read it back
- [ ] Port `rng.js` to MFL, test against upstream output
- [ ] `--shot` renders to PNG and exits

## M1: one bare planet
- [ ] Shader loading with upstream's `#include` chunks
- [ ] Elevation bake on the GPU for `terran`
- [ ] Sphere rendering, orbit camera, one sun

## M2: a terran world
- [ ] Spec and preset for `terran`
- [ ] Surface and biome bake, hydrology
- [ ] Atmosphere, clouds, tone mapping
- [ ] Side-by-side comparison with upstream

## M3: breadth
- [ ] More solid world types
- [ ] Gas giants, rings, moons

## Later, maybe
Atlas and survey map, tune controls, megastructures, cinema, audio.
