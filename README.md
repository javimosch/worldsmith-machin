<p align="center"><img src="docs/icon.svg" width="112" alt="worldsmith-machin icon: a planet cut by a cube grid"></p>

# worldsmith-machin

**[Website](https://javimosch.github.io/worldsmith-machin/)** · [Original Worldsmith](https://github.com/ovidiuvio/worldsmith) · [awesome-machin](https://github.com/javimosch/awesome-machin)

**Inspired by and ported from [Worldsmith](https://github.com/ovidiuvio/worldsmith) by Ovidiu Ionescu**
([try the original in your browser](https://ovidiuvio.github.io/worldsmith/)). This is an independent,
unofficial port to [machin](https://github.com/javimosch/machin) (MFL) as a native binary. The idea, the
design and the parts of the code taken from upstream are theirs, under the MIT licence.

**Status: M2.5, in progress.** A `terran` seed now gives upstream's terrain: the same world settings, plates,
elevation shader, sea level and rivers (for seed 7, sea level, land fraction and river count equal upstream's).
Surface colours, clouds and atmosphere are still this port's own simpler versions, so it does not look the same yet.

![upstream and this port, seed 7](docs/compare-seed7.jpg)

## Run
Linux x86-64, [`machin`](https://github.com/javimosch/machin), a C compiler, OpenGL 3.3 and the OpenGL and X11
development headers. Early work in progress, tested only with Intel graphics.

```sh
./build.sh                                   # fetches raylib 5.0 into vendor/ on first run
./worldsmith --seed 7                        # drag to orbit, wheel zoom, left/right seed, R random
./worldsmith --seed 7 --shot planet.png      # render one image and exit
./test.sh                                    # RNG parity with upstream, drainage checks
```
Run from the repo root, or set `WORLDSMITH_SHADERS` to the `src/shaders` folder.

## Documents

- [Vision](docs/VISION.md): what this is and why
- [North star](docs/NORTH-STAR.md): how we know it works
- [Roadmap](docs/ROADMAP.md): the order of work

Upstream reference commit: `6d1c239acbc2b243bdedfde0dd28bd76fbcd884b`.
The upstream copyright notice is kept in [LICENSE](LICENSE). Code adapted from upstream may carry
third-party notices (upstream `CREDITS.md`); carry them over with the code. The upstream soundtrack
(CC BY 4.0) is not included.
