#include "mavlink_link.hpp"

bool MavlinkLink::parse(uint8_t byte, mavlink_message_t &out)
{
    // The library keeps the parser state per channel; we use one channel
    return mavlink_parse_char(MAVLINK_COMM_0, byte, &out, &status_) != 0;
}

void MavlinkLink::send(const mavlink_message_t &msg)
{
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    const uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);
    write_(buf, len);
}

void MavlinkLink::send_heartbeat()
{
    mavlink_message_t msg;
    mavlink_msg_heartbeat_pack(SYSID, COMPID, &msg,
                               MAV_TYPE_ONBOARD_CONTROLLER,   // "I am a companion module"
                               MAV_AUTOPILOT_INVALID,         // "I am not an autopilot"
                               0, 0, MAV_STATE_ACTIVE);
    send(msg);
}

void MavlinkLink::send_named_float(const char *name, float value, uint32_t time_ms)
{
    mavlink_message_t msg;
    mavlink_msg_named_value_float_pack(SYSID, COMPID, &msg, time_ms, name, value);  // name: max 10 chars
    send(msg);
}

void MavlinkLink::send_statustext(uint8_t severity, const char *text)
{
    mavlink_message_t msg;
    mavlink_msg_statustext_pack(SYSID, COMPID, &msg, severity, text, 0, 0);
    send(msg);
}

void MavlinkLink::request_mode(uint32_t custom_mode)
{
    mavlink_message_t msg;
    mavlink_msg_command_long_pack(SYSID, COMPID, &msg,
                                  TARGET_SYSID, TARGET_COMPID,
                                  MAV_CMD_DO_SET_MODE, 0,
                                  MAV_MODE_FLAG_CUSTOM_MODE_ENABLED,     // param1: use custom_mode
                                  static_cast<float>(custom_mode),       // param2: Rover mode number
                                  0, 0, 0, 0, 0);
    send(msg);
}
