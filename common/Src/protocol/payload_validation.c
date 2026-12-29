#include "protocol/payload_validation.h"
#include "protocol/little_endian.h"

#include <stdbool.h>

/* 필드 순서: TYPE, 필수 앞부분 크기(B), 반복 항목 크기(B), 개수 필드의 바이트 위치(0부터).
 * 반복 항목 크기가 0이면 개수 필드 위치는 사용하지 않는다. */
static const PayloadLayout PAYLOAD_LAYOUTS[] = {
    {MESSAGE_MODE_COMMAND, 1, 0, 0},  /* 모드 명령: 요청 코드 1B. */
    {MESSAGE_HEARTBEAT, 0, 0, 0},  /* 살아 있음: 페이로드가 없으며 LEN은 반드시 0. */
    {MESSAGE_REPORT_REQUEST, 0, 0, 0},  /* 보고 요청: 각 바이트가 보고 TYPE 하나이며 LEN이 곧 요청 개수. */
    {MESSAGE_DRIVE_COMMAND, 4, 0, 0},  /* 주행 명령: 속도와 회전 속도 각 2B. */
    {MESSAGE_ARM_COMMAND, 3, 2, 2},  /* 로봇팔 명령: 속도 2B와 관절 수 1B 뒤에 관절별 목표 각도 2B. */
    {MESSAGE_GRIPPER_COMMAND, 3, 1, 2},  /* 집게 명령: 속도 2B와 집게 수 1B 뒤에 집게별 목표 열림 1B. */
    {MESSAGE_CARGO_COMMAND, 3, 1, 2},  /* 적재함 명령: 속도 2B와 통 수 1B 뒤에 통별 목표 기울기 1B. */
    {MESSAGE_SYSTEM_STATUS, 13, 0, 0}, /* 시스템 상태: 모드, 오류 비트, 부팅 경과 시간, 오류·순번 카운터, 배터리 전압 총 13B. */
    {MESSAGE_DEVICE_INFO, 6, 0, 0},  /* 기본 사양: 규약 버전 2B, 펌웨어 버전 3B, 기기 버전 1B. */
    {MESSAGE_COMMAND_RESPONSE, 3, 0, 0},  /* 명령 응답: 받은 명령의 SEQ, TYPE, 처리 결과 각 1B. */
    {MESSAGE_DRIVE_STATUS, 14, 0, 0}, /* 주행 상태: 속도·회전 속도 각 2B, x·y 위치 각 4B, 방향 2B. */
    {MESSAGE_ARM_STATUS, 3, 2, 1},  /* 로봇팔 상태: 명령 SEQ, 관절 수, 상태 각 1B 뒤에 관절별 실제 각도 2B. */
    {MESSAGE_GRIPPER_STATUS, 3, 1, 1},  /* 집게 상태: 명령 SEQ, 집게 수, 상태 각 1B 뒤에 집게별 실제 열림 1B. */
    {MESSAGE_CARGO_STATUS, 3, 1, 1},  /* 적재함 상태: 명령 SEQ, 통 수, 상태 각 1B 뒤에 통별 실제 기울기 1B. */
    {MESSAGE_CARGO_FILL, 1, 1, 0},  /* 적재함 만재: 통 수 1B 뒤에 통별 채움 비율 1B. */
    {MESSAGE_DISTANCE_REPORT, 1, 2, 0}   /* 거리센서: 센서 수 1B 뒤에 센서별 측정 거리 2B. */
};

static bool ArePercentagesValid(const uint8_t *values, size_t count, bool allowUnknown)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (values[i] > 100U && !(allowUnknown && values[i] == UINT8_MAX))
        {
            return false;
        }
    }
    return true;
}

static bool AreFieldsValid(uint8_t type, const uint8_t *payload)
{
    switch (type)
    {
        case MESSAGE_MODE_COMMAND: /* 모드 명령: 요청 코드 1~4. */
        case MESSAGE_SYSTEM_STATUS: /* 시스템 상태 보고: 현재 모드 1~4. */
            return payload[0] >= 1U && payload[0] <= 4U;
        case MESSAGE_COMMAND_RESPONSE: /* 명령 응답: 결과 코드 0~7(7은 예약). */
            return payload[2] <= 7U;
        case MESSAGE_DRIVE_STATUS: /* 주행 상태 보고: 방향은 −3142~3142 mrad. */
        {
            int16_t headingMrad = ReadInt16LE(payload + 12);
            return headingMrad >= -3142 && headingMrad <= 3142;
        }
        case MESSAGE_ARM_STATUS: /* 로봇팔 상태 보고: 동작 상태 0~3. */
            return payload[2] <= 3U;
        case MESSAGE_GRIPPER_STATUS: /* 집게 상태 보고: 동작 상태 0~3, 실제 열림 0~100%. */
        case MESSAGE_CARGO_STATUS: /* 적재함 상태 보고: 동작 상태 0~3, 실제 기울기 0~100%. */
            return payload[2] <= 3U && ArePercentagesValid(payload + 3, payload[1], false);
        case MESSAGE_CARGO_FILL: /* 적재함 만재 보고: 채움 비율 0~100% 또는 255(모름). */
            return ArePercentagesValid(payload + 1, payload[0], true);
        default:
            /* 나머지 등록 메시지는 추가 필드 검사 없이 통과한다. 집게·적재함 명령의
             * 100% 초과 값과 보고 요청의 미등록 TYPE은 각 처리기가 다룬다. */
            return true;
    }
}

PayloadValidation ValidatePayload(uint8_t type, const uint8_t *payload, size_t length)
{
    if (length > MAX_PROTOCOL_PAYLOAD_BYTES)
    {
        return PAYLOAD_INVALID_LENGTH;
    }
    for (size_t i = 0; i < sizeof(PAYLOAD_LAYOUTS) / sizeof(PAYLOAD_LAYOUTS[0]); ++i)
    {
        const PayloadLayout *layout = &PAYLOAD_LAYOUTS[i];
        if (layout->type != type)
        {
            continue;
        }
        if (length < layout->prefixBytes || (type == MESSAGE_HEARTBEAT && length != 0U))
        {
            return PAYLOAD_INVALID_LENGTH;
        }
        if (length != 0U && payload == NULL)
        {
            return PAYLOAD_MISSING_BUFFER;
        }
        if (layout->itemBytes != 0U &&
            payload[layout->countOffset] > (length - layout->prefixBytes) / layout->itemBytes)
        {
            return PAYLOAD_INVALID_LENGTH;
        }
        return AreFieldsValid(type, payload) ? PAYLOAD_VALID : PAYLOAD_INVALID_VALUE;
    }
    return PAYLOAD_UNKNOWN_TYPE;
}
