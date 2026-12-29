#include "protocol/message_payload.h"
#include "protocol/drive_command.h"
#include "protocol/little_endian.h"
#include "protocol/payload_validation.h"

#include <string.h>

bool EncodeMessagePayload(const ProtocolMessage *message, uint8_t *payload, size_t capacity, size_t *written)
{
    if (message == NULL || written == NULL)
    {
        return false;
    }

    uint8_t bytes[MAX_PROTOCOL_PAYLOAD_BYTES];
    size_t length = 0;
    switch (message->type)
    {
        case MESSAGE_MODE_COMMAND:
            bytes[0] = message->fields.modeCommand.request;
            length = 1U;
            break;
        case MESSAGE_HEARTBEAT:
            length = 0U;
            break;
        case MESSAGE_REPORT_REQUEST:
            if (message->fields.reportRequest.count > 32U)
            {
                return false;
            }
            memcpy(bytes, message->fields.reportRequest.types, message->fields.reportRequest.count);
            length = message->fields.reportRequest.count;
            break;
        case MESSAGE_DRIVE_COMMAND:
            EncodeDriveCommand(&message->fields.driveCommand, bytes, sizeof(bytes));
            length = 4U;
            break;
        case MESSAGE_ARM_COMMAND:
            if (message->fields.armCommand.count > 14U)
            {
                return false;
            }
            WriteUint16LE(bytes, message->fields.armCommand.speedDegps);
            bytes[2] = message->fields.armCommand.count;
            for (size_t i = 0; i < message->fields.armCommand.count; ++i)
            {
                WriteInt16LE(bytes + 3 + 2U * i, message->fields.armCommand.anglesDeciDeg[i]);
            }
            length = 3U + 2U * message->fields.armCommand.count;
            break;
        case MESSAGE_GRIPPER_COMMAND:
            if (message->fields.gripperCommand.count > 29U)
            {
                return false;
            }
            WriteUint16LE(bytes, message->fields.gripperCommand.speedPercentPerSec);
            bytes[2] = message->fields.gripperCommand.count;
            memcpy(bytes + 3, message->fields.gripperCommand.openingsPercent, message->fields.gripperCommand.count);
            length = 3U + message->fields.gripperCommand.count;
            break;
        case MESSAGE_CARGO_COMMAND:
            if (message->fields.cargoCommand.count > 29U)
            {
                return false;
            }
            WriteUint16LE(bytes, message->fields.cargoCommand.speedPercentPerSec);
            bytes[2] = message->fields.cargoCommand.count;
            memcpy(bytes + 3, message->fields.cargoCommand.tiltsPercent, message->fields.cargoCommand.count);
            length = 3U + message->fields.cargoCommand.count;
            break;
        case MESSAGE_SYSTEM_STATUS:
            bytes[0] = message->fields.systemStatus.mode;
            WriteUint16LE(bytes + 1, message->fields.systemStatus.errorBits);
            WriteUint32LE(bytes + 3, message->fields.systemStatus.uptimeMs);
            WriteUint16LE(bytes + 7, message->fields.systemStatus.crcErrors);
            WriteUint16LE(bytes + 9, message->fields.systemStatus.skippedSeq);
            WriteUint16LE(bytes + 11, message->fields.systemStatus.batteryMv);
            length = 13U;
            break;
        case MESSAGE_DEVICE_INFO:
            bytes[0] = message->fields.deviceInfo.protocolMajor;
            bytes[1] = message->fields.deviceInfo.protocolMinor;
            bytes[2] = message->fields.deviceInfo.firmwareMajor;
            bytes[3] = message->fields.deviceInfo.firmwareMinor;
            bytes[4] = message->fields.deviceInfo.firmwarePatch;
            bytes[5] = message->fields.deviceInfo.deviceVersion;
            length = 6U;
            break;
        case MESSAGE_COMMAND_RESPONSE:
            bytes[0] = message->fields.commandResponse.commandSeq;
            bytes[1] = message->fields.commandResponse.commandType;
            bytes[2] = message->fields.commandResponse.result;
            length = 3U;
            break;
        case MESSAGE_DRIVE_STATUS:
            WriteInt16LE(bytes, message->fields.driveStatus.speedMmps);
            WriteInt16LE(bytes + 2, message->fields.driveStatus.angularVelMradps);
            WriteInt32LE(bytes + 4, message->fields.driveStatus.xMm);
            WriteInt32LE(bytes + 8, message->fields.driveStatus.yMm);
            WriteInt16LE(bytes + 12, message->fields.driveStatus.headingMrad);
            length = 14U;
            break;
        case MESSAGE_ARM_STATUS:
            if (message->fields.armStatus.count > 14U)
            {
                return false;
            }
            bytes[0] = message->fields.armStatus.commandSeq;
            bytes[1] = message->fields.armStatus.count;
            bytes[2] = message->fields.armStatus.state;
            for (size_t i = 0; i < message->fields.armStatus.count; ++i)
            {
                WriteInt16LE(bytes + 3 + 2U * i, message->fields.armStatus.anglesDeciDeg[i]);
            }
            length = 3U + 2U * message->fields.armStatus.count;
            break;
        case MESSAGE_GRIPPER_STATUS:
            if (message->fields.gripperStatus.count > 29U)
            {
                return false;
            }
            bytes[0] = message->fields.gripperStatus.commandSeq;
            bytes[1] = message->fields.gripperStatus.count;
            bytes[2] = message->fields.gripperStatus.state;
            memcpy(bytes + 3, message->fields.gripperStatus.openingsPercent, message->fields.gripperStatus.count);
            length = 3U + message->fields.gripperStatus.count;
            break;
        case MESSAGE_CARGO_STATUS:
            if (message->fields.cargoStatus.count > 29U)
            {
                return false;
            }
            bytes[0] = message->fields.cargoStatus.commandSeq;
            bytes[1] = message->fields.cargoStatus.count;
            bytes[2] = message->fields.cargoStatus.state;
            memcpy(bytes + 3, message->fields.cargoStatus.tiltsPercent, message->fields.cargoStatus.count);
            length = 3U + message->fields.cargoStatus.count;
            break;
        case MESSAGE_CARGO_FILL:
            if (message->fields.cargoFill.count > 31U)
            {
                return false;
            }
            bytes[0] = message->fields.cargoFill.count;
            memcpy(bytes + 1, message->fields.cargoFill.fillsPercent, message->fields.cargoFill.count);
            length = 1U + message->fields.cargoFill.count;
            break;
        case MESSAGE_DISTANCE_REPORT:
            if (message->fields.distanceReport.count > 15U)
            {
                return false;
            }
            bytes[0] = message->fields.distanceReport.count;
            for (size_t i = 0; i < message->fields.distanceReport.count; ++i)
            {
                WriteUint16LE(bytes + 1 + 2U * i, message->fields.distanceReport.distancesMm[i]);
            }
            length = 1U + 2U * message->fields.distanceReport.count;
            break;
        default:
            return false;
    }
    if (capacity < length || (length != 0U && payload == NULL) ||
        ValidatePayload((uint8_t)message->type, bytes, length) != PAYLOAD_VALID)
    {
        return false;
    }
    if (length != 0U)
    {
        memcpy(payload, bytes, length);
    }
    *written = length;
    return true;
}

bool DecodeMessagePayload(uint8_t type, const uint8_t *payload, size_t length, ProtocolMessage *message)
{
    if (message == NULL || ValidatePayload(type, payload, length) != PAYLOAD_VALID)
    {
        return false;
    }
    ProtocolMessage decoded = {.type = (MessageType)type};
    switch (decoded.type)
    {
        case MESSAGE_MODE_COMMAND:
            decoded.fields.modeCommand.request = payload[0];
            break;
        case MESSAGE_HEARTBEAT:
            break;
        case MESSAGE_REPORT_REQUEST:
            decoded.fields.reportRequest.count = (uint8_t)length;
            for (size_t i = 0; i < decoded.fields.reportRequest.count; ++i)
            {
                decoded.fields.reportRequest.types[i] = payload[i];
            }
            break;
        case MESSAGE_DRIVE_COMMAND:
            DecodeDriveCommand(payload, length, &decoded.fields.driveCommand);
            break;
        case MESSAGE_ARM_COMMAND:
            decoded.fields.armCommand.speedDegps = ReadUint16LE(payload);
            decoded.fields.armCommand.count = payload[2];
            for (size_t i = 0; i < decoded.fields.armCommand.count; ++i)
            {
                decoded.fields.armCommand.anglesDeciDeg[i] = ReadInt16LE(payload + 3 + 2U * i);
            }
            break;
        case MESSAGE_GRIPPER_COMMAND:
            decoded.fields.gripperCommand.speedPercentPerSec = ReadUint16LE(payload);
            decoded.fields.gripperCommand.count = payload[2];
            memcpy(decoded.fields.gripperCommand.openingsPercent, payload + 3, decoded.fields.gripperCommand.count);
            break;
        case MESSAGE_CARGO_COMMAND:
            decoded.fields.cargoCommand.speedPercentPerSec = ReadUint16LE(payload);
            decoded.fields.cargoCommand.count = payload[2];
            memcpy(decoded.fields.cargoCommand.tiltsPercent, payload + 3, decoded.fields.cargoCommand.count);
            break;
        case MESSAGE_SYSTEM_STATUS:
            decoded.fields.systemStatus.mode = payload[0];
            decoded.fields.systemStatus.errorBits = ReadUint16LE(payload + 1);
            decoded.fields.systemStatus.uptimeMs = ReadUint32LE(payload + 3);
            decoded.fields.systemStatus.crcErrors = ReadUint16LE(payload + 7);
            decoded.fields.systemStatus.skippedSeq = ReadUint16LE(payload + 9);
            decoded.fields.systemStatus.batteryMv = ReadUint16LE(payload + 11);
            break;
        case MESSAGE_DEVICE_INFO:
            decoded.fields.deviceInfo.protocolMajor = payload[0];
            decoded.fields.deviceInfo.protocolMinor = payload[1];
            decoded.fields.deviceInfo.firmwareMajor = payload[2];
            decoded.fields.deviceInfo.firmwareMinor = payload[3];
            decoded.fields.deviceInfo.firmwarePatch = payload[4];
            decoded.fields.deviceInfo.deviceVersion = payload[5];
            break;
        case MESSAGE_COMMAND_RESPONSE:
            decoded.fields.commandResponse.commandSeq = payload[0];
            decoded.fields.commandResponse.commandType = payload[1];
            decoded.fields.commandResponse.result = payload[2];
            break;
        case MESSAGE_DRIVE_STATUS:
            decoded.fields.driveStatus.speedMmps = ReadInt16LE(payload);
            decoded.fields.driveStatus.angularVelMradps = ReadInt16LE(payload + 2);
            decoded.fields.driveStatus.xMm = ReadInt32LE(payload + 4);
            decoded.fields.driveStatus.yMm = ReadInt32LE(payload + 8);
            decoded.fields.driveStatus.headingMrad = ReadInt16LE(payload + 12);
            break;
        case MESSAGE_ARM_STATUS:
            decoded.fields.armStatus.commandSeq = payload[0];
            decoded.fields.armStatus.count = payload[1];
            decoded.fields.armStatus.state = payload[2];
            for (size_t i = 0; i < decoded.fields.armStatus.count; ++i)
            {
                decoded.fields.armStatus.anglesDeciDeg[i] = ReadInt16LE(payload + 3 + 2U * i);
            }
            break;
        case MESSAGE_GRIPPER_STATUS:
            decoded.fields.gripperStatus.commandSeq = payload[0];
            decoded.fields.gripperStatus.count = payload[1];
            decoded.fields.gripperStatus.state = payload[2];
            memcpy(decoded.fields.gripperStatus.openingsPercent, payload + 3, decoded.fields.gripperStatus.count);
            break;
        case MESSAGE_CARGO_STATUS:
            decoded.fields.cargoStatus.commandSeq = payload[0];
            decoded.fields.cargoStatus.count = payload[1];
            decoded.fields.cargoStatus.state = payload[2];
            memcpy(decoded.fields.cargoStatus.tiltsPercent, payload + 3, decoded.fields.cargoStatus.count);
            break;
        case MESSAGE_CARGO_FILL:
            decoded.fields.cargoFill.count = payload[0];
            memcpy(decoded.fields.cargoFill.fillsPercent, payload + 1, decoded.fields.cargoFill.count);
            break;
        case MESSAGE_DISTANCE_REPORT:
            decoded.fields.distanceReport.count = payload[0];
            for (size_t i = 0; i < decoded.fields.distanceReport.count; ++i)
            {
                decoded.fields.distanceReport.distancesMm[i] = ReadUint16LE(payload + 1 + 2U * i);
            }
            break;
        default:
            return false;
    }
    *message = decoded;
    return true;
}
