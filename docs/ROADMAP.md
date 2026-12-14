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

## M2: a terran world, looks first (done)
- [x] Biomes, rivers (priority-flood drainage), baked clouds, atmosphere, ACES tone mapping
- [x] Side-by-side comparison with upstream ([seed 7](compare-seed7.jpg))

These are our own simpler versions, not upstream's code.

## M2.5: upstream parity (in progress)
- [x] Spec and preset for `terran`, including the default "Woven" look (matches upstream for seeds 0..900)
- [x] Plate tectonics layout (matches upstream)
- [x] Hydrology and drainage (match upstream on synthetic inputs; seed 7's statistics match on real terrain)
- [x] Upstream's elevation, base, river raster and normal passes running natively
- [ ] Geology drivers and upstream's surface pass (materials, colour)
- [ ] Upstream's cloud pass and cloud systems
- [ ] Upstream's renderer and atmosphere

## M3: breadth
- [ ] More solid world types
- [ ] Gas giants, rings, moons

## Later, maybe
Atlas and survey map, tune controls, megastructures, cinema, audio.
