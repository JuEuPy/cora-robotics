# 레거시 · USB DFU로 펌웨어 업로드

이 프로젝트에서 ST-LINK 도입 전에 사용한 업로드 절차입니다. ST-LINK 없이 빌드된 ELF를 기록하고 검증할 때 사용할 수 있습니다. 중단점을 사용하는 개발 절차는 [ST-LINK를 이용한 디버그 방법](stm32_stlink_debug.md)을 따릅니다.

1. VS Code에서 STM32 프로젝트를 Debug로 빌드해 `STM32/build/Debug/cora.elf`를 생성합니다.
2. 대상 보드의 BOOT0을 부트로더 진입 위치로 설정하고 USB를 연결한 뒤 RESET을 누릅니다. USB DFU 모드의 보드는 한 대만 연결합니다.
3. 저장소 루트의 PowerShell에서 `.\STM32\upload.bat`을 실행합니다. [업로드 스크립트](../STM32/upload.bat)가 표시한 ELF 경로와 USB 포트를 확인한 뒤 `Y`를 입력합니다.
4. 쓰기와 검증이 완료되었다는 메시지가 나오면 BOOT0을 평소 실행 위치로 되돌리고 RESET을 누릅니다.
