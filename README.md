# worldsmith-machin

A native port of [Worldsmith](https://github.com/ovidiuvio/worldsmith), Ovidiu Ionescu's procedural
planet generator (MIT), written in [machin](https://github.com/javimosch/machin) (MFL).

**Status: M0 and M1.** One bare `terran` planet: baked on the GPU, lit by one sun, orbit camera.
The terrain shader is a simplified stand-in, so a seed does **not** yet give the same planet as upstream.

## Run
Linux x86-64, `machin`, a C compiler, OpenGL 3.3 and X11 headers.

```sh
./build.sh                                   # fetches raylib 5.0 into vendor/ on first run
./worldsmith --seed 7                        # drag to orbit, wheel zoom, left/right seed, R random
./worldsmith --seed 7 --shot planet.png      # render one image and exit
./test.sh                                    # RNG parity with upstream
```
Run from the repo root, or set `WORLDSMITH_SHADERS` to the `src/shaders` folder.

- [Vision](docs/VISION.md): what this is and why
- [North star](docs/NORTH-STAR.md): how we know it works
- [Roadmap](docs/ROADMAP.md): the order of work

Upstream reference commit: `6d1c239acbc2b243bdedfde0dd28bd76fbcd884b`.
The upstream copyright notice is kept in [LICENSE](LICENSE). Code adapted from upstream may carry
third-party notices (upstream `CREDITS.md`); carry them over with the code. The upstream soundtrack
(CC BY 4.0) is not included.
