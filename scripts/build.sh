#!/usr/bin/env bash
# Build the aarch64 Schwung module in a glibc-2.35 container.
set -euo pipefail
cd "$(dirname "$0")/.."

docker image inspect schwung-polivoks-builder >/dev/null 2>&1 || \
    docker build -t schwung-polivoks-builder -f scripts/Dockerfile scripts

docker run --rm \
    -v "$PWD:/work" \
    -u "$(id -u):$(id -g)" \
    -w /work \
    schwung-polivoks-builder \
    ./scripts/docker-build.sh
