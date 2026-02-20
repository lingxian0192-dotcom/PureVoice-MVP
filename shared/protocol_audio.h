#pragma once

#include <cstdint>

// 1 Byte Header: 0x01 = Audio, 0x02 = Ping/Punch
enum class PacketType : uint8_t {
    Audio = 0x01,
    Punch = 0x02
};

#pragma pack(push, 1)
struct AudioPacketHeader {
    uint8_t type;       // PacketType (cast to PacketType enum)
    uint16_t seq;       // Sequence Number
    uint32_t user_id;   // User ID
};
#pragma pack(pop)

// Total Header Size = 1 + 2 + 4 = 7 Bytes
static_assert(sizeof(AudioPacketHeader) == 7, "AudioPacketHeader size must be 7 bytes");
