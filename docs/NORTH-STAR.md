# North star

> `worldsmith --type terran --seed 7 --shot out.png` renders a world a person recognises as the same
> planet as upstream's `?type=terran&seed=7`.

## How we measure it
| check | target |
|---|---|
| Same seed, two runs on one machine | identical image |
| MFL RNG against upstream `src/core/rng.js` | identical sequence |
| Side by side with upstream | same continents, climate and palette |
| Interactive orbit, high quality, desktop GPU | 30 fps or more |

Pixel-exact parity with upstream is not a goal: drivers and GL dialects differ.

## Open risks
- ~~Can machin's FFI drive the OpenGL calls raylib does not cover?~~ Yes, through a thin C header (`src/glx.h`).
- ~~JS integer arithmetic in MFL~~ Matches for the RNG (`./test.sh`). Float-heavy generation code is still unproven.
- Terrain bake shaders are large; compile time on desktop drivers is unknown.
