# ST-LINK를 이용한 디버그 방법

Windows의 VS Code에서 ST-LINK/V2로 WEACT-002(STM32F411CEU6)에 펌웨어를 올리고 중단점에서 실행 상태를 확인하는 절차입니다.

## 1. SWD 배선

보드와 ST-LINK의 USB를 모두 분리한 상태에서 실물에 인쇄된 핀 이름을 보고 연결합니다.

| ST-LINK/V2 | WEACT-002 SWD 헤더 | MCU 핀 |
|---|---|---|
| SWDIO | DIO 또는 SWDIO | PA13 |
| SWCLK | CLK 또는 SWCLK | PA14 |
| GND | GND | GND |

보드는 자체 USB로 전원을 공급하고 ST-LINK는 PC의 USB에 꽂습니다. 이 배선에서는 동글의 3.3V와 5V 출력 핀을 비워 둡니다. BOOT0은 평소 실행 위치에 둡니다. [프로젝트 핀맵](pinmap.md)

## 2. VS Code에서 디버그 시작

1. VS Code에서 저장소 루트인 `cora-robotics` 폴더를 엽니다. [디버그 설정](../.vscode/launch.json)과 [CMake 소스 경로 설정](../.vscode/settings.json)이 이 폴더에 있습니다.
2. STM32CubeIDE for Visual Studio Code 확장을 활성화합니다. **실행 및 디버그**(`Ctrl+Shift+D`)에서 **STM32Cube: Launch ST-Link GDB Server**를 선택하고 **F5**를 누릅니다.
3. 현재 설정은 빌드 후 펌웨어를 기록하고 `main()`에서 멈춥니다. 확인할 소스 줄에 **F9**로 중단점을 설정한 뒤 **F5**로 계속 실행합니다. **Shift+F5**로 디버그 세션을 종료합니다.

## 연결이 실패할 때

- **`No bundle project could be found`** — VS Code에서 `cube` 명령을 사용할 수 있는 터미널을 열고 저장소 루트에서 `cube bundle init --project`를 실행합니다. `cube bundle list --project`가 루트의 `.settings/bundles.store.json`을 표시하면 F5를 다시 누릅니다.
- **`could not connect` 또는 `DEV_CONNECT_ERR`** — 디버그 세션을 종료한 뒤 아래 명령을 차례로 실행합니다. 첫 명령은 PC와 동글 사이를, 두 번째 명령은 동글과 MCU 사이를 확인합니다. 예시의 버전 폴더는 설치된 STM32CubeProgrammer 버전에 맞춥니다.

```powershell
$programmer = "$env:LOCALAPPDATA\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe"
& $programmer -l stlink
& $programmer -c port=SWD mode=HotPlug
```

첫 명령에서 `ST-LINK SN`과 `ST-LINK FW`가 나오면 동글이 인식된 것입니다. 펌웨어 버전이 비어 있으면 동글의 USB 연결부터 확인합니다. 첫 명령은 성공하고 두 번째 명령에서 MCU의 `Device ID`를 읽지 못하면 보드 전원과 SWD 세 선을 확인합니다.
