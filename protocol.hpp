#ifndef PROTOCOL_HPP
#define PROTOCOL_HPP
#include <cstdint>

#pragma pack(push, 1)
struct HarnessFrame {
    uint32_t seq;
    uint8_t payload[160];
};

// 324 bytes: Contains current and previous payload
struct FullPacket {
    uint32_t seq;
    uint8_t current[160];
    uint8_t previous[160];
};

// 164 bytes: Contains only current payload
struct HalfPacket {
    uint32_t seq;
    uint8_t current[160];
};
#pragma pack(pop)

#endif