#ifndef CORA_PROTOCOL_FRAME_H
#define CORA_PROTOCOL_FRAME_H

#include "protocol/protocol_types.h"

#include <stdbool.h>
#include <stddef.h>

/* 성공 시에만 출력 버퍼와 written을 갱신한다. seq는 송신자가 배정한다. */
bool EncodeProtocolFrame(const ProtocolMessage *message, uint8_t seq, uint8_t *output, size_t capacity, size_t *written);

/* 링크마다 FrameReceiver를 {0}으로 초기화한다. nowMs는 단조 증가하는 수신 시각이다.
 * 같은 시각의 바이트를 묶어 전달할 수 있다. 입력 사이의 무수신 시간은 다음 호출에서 검사한다.
 * handler는 완성 프레임마다 동기 호출된다. frame은 콜백 안에서만 유효하다.
 * TYPE 00/FF 외의 미등록 TYPE도 상위 명령 처리기가 응답 여부를 결정하도록 전달한다.
 * 반환값은 인자 유효 여부이며, 손상 프레임은 카운터에 집계한다. */
bool ReceiveFrameBytes(FrameReceiver *receiver, const uint8_t *input, size_t length, uint32_t nowMs,
                       FrameHandler handler, void *context);

#endif
