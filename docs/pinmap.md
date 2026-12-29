> 원본: [Confluence PDKY · Pin map](https://book0109.atlassian.net/wiki/spaces/PDKY/pages/4849665/Pin+map) (v5). 내용을 바꿀 때는 Confluence와 함께 고칩니다.

# 환경미화로봇 · STM32 차량 제어

STM32F411CEU6(WEACT-002)를 사용하는 차량 1대 기준이다. 후방 ToF 1개, 적재함 1개, 초음파 센서 1개를 사용한다. 서보는 조향 1개, 적재함 리프팅 1개, 로봇팔·집게 6개로 총 8개다. 1호차와 2호차에 같은 핀맵을 적용한다. 로봇팔은 구매한 아이씨팩토리 ICF0608을 사용한다. 보드의 `A0`는 STM32의 `PA0`를 뜻한다.

## 하위 페이지

| 페이지 | 주요 내용 |
| --- | --- |
| 01 · STM32 전체 핀맵 | 보드 표기, MCU 핀, CubeMX Mode, 부품 단자 대조 |
| 02 · 뒷바퀴 구동과 엔코더 | 좌우 모터 배선, TB6612FNG 제어, 엔코더 출력 확인 |
| 03 · 장애물 감지와 적재함 만재 판정 | ToF 주소 초기화, 초음파 배선과 판정 조건 |
| 04 · 서보 제어와 Jetson 연동 | 서보 채널과 전원 분기, 카메라 연결, 수거·배출 흐름 |
| 05 · CubeMX 설정과 초기 점검 | 주변장치, 인터럽트, 타이머 클럭, 실물 확인 항목 |

## 하드웨어 구성

| 부품 | 차량 1대당 | 역할 |
| --- | --- | --- |
| VL53L0X ToF | 1개 | 후방 거리 측정(통신 명세 기준) |
| HC-SR04 초음파 센서 | 1개 | 적재함 1개의 만재 여부 확인 |
| 차체 내장 엔코더 | 2개 | 좌·우 뒷바퀴의 회전 방향과 속도 측정 |
| DC 모터 드라이버 | 1개 | TB6612FNG로 좌·우 뒷바퀴 DC 모터 구동 |
| PCA9685 | 1개 기준 | 조향·적재함·로봇팔 서보 총 8개 제어 |
| Jetson Orin Nano | 1개 | 카메라 영상 처리, 쓰레기 분류, 주행·수거·배출 명령 |
| ICF0608 로봇팔 | 1개 | 관절과 집게를 움직여 분류된 쓰레기를 해당 적재함에 넣음 |
| 주행 오류 리셋 버튼 | 1개 | 오류 발생 시 STM32 재시작 요청 |

---

# 01 · STM32 전체 핀맵

`부품 쪽 단자`는 전선 반대쪽을 연결하는 위치다. 예를 들어 `PB8 → PCA9685 SCL`은 WEACT-002의 `B8`과 PCA9685의 `SCL`을 연결한다는 뜻이다.

CubeMX에서 **MCU Selector → `STM32F411CEUx`**를 선택한다. 타이머·I²C·UART는 먼저 아래의 **주변장치별 설정**에서 Mode를 활성화한 뒤, `Pinout view`에서 표에 맞는 핀을 지정한다. GPIO 출력과 EXTI 입력은 칩 그림의 해당 핀을 직접 클릭해 선택한다.

핀의 세부 설정은 **System Core → GPIO → Configuration** 또는 해당 주변장치의 **GPIO Settings**에서 확인한다. 표의 `No pull`은 STM32 내부 풀업·풀다운을 끈다는 뜻이다.

## 엔코더

| 기능 | 보드 표기 | STM32 핀 | Pinout에서 선택할 Mode | GPIO Configuration | 부품 쪽 단자 |
| --- | --- | --- | --- | --- | --- |
| 왼쪽 뒷바퀴 엔코더 A상 | `A0` | `PA0` | `TIM2_CH1` | 타이머 대체 기능, `No pull`로 시작 | 왼쪽 엔코더 `A` |
| 왼쪽 뒷바퀴 엔코더 B상 | `A1` | `PA1` | `TIM2_CH2` | 타이머 대체 기능, `No pull`로 시작 | 왼쪽 엔코더 `B` |
| 오른쪽 뒷바퀴 엔코더 A상 | `B6` | `PB6` | `TIM4_CH1` | 타이머 대체 기능, `No pull`로 시작 | 오른쪽 엔코더 `A` |
| 오른쪽 뒷바퀴 엔코더 B상 | `B7` | `PB7` | `TIM4_CH2` | 타이머 대체 기능, `No pull`로 시작 | 오른쪽 엔코더 `B` |

## DC 모터 드라이버

| 기능 | 보드 표기 | STM32 핀 | Pinout에서 선택할 Mode | GPIO Configuration | 부품 쪽 단자 |
| --- | --- | --- | --- | --- | --- |
| 왼쪽 모터 PWM | `B0` | `PB0` | `TIM3_CH3` | `Alternate Function Push Pull`, `No pull`, `Low Speed` | TB6612FNG `PWMA` |
| 오른쪽 모터 PWM | `B1` | `PB1` | `TIM3_CH4` | `Alternate Function Push Pull`, `No pull`, `Low Speed` | TB6612FNG `PWMB` |
| 왼쪽 모터 방향 입력 1 | `B12` | `PB12` | `GPIO_Output` | `Output Push Pull`, `No pull`, `Low Speed`, 초기 `Low` | TB6612FNG `AIN1` |
| 왼쪽 모터 방향 입력 2 | `B13` | `PB13` | `GPIO_Output` | `Output Push Pull`, `No pull`, `Low Speed`, 초기 `Low` | TB6612FNG `AIN2` |
| 오른쪽 모터 방향 입력 1 | `B14` | `PB14` | `GPIO_Output` | `Output Push Pull`, `No pull`, `Low Speed`, 초기 `Low` | TB6612FNG `BIN1` |
| 오른쪽 모터 방향 입력 2 | `B15` | `PB15` | `GPIO_Output` | `Output Push Pull`, `No pull`, `Low Speed`, 초기 `Low` | TB6612FNG `BIN2` |
| 모터 드라이버 활성화 | `A4` | `PA4` | `GPIO_Output` | Output Push Pull, No pull, Low Speed, 초기 Low, User Label `MOTOR_STBY` | TB6612FNG `STBY` |

## I²C 버스와 ToF

| 기능 | 보드 표기 | STM32 핀 | Pinout에서 선택할 Mode | GPIO Configuration | 부품 쪽 단자 |
| --- | --- | --- | --- | --- | --- |
| I²C 클럭 | `B8` | `PB8` | `I2C1_SCL` | `Alternate Function Open Drain`, `No pull`, 버스에 외부 3.3V 풀업 | ToF 1개와 PCA9685의 `SCL` |
| I²C 데이터 | `B9` | `PB9` | `I2C1_SDA` | `Alternate Function Open Drain`, `No pull`, 버스에 외부 3.3V 풀업 | ToF 1개와 PCA9685의 `SDA` |
| 후방 ToF(배선안) 활성화 | `A5` | `PA5` | `GPIO_Output` | `Output Open Drain`, `No pull`, `Low Speed`, 초기 `Low` | 후방 ToF(배선안) `XSHUT` |

## 적재함 초음파 센서

| 기능 | 보드 표기 | STM32 핀 | Pinout에서 선택할 Mode | GPIO Configuration | 부품 쪽 단자 |
| --- | --- | --- | --- | --- | --- |
| 초음파 측정 시작 | `B10` | `PB10` | `GPIO_Output` | `Output Push Pull`, `No pull`, `Low Speed`, 초기 `Low` | HC-SR04 `TRIG` |
| 초음파 응답 | `A7` | `PA7` | `GPIO_EXTI7` | `External Interrupt Mode with Rising/Falling edge trigger detection`, `No pull` | HC-SR04 `ECHO` → 전압 변환 → `PA7` |

## Jetson UART와 SWD

| 기능 | 보드 표기 | STM32 핀 | Pinout에서 선택할 Mode | GPIO Configuration | 부품 쪽 단자 |
| --- | --- | --- | --- | --- | --- |
| Jetson으로 송신 | `A2` | `PA2` | `USART2_TX` | UART 대체 기능, `No pull`로 시작 | Jetson J12 10번 `RX` |
| Jetson에서 수신 | `A3` | `PA3` | `USART2_RX` | UART 대체 기능, `No pull`로 시작 | Jetson J12 8번 `TX` |
| Jetson 통신 접지 | `G` | `GND` | 공통 접지 | CubeMX 설정 없음 | Jetson J12 6번 `GND` |
| ST-LINK 디버그 | SWD 헤더 | `PA13` / `PA14` | `SYS → Debug → Serial Wire` | CubeMX 기본 배정 | `SWDIO` / `SWCLK` |

## GPIO 주행 오류 리셋 버튼

| 기능 | 보드 표기 | STM32 핀 | Pinout에서 선택할 Mode | GPIO Configuration | 부품 쪽 단자 |
| --- | --- | --- | --- | --- | --- |
| 주행 오류 리셋 요청 | A9 | PA9 | `GPIO_Input` | Input, Pull-up, 사용자 라벨 `RESET_BTN` | 누름 버튼 한쪽은 A9, 다른 쪽은 GND |

버튼은 평소 열려 있고 누를 때만 연결되는 타입을 사용한다. 평소에는 내부 풀업으로 HIGH이며, 누르면 LOW가 된다. CubeMX에서 PA9를 `GPIO_Input`으로 선택한 뒤 **System Core → GPIO → Pull-up**을 설정한다. 펌웨어는 버튼을 주기적으로 읽고 채터링을 제거하므로 EXTI 설정은 필요 없다.

유효한 눌림을 감지하면 뒷바퀴 PWM을 0으로 내리고 PA4를 LOW로 설정한 뒤, 펌웨어에서 `NVIC_SystemReset()`을 호출한다. 재부팅 후에는 정지 상태에서 새 출발 명령을 기다린다. 리셋 중에도 STBY가 LOW로 유지되도록 모듈의 풀업 여부와 풀다운 회로를 확인한다.

GPIO 버튼의 감지와 리셋 요청은 펌웨어가 실행 중일 때 동작한다. 펌웨어가 완전히 멈춘 경우에는 보드의 전용 리셋 버튼 또는 `R(NRST)–GND`에 연결한 하드웨어 버튼을 사용한다.

현재 문서의 USART2 배정 기준으로 PA9를 추가한다. TB6612FNG의 STBY와 SWD를 포함해 총 21개를 사용한다. PA6, PA8, PA10은 현재 예비 핀이다. USART1을 PA9/PA10으로 배정하는 서보 피드백용 재배치안을 적용할 때는 이 버튼 핀도 다시 배정해야 한다.

### 리셋 후 청소 복구

리셋 후 STM32는 바퀴 PWM을 0으로 유지한다. STM32와 Jetson의 통신이 다시 연결되고 센서와 구동 상태를 확인하면, 운영자가 복구 방식을 선택한다. Jetson은 선택에 따라 청소 계획을 정한 뒤 STM32에 새 출발 명령을 보낸다.

| 복구 방식 | 동작 |
| --- | --- |
| 처음부터 청소 | 새 작업으로 시작한다. 저장된 청소 진행 기록을 이어받지 않고, 배정받은 청소 경로의 시작점으로 안전하게 이동한 뒤 처음부터 청소한다. 적재함 상태는 센서로 다시 확인한다. |
| 멈춘 지점부터 이어서 청소 | Jetson이 DB에 저장된 해당 차량의 마지막 유효한 청소 진행 기록을 불러온다. 실제 차량 위치를 다시 확인한 뒤, 저장된 마지막 위치와 완료 구간을 기준으로 남은 경로를 다시 계산해 청소를 재개한다. |

Jetson은 주행 중 차량 ID, 작업 ID, 담당 구역, 마지막 확인 위치 또는 경로 지점, 청소 완료 구간과 저장 시각을 DB에 주기적으로 저장한다. 리셋 버튼이 눌리기 직전에만 저장하면 오류 발생 시 기록을 남기지 못할 수 있다. 이어서 청소할 수 있는 범위는 DB에 마지막으로 저장된 진행 기록에 따라 달라진다.

유효한 진행 기록이 없거나 실제 차량 위치를 확인할 수 없으면 차량은 정지 상태를 유지한다. 이때 운영자가 위치를 확인하거나 처음부터 청소를 선택한 뒤 출발시킨다.

---

# 02 · 뒷바퀴 구동과 엔코더

차량 한 대에는 왼쪽·오른쪽 뒷바퀴 모터가 있고, 각 모터에 엔코더가 하나씩 달려 있다. **A상과 B상은 엔코더 하나에서 나오는 신호 두 가닥**이다. 왼쪽 엔코더의 A/B는 `TIM2`가 함께 읽고, 오른쪽 엔코더의 A/B는 `TIM4`가 함께 읽는다. STM32는 펄스가 들어오는 빈도로 회전 속도를, A/B 신호가 바뀌는 순서로 회전 방향을 읽는다.

| 배선 | 연결 |
| --- | --- |
| 왼쪽 모터 구동선 2가닥 | TB6612FNG AO1 / AO2 |
| 오른쪽 모터 구동선 2가닥 | TB6612FNG BO1 / BO2 |
| 왼쪽 엔코더 A/B | STM32 `PA0` / `PA1` |
| 오른쪽 엔코더 A/B | STM32 `PB6` / `PB7` |
| 각 엔코더 `VCC/GND` | 엔코더 정격 전원 및 STM32 공통 `GND` |
| 드라이버 모터 전원 | VM에 전류 제한이 가능한 모터 전원 연결 및 공통 `GND` |

TB6612FNG의 VCC는 STM32의 3.3V에 연결하고 GND는 공통으로 묶는다. 부팅 시 PA4(STBY)는 LOW로 유지한다. 두 PWM의 듀티를 0으로 초기화하고 방향을 설정한 뒤 출발 명령이 들어오면 STBY를 HIGH로 올린다.

**전원 주의** 4S 리튬이온 배터리는 완충 시 16.8V로 VM의 절대 최대 정격 15V를 초과한다. 직접 연결하지 말고 VM 동작 범위(2.5\~13.5V) 안으로 감압한다. 12V에서 모터 한 개의 정지 전류는 3.2A로 드라이버의 채널당 평균 전류 정격 1.2A를 초과한다. 피크 3.2A는 짧은 펄스 조건에서만 허용된다. 전류 제한과 과부하 보호를 확인하기 전에는 부하 주행을 하지 않는다.

실물에서 엔코더 전원과 A/B 출력 전압을 확인한다. A/B가 5V로 출력되면 3.3V 입력에 맞게 변환한다. 표의 `No pull`은 엔코더가 A/B 신호를 직접 구동할 때의 시작값이다. 오픈드레인 출력이면 3.3V 쪽 풀업 조건을 확인한다. `PA0`가 보드의 `KEY` 버튼과 공유되는지 확인하고, 공유되는 보드에서는 엔코더가 연결된 상태로 `KEY`를 누르지 않는다.

---

# 03 · 장애물 감지와 적재함 만재 판정

## VL53L0X ToF 연결

| 단자 | 후방(배선안) |
| --- | --- |
| `SCL` | `PB8` |
| `SDA` | `PB9` |
| `XSHUT` | `PA5` |
| `VIN/VCC` | 모듈 정격 전원 |
| `GND` | 공통 `GND` |
| 초기화 후 7비트 주소 | `0x31` |

통신 명세 0xD1에 따라 후방 ToF 1개를 사용한다. 기존 중앙 채널의 PA5와 초기화 후 주소 0x31을 유지하는 배선안이다. 장착 방향과 실제 배선을 확인한 뒤 후방 거리값을 검증한다. 부팅 시 PA5를 LOW로 유지했다가 오픈드레인 출력을 해제하고 기본 주소 0x29에서 0x31로 설정한다. XSHUT는 모듈 측 풀업을 사용하고 SDA/SCL은 3.3V로 풀업한다. 폴링 시 GPIO1/INT는 연결하지 않는다.

## HC-SR04 적재함 초음파 센서 연결

| HC-SR04 단자 | 적재함 |
| --- | --- |
| `VCC` | 5V |
| `TRIG` | `PB10` |
| `ECHO` | 3.3V 레벨 변환 → `PA7` |
| `GND` | STM32와 공통 `GND` |

`ECHO` 분압 예시는 센서 `ECHO`와 STM32 입력 사이에 10kΩ, STM32 입력과 `GND` 사이에 15kΩ이다. 5V 신호가 약 3.0V로 내려간다. 실제 모듈이 STM32의 3.3V `TRIG`를 인식하는지 단품 시험으로 확인한다.

적재함 위에서 아래를 향하도록 센서를 설치한다. 기준 거리보다 짧은 유효 측정값이 여러 번 연속으로 들어오면 만재로 판단한다. 응답 없음은 측정 실패로 처리하고 리프팅 중에는 판정을 중지한다.

---

# 04 · 서보 제어와 Jetson 연동

## PCA9685 서보모터 드라이버 연결

| PCA9685 단자 | 연결 |
| --- | --- |
| `SCL` | STM32 `PB8` |
| `SDA` | STM32 `PB9` |
| `VCC` | 3.3V 논리 전원 |
| `GND` | STM32와 서보 전원의 공통 `GND` |
| `V+` | 같은 전압으로 구동하는 서보에만 해당 전원 연결 |

| 채널 | 연결하는 서보 |
| --- | --- |
| `CH0` | 앞바퀴 조향 LD-1501MG |
| `CH1` | 적재함 리프팅 서보 |
| `CH2` | 예비(미사용) |
| `CH3` | 로봇팔 베이스 회전 |
| `CH4` | 로봇팔 어깨 |
| `CH5` | 로봇팔 팔꿈치 |
| `CH6` | 로봇팔 손목 굽힘 |
| `CH7` | 로봇팔 손목 회전 |
| `CH8` | 로봇팔 집게 |

PCA9685 기본 주소는 `0x40`이며 PWM은 50Hz로 설정한다. 조향 서보는 6\~8.4V, ICF0608의 MG996R 서보 6개는 판매처 기준 4.8\~6V다. 전원을 별도 분기로 구성할 때는 서보의 신호선을 PCA9685 채널에, 전원선과 접지선을 해당 전원 분배점에 연결한다. 각 분기의 `GND`를 공유하고 서로 다른 전원의 양극을 PCA9685 공통 `V+`에 합치지 않는다.

적재함 서보가 50Hz를 지원하면 CH1에 연결하고 CH2는 예비로 둔다. 다른 주파수가 필요하면 같은 I²C 버스에 주소 0x41인 PCA9685를 추가할 수 있다. 서보 전압은 실제 모델 정격을 따른다.

## Jetson과 카메라

Jetson Orin Nano Developer Kit의 J12 40핀 헤더 기준이다.

| Jetson | STM32 |
| --- | --- |
| J12 8번 `TX` | `PA3 / USART2_RX` |
| J12 10번 `RX` | `PA2 / USART2_TX` |
| J12 6번 `GND` | `GND` |

UART는 3.3V 신호이며 각 보드는 정격 전원으로 구동한다. RealSense D435는 Jetson USB에 연결한다. IMX219를 사용할 경우 Jetson CSI 포트에 연결한다.

Jetson이 수거 명령을 보내면 STM32는 PCA9685 CH3\~CH8로 로봇팔을 움직여 쓰레기를 적재함에 넣는다. 만재 시 Jetson은 배출 장소로 이동하고 STM32는 CH1으로 적재함을 들어 올린다.

---

# 05 · CubeMX 설정과 초기 점검

핀 배치도에서 `TIM2_CH1` 같은 이름은 **그 핀이 담당하는 신호**를 뜻한다. 왼쪽 메뉴의 **Mode**에서 주변장치를 활성화하고, 아래쪽 **Configuration → Parameter Settings**에서 동작 값을 입력한다.

| CubeMX 메뉴 | Mode에서 선택 | Configuration → Parameter Settings |
| --- | --- | --- |
| `System Core → SYS` | `Debug → Serial Wire` | `PA13 = SWDIO`, `PA14 = SWCLK` 배정 확인 |
| `Timers → TIM2` | `Combined Channels → Encoder Mode` | `Encoder Mode TI1 and TI2`, Prescaler `0`, Counter Period `4294967295` (`0xFFFFFFFF`), Clock Division `DIV1` |
| `Timers → TIM4` | `Combined Channels → Encoder Mode` | `Encoder Mode TI1 and TI2`, Prescaler `0`, Counter Period `65535` (`0xFFFF`), Clock Division `DIV1` |
| `Timers → TIM3` | `Clock Source → Internal Clock`, `Channel 3 → PWM Generation CH3`, `Channel 4 → PWM Generation CH4` | Counter Mode `Up`. CH3·CH4 각각 `PWM Mode 1`, Pulse `0`, Polarity `High`. Prescaler와 Counter Period는 아래 표 참고 |
| `Timers → TIM5` | `Clock Source → Internal Clock` | Counter Mode `Up`, Counter Period `4294967295`. Prescaler를 조정해 1MHz 카운터 설정. 외부 채널 미할당 |
| `Connectivity → I2C1` | `I2C` | `Standard Mode`, `100000 Hz`, `7-bit addressing`. `PB8 = SCL`, `PB9 = SDA` 확인 |
| `Connectivity → USART2` | `Asynchronous` | `115200 bps`, Word Length `8 Bits`, Parity `None`, Stop Bits `1`, Hardware Flow Control `None`, Mode `Receive and Transmit` |

## 엔코더 입력 설정

`TIM2`와 `TIM4` 모두 **CH1·CH2에 같은 설정**으로 시작한다.

| 항목 | 초기값 |
| --- | --- |
| Input Polarity | `Rising Edge` |
| Input Selection | `Direct TI` |
| Input Prescaler | `DIV1` |
| Input Filter | `0` |

`Encoder Mode TI1 and TI2`에서 타이머가 A상과 B상을 함께 읽는다. 바퀴를 손으로 앞뒤로 돌려 카운트가 증가·감소하는지 먼저 확인한다.

## 초음파 및 UART 인터럽트

| CubeMX 메뉴 | 설정 |
| --- | --- |
| `System Core → GPIO` | `PA7` Rising/Falling edge 인터럽트 |
| `System Core → NVIC` | `EXTI line[9:5] interrupts` 활성화 |
| `USART2 → NVIC Settings` | `HAL_UART_Receive_IT()`로 수신할 경우 `USART2 global interrupt` 활성화 |

PA7에서 ECHO의 상승·하강 에지를 감지하고 TIM5 카운트 차이로 펄스 길이를 구한다.

## TIM3·TIM5 클럭 설정

**Clock Configuration → APB1 Timer clocks**에 표시된 타이머 입력 클럭을 기준으로 설정한다.

| APB1 타이머 입력 클럭 | TIM3 모터 PWM 10kHz 시작값 | TIM5 초음파 시간 측정 1µs 단위 |
| --- | --- | --- |
| 84MHz | Prescaler `0`, Counter Period `8399` | Prescaler `83`, Counter Period `4294967295` |
| 100MHz | Prescaler `0`, Counter Period `9999` | Prescaler `99`, Counter Period `4294967295` |

- **TIM3 모터 PWM 주파수** = 타이머 입력 클럭 ÷ `((Prescaler + 1) × (Counter Period + 1))`. 10kHz는 TB6612FNG 시험 시작값이다.
- **TIM5 카운터 주파수** = 타이머 입력 클럭 ÷ `(Prescaler + 1)`. 1MHz에서 카운터가 1 증가하는 시간은 1µs다.
- **서보 PWM 50Hz**는 PCA9685에서 설정한다. CubeMX에서 서보용 PWM 핀을 따로 배정할 필요가 없다.

## 전원 투입 전 실물 확인

이 핀맵은 문서 기준이다. 차량에 전원을 넣기 전에 엔코더 출력 전압, `PA0`와 `KEY` 공유 여부, 적재함 서보 정격, 최종 모터 드라이버 모델을 실물에서 확인한다.
