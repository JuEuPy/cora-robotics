# AGENT.md — 프로젝트 AI 개발 지침

- 프로젝트: 자율주행 분리수거 차량
- 문서 버전: v1.0 (초안)
- 작성일: 2026-12-09 (KST)
- 적용 대상: 모든 개발자 및 AI 코딩 에이전트
- 기본 개발 언어: C
- 보조 개발 언어: 필요에 따라 C++, Python

## 1. 필수 작업 원칙

- 이 문서는 코드 생성, 수정, 검토 및 리팩터링 시 적용한다.
- 작업 전 기존 코드, 관련 헤더, 빌드 설정, 공식 요구사항 및 통신 명세서를 확인한다.
- C로 구현 가능한 기능은 가급적 C로 구현한다. STM32 펌웨어와 Jetson 소프트웨어 모두 C를 우선 고려한다.
- AI 추론, 영상 처리, 외부 프레임워크 등의 제약 또는 개발 효율상 합리적인 이유가 있는 경우에만 C++ 또는 Python을 사용한다. 언어 변경이나 혼용의 이유를 명시한다.
- 기존 아키텍처와 인터페이스를 유지하고 요청 범위 밖의 수정, 이름 변경 및 리팩터링을 지양한다.
- 불명확한 하드웨어 사양, 핀맵, 안전 조건 및 통신 값을 임의로 확정하지 않는다.
- 규칙 충돌이나 예외가 필요한 경우 사유를 명시하고 팀과 협의한다. 필요한 정보가 부족하면 해당 제약을 명시하며 안전에 영향을 주는 가정을 임의로 적용하지 않는다.

### 1.1. 적용 우선순위

1. 시스템 안전 요구사항
2. 공식 통신 및 인터페이스 명세서
3. 외부 라이브러리 및 프레임워크의 필수 규칙
4. 프로젝트 코딩 컨벤션 및 본 문서
5. 개인 코딩 스타일

상위 규칙끼리 충돌하면 임의로 해결하지 않는다. STM32 HAL/CMSIS, CubeMX 자동 생성 코드, C 표준 라이브러리, Linux API, 외부 라이브러리 및 고정 인터페이스의 이름은 임의로 변경하지 않는다.

## 2. 명명 규칙 (Naming Convention)

| 대상 | 규칙 | 예시 |
| --- | --- | --- |
| 지역·전역 변수 및 매개변수 | camelCase | `motorSpeedRpm` |
| Boolean 변수 | camelCase, 의미에 맞는 표현 | `isConnected` |
| 배열·포인터·이중 포인터 | camelCase | `rxBuffer`, `targetMotor`, `buffers` |
| 구조체·공용체·열거형 변수 및 멤버 | camelCase | `vehicleStatus`, `sensorData`, `motorState` |
| 함수 포인터 변수 | camelCase | `sensorCallback` |
| 함수 및 사용자 정의 타입 | PascalCase | `SetMotorSpeed`, `MotorControl` |
| 구조체·공용체 태그 | PascalCase + Tag | `MotorControlTag` |
| 열거형 상수 | UPPER_SNAKE_CASE | `MOTOR_STOP` |
| 매크로 및 이름이 지정된 상수 | UPPER_SNAKE_CASE | `RX_BUFFER_SIZE` |
| C 소스·헤더 파일 및 디렉터리 | snake_case | `motor_control.c`, `motor_control.h` |

### 2.1. 변수

- 자료형 접두어를 사용하지 않는다. `u16MotorSpeed`, `bIsConnected`, `aRxBuffer`, `pData`, `stMotorControl`, `eMotorState`, `fnCallback` 등의 헝가리안 표기법을 신규 코드에 적용하지 않는다.
- 자료형이 변경되어도 역할이 동일하면 변수명을 유지한다.
- Boolean 변수는 `is`, `has`, `can`, `should` 등의 의미 표현을 사용한다. `flag`처럼 의미가 불명확한 이름을 지양한다.
- 배열은 필요 시 복수형을 사용한다. 포인터도 역할을 중심으로 명명하며, 동일 범위에서 원본과 구분해야 할 경우 `Ref`, `Ptr`, `Out` 등을 선택적으로 사용할 수 있다.
- 단순 반복문 인덱스 및 좌표는 `i`, `j`, `x`, `y`, `z` 등을 허용한다.
- `data`, `temp`, `cnt`, `val`, `buf`, `err`처럼 문맥 없이 불명확한 이름은 지양한다. `packetCount`, `sensorValue`, `uartRxBuf`처럼 역할을 명시한다.

### 2.2. 변수명 길이 및 축약어

- 의미 단어는 가급적 3개 이하로 작성한다. 4개 이상이면 축약 가능성을 검토하고, 5개 이상이면 이름과 역할을 재검토한다.
- 물리량·데이터 단위 및 Boolean 상태 표현 `is`, `has`, `can`, `should`는 단어 수에서 제외한다. 표준 복합 축약어는 하나의 단어로 계산한다.
- 먼저 문맥상 중복되는 단어를 제거하고, 다음으로 표준 축약어를 사용한다. 단순 축약은 글자 수를 줄일 뿐 의미 단어 수를 자동으로 줄이지 않는다.
- 현재값·목표값·이전값, 센서 방향, 오류 대상 등 핵심 의미를 잃어서는 안 된다.
- 단어가 3개 이하이며 충분히 읽기 쉬우면 불필요하게 축약하지 않는다.
- 의미 손실, 안전 제어 및 외부 인터페이스 등의 이유가 있으면 3개를 초과해도 된다. 함수명·타입명·매크로·상수에는 이 제한을 강제하지 않는다.
- 동일한 의미에는 동일한 축약어를 사용한다. 신규 축약어는 임의 생성하지 않고 팀 협의 후 추가한다.
- 변수명 첫 단어에 위치한 축약어는 camelCase에 맞춰 소문자로 시작한다. 예: `rxBuffer`, `uartRxBuf`, `isEStopActive`, `crcValue`.
- `Temp`는 Temperature의 의미로만 사용한다. 임시 값에는 역할을 드러내는 별도 이름을 사용한다. `Cur`는 현재값을 의미하며 전류와 혼동하지 않는다.

| 원본 단어 | 허용 축약어 | 원본 단어 | 허용 축약어 |
| --- | --- | --- | --- |
| Current | Cur | Previous | Prev |
| Target | Tgt | Reference | Ref |
| Maximum | Max | Minimum | Min |
| Average | Avg | Configuration | Cfg |
| Information | Info | Parameter | Param |
| Value | Val | Count | Cnt |
| Index | Idx | Number | Num |
| Identifier | Id | Length | Len |
| Error | Err | Threshold | Thresh |
| Initialize | Init | Control | Ctrl |
| Communication | Comm | Command | Cmd |
| Response | Resp | Request | Req |
| Receive | Rx | Transmit | Tx |
| Buffer | Buf | Packet | Pkt |
| Sequence | Seq | Acknowledgment | Ack |
| Negative Acknowledgment | Nack | Heartbeat | Hb |
| Watchdog | Wdt | Protocol | Proto |
| Checksum | ChkSum | Serialize | Ser |
| Deserialize | Deser | Pointer | Ptr |
| Output | Out | Vehicle | Veh |
| Position | Pos | Velocity | Vel |
| Acceleration | Accel | Distance | Dist |
| Direction | Dir | Temperature | Temp |
| Frequency | Freq | Encoder | Enc |
| Steering | Steer | EmergencyStop | EStop |
| Obstacle | Obs | Object | Obj |
| Detection | Det | Battery | Batt |
| Voltage | Volt | Image | Img |
| Camera | Cam | Coordinate | Coord |
| Resolution | Res | Confidence | Conf |
| BoundingBox | Bbox | Inference | Infer |
| Classification | Cls | TargetObject | TgtObj |
| DistanceSensor | DistSensor | | |

공통 용어: Vehicle, Motor, Steering, RobotArm, Joint, Gripper, CargoBin, Obstacle, TargetObject, Encoder, DistanceSensor, EmergencyStop, Heartbeat, Watchdog, Communication, Packet, Frame, Command, Payload, State(상태), Status(상태 정보), Error, Position, Direction, Speed, Angle, Distance, Control, Configuration. 공식 명세서의 용어가 우선한다.

| 축약 전 | 축약 후 (문맥상 의미가 명확한 경우) |
| --- | --- |
| `lastHeartbeatReceiveTimeMs` | `lastHbRxMs` |
| `targetVehicleMovingSpeedMps` | `tgtVehSpeedMps` |
| `uartReceiveDataBuffer` | `uartRxBuf` |
| `frontObstacleDetectionDistanceMm` | `frontObsDistMm` |
| `receivedPacketPayloadLength` | `rxPayloadLen` |
| `vehicleCommunicationConfiguration` | `vehCommCfg` |
| `robotArmJointTargetAngleDeg` | `jointTgtAngleDeg` |
| `isEmergencyStopConditionActive` | `isEStopActive` |

### 2.3. 단위 표기

물리량 및 시간 단위는 필요 시 변수명 끝에 표시하며, 축약을 위해 제거하지 않는다. 단위가 다른 값은 명시적으로 변환한다. 통신 데이터 단위 및 스케일은 공식 명세서를 우선한다.

| 단위 | 접미어 | 예시 |
| --- | --- | --- |
| ms | Ms | `timeoutMs` |
| mm | Mm | `distanceMm` |
| m/s | Mps | `vehicleSpeedMps` |
| m/s² | Mps2 | `accelerationMps2` |
| degree | Deg | `steeringAngleDeg` |
| rad | Rad | `steeringAngleRad` |
| rad/s | Radps | `angularVelRadps` |
| RPM | Rpm | `motorSpeedRpm` |
| V | V | `batteryVoltageV` |
| A | A | `motorCurrentA` |
| W | W | `motorPowerW` |
| Hz | Hz | `pwmFrequencyHz` |
| °C | Celsius | `motorTempCelsius` |
| kg | Kg | `cargoMassKg` |
| % | Percent | `batteryLevelPercent` |
| byte | Bytes | `packetSizeBytes` |
| pixel | Px | `imgWidthPx` |

### 2.4. 함수 및 사용자 정의 자료형

- 함수는 PascalCase를 사용하고 가능하면 동사로 시작한다. 반환 자료형 접두어를 사용하지 않는다.
- 매개변수가 없는 C 함수는 `(void)`를 명시한다. 매개변수에는 변수 명명 규칙을 적용한다.
- 권장 동사: Init, Deinit, Set, Get, Read, Write, Send, Receive, Update, Check, Calculate, Process, Parse, Validate, Serialize, Deserialize, Start, Stop, Reset, Enable, Disable, Is, Has, Can, Handle.
- 구조체, 공용체, C 열거형 선언에는 `typedef`를 사용하고 타입 이름은 PascalCase로 작성한다. 구조체 및 공용체 태그는 `Tag` 접미어를 사용한다. `_MotorControl`과 같은 구현체 예약 식별자를 사용하지 않는다.
- 열거형 상수는 기능별 접두어를 권장한다. 공식 프로토콜에 정의된 값은 임의로 변경하지 않는다.
- 함수 포인터 타입은 PascalCase로 작성하고 `Callback`, `Handler` 등의 접미어를 권장한다.

```c
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef enum
{
    MOTOR_STOP = 0,
    MOTOR_FORWARD,
    MOTOR_REVERSE,
    MOTOR_ERROR
} MotorState;

typedef struct MotorControlTag
{
    int16_t targetSpeedRpm;
    int16_t currentSpeedRpm;
    int32_t encoderCount;
    bool isRunning;
    MotorState state;
} MotorControl;

typedef union SensorDataTag
{
    uint32_t value;
    uint8_t bytes[4];
} SensorData;

typedef void (*SensorCallback)(uint16_t sensorValue);

void SetMotorSpeed(int16_t targetSpeedRpm);
bool IsEmergencyStopActive(void);
```

### 2.5. 매크로 및 상수

- UPPER_SNAKE_CASE를 사용하고 필요한 단위를 끝에 붙인다.
- 의미 있는 고정값은 매크로 또는 상수로 정의하는 것을 권장한다.
- `MAX`, `MIN`, `DEFAULT`, `COUNT`, `SIZE`, `LENGTH`, `INTERVAL`, `TIMEOUT`, `DELAY`, `THRESHOLD`, `FREQUENCY` 등의 공통 용어를 사용한다.
- 읽기 전용 대상을 가리키는 포인터(`const uint8_t *packetData`)는 일반 변수 명명 규칙을 적용한다.

## 3. 코드 형식 및 모듈 구성

### 3.1. C/C++ 코드 정렬

- 탭 대신 공백 4칸으로 한 단계씩 들여쓴다.
- 함수, 조건문, 반복문의 여는 중괄호는 다음 줄에 둔다(Allman). 닫는 중괄호와 `else`도 각각 별도 줄에 둔다.
- 제어문 키워드와 여는 괄호 사이는 한 칸 띄운다. 함수 호출은 함수명과 괄호를 붙인다.
- 대입 연산자와 이항 비교 연산자 양쪽은 한 칸씩 띄운다.
- 조건문과 반복문은 실행문이 한 줄이어도 중괄호를 사용하는 것을 권장한다.
- 기존 중괄호 및 들여쓰기 규칙을 유지하면서, 가독성을 해치지 않는 범위에서 함수 호출, 선언, 대입 및 간단한 표현식은 가급적 한 줄로 작성한다.

```c
if (a > 0)
{
    a = 1;
}
else
{
    a = 2;
}
```

자동 정렬에는 clang-format을 사용한다. 아래는 프로젝트 루트의 `.clang-format`에 사용할 설정 예시다. 직접 작성하거나 수정한 C/C++ 코드에만 적용하고, 자동 생성 코드와 외부 라이브러리는 제외한다.

```yaml
BasedOnStyle: LLVM
BreakBeforeBraces: Allman
IndentWidth: 4
TabWidth: 4
UseTab: Never
SpaceBeforeParens: ControlStatements
SpaceBeforeAssignmentOperators: true
AllowShortFunctionsOnASingleLine: None
AllowShortIfStatementsOnASingleLine: Never
AllowShortLoopsOnASingleLine: false
AllowShortBlocksOnASingleLine: Never
```

### 3.2. 모듈 구성

- 모든 자체 헤더에 중복되지 않는 UPPER_SNAKE_CASE Header Guard를 작성한다.
- 같은 모듈의 `.c`와 `.h`는 동일한 기본 이름을 사용한다.
- 주석은 설계 의도, 복잡한 연산, 하드웨어 제약 및 예외 처리 이유를 설명한다. 추가 구현은 `TODO`, 알려진 수정 필요 문제는 `FIXME`로 표시한다.
- 자동 생성 파일과 외부 라이브러리 파일명·코드는 임의로 변경하지 않는다.

```c
#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include <stdint.h>

void InitMotor(void);
void SetMotorSpeed(int16_t targetSpeedRpm);

#endif
```

## 4. 메모리 및 안전한 C 코드 작성

### 4.1. 펌웨어 동적 메모리 할당 금지

- STM32 및 Arduino 펌웨어에서 `malloc()`, `calloc()`, `realloc()`, `free()` 및 C++ 동적 할당·해제 `new`/`delete`를 사용하지 않는다.
- 고정 크기 배열 및 사전 정의 버퍼로 관리한다. 큰 지역 배열의 스택 사용량을 검토하고 VLA 사용을 지양한다.
- 라이브러리 또는 API가 내부적으로 동적 할당을 사용하는지 확인한다.
- 해당 제한을 Jetson 상위 제어·AI 소프트웨어에 일괄 적용하지 않는다.

### 4.2. 헤더 파일 및 전역 변수

- 프로젝트 자체 헤더에 `static` 변수나 함수를 선언·정의하지 않는다. `static inline` 함수도 사용하지 않는다.
- 소스 파일 내부에서 접근 범위를 제한하거나 상태를 유지하는 `static`은 허용한다.
- 불필요한 전역 변수를 지양하고 모듈 내부 상태는 가급적 소스 파일의 `static` 변수와 함수 인터페이스로 관리한다.
- 외부 공유가 필요한 전역 변수는 헤더에서 `extern`으로 선언하고 소스 파일 한 곳에서 정의한다.

### 4.3. 초기화 및 범위 검증

- 초기화되지 않은 지역 변수의 값을 사용하지 않는다. 구조체·배열은 필요한 초기값을 명시하고, 유효한 대상을 가리키지 않는 포인터는 `NULL`로 초기화하는 것을 권장한다.
- 센서 및 모터 상태는 안전 요구사항에 맞게 초기화한다. 구조체의 0 초기화가 항상 안전한 상태라고 가정하지 않는다.
- 역참조 전에 포인터의 NULL 여부, 대상 범위 및 수명을 확인한다. NULL 확인만으로 유효성이 보장되는 것은 아니다.
- 배열 인덱스, 원본·대상 버퍼 용량, 실제 수신 길이, 정수 오버플로 및 버퍼 오버플로 가능성을 확인한다.

### 4.4. 인터럽트 및 공유 데이터

- ISR은 가능한 한 짧게 유지하고 블로킹, 장시간 대기 및 복잡한 연산은 지양한다.
- ISR과 일반 실행 흐름 사이의 공유 변수에는 필요한 경우 `volatile`을 적용한다. `volatile`만으로 원자성과 동기화가 보장된다고 가정하지 않는다.
- 필요에 따라 임계 구역, 원자적 연산 또는 적절한 동기화 방법을 적용한다.
- DMA 공유 버퍼의 접근 시점 및 대상 하드웨어의 캐시 일관성을 고려한다.

## 5. 통신 데이터 처리 (Serialization / Deserialization)

### 5.1. 필수 원칙

- Jetson ↔ STM32 및 기타 장치 간 구조화된 통신 데이터는 공식 명세서에 따라 직렬화·역직렬화한다.
- 프로그램 내부 자료구조와 실제 전송되는 바이트 배열을 구분한다.
- 일반 구조체·공용체의 메모리를 그대로 전송하거나 수신 버퍼를 구조체 포인터로 직접 형변환하여 접근하지 않는다.
- Packed 구조체가 명세서에 있더라도 선언만으로 패딩, 바이트 순서, 자료형 표현 및 유효성이 모두 보장된다고 가정하지 않는다.
- `<stdint.h>`의 고정 크기 정수 자료형을 우선 사용한다. `int`, `long`, `size_t` 등의 플랫폼 의존 크기를 전송 형식으로 사용하지 않는다.
- `bool` 및 `enum`은 명세서에서 지정한 정수 표현으로 변환하고 수신된 값이 정의된 값인지 검증한다. 포인터 주소를 전송하지 않는다.
- 실수를 전송할 경우 크기·표현 형식·바이트 순서를 명세서에 명시해야 한다. 정수 스케일링은 단위·비율·범위를 따른다.
- Jetson ↔ STM32의 다중 바이트 필드는 공식 명세서의 Little Endian을 적용한다. 통신 상대가 동일한 Endianness여도 명시적으로 변환한다.
- 펌웨어 직렬화·역직렬화에 동적 할당을 사용하지 않는다. 호출부에서 성공·실패를 확인할 수 있게 구현한다.

### 5.2. 송수신 처리 순서

```text
TX: 내부 데이터 검증 → 직렬화 → 프레임 구성 → CRC 등 무결성 정보 생성 → 송신
RX: 수신 버퍼 → 프레임 분리 및 길이·무결성 검증 → 역직렬화 → 값·안전 상태 검증 → 명령 처리
```

- SOF, LEN, TYPE, SEQ, PAYLOAD 및 CRC의 구조·크기·검증 방법은 공식 통신 명세서를 따른다.
- 수신 길이 및 버퍼 용량을 확인하기 전에 범위를 벗어나 접근하지 않는다. 불완전 프레임 및 연속 프레임을 고려한다.
- 정의되지 않은 유형, 잘못된 길이, CRC 불일치, 유효하지 않은 열거형 및 허용 범위 밖의 값은 정상 명령으로 처리하지 않는다.
- 역직렬화 실패 데이터를 제어 로직에 반영하지 않는다. 모터·액추에이터 제어 전 현재 안전 상태를 확인한다.
- 통신 오류, Heartbeat 및 안전 정지 처리는 공식 명세서와 안전 요구사항을 따른다. 미확정 SOF 값, CRC 방식, 타임아웃, 안전 임계값 등을 임의로 결정하지 않는다.
- 기존 통신 데이터의 크기, 순서, 값 및 구조를 임의로 변경하지 않는다. 변경이 필요하면 명세서 개정 및 양측 호환성 검토를 먼저 수행한다.

### 5.3. 직렬화 예시 (16비트 Little Endian)

다음은 데이터 변환 방식의 예시이며 공식 패킷 구현이나 확정 사양이 아니다. `0x1234`는 `0x34, 0x12` 순서로 변환한다.

```c
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

bool SerializeUint16LE(uint8_t *buffer, size_t bufferSize, uint16_t value)
{
    if (buffer == NULL || bufferSize < 2U)
    {
        return false;
    }

    buffer[0] = (uint8_t)(value & 0xFFU);
    buffer[1] = (uint8_t)((value >> 8U) & 0xFFU);

    return true;
}

bool DeserializeUint16LE(const uint8_t *buffer, size_t bufferSize, uint16_t *outValue)
{
    if (buffer == NULL || outValue == NULL || bufferSize < 2U)
    {
        return false;
    }

    *outValue = (uint16_t)((uint16_t)buffer[0] |
                          ((uint16_t)buffer[1] << 8U));

    return true;
}
```

### 5.4. 권장 모듈 및 검증

| 모듈 | 역할 |
| --- | --- |
| `uart_comm.c` / `.h` | UART 송수신 및 버퍼 관리 |
| `protocol.c` / `.h` | 프레임 구성·분리·검증 |
| `serialization.c` / `.h` | 직렬화·역직렬화 |
| `motor_control.c` / `.h` | 모터 제어 |
| `safety_control.c` / `.h` | 안전 제어 및 오류 대응 |

실제 저장소 구조를 우선한다. 필요 시 `protocol` 모듈에 직렬화를 포함할 수 있으며 변환 로직을 중복 구현하지 않는다.

통신 변경 시 정상 데이터, 최소·최대값, 부호 있는 정수, NULL, 부족한 버퍼, 잘못된 길이, 정의되지 않은 유형, CRC 오류, 불완전·연속 프레임, 명령 범위 오류를 검증한다. 왕복 변환 결과와 명세서의 기대 바이트 배열을 각각 비교하며, 가능한 환경에서 Jetson ↔ STM32 실제 송수신을 검증한다.

## 6. 변경 및 Git 작업 원칙

- 기존 변수명, 함수명, 타입명을 변경해야 할 때 관련 선언·정의·호출부를 일관되게 수정한다.
- 명명 규칙 적용을 이유로 요청하지 않은 파일을 일괄 수정하지 않는다. 공식 프로토콜 및 외부 API의 고정 명칭은 유지한다.
- Git 작업은 프로젝트의 별도 Git 컨벤션을 따른다. 기본 커밋 유형은 `feat`, `fix`, `docs`, `refactor`, `chore`이다.
- 실제 변경에 맞는 커밋 메시지를 작성하고 관련 Jira 이슈 키가 존재하는 경우 팀 규칙에 따라 사용한다. 이슈 키를 만들어내지 않는다.
- 별도 승인 없이 공유 이력 재작성, 강제 Push, 브랜치 삭제 또는 PR Merge를 수행하지 않는다.
- 비밀 정보, 인증 토큰 및 불필요한 빌드 결과물을 커밋하지 않는다.

## 7. 작업 완료 검토 (AI Checklist)

- [ ] C 우선 원칙과 기존 아키텍처·공식 명세서를 준수했는가?
- [ ] 변수·함수·타입·상수·파일명이 각 명명 규칙을 준수하는가?
- [ ] 변수명에 자료형 접두어가 없고, 3단어 권장 기준 및 표준 축약어를 검토했는가?
- [ ] 필요한 단위 표기 및 명확한 의미를 유지했는가?
- [ ] 펌웨어 동적 메모리 할당과 자체 헤더의 static 변수·함수가 없는가?
- [ ] 초기화, 포인터 수명, 배열·버퍼 범위 및 오버플로를 검토했는가?
- [ ] ISR 및 공유 데이터 처리가 적절한가?
- [ ] 통신 데이터를 직렬화·역직렬화하고 길이·무결성·값을 검증했는가? (해당 시)
- [ ] 검증되지 않은 명령이 하드웨어 제어에 사용되지 않는가?
- [ ] 공식 명세서의 Endianness 및 데이터 구조를 유지했는가?
- [ ] 요청 범위 밖의 코드 변경이 없는가?
- [ ] 가능한 빌드 및 테스트를 수행하고 실제 결과를 확인했는가?

작업 완료 시 변경 내용, 변경 파일, 빌드·테스트의 실제 결과, 미실시 항목 및 사유, 남은 위험과 적용한 예외를 명시한다. 수행하지 않은 테스트나 하드웨어 검증을 성공으로 보고하지 않는다.

## 8. 문서 관리

- 본 문서는 기존 코딩 컨벤션의 AI 실행용 요약 지시서이다. 상세 코딩 컨벤션과 공식 요구사항·인터페이스 명세서도 함께 참조한다.
- 별도로 정의되지 않은 C++/Python 전용 규칙 및 C 표준 버전을 임의로 확정하지 않는다.
- 예제의 값 및 모듈 구성은 규칙 설명용이며 확정된 시스템 사양이 아니다.
- 규칙의 신규 추가 및 변경은 팀 협의 후 관련 문서에 함께 반영한다.

## Git 작업 규칙

### 커밋 메시지

커밋 메시지는 다음 형식을 준수한다.

```
<type>: [<Jira 이슈 키>] <변경 내용>
```

사용 가능한 기본 커밋 유형은 다음과 같다.

- feat: 신규 기능 개발 및 기존 기능 확장
- fix: 버그 및 오류 수정
- docs: 문서 작성 및 수정
- refactor: 기존 동작 변경 없이 코드 구조 개선
- chore: 일반적인 프로젝트 관리 작업

### 작성 원칙

- 커밋 유형은 영어 소문자로 작성한다.
- 변경 내용은 한글로 작성한다.
- 기술 용어 및 식별자는 원문을 유지한다.
- 실제 등록된 Jira 이슈 키를 사용한다.
- Jira 이슈 키를 임의로 생성하지 않는다.
- 실제 변경 사항을 기반으로 작성한다.
- 수행하지 않은 테스트를 완료했다고 기록하지 않는다.
- GitLens 커밋 메시지 생성 설정과 동일한 작성 기준을 유지한다.

### 브랜치 운영

- 기능별 브랜치를 기반으로 개발한다.
- 현재 작업 브랜치 및 변경 사항을 먼저 확인한다.
- main 브랜치에서 직접 개발하지 않는다.
- 사용자 승인 없이 브랜치를 변경하거나 생성하지 않는다.
- 미확정된 병합 경로를 임의로 결정하지 않는다.

### Git 작업 권한

사용자의 명시적인 요청 또는 승인 없이 다음 작업을 수행하지 않는다.

- git add
- git commit
- git push
- git pull
- git merge
- 브랜치 생성 및 삭제
- Pull Request 생성

Force Push 및 공유 브랜치 이력의 임의 변경을 금지한다.

팀원의 기존 변경 사항을 임의로 삭제하거나 덮어쓰지 않는다.

### 작업 완료 보고

작업 완료 시 다음 내용을 보고한다.

- 수정 파일
- 주요 변경 사항
- 테스트 수행 결과
- 미해결 문제
- 권장 커밋 메시지

### Jira 이슈 키 자동 추출

- 커밋 메시지 생성 전 `git branch --show-current`를 실행하여 현재 브랜치명을 확인한다.
- 브랜치명에서 `PDKY-[0-9]+` 패턴에 해당하는 Jira 이슈 키를 추출한다.
- 추출하거나 사용자가 지정한 Jira 이슈 키는 권장·실제 커밋 메시지에서 항상 대괄호로 한 번 감싼다. 예: `[PDKY-44]`.
- 사용자가 명시적으로 지정한 이슈 키가 있는 경우 해당 키를 우선 사용한다.
- Jira 이슈 키를 확인할 수 없는 경우 사용자에게 이슈 번호를 요청한다.
- 존재하지 않는 이슈 키를 임의로 생성하지 않는다.
- PDKY-XXX와 같은 임시 이슈 키로 실제 커밋하지 않는다.
- 사용자의 승인 없이 Commit 및 Push를 수행하지 않는다.

## push test
