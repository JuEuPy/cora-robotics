# 인터페이스

Jetson ↔ STM32 인터페이스 문서입니다. 목표는 **Jetson·STM·부품이 바뀌어도 상대쪽 프로그램을 고치지 않는 것**입니다.

| 파일 | 내용 |
|---|---|
| [protocol.md](protocol.md) | 통신 프로토콜 v1.0 (UART 프레임, 메시지, 응답·순번, 모드·안전 규칙) |
| [pinmap.md](pinmap.md) | STM32 핀맵과 CubeMX 설정 (Confluence 「Pin map」 사본) |
| `img/` | protocol.md 그림 |
| `diagram-src/` | 그림 원본 (HTML) |

규약을 바꿀 때는 문서와 양쪽 송수신 코드를 함께 고치고, `protocol.md`의 버전과 변경 기록을 올립니다.
