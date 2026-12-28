# CORA Linux 빌드 환경

| 빌드 대상 | 이미지 | 사용법 |
| --- | --- | --- |
| Ubuntu 관제 PC · x86-64 | `cora-ubuntu-build:dev` | 아래 절차 |
| Jetson · ARM64 | `cora-jetson-build:dev` | [Jetson 크로스 컴파일](jetson/README.md) |

## Ubuntu 관제 PC

개발 PC의 WSL2 Ubuntu 24.04에서 Linux x86-64용 C11 및 C++17 프로그램을 빌드한다. Qt Widgets, OpenCV, cJSON을 사용한다. STM32 펌웨어는 기존 Windows 빌드 환경을 유지한다.

### WSL2에서 빌드 결과 실행

WSL2 Ubuntu 24.04에서 처음 실행할 때 Qt 런타임과 offscreen 플랫폼 플러그인을 설치한다.

```bash
sudo apt update && sudo apt install --no-install-recommends libqt6widgets6t64 qt6-qpa-plugins
```

빌드가 끝난 뒤 같은 WSL 터미널에서 Release 샘플을 실행한다.

```bash
release="$HOME/.cache/cora/build/cora-robotics/docker/ubuntu-x86_64/check/Release"
"$release/check_json" && QT_QPA_PLATFORM=offscreen "$release/check_gui"
```

두 프로그램이 종료 코드 0으로 끝나면 WSL 직접 실행 검증을 통과한 것이다.

### 1. 이미지 만들기

Docker Engine이 실행 중인 WSL 터미널에서 저장소 루트로 이동한다. 아래 명령은 일반 사용자로 실행하고 Docker 접근에만 sudo를 사용한다.

```bash
sudo docker build --platform linux/amd64 \
  -f docker/ubuntu/Dockerfile -t cora-ubuntu-build:dev docker/
```

빌드 컨텍스트는 `docker/`다. `docker/.dockerignore`는 이미지에 필요한 파일만 허용한다. 샘플과 제품 소스는 빌드 이미지에 복사하지 않으므로 소스만 수정한 경우 아래 검사부터 다시 실행한다.

### 빌드 스크립트 사용법

WSL2에서 `cora-ubuntu-build:dev` 이미지를 준비한 뒤, 저장소 루트에서 원하는 구성의 명령 하나를 실행한다.

```bash
bash docker/ubuntu/build.sh                 # Release (기본값)
bash docker/ubuntu/build.sh Debug
bash docker/ubuntu/build.sh RelWithDebInfo
```

스크립트는 선택한 구성으로 관제 PC용 샘플을 빌드하고 `cjson`과 `qt_opencv` 테스트를 실행한다. 결과물은 `~/.cache/cora/build/cora-robotics/docker/ubuntu-x86_64/check/<구성>/`에 생성된다.

### 2. 이미지 검증

호스트의 일반 사용자 UID와 GID로 빌드한다. 샘플은 읽기 전용으로 연결하고 `~/.cache/cora/build/cora-robotics/docker/ubuntu-x86_64/check/<구성>`에 결과를 남긴다. Qt는 offscreen 플러그인을 사용하므로 화면 연결이 필요 없다.

```bash
out="$HOME/.cache/cora/build/cora-robotics"
mkdir -p "$out/docker/ubuntu-x86_64"
sudo docker run --rm --network none --user "$(id -u):$(id -g)" -e HOME=/tmp \
  -v "$PWD/docker/ubuntu/check:/workspace/check:ro" \
  -v "$out:/out" cora-ubuntu-build:dev bash -ec '
    for mode in Debug RelWithDebInfo Release; do
        dir=/out/docker/ubuntu-x86_64/check/$mode
        cmake -S /workspace/check -B "$dir" -DCMAKE_BUILD_TYPE="$mode"
        cmake --build "$dir" --parallel 2
        ctest --test-dir "$dir" --output-on-failure
        readelf -h "$dir/check_gui" | grep Machine
    done
    cppcheck --project=/out/docker/ubuntu-x86_64/check/Debug/compile_commands.json --enable=warning,performance,portability --error-exitcode=1
  '
```

각 구성에서 `cjson`과 `qt_opencv` 두 테스트가 통과하고 ELF의 Machine이 x86-64인지 확인한다. 첫 테스트는 C에서 JSON을 읽는다. 두 번째 테스트는 Qt와 OpenCV의 C++ API를 사용해 행렬의 비영 픽셀 수를 계산하고 위젯의 텍스트를 검사한다. 실제 제품 GUI 표시, 장비 통신과 배포는 별도 검증한다.

### 3. 버전 확인

```bash
sudo docker run --rm --network none cora-ubuntu-build:dev bash -ec '
  gcc --version | head -1
  g++ --version | head -1
  cmake --version | head -1
  ninja --version
  pkg-config --modversion Qt6Widgets opencv4 libcjson
  clang-format --version
  cppcheck --version
'
```

| 도구 | 기준 버전 |
| --- | --- |
| GCC / G++ | 13.3.0 |
| CMake / Ninja | 3.28.3 / 1.11.1 |
| Qt Widgets / OpenCV | 6.4.2 / 4.6.0 |
| cJSON | 1.7.17 |
| clang-format / Cppcheck | 18.1.3 / 2.13.0 |

Dockerfile에 Ubuntu 24.04 베이스 이미지의 digest와 주요 패키지 버전을 고정했다. 전이 의존성은 Ubuntu 저장소 상태에 따라 달라질 수 있다. 고정한 버전이 사라지면 패키지 후보를 다시 확인하고 위 검사를 거쳐 버전을 갱신한다. `dev`는 로컬 시험용 태그다.
