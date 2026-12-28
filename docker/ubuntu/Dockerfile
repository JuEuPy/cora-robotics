FROM ubuntu:24.04@sha256:541f4bc68ba6724c7bbf055e3f8e9fd1be134f690a5521a22e7904249ed82f09

# Keep project sources and build output outside the toolchain image.
RUN test "$(dpkg --print-architecture)" = amd64 \
    && apt-get -o APT::Update::Error-Mode=any update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        ca-certificates \
        gcc g++ \
        gcc-13=13.3.0-6ubuntu2~24.04.2 \
        g++-13=13.3.0-6ubuntu2~24.04.2 \
        cmake=3.28.3-1build7 \
        ninja-build=1.11.1-2 \
        pkg-config \
        qt6-base-dev=6.4.2+dfsg-21.1build5 \
        qt6-qpa-plugins \
        libopencv-dev=4.6.0+dfsg-13.1ubuntu1 \
        libcjson-dev=1.7.17-1 \
        clang-format=1:18.0-59~exp2 \
        cppcheck=2.13.0-2ubuntu3 \
    && rm -rf /var/lib/apt/lists/*

# Qt's XKB discovery needs the development headers even for offscreen tests.
RUN apt-get -o APT::Update::Error-Mode=any update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends libxkbcommon-dev \
    && rm -rf /var/lib/apt/lists/*

ENV CC=gcc-13 CXX=g++-13 CMAKE_GENERATOR=Ninja
WORKDIR /workspace
