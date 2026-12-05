# Ubuntu 22.04 matches Move's glibc 2.35.
FROM ubuntu:22.04
RUN apt-get update && apt-get install -y --no-install-recommends \
        gcc-aarch64-linux-gnu g++-aarch64-linux-gnu \
        build-essential cmake ninja-build make file git ca-certificates python3 \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /work
ENV CROSS_PREFIX=aarch64-linux-gnu-
