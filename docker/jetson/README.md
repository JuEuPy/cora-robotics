# Jetson ARM64 기본 빌드 검사

WSL2 Ubuntu 24.04에서 저장소 루트를 열고 아래 명령을 실행한다. 개발 PC와 빌드 컨테이너는 x86-64이며 결과물은 Linux AArch64 ELF다. Ubuntu의 ARM64 교차 개발 패키지로 기본 C/C++ 런타임을 검사한다. 전용 Sysroot, CUDA, TensorRT, 카메라 동작은 검사하지 않는다.

## 1. 이미지 빌드

```bash
sudo docker build --platform linux/amd64 \
  -t cora-jetson-build:dev -f docker/jetson/Dockerfile docker/
sudo docker run --rm --network none cora-jetson-build:dev bash -ec '
  "$CC" -dumpmachine
  "$CC" -dumpfullversion
  "$CXX" -dumpfullversion
  cmake --version
  ninja --version
'
```

대상은 `aarch64-linux-gnu`, GCC와 G++는 13.3.0, CMake는 3.28.3, Ninja는 1.11.1이다. 베이스 이미지와 주요 패키지 버전은 Dockerfile에 고정한다. Ubuntu 저장소에서 버전이 사라지면 새 후보로 재검증한다.

## 2. 샘플 빌드 및 ELF 검사

### 빌드 스크립트 사용법

WSL2에서 `cora-jetson-build:dev` 이미지를 준비한 뒤, 저장소 루트에서 원하는 구성의 명령 하나를 실행한다.

```bash
bash docker/jetson/build.sh                 # Release (기본값)
bash docker/jetson/build.sh Debug
bash docker/jetson/build.sh RelWithDebInfo
```

스크립트는 `check_c`와 `check_cpp`를 빌드하고 두 ELF의 대상 아키텍처가 `AArch64`인지 확인한다. 결과물은 `~/.cache/cora/build/cora-robotics/docker/jetson-aarch64/toolchain/<구성>/`에 생성된다.

### 수동 빌드 및 추가 검사

WSL 일반 사용자로 실행한다. Jetson용 CMake 프로젝트는 `jetson_aarch64.cmake`로 대상 OS, 아키텍처, C/C++ 컴파일러를 지정한다. 아래 명령은 기존 검사 캐시와 구분하여 `toolchain` 디렉터리에 빌드한다.

```bash
out="$HOME/.cache/cora/build/cora-robotics"
mkdir -p "$out/docker/jetson-aarch64"
sudo docker run --rm --network none --user "$(id -u):$(id -g)" -e HOME=/tmp \
  -v "$PWD/docker/jetson/check:/workspace/check:ro" \
  -v "$PWD/docker/jetson/jetson_aarch64.cmake:/workspace/jetson_aarch64.cmake:ro" \
  -v "$out:/out" cora-jetson-build:dev bash -ec '
    for mode in Debug RelWithDebInfo Release; do
        dir=/out/docker/jetson-aarch64/toolchain/$mode
        cmake -S /workspace/check -B "$dir" -DCMAKE_BUILD_TYPE="$mode" \
          --toolchain /workspace/jetson_aarch64.cmake
        cmake --build "$dir" --parallel 2
        for app in check_c check_cpp; do
            aarch64-linux-gnu-readelf -h "$dir/$app" | grep -E "Machine: +AArch64"
            aarch64-linux-gnu-readelf -l "$dir/$app" | grep "ld-linux-aarch64.so.1"
            aarch64-linux-gnu-readelf -d "$dir/$app" | grep NEEDED
        done
    done
    "$CC" -dM -E -x c /dev/null | grep "^#define __aarch64__ 1$"
    "$CXX" -dM -E -x c++ /dev/null | grep "^#define __aarch64__ 1$"
    cppcheck -D__aarch64__=1 \
      --project=/out/docker/jetson-aarch64/toolchain/Debug/compile_commands.json \
      --enable=warning,performance,portability --error-exitcode=1
  '
```

구성별로 `check_c`와 `check_cpp` 두 파일이 생성된다. 각 파일에 대해 `AArch64`, 동적 로더 `ld-linux-aarch64.so.1`, 필요한 공유 라이브러리를 확인한다. 호스트에서 ARM64 프로그램을 직접 실행하지 않는다.

컴파일 데이터베이스에는 컴파일러의 내장 매크로가 포함되지 않는다. 두 컴파일러에서 `__aarch64__` 값을 확인한 후 Cppcheck에 전달한다.



## 3. 실물 실행

### 배포 스크립트로 실행

WSL2의 저장소 루트에서 실행한다. 먼저 원하는 구성을 `build.sh`로 빌드하고, WSL에서 SSH 호스트 키를 확인한 Jetson 주소를 입력한다.

```bash
read -r -p 'Jetson 사용자@호스트: ' target
bash docker/jetson/build.sh Debug
bash docker/jetson/deploy.sh "$target" Debug
```

`build.sh`와 `deploy.sh` 모두 구성을 생략하면 `Release`를 사용한다. `deploy.sh`는 선택한 구성의 `check_c`와 `check_cpp`를 Jetson의 임시 디렉터리로 전송해 실행한다. 두 프로그램이 모두 통과하면 `GNU11 AArch64 PASS`와 `C++17 AArch64 PASS`가 출력된다.

### 세 구성 수동 전송 및 실행

실물 실행 전에 Debug, RelWithDebInfo, Release 세 구성을 모두 빌드한다. 2절의 빌드 스크립트를 구성별로 한 번씩 실행하거나, 수동 빌드 명령을 한 번 실행하면 된다.

SSH 호스트 키를 확인한 Jetson 주소를 사용한다. 아래 명령은 WSL에서 실행하며, Windows OpenSSH와 WSL의 접속 설정은 별개다. 장치에는 임시 폴더만 만들고 패키지는 설치하지 않는다.

```bash
read -r -p 'Jetson user@host: ' target
(
    set -eo pipefail
    cd "$HOME/.cache/cora/build/cora-robotics/docker/jetson-aarch64/toolchain"
    tar -cf - {Debug,RelWithDebInfo,Release}/{check_c,check_cpp} |
        ssh -T -o StrictHostKeyChecking=yes "$target" '
            set -eu
            test "$(uname -m)" = aarch64
            test -f /etc/nv_tegra_release
            cd "$(mktemp -d)"
            pwd
            tar -xf -
            for mode in Debug RelWithDebInfo Release; do
                echo "$mode"
                "./$mode/check_c"
                "./$mode/check_cpp"
            done
        '
)
```

각 구성에서 `GNU11 AArch64 PASS`와 `C++17 AArch64 PASS`를 확인한다. 두 샘플은 바이트 `34 12`를 `0x1234`로 조립한다. C++ 샘플은 구조적 바인딩과 표준 출력으로 C++17 컴파일 및 libstdc++ 실행 의존성을 확인한다.
