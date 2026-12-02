// mavlink_link.hpp — MAVLink over one UART: what the module sends to the autopilot.
//
// The module is a MAVLink component of the same vehicle (system 1) with the
// standard companion id MAV_COMP_ID_ONBOARD_COMPUTER (191). ArduPilot forwards
// its messages to the ground stations, so QGroundControl sees them too.

#ifndef MAVLINK_LINK_HPP
#define MAVLINK_LINK_HPP

#include <cstdint>
#include "common/mavlink.h"

class MavlinkLink {
public:
    // Writes raw bytes to the UART; must be thread-safe (the app wraps it in a mutex)
    using WriteFn = void (*)(const uint8_t *data, uint16_t length);

    static constexpr uint8_t SYSID        = 1;                             // our vehicle
    static constexpr uint8_t COMPID       = MAV_COMP_ID_ONBOARD_COMPUTER;  // 191
    static constexpr uint8_t TARGET_SYSID = 1;                             // the autopilot
    static constexpr uint8_t TARGET_COMPID = MAV_COMP_ID_AUTOPILOT1;       // 1

    explicit MavlinkLink(WriteFn write) : write_(write) {}

    // Feed one received byte; true when a complete message with a valid CRC is in `out`
    bool parse(uint8_t byte, mavlink_message_t &out);

    void send_heartbeat();
    void send_named_float(const char *name, float value, uint32_t time_ms);
    void send_statustext(uint8_t severity, const char *text);
    void request_mode(uint32_t custom_mode);      // COMMAND_LONG DO_SET_MODE

    MavlinkLink(const MavlinkLink &) = delete;
    MavlinkLink &operator=(const MavlinkLink &) = delete;

private:
    void send(const mavlink_message_t &msg);

    WriteFn           write_;
    mavlink_status_t  status_ = {};
};

#endif
