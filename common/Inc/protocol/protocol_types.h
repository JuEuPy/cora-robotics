#ifndef CORA_PROTOCOL_TYPES_H
#define CORA_PROTOCOL_TYPES_H

#include <stdint.h>

#define MAX_PROTOCOL_PAYLOAD_BYTES 32U
#define PROTOCOL_FRAME_OVERHEAD_BYTES 7U
#define MAX_PROTOCOL_FRAME_BYTES (PROTOCOL_FRAME_OVERHEAD_BYTES + MAX_PROTOCOL_PAYLOAD_BYTES)

/* 프레임 검사를 통과한 원본 필드. 명령 실행 전 페이로드 검증은 별도로 수행한다. */
typedef struct ReceivedFrameTag
{
    uint8_t type;
    uint8_t seq;
    uint8_t payloadLen;
    uint8_t payload[MAX_PROTOCOL_PAYLOAD_BYTES];
} ReceivedFrame;

typedef struct FrameReceiverTag
{
    uint8_t bytes[MAX_PROTOCOL_FRAME_BYTES];
    uint8_t used;
    uint32_t lastByteMs;
    uint16_t crcErrors;
    uint32_t lengthErrors;
    uint32_t typeErrors;
    uint32_t timeouts;
} FrameReceiver;

typedef void (*FrameHandler)(const ReceivedFrame *frame, void *context);

typedef enum
{
    MESSAGE_MODE_COMMAND = 0x11,
    MESSAGE_HEARTBEAT = 0x12,
    MESSAGE_REPORT_REQUEST = 0x13,
    MESSAGE_DRIVE_COMMAND = 0x21,
    MESSAGE_ARM_COMMAND = 0x31,
    MESSAGE_GRIPPER_COMMAND = 0x32,
    MESSAGE_CARGO_COMMAND = 0x41,
    MESSAGE_SYSTEM_STATUS = 0x91,
    MESSAGE_DEVICE_INFO = 0x93,
    MESSAGE_COMMAND_RESPONSE = 0x9F,
    MESSAGE_DRIVE_STATUS = 0xA1,
    MESSAGE_ARM_STATUS = 0xB1,
    MESSAGE_GRIPPER_STATUS = 0xB2,
    MESSAGE_CARGO_STATUS = 0xC1,
    MESSAGE_CARGO_FILL = 0xC2,
    MESSAGE_DISTANCE_REPORT = 0xD1
} MessageType;

typedef enum
{
    PAYLOAD_VALID,
    PAYLOAD_UNKNOWN_TYPE,
    PAYLOAD_INVALID_LENGTH,
    PAYLOAD_INVALID_VALUE,
    PAYLOAD_MISSING_BUFFER
} PayloadValidation;

typedef struct PayloadLayoutTag
{
    uint8_t type;
    uint8_t prefixBytes;
    uint8_t itemBytes;
    uint8_t countOffset;
} PayloadLayout;

typedef struct ModeCommandTag
{
    uint8_t request;
} ModeCommand;

typedef struct ReportRequestTag
{
    uint8_t count;
    uint8_t types[32];
} ReportRequest;

typedef struct DriveCommandTag
{
    int16_t speedMmps;
    int16_t angularVelMradps;
} DriveCommand;

typedef struct ArmCommandTag
{
    uint16_t speedDegps;
    uint8_t count;
    int16_t anglesDeciDeg[14];
} ArmCommand;

typedef struct GripperCommandTag
{
    uint16_t speedPercentPerSec;
    uint8_t count;
    uint8_t openingsPercent[29];
} GripperCommand;

typedef struct CargoCommandTag
{
    uint16_t speedPercentPerSec;
    uint8_t count;
    uint8_t tiltsPercent[29];
} CargoCommand;

typedef struct SystemStatusTag
{
    uint8_t mode;
    uint16_t errorBits;
    uint32_t uptimeMs;
    uint16_t crcErrors;
    uint16_t skippedSeq;
    uint16_t batteryMv;
} SystemStatus;

typedef struct DeviceInfoTag
{
    uint8_t protocolMajor;
    uint8_t protocolMinor;
    uint8_t firmwareMajor;
    uint8_t firmwareMinor;
    uint8_t firmwarePatch;
    uint8_t deviceVersion;
} DeviceInfo;

typedef struct CommandResponseTag
{
    uint8_t commandSeq;
    uint8_t commandType;
    uint8_t result;
} CommandResponse;

typedef struct DriveStatusTag
{
    int16_t speedMmps;
    int16_t angularVelMradps;
    int32_t xMm;
    int32_t yMm;
    int16_t headingMrad;
} DriveStatus;

typedef struct ArmStatusTag
{
    uint8_t commandSeq;
    uint8_t count;
    uint8_t state;
    int16_t anglesDeciDeg[14];
} ArmStatus;

typedef struct GripperStatusTag
{
    uint8_t commandSeq;
    uint8_t count;
    uint8_t state;
    uint8_t openingsPercent[29];
} GripperStatus;

typedef struct CargoStatusTag
{
    uint8_t commandSeq;
    uint8_t count;
    uint8_t state;
    uint8_t tiltsPercent[29];
} CargoStatus;

typedef struct CargoFillTag
{
    uint8_t count;
    uint8_t fillsPercent[31];
} CargoFill;

typedef struct DistanceReportTag
{
    uint8_t count;
    uint16_t distancesMm[15];
} DistanceReport;

typedef struct ProtocolMessageTag
{
    MessageType type;
    union
    {
        ModeCommand modeCommand;
        ReportRequest reportRequest;
        DriveCommand driveCommand;
        ArmCommand armCommand;
        GripperCommand gripperCommand;
        CargoCommand cargoCommand;
        SystemStatus systemStatus;
        DeviceInfo deviceInfo;
        CommandResponse commandResponse;
        DriveStatus driveStatus;
        ArmStatus armStatus;
        GripperStatus gripperStatus;
        CargoStatus cargoStatus;
        CargoFill cargoFill;
        DistanceReport distanceReport;
    } fields;
} ProtocolMessage;

#endif
