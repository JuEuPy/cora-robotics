FROM ubuntu:24.04@sha256:541f4bc68ba6724c7bbf055e3f8e9fd1be134f690a5521a22e7904249ed82f09

# The compiler runs on amd64 and links against ARM64 target libraries.
RUN test "$(dpkg --print-architecture)" = amd64 \
    && apt-get -o APT::Update::Error-Mode=any update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        ca-certificates \
        gcc-aarch64-linux-gnu g++-aarch64-linux-gnu \
        gcc-13-aarch64-linux-gnu=13.3.0-6ubuntu2~24.04.2cross1 \
        g++-13-aarch64-linux-gnu=13.3.0-6ubuntu2~24.04.2cross1 \
        binutils-aarch64-linux-gnu=2.42-4ubuntu2.12 \
        libc6-dev-arm64-cross=2.39-0ubuntu8cross1 \
        cmake=3.28.3-1build7 \
        ninja-build=1.11.1-2 \
        clang-format=1:18.0-59~exp2 \
        cppcheck=2.13.0-2ubuntu3 \
    && rm -rf /var/lib/apt/lists/*

ENV CC=aarch64-linux-gnu-gcc-13 CXX=aarch64-linux-gnu-g++-13 CMAKE_GENERATOR=Ninja
WORKDIR /workspace
