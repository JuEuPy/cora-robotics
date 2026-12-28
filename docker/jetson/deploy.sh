#!/usr/bin/env bash
set -euo pipefail

if (( $# < 1 || $# > 2 )); then
    echo "사용법: $0 사용자@호스트 [Debug|RelWithDebInfo|Release]" >&2
    exit 2
fi

target="$1"
mode="${2:-Release}"

case "$mode" in
    Debug|RelWithDebInfo|Release) ;;
    *)
        echo "지원하지 않는 빌드 구성: $mode" >&2
        exit 2
        ;;
esac

build_dir="$HOME/.cache/cora/build/cora-robotics/docker/jetson-aarch64/toolchain/$mode"

for app in check_c check_cpp; do
    if [[ ! -f "$build_dir/$app" || ! -x "$build_dir/$app" ]]; then
        echo "실행 파일을 찾을 수 없거나 실행 권한이 없습니다: $build_dir/$app" >&2
        echo "먼저 저장소 루트에서 실행하세요: bash docker/jetson/build.sh $mode" >&2
        exit 1
    fi
done

echo "Jetson 샘플 실행: $target ($mode)"

tar -C "$build_dir" -cf - check_c check_cpp |
    ssh -T -o StrictHostKeyChecking=yes -- "$target" '
        set -eu

        if [ "$(uname -m)" != aarch64 ] || [ ! -f /etc/nv_tegra_release ]; then
            echo "대상 장치에서 Jetson AArch64 환경을 확인할 수 없습니다." >&2
            exit 1
        fi

        work_dir=$(mktemp -d)
        trap '\''rm -f -- "$work_dir/check_c" "$work_dir/check_cpp"; rmdir -- "$work_dir"'\'' EXIT

        tar -C "$work_dir" -xf -
        "$work_dir/check_c"
        "$work_dir/check_cpp"
    '