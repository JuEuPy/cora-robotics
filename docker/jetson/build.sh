#!/usr/bin/env bash
set -euo pipefail

mode="${1:-Release}"
if (( $# > 1 )); then
    echo "사용법: $0 [Debug|RelWithDebInfo|Release]" >&2
    exit 2
fi

case "$mode" in
    Debug|RelWithDebInfo|Release) ;;
    *)
        echo "지원하지 않는 빌드 구성: $mode" >&2
        exit 2
        ;;
esac

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
out="$HOME/.cache/cora/build/cora-robotics"
mkdir -p "$out/docker/jetson-aarch64/toolchain/$mode"

sudo docker run --rm --network none \
    --user "$(id -u):$(id -g)" -e HOME=/tmp \
    -v "$script_dir/check:/workspace/check:ro" \
    -v "$script_dir/jetson_aarch64.cmake:/workspace/jetson_aarch64.cmake:ro" \
    -v "$out:/out" \
    cora-jetson-build:dev bash -euc '
        mode="$1"
        dir="/out/docker/jetson-aarch64/toolchain/$mode"
        cmake -S /workspace/check -B "$dir" \
            --toolchain /workspace/jetson_aarch64.cmake \
            -DCMAKE_BUILD_TYPE="$mode"
        cmake --build "$dir" --parallel 2

        for app in check_c check_cpp; do
            echo "$mode/$app"
            header="$(LC_ALL=C aarch64-linux-gnu-readelf -h "$dir/$app")"
            grep -E "Machine: +AArch64" <<< "$header"
        done
    ' bash "$mode"

echo "빌드 결과: $out/docker/jetson-aarch64/toolchain/$mode"
