#include "protocol/message_payload.h"
#include "protocol/payload_validation.h"

#include <stdio.h>
#include <string.h>

static bool CheckEncoding(const ProtocolMessage *message, const uint8_t *expected, size_t length)
{
    uint8_t bytes[MAX_PROTOCOL_PAYLOAD_BYTES + 1];
    memset(bytes, 0xa5, sizeof(bytes));
    size_t written = sizeof(bytes);
    return EncodeMessagePayload(message, bytes, length, &written) && written == length &&
           bytes[length] == 0xa5 && (length == 0 || memcmp(bytes, expected, length) == 0);
}

static bool CheckModeCommand(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_MODE_COMMAND, .fields.modeCommand = {4}};
    const uint8_t bytes[] = {0x04};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0x11, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_MODE_COMMAND &&
           decoded.fields.modeCommand.request == expected.fields.modeCommand.request;
}

static bool CheckHeartbeat(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_HEARTBEAT};
    const uint8_t *bytes = NULL;
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, 0) &&
           DecodeMessagePayload(0x12, bytes, 0, &decoded) &&
           decoded.type == MESSAGE_HEARTBEAT;
}

static bool CheckReportRequest(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_REPORT_REQUEST, .fields.reportRequest = {2, {147, 194}}};
    const uint8_t bytes[] = {0x93, 0xc2};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0x13, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_REPORT_REQUEST &&
           decoded.fields.reportRequest.count == expected.fields.reportRequest.count &&
           memcmp(decoded.fields.reportRequest.types, expected.fields.reportRequest.types, 2 * sizeof(uint8_t)) == 0;
}

static bool CheckDriveCommand(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_DRIVE_COMMAND, .fields.driveCommand = {200, -100}};
    const uint8_t bytes[] = {0xc8, 0x00, 0x9c, 0xff};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0x21, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_DRIVE_COMMAND &&
           decoded.fields.driveCommand.speedMmps == expected.fields.driveCommand.speedMmps &&
           decoded.fields.driveCommand.angularVelMradps == expected.fields.driveCommand.angularVelMradps;
}

static bool CheckArmCommand(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_ARM_COMMAND, .fields.armCommand = {60, 5, {0, 450, -300, 900, 0}}};
    const uint8_t bytes[] = {0x3c, 0x00, 0x05, 0x00, 0x00, 0xc2, 0x01, 0xd4, 0xfe, 0x84, 0x03, 0x00, 0x00};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0x31, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_ARM_COMMAND &&
           decoded.fields.armCommand.speedDegps == expected.fields.armCommand.speedDegps &&
           decoded.fields.armCommand.count == expected.fields.armCommand.count &&
           memcmp(decoded.fields.armCommand.anglesDeciDeg, expected.fields.armCommand.anglesDeciDeg, 5 * sizeof(int16_t)) == 0;
}

static bool CheckGripperCommand(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_GRIPPER_COMMAND, .fields.gripperCommand = {50, 1, {100}}};
    const uint8_t bytes[] = {0x32, 0x00, 0x01, 0x64};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0x32, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_GRIPPER_COMMAND &&
           decoded.fields.gripperCommand.speedPercentPerSec == expected.fields.gripperCommand.speedPercentPerSec &&
           decoded.fields.gripperCommand.count == expected.fields.gripperCommand.count &&
           memcmp(decoded.fields.gripperCommand.openingsPercent, expected.fields.gripperCommand.openingsPercent, 1 * sizeof(uint8_t)) == 0;
}

static bool CheckCargoCommand(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_CARGO_COMMAND, .fields.cargoCommand = {0, 1, {100}}};
    const uint8_t bytes[] = {0x00, 0x00, 0x01, 0x64};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0x41, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_CARGO_COMMAND &&
           decoded.fields.cargoCommand.speedPercentPerSec == expected.fields.cargoCommand.speedPercentPerSec &&
           decoded.fields.cargoCommand.count == expected.fields.cargoCommand.count &&
           memcmp(decoded.fields.cargoCommand.tiltsPercent, expected.fields.cargoCommand.tiltsPercent, 1 * sizeof(uint8_t)) == 0;
}

static bool CheckSystemStatus(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_SYSTEM_STATUS, .fields.systemStatus = {4, 0, 123456, 0, 2, 11100}};
    const uint8_t bytes[] = {0x04, 0x00, 0x00, 0x40, 0xe2, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x5c, 0x2b};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0x91, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_SYSTEM_STATUS &&
           decoded.fields.systemStatus.mode == expected.fields.systemStatus.mode &&
           decoded.fields.systemStatus.errorBits == expected.fields.systemStatus.errorBits &&
           decoded.fields.systemStatus.uptimeMs == expected.fields.systemStatus.uptimeMs &&
           decoded.fields.systemStatus.crcErrors == expected.fields.systemStatus.crcErrors &&
           decoded.fields.systemStatus.skippedSeq == expected.fields.systemStatus.skippedSeq &&
           decoded.fields.systemStatus.batteryMv == expected.fields.systemStatus.batteryMv;
}

static bool CheckDeviceInfo(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_DEVICE_INFO, .fields.deviceInfo = {1, 0, 1, 2, 0, 1}};
    const uint8_t bytes[] = {0x01, 0x00, 0x01, 0x02, 0x00, 0x01};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0x93, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_DEVICE_INFO &&
           decoded.fields.deviceInfo.protocolMajor == expected.fields.deviceInfo.protocolMajor &&
           decoded.fields.deviceInfo.protocolMinor == expected.fields.deviceInfo.protocolMinor &&
           decoded.fields.deviceInfo.firmwareMajor == expected.fields.deviceInfo.firmwareMajor &&
           decoded.fields.deviceInfo.firmwareMinor == expected.fields.deviceInfo.firmwareMinor &&
           decoded.fields.deviceInfo.firmwarePatch == expected.fields.deviceInfo.firmwarePatch &&
           decoded.fields.deviceInfo.deviceVersion == expected.fields.deviceInfo.deviceVersion;
}

static bool CheckCommandResponse(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_COMMAND_RESPONSE, .fields.commandResponse = {8, 49, 0}};
    const uint8_t bytes[] = {0x08, 0x31, 0x00};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0x9F, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_COMMAND_RESPONSE &&
           decoded.fields.commandResponse.commandSeq == expected.fields.commandResponse.commandSeq &&
           decoded.fields.commandResponse.commandType == expected.fields.commandResponse.commandType &&
           decoded.fields.commandResponse.result == expected.fields.commandResponse.result;
}

static bool CheckDriveStatus(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_DRIVE_STATUS, .fields.driveStatus = {200, 0, 1500, -20, 157}};
    const uint8_t bytes[] = {0xc8, 0x00, 0x00, 0x00, 0xdc, 0x05, 0x00, 0x00, 0xec, 0xff, 0xff, 0xff, 0x9d, 0x00};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0xA1, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_DRIVE_STATUS &&
           decoded.fields.driveStatus.speedMmps == expected.fields.driveStatus.speedMmps &&
           decoded.fields.driveStatus.angularVelMradps == expected.fields.driveStatus.angularVelMradps &&
           decoded.fields.driveStatus.xMm == expected.fields.driveStatus.xMm &&
           decoded.fields.driveStatus.yMm == expected.fields.driveStatus.yMm &&
           decoded.fields.driveStatus.headingMrad == expected.fields.driveStatus.headingMrad;
}

static bool CheckArmStatus(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_ARM_STATUS, .fields.armStatus = {8, 5, 0, {2, 448, -299, 897, 0}}};
    const uint8_t bytes[] = {0x08, 0x05, 0x00, 0x02, 0x00, 0xc0, 0x01, 0xd5, 0xfe, 0x81, 0x03, 0x00, 0x00};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0xB1, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_ARM_STATUS &&
           decoded.fields.armStatus.commandSeq == expected.fields.armStatus.commandSeq &&
           decoded.fields.armStatus.count == expected.fields.armStatus.count &&
           decoded.fields.armStatus.state == expected.fields.armStatus.state &&
           memcmp(decoded.fields.armStatus.anglesDeciDeg, expected.fields.armStatus.anglesDeciDeg, 5 * sizeof(int16_t)) == 0;
}

static bool CheckGripperStatus(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_GRIPPER_STATUS, .fields.gripperStatus = {9, 1, 1, {40}}};
    const uint8_t bytes[] = {0x09, 0x01, 0x01, 0x28};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0xB2, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_GRIPPER_STATUS &&
           decoded.fields.gripperStatus.commandSeq == expected.fields.gripperStatus.commandSeq &&
           decoded.fields.gripperStatus.count == expected.fields.gripperStatus.count &&
           decoded.fields.gripperStatus.state == expected.fields.gripperStatus.state &&
           memcmp(decoded.fields.gripperStatus.openingsPercent, expected.fields.gripperStatus.openingsPercent, 1 * sizeof(uint8_t)) == 0;
}

static bool CheckCargoStatus(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_CARGO_STATUS, .fields.cargoStatus = {3, 1, 0, {0}}};
    const uint8_t bytes[] = {0x03, 0x01, 0x00, 0x00};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0xC1, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_CARGO_STATUS &&
           decoded.fields.cargoStatus.commandSeq == expected.fields.cargoStatus.commandSeq &&
           decoded.fields.cargoStatus.count == expected.fields.cargoStatus.count &&
           decoded.fields.cargoStatus.state == expected.fields.cargoStatus.state &&
           memcmp(decoded.fields.cargoStatus.tiltsPercent, expected.fields.cargoStatus.tiltsPercent, 1 * sizeof(uint8_t)) == 0;
}

static bool CheckCargoFill(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_CARGO_FILL, .fields.cargoFill = {1, {85}}};
    const uint8_t bytes[] = {0x01, 0x55};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0xC2, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_CARGO_FILL &&
           decoded.fields.cargoFill.count == expected.fields.cargoFill.count &&
           memcmp(decoded.fields.cargoFill.fillsPercent, expected.fields.cargoFill.fillsPercent, 1 * sizeof(uint8_t)) == 0;
}

static bool CheckDistanceReport(void)
{
    const ProtocolMessage expected = {.type = MESSAGE_DISTANCE_REPORT, .fields.distanceReport = {1, {350}}};
    const uint8_t bytes[] = {0x01, 0x5e, 0x01};
    ProtocolMessage decoded = {0};
    return CheckEncoding(&expected, bytes, sizeof(bytes)) &&
           DecodeMessagePayload(0xD1, bytes, sizeof(bytes), &decoded) &&
           decoded.type == MESSAGE_DISTANCE_REPORT &&
           decoded.fields.distanceReport.count == expected.fields.distanceReport.count &&
           memcmp(decoded.fields.distanceReport.distancesMm, expected.fields.distanceReport.distancesMm, 1 * sizeof(uint16_t)) == 0;
}

static bool CheckBoundaries(void)
{
    ProtocolMessage message = {.type = MESSAGE_REPORT_REQUEST};
    uint8_t bytes[MAX_PROTOCOL_PAYLOAD_BYTES];
    size_t written = 99;
    message.fields.reportRequest.count = sizeof(bytes);
    memset(message.fields.reportRequest.types, 0x91, sizeof(bytes));
    if (!EncodeMessagePayload(&message, bytes, sizeof(bytes), &written) || written != sizeof(bytes) ||
        !DecodeMessagePayload(0x13, bytes, sizeof(bytes), &message) || message.fields.reportRequest.count != 32)
    {
        return false;
    }
    message.fields.reportRequest.count++;
    if (EncodeMessagePayload(&message, bytes, sizeof(bytes), &written))
    {
        return false;
    }
    message.type = MESSAGE_DISTANCE_REPORT;
    message.fields.distanceReport.count = 1;
    message.fields.distanceReport.distancesMm[0] = UINT16_MAX;
    const uint8_t extended[] = {1, 0xff, 0xff, 0xab};
    if (EncodeMessagePayload(&message, bytes, 2, &written) || written != sizeof(bytes) || bytes[0] != 0x91 ||
        DecodeMessagePayload(0xd1, extended, 2, &message) || DecodeMessagePayload(0xd1, NULL, 3, &message) ||
        !DecodeMessagePayload(0xd1, extended, sizeof(extended), &message))
    {
        return false;
    }
    return message.fields.distanceReport.count == 1 && message.fields.distanceReport.distancesMm[0] == UINT16_MAX;
}

int main(void)
{
    const struct
    {
        const char *name;
        bool (*check)(void);
    } cases[] = {
        {"0x11", CheckModeCommand},
        {"0x12", CheckHeartbeat},
        {"0x13", CheckReportRequest},
        {"0x21", CheckDriveCommand},
        {"0x31", CheckArmCommand},
        {"0x32", CheckGripperCommand},
        {"0x41", CheckCargoCommand},
        {"0x91", CheckSystemStatus},
        {"0x93", CheckDeviceInfo},
        {"0x9F", CheckCommandResponse},
        {"0xA1", CheckDriveStatus},
        {"0xB1", CheckArmStatus},
        {"0xB2", CheckGripperStatus},
        {"0xC1", CheckCargoStatus},
        {"0xC2", CheckCargoFill},
        {"0xD1", CheckDistanceReport},
        {"boundaries", CheckBoundaries}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        if (!cases[i].check())
        {
            fprintf(stderr, "Payload test failed: %s\n", cases[i].name);
            return 1;
        }
    }
    return 0;
}
