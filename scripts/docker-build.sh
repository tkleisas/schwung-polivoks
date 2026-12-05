#!/usr/bin/env bash
# Runs inside the Ubuntu 22.04 build container. Do not run on a host with a
# newer glibc: the aarch64 artifact must stay compatible with Move.
set -euo pipefail
cd "$(dirname "$0")/.."

python3 tools/gen_params.py

rm -rf build-native build-aarch64

echo "=== native ABI + DSP test ==="
cmake -B build-native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-native --parallel
./build-native/polivoks_loadtest ./build-native/dsp.so

echo "=== aarch64 cross build ==="
cmake -B build-aarch64 -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-toolchain.cmake \
    -DCMAKE_BUILD_TYPE=Release
cmake --build build-aarch64 --parallel

file build-aarch64/dsp.so
readelf -d build-aarch64/dsp.so | grep NEEDED || true

echo "=== package ==="
rm -rf dist/polivoks-1982
mkdir -p dist/polivoks-1982/LICENSES
cp build-aarch64/dsp.so dist/polivoks-1982/
cp module.json README.md LICENSE dist/polivoks-1982/
cp LICENSES/SCHWUNG-MIT.txt dist/polivoks-1982/LICENSES/
cp build-aarch64/polivoks_loadtest dist/polivoks-1982/
(cd dist && tar -czf polivoks-1982-module.tar.gz polivoks-1982)
echo "tarball: dist/polivoks-1982-module.tar.gz"
