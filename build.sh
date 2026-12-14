#!/bin/sh
# Build ./worldsmith. Fetches raylib 5.0 (static) into vendor/ on first run.
set -e
cd "$(dirname "$0")"
RL=vendor/raylib-5.0_linux_amd64
if [ ! -f $RL/lib/libraylib.a ]; then
  mkdir -p vendor
  curl -fsSL https://github.com/raysan5/raylib/releases/download/5.0/raylib-5.0_linux_amd64.tar.gz | tar xz -C vendor
fi
mkdir -p build
machin encode src/rng.src src/hydro.src src/spec*.src src/layout.src src/hydrology.src src/terrain.src src/main.src > build/app.mfl
machin build build/app.mfl -o worldsmith --cflags "-I$PWD/src -I$PWD/$RL/include" --ldflags "-L$PWD/$RL/lib" --static-link raylib
