#!/usr/bin/env bash
set -euo pipefail

if (( $# > 1 )); then
    echo "사용법: $0 [Debug|RelWithDebInfo|Release]" >&2
    exit 2
fi

mode="${1:-Release}"
case "$mode" in
    Debug|RelWithDebInfo|Release) ;;
    *)
        echo "지원하지 않는 빌드 구성: $mode" >&2
        exit 2
        ;;
esac

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
out="$HOME/.cache/cora/build/cora-robotics"
mkdir -p "$out/docker/ubuntu-x86_64/check/$mode"

sudo docker run --rm --network none \
    --user "$(id -u):$(id -g)" -e HOME=/tmp \
    -v "$script_dir/check:/workspace/check:ro" \
    -v "$out:/out" \
    cora-ubuntu-build:dev bash -euc '
        dir="/out/docker/ubuntu-x86_64/check/$1"
        cmake -S /workspace/check -B "$dir" -DCMAKE_BUILD_TYPE="$1"
        cmake --build "$dir" --parallel 2
        ctest --test-dir "$dir" --no-tests=error --output-on-failure
    ' bash "$mode"

echo "빌드 결과: $out/docker/ubuntu-x86_64/check/$mode"