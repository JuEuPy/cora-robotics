# CORA 공통 구조화 로깅 명세서

- 버전: v1.0 초안
- 작성일: 2026-12-28 (KST)
- 적용 대상: Jetson, STM32, Ubuntu 관제 및 향후 통합 로그 뷰어
- 구현 기준: Jetson 비동기 로거 및 공통 C 인터페이스
- 관련 문서: [통신 프로토콜 v1.0](protocol.md), [개발 지침](../AGENTS.md)

## 1. 목적 및 구현 범위

차량의 통신, 함수 호출, 오류 발생 위치를 공통 형식으로 기록하고 장치별 로그를 비교할 수 있도록 한다. 로거는 차량 제어 및 안전 처리와 분리하며, 로깅 실패가 명령 처리 결과나 안전 동작을 변경하지 않도록 한다.

| 대상 | 현재 상태 |
| --- | --- |
| 공통 C 인터페이스 및 레코드 | 구현 |
| Jetson 비동기 JSONL 저장 | 구현 및 기본 실물 검증 |
| Ubuntu 로거 | 구현 예정 |
| STM32 로그 생성·보관·전달 | 협의 및 구현 예정 |
| 통합 로그 뷰어 | 별도 단계 |
| 처리 성능 및 큐 포화 검증 | 보류 |

로그 전송을 위한 UART 메시지 추가, 기존 제어 패킷 변경, ROS 연동 및 장치 간 시계 동기화 방식은 이 명세에서 확정하지 않는다.

## 2. 로깅 모듈 구조

```text
common/
├── CMakeLists.txt
├── Inc/logger/
│   ├── logger_types.h    공통 자료형
│   ├── logger.h          공개 호출 인터페이스
│   └── logger_port.h     플랫폼 구현 인터페이스
└── Src/logger/
    └── logger.c          공통 로그 생성 및 검증

JETSON/
├── main.c                초기화 및 정상 종료
├── Inc/debug_cli.h       Debug CLI 선언
├── src/debug_cli.c       개발용 로그 테스트
├── src/logger_port.c     시간 획득, 로그 큐, 저장 스레드, JSONL 기록
└── tests/                로거 검증 코드
```

헤더 의존성은 아래와 같다. 화살표는 참조하는 방향이다.

```mermaid
flowchart TD
    CORE["logger.c"] --> API["logger.h"]
    CORE --> PORT["logger_port.h"]
    JETSON["JETSON/src/logger_port.c"] --> PORT
    API --> TYPES["logger_types.h"]
    PORT --> TYPES
```

로그 호출은 다음 순서로 처리한다.

```mermaid
flowchart TD
    CALL["LOG_COMM / LOG_CALL / LOG_ERROR"] --> PUBLIC["LogComm / LogCall / LogError"]
    PUBLIC --> RECORD["RecordLog: 장치 ID와 시각 설정"]
    RECORD --> WRITE["WriteLog: 플랫폼별 기록 요청"]
    WRITE --> QUEUE["Jetson 로그 큐"]
    QUEUE --> WORKER["전용 저장 스레드"]
    WORKER --> FILE["날짜별 JSONL 파일"]
```

공통 모듈은 플랫폼별 함수를 직접 호출하고, 빌드 시 해당 플랫폼의 구현을 링크한다. 특정 OS의 파일 API나 스레드 API는 공통 로거에 포함하지 않는다.

## 3. 공통 로그 레코드

내부 자료형은 [logger_types.h](../common/Inc/logger/logger_types.h)를 기준으로 한다. C 구조체의 메모리를 그대로 파일 또는 통신 채널에 출력하지 않고 필드별로 직렬화한다.

| 필드 | C 자료형 | JSON 자료형 | 의미 |
| --- | --- | --- | --- |
| `logType` | `LogType` | 정수 | 로그 종류 |
| `deviceId` | `const char *` | 문자열 | 로그를 발생시킨 장치 식별자 |
| `timeMs` | `uint64_t` | 정수 | 로그 호출 시각(ms) |
| `timeBase` | `LogTimeBase` | 정수 | 시간 기준 |
| `module` | `const char *` | 문자열 | 소스 모듈 |
| `function` | `const char *` | 문자열 | 로그 호출 함수 |
| `lineNum` | `uint32_t` | 정수 | 호출 위치의 소스 코드 줄 번호 |
| `callPhase` | `LogCallPhase` | 정수 | 함수 진입·종료 구분 |
| `message` | `const char *` | 문자열 또는 null | 상세 메시지, 없으면 null |
| `packet` | `LogPacketInfo` | 객체 또는 null | 통신 관련 정보, 해당 없으면 null |

모든 상위 키는 출력한다. `deviceId`, `module`, `function`은 비어 있지 않은 문자열을 사용한다. 현재 Jetson의 장치 식별자 `jetson-01`은 개발용 고정값이며, 차량별 식별자 배정 및 설정 방식은 추후 정한다.

### 3.1. 로그 종류 (logType)

| 값 | C 열거 상수 | 의미 |
| --- | --- | --- |
| 0 | `LOG_TYPE_COMM` | 통신 |
| 1 | `LOG_TYPE_CALL` | 함수 호출 |
| 2 | `LOG_TYPE_ERROR` | 오류 |

숫자는 중요도나 우선순위가 아니다. 통신 오류는 `logType=2`로 기록하며, 확보한 패킷 정보를 함께 전달할 수 있다.

### 3.2. 시간 기준 (timeBase)

| 값 | C 열거 상수 | 의미 |
| --- | --- | --- |
| 0 | `LOG_TIME_UNAVAILABLE` | 시간 획득 실패; timeMs는 0 |
| 1 | `LOG_TIME_BOOT` | 부팅 이후 경과 시간(ms) |
| 2 | `LOG_TIME_UNIX` | UNIX epoch 이후 경과 시간(ms) |

현재 Jetson은 `clock_gettime(CLOCK_REALTIME)`으로 `timeBase=2`를 기록한다. Ubuntu도 시스템 시각을 사용하는 방향이며 아직 미구현이다. STM32는 부팅 후 경과 시간을 사용하는 방향이며 타이머 및 오버플로 처리 방식은 미정이다.

시각은 큐 등록 전에 호출 스레드에서 획득한다. ms 단위로 가깝게 발생한 로그의 시각이 같을 수 있고, 시스템 시각은 보정에 따라 뒤로 이동할 수 있다. 서로 다른 시간 기준의 값을 직접 빼서 장치 간 통신 지연을 계산하지 않는다. UNIX 시각을 쓰는 장치끼리도 시계 동기화가 검증되기 전에는 정확한 장치 간 지연이나 시간 순서를 보장할 수 없다.

### 3.3. 함수 호출 단계 (callPhase)

| 값 | C 열거 상수 | 의미 |
| --- | --- | --- |
| 0 | `LOG_PHASE_NONE` | 해당 없음 |
| 1 | `LOG_PHASE_ENTER` | 함수 진입 |
| 2 | `LOG_PHASE_EXIT` | 함수 종료 |

함수 호출 로그에서는 1 또는 2를 사용한다. 통신·오류 로그는 0을 사용한다.

### 3.4. 통신 방향 (direction)

| 값 | C 열거 상수 | 의미 |
| --- | --- | --- |
| 0 | `LOG_DIR_NONE` | 통신 정보 없음 |
| 1 | `LOG_DIR_TX` | 로그 발생 장치 기준 송신 |
| 2 | `LOG_DIR_RX` | 로그 발생 장치 기준 수신 |

내부에서 방향이 0인 레코드는 JSON의 `packet: null`로 출력한다. 통신 패킷 객체의 방향은 1 또는 2이다.

## 4. 통신 로그 정보

| JSON 필드 | C 자료형 | JSON 자료형 | 의미 |
| --- | --- | --- | --- |
| `linkId` | `const char *` | 문자열 | 통신 링크 식별자 |
| `direction` | `LogDirection` | 정수 | 송신·수신 방향 |
| `pktType` | `uint8_t` | 정수 0~255 또는 null | 해당 프레임의 TYPE |
| `seq` | `uint8_t` | 정수 0~255 또는 null | 해당 프레임의 SEQ |
| `refSeq` | `uint8_t` | 정수 0~255 또는 null | 참조 대상 명령의 SEQ |
| `refPktType` | `uint8_t` | 정수 0~255 또는 null | 참조 대상 명령의 TYPE |

내부에서는 숫자 0을 유효한 값과 구분하기 위해 `hasPktType`, `hasSeq`, `hasRefSeq`를 사용한다. 플래그가 false인 숫자 필드는 JSON에서 null로 출력한다. 세 플래그 자체는 JSON에 출력하지 않는다.

TYPE의 숫자 표현 범위와 공식 프로토콜에서 유효한 메시지 번호는 별개이다. 메시지 번호의 의미와 정상 수신 여부는 [protocol.md](protocol.md)를 따른다.

### 4.1. 동일 패킷의 송신·수신 연결

공식 통신 명세에서 프레임 `SEQ`는 보낸 쪽의 1바이트 순번이며 0~255 범위에서 증가 후 재사용된다. 로거가 별도의 순번을 발생시키거나 패킷의 SEQ를 변경하지 않는다.

**동일한 프레임의 송신 로그와 정상 수신 로그에는 동일한 SEQ 및 TYPE을 기록한다.** 방향은 각각 TX와 RX로 다르며, 장치 식별자도 구분한다. 같은 물리·논리 링크를 양쪽에서 비교할 수 있도록 동일한 링크 식별자를 사용한다. 실제 링크 식별자 명명 및 차량별 배정은 통신 연동 단계에서 정한다.

예시: Jetson이 명령 TYPE `0x31`(49), SEQ 7을 STM32에 보낸 경우와 STM32의 응답 TYPE `0x9F`(159), 프레임 SEQ 42를 가정한다.

| 발생 장치 | 방향 | pktType | seq | refSeq | refPktType |
| --- | --- | --- | --- | --- | --- |
| Jetson | TX | 49 | 7 | null | null |
| STM32 | RX | 49 | 7 | null | null |
| STM32 | TX | 159 | 42 | 7 | 49 |
| Jetson | RX | 159 | 42 | 7 | 49 |

위 예시에서 명령 송신·수신의 `seq=7`은 같고, 응답 송신·수신의 `seq=42`도 같다. 응답 프레임 자체의 SEQ를 원래 요청의 SEQ로 덮어쓰지 않는다. 응답의 원래 명령은 PAYLOAD에 있는 받은 명령의 SEQ·TYPE을 `refSeq`·`refPktType`으로 별도 기록하여 연결한다.

로봇팔(`0xB1`), 집게(`0xB2`), 적재함(`0xC1`) 상태도 공식 명세에 정의된 마지막 명령 순번을 참조할 수 있다. 참조 정보 매핑은 통신 모듈 구현 시 검증하며, 참조를 알 수 없으면 null로 기록한다. `0x9F`의 성공 응답은 명령 실행 시작을 의미하며 동작 완료와는 구분한다.

재전송 및 8비트 순번 재사용이 존재하므로 `seq` 하나를 전체 시스템에서 영구적으로 고유한 ID로 사용하지 않는다. 링크, 장치, 방향, TYPE, 참조 정보, 전후 로그를 함께 비교한다.

### 4.2. 불완전한 수신

수신 오류가 발생해 프레임의 TYPE 또는 SEQ를 확인할 수 없으면 해당 필드만 null로 기록한다. 링크와 방향을 알 수 있으면 패킷 객체를 유지하고, 패킷 정보가 전혀 필요하지 않은 일반 오류는 `packet: null`로 출력한다.

오류 로그 기록을 위해 유효하지 않은 패킷을 제어 로직에 넘기거나, 아직 수신되지 않은 TYPE·SEQ를 추정하지 않는다.

## 5. 호출 인터페이스

외부 모듈은 [logger.h](../common/Inc/logger/logger.h)를 포함한다. 각 소스의 상단에서 `LOG_MODULE`을 한 번 정의한다.

```c
#include "logger/logger.h"

#define LOG_MODULE "uart_comm"
```

| 공개 인터페이스 | 역할 |
| --- | --- |
| `InitLogger(deviceId)` | 로그 저장 환경 초기화 및 장치 ID 복사 |
| `LOG_COMM(packet, message)` | 통신 로그 생성 |
| `LOG_CALL(callPhase)` | 함수 진입·종료 로그 생성 |
| `LOG_ERROR(packet, message)` | 오류 로그 생성 |
| `DeinitLogger(void)` | 로그 생산 종료 후 큐 저장 및 자원 정리 |

매크로는 실제 공개 함수 `LogComm()`, `LogCall()`, `LogError()`에 모듈명, `__func__`, `__LINE__`을 전달한다. 장치 ID, 시간 및 시간 기준은 로거가 자동으로 채운다. 로그 종류는 호출 인터페이스에 따라 결정된다. 호출자는 패킷 정보, 함수 호출 단계, 메시지 중 해당 로그에서 필요한 것만 전달한다.

정상 송신 로그 예시(송신 성공 이후 호출하는 예시이며 실제 전송 코드는 아님):

```c
const LogPacketInfo packet = {
    .linkId = "debug_test",
    .direction = LOG_DIR_TX,
    .hasPktType = true,
    .pktType = 0x21U,
    .hasSeq = true,
    .seq = 7U
};
LOG_COMM(&packet, "Packet sent");
```

SEQ 확인 전 수신 오류 및 일반 오류 예시:

```c
const LogPacketInfo rxPacket = {
    .linkId = "debug_test",
    .direction = LOG_DIR_RX
};
LOG_ERROR(&rxPacket, "Incomplete header");
LOG_ERROR(NULL, "Initialization failed");
```

함수 진입과 종료 예시:

```c
void ProcessPacket(void)
{
    LOG_CALL(LOG_PHASE_ENTER);

    /* 실제 패킷 처리 */

    LOG_CALL(LOG_PHASE_EXIT);
}
```

함수 진입 자체가 필요하면 진입 시, 종료 결과가 필요하면 해당 return 직전에 기록한다. 중간 return이 있는 경우 마지막 줄의 로그만으로 모든 종료를 관찰할 수 없다. 모든 함수 및 분기에서 무조건 기록하는 규칙은 두지 않는다.

초기화는 다른 로그 생산 스레드나 태스크를 시작하기 전에 완료해야 한다. 종료는 로그를 생산하는 스레드나 태스크를 모두 정지한 뒤 호출한다. 호출 문자열과 원본 패킷은 호출이 반환될 때까지 유효해야 하며, Jetson은 필요한 값과 문자열을 큐에 복사한다.

## 6. JSONL 출력 명세

문자열은 UTF-8을 사용한다. 하나의 로그 레코드를 한 줄의 JSON 객체로 기록하고 LF로 구분한다. 문자열 내부의 따옴표, 역슬래시, 제어 문자 등은 JSON 규칙에 따라 이스케이프한다. 패킷 TYPE과 SEQ는 JSON 정수로 출력하며 별도의 16진수 문자열로 변환하지 않는다.

정상 통신, 함수 진입, 일반 오류, SEQ 미확인 수신 오류의 출력 예시:

```jsonl
{"logType":0,"deviceId":"jetson-01","timeMs":1798464769044,"timeBase":2,"module":"debug_cli","function":"TestCommLog","lineNum":106,"callPhase":0,"message":"debug_comm_test","packet":{"linkId":"debug_test","direction":1,"pktType":33,"seq":7,"refSeq":null,"refPktType":null}}
{"logType":1,"deviceId":"jetson-01","timeMs":1798464769044,"timeBase":2,"module":"debug_cli","function":"TestCallLog","lineNum":111,"callPhase":1,"message":null,"packet":null}
{"logType":2,"deviceId":"jetson-01","timeMs":1798464769044,"timeBase":2,"module":"debug_cli","function":"TestErrorLog","lineNum":116,"callPhase":0,"message":"debug_error_test: \"quote\" \\ path\u000anext","packet":null}
{"logType":2,"deviceId":"jetson-01","timeMs":1798464769044,"timeBase":2,"module":"debug_cli","function":"TestRxErrorLog","lineNum":122,"callPhase":0,"message":"debug_rx_header_incomplete","packet":{"linkId":"debug_test","direction":2,"pktType":null,"seq":null,"refSeq":null,"refPktType":null}}
```

예시는 실제 Debug CLI 검증 로그를 현재 간소화된 출력 형식에 맞춰 표현한 것이다. 실제 통신을 수행한 기록은 아니다. 이전에 저장된 로그의 유효성 플래그 키는 소급해서 삭제하지 않는다. 향후 로그 뷰어에서는 이전 로그에 존재하는 추가 필드를 허용하는 것을 권장한다.

## 7. Jetson 비동기 저장 정책

| 항목 | 현재 구현 |
| --- | --- |
| 큐 | 고정 크기 FIFO 링 버퍼 256 레코드 |
| 저장 처리 | POSIX pthread 전용 스레드 1개 |
| 동기화 | Mutex 및 Condition Variable |
| 문자열 복사 | 큐 내부 고정 버퍼로 복사 |
| 큐 포화 | 기존 큐를 유지하고 새 로그를 거절 |
| 길이 초과 | 문자열을 잘라내지 않고 해당 레코드 거절 |
| 파일 쓰기 실패 | 실패 수 집계 후 다음 레코드 처리 |
| 정상 종료 | 큐 생산 중단, 남은 레코드 처리, pthread_join |
| 파일 기록 | 레코드마다 파일 추가 모드로 열기, 쓰기 및 닫기 |

256개는 큐의 초기 구현 용량이며 누적 저장 파일의 개수·크기 제한이 아니다. 실제 최대 처리량과 호출 지연은 아직 측정하지 않았다. 로그 큐의 Mutex 획득 및 문자열 복사에 따른 짧은 대기가 존재하므로 로깅이 완전한 비차단 또는 하드 실시간 처리를 보장하지는 않는다.

### 7.1. 길이 제한 (현재 구현)

| 문자열 | 허용 최대 길이 (UTF-8 바이트, 종료 NUL 제외) |
| --- | ---: |
| deviceId | 31 |
| module | 63 |
| function | 127 |
| linkId | 63 |
| message | 511 |

공통 초기화는 장치 ID를 최대 31바이트로 제한한다. 나머지 길이 제한은 현재 Jetson 큐의 설정이며 STM32 전체 메모리나 Ubuntu 큐 용량의 확정 사양은 아니다.

### 7.2. 실패 처리와 종료 통계

현재 공개 로그 호출 함수는 void를 반환한다. 내부 `WriteLog()`의 성공은 큐에 등록됐음을 뜻하며 파일 저장 완료를 뜻하지 않는다.

정상 종료에서 `DeinitLogger()`는 플랫폼 종료 결과를 반환한다. Jetson은 거절된 로그, 쓰기 실패, 남은 큐 또는 저장 스레드 오류가 존재하면 stderr에 종료 통계를 출력하고 false를 반환한다. 공개 인터페이스에서 초기화 실패나 잘못된 호출 인자로 사전에 무시한 로그는 큐의 dropped 수에 포함되지 않을 수 있다.

| 통계 | 의미 |
| --- | --- |
| dropped | 큐에 등록하지 못한 레코드 수 |
| writeFailed | 파일 저장이 실패한 레코드 수 |
| pending | 종료 후 큐에 남은 레코드 수 |
| workerFailed | 저장 스레드 오류 여부 |

종료 통계의 실시간 외부 전달은 아직 구현하지 않았다. 파일 쓰기 실패로 JSONL 마지막 줄이 불완전할 가능성이 있으며 별도의 복구 절차는 미정이다. 현재 fsync를 사용하지 않으므로 정상 종료 이후 파일을 닫았더라도 갑작스러운 전원 차단에서 저장을 보장하지 않는다. 강제 종료 시 큐의 미저장 로그가 손실될 수 있다.

## 8. 플랫폼별 저장 위치

| 플랫폼 | 저장 위치·정책 | 상태 |
| --- | --- | --- |
| Jetson 자체 로그 | `$HOME/log/jetson/YYYY-MM-DD.jsonl`, 기존 파일에 추가, 자동 삭제 및 용량 제한 없음 | 구현 |
| STM32에서 전달된 로그 | `$HOME/log/stm/` | Jetson에서 디렉터리만 생성, 전달·저장 미구현 |
| Ubuntu | 로컬 파일에 누적 저장, 자동 삭제 및 용량 제한 없음 | 경로·포트 구현 미정 |
| STM32 자체 저장 | 버퍼 규모, 보관 방식, 재부팅 후 보존 및 로그 전달 방식 | 협의 필요 |

Jetson 파일명은 로그 발생 시각을 장치의 현지 시간으로 변환한 날짜를 사용한다. 시각을 얻지 못했거나 날짜 변환에 실패한 경우 `undated.jsonl`에 저장한다. `HOME`은 실행 계정의 절대 경로여야 한다.

Linux에서 디스크 공간이 부족해지는 상황은 별도의 운영 모니터링이 필요하다. STM32에서는 동적 메모리 할당을 사용하지 않으며 ISR에서 블로킹 출력이나 장시간 처리를 수행하지 않는다. 로거 문자열을 기존 제어 UART에 임의로 섞지 않는다.

## 9. Debug CLI 및 검증

Jetson의 Debug 구성에만 CLI를 포함한다. Release 및 RelWithDebInfo에서는 CLI를 포함하지 않는다. 현재 일반 차량 애플리케이션 진입부는 TODO 상태이며 CLI가 아닌 Release 실행에는 차량 제어 로직이 아직 없다.

| 명령 | 동작 |
| --- | --- |
| help | 명령 목록 |
| time | 시간 확인 |
| log comm | 테스트 통신 로그 |
| log call | 테스트 함수 진입 로그 |
| log error | 테스트 일반 오류 로그 |
| log rx-error | SEQ 미확인 테스트 수신 오류 로그 |
| exit, quit | 정상 종료 후 큐 저장 |

WSL에서 네이티브 빌드로 자동 검증할 수 있다. CTest는 크로스 컴파일이 아닌 구성에서 등록된다.

```bash
cd /mnt/c/Users/kccistc/Documents/GitHub/cora-robotics
sudo docker run --rm --network none --user "$(id -u):$(id -g)" \
  -e HOME=/tmp -v "$PWD:/workspace:ro" cora-ubuntu-build:dev bash -ec '
    for mode in Debug Release; do
      cmake -S /workspace/JETSON -B /tmp/build-$mode -DCMAKE_BUILD_TYPE=$mode
      cmake --build /tmp/build-$mode --parallel 2
      ctest --test-dir /tmp/build-$mode --output-on-failure
    done
  '
```

| 테스트 | 검증 내용 |
| --- | --- |
| logger_port | 시간 획득 및 NULL 출력 포인터 처리 |
| logger_async | 4개 생산 스레드의 고유 로그 128개, 데이터 복사, 정상 종료, 길이 초과 로그 1개 거절 |
| debug_cli | Debug 명령, JSON 필드·null·이스케이프, 중복 플래그 제거, 재실행 누적 저장 및 Release CLI 비활성화 |

### 9.1. 현재 확인한 결과

| 항목 | 상태 |
| --- | --- |
| Jetson AArch64 Debug 빌드 및 실물 실행 | PASS |
| Jetson 동기식 기준 버전에서 재실행 후 누적 저장 | PASS |
| Jetson 비동기 테스트: 128줄, 의도된 길이 초과 1개 거절, writeFailed/pending/workerFailed 0 | PASS |
| Jetson 실제 Debug CLI: 통신·함수·일반 오류·수신 오류 4개, 정상 종료 | PASS (JSON 플래그 간소화 이전 형식) |
| WSL Debug 자동 테스트 3개 | PASS (간소화 이전 직접 확인) |
| JSON 간소화 이후 WSL Release 자동 테스트 3개 | PASS (사용자 제공 결과) |
| JSON 간소화 직후 Jetson 실물 재검증 | 미확인 |
| Release Jetson 실물 실행 및 RelWithDebInfo 실행 | 미확인 |
| 큐 포화·장시간 부하·최대 처리율 및 지연 | 보류 |
| 재부팅 및 강제 종료·전원 차단 상황 | 미검증 |
| Ubuntu 및 STM32 연동 | 미구현 |

검증 결과는 현재 대화에서 제공된 실행 결과를 기준으로 하며, 코드가 변경된 경우 영향받는 테스트를 다시 수행한다. 테스트에서 큐 포화 상황을 검증한 것으로 간주하지 않는다. 의도적으로 폐기한 1개는 길이 제한 초과 레코드이다.

## 10. 변경 및 협의

- 공식 통신 프로토콜과 안전 규칙이 로깅 규칙보다 우선한다.
- 공통 자료형이나 JSON 출력 형식을 변경하면 본 문서, 관련 테스트 및 플랫폼 구현을 함께 검토한다.
- 통합 로그 뷰어는 장치별 시간 기준, 동일 ms 시각, SEQ 재사용 및 누락 필드를 고려해야 한다.
- Ubuntu와 STM32 구현 전에 플랫폼별 저장 경로, 장치 식별자, 링크 식별자, STM32 시간 및 로그 전달 방식을 협의한다.
- 큐와 문자열 용량은 현재 구현값이며 실제 운용 부하를 기준으로 조정할 수 있다.
