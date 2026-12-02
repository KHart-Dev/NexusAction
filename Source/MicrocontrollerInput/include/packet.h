// Keep identical: app/include/packet.h, firmware/include/packet.h
#pragma once
#include <stdint.h>

#pragma pack(push, 1)
struct FromDevicePacket {
    uint8_t sw;    // 0: released, 1: pressed
    uint16_t vol;  // 0~1023
};

struct ToDevicePacket {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};
#pragma pack(pop)
