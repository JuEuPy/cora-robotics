# CORA 차량 전진 시험 인수인계
[저장소](https://github.com/JuEuPy/cora-robotics) · [Confluence 핀맵 v5 게시 페이지](https://book0109.atlassian.net/wiki/spaces/PDKY/pages/4849665/Pin+map) · [주행 구동 출력 PDKY-29](https://book0109.atlassian.net/browse/PDKY-29)

목표는 STM32F411CEU6에서 후륜 DC 모터 두 개의 전진 방향과 정지를 확인하는 것. 자율주행은 제외한다. PDKY-77은 센서 수량 문서 수정으로 완료했다. 이후 TB6612FNG 핀맵을 Confluence에 반영했다. 이 대화에서 펌웨어와 .ioc 수정, 실차 시험은 하지 않았다.

## 로컬에서 먼저 확인할 사항
저장소 AGENTS.md를 읽고 현재 브랜치와 작업 트리 상태를 확인한다. STM32/cora.ioc와 생성된 GPIO 및 TIM3 초기화 코드를 아래 배정과 대조한다. 차이와 필요한 변경을 먼저 설명한다.

- TB6612FNG만 사용. 왼쪽 PWMA PB0 TIM3_CH3, AIN1 PB12, AIN2 PB13. 오른쪽 PWMB PB1 TIM3_CH4, BIN1 PB14, BIN2 PB15.
- STBY PA4 MOTOR_STBY, GPIO 출력 Push Pull, No pull, Low Speed, 초기 LOW. 부팅과 리셋 시 구동 금지. PWM 초기값 0. 명시적 시작 입력 후 1회 저속 구동하고 1초 이내 PWM 0 및 STBY LOW로 출력을 차단하는 시험안. 실제 정지와 좌우 극성은 실물에서 확인.
- 초음파 1개 TRIG PB10, ECHO PA7(3.3V 레벨 변환). 후방 ToF 1개 XSHUT PA5 배선안은 실물 확인 필요. 적재함 1개, 리프팅 서보 CH1, CH2 예비. 전체 서보 8개.
- VCC 3.3V, 공통 접지. SZ-08CV는 서보용. 구동 배터리 미확인. 4S BMS 구매 기록만 있음. 4S 완충 16.8V를 VM에 직결 금지. 12V 모터 정지 전류 3.2A는 채널당 평균 정격 1.2A 초과. PWM만으로 전류 제한을 보장할 수 없다. 전압과 전류 보호를 확인하고 차체를 고정해 바퀴를 띄운 상태에서 한 채널씩 확인한다.
