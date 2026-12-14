#!/bin/sh
# RNG parity with upstream (tests/rng.expected comes from tools/rng-ref.js)
set -e
cd "$(dirname "$0")"
mkdir -p build
machin encode src/rng.src tests/rng_test.src > build/rng_test.mfl
timeout 30 machin run build/rng_test.mfl | diff tests/rng.expected -
echo "rng parity: ok"
machin encode src/hydro.src tests/hydro_test.src > build/hydro_test.mfl
timeout 30 machin run build/hydro_test.mfl
if [ -d vendor/upstream ]; then tools/ref-spec-test.sh; fi
