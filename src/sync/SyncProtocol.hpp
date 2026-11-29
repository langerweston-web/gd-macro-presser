#pragma once

#include <cstdint>
#include <cstring>

namespace peko {

/**
 * Peko wireless sync — UDP (primary) / BLE (fallback) binary packet.
 * Magic "PKS1", little-endian, 28 bytes.
 */
#pragma pack(push, 1)
struct SyncPacket {
    char magic[4];          // 'P','K','S','1'
    uint8_t type;           // SyncType
    uint8_t flags;          // bit0=hardStop, bit1=practiceCheckpoint; InputEcho/SchedPress: ch|(down<<7)
    uint16_t seq;
    uint32_t attempt;       // TimeSync ACK: t2_us32
    uint32_t levelId;       // TimeSync ACK: t3_us32
    uint32_t startFrame;
    uint8_t startPct;       // 0–100
    uint8_t reserved;
    int16_t latencyCompMs;  // wireless latency compensation
    uint32_t timestampMs;   // sender time — ms for START; µs32 for TimeSync/Echo/Beacon/SchedPress target
};
#pragma pack(pop)

static_assert(sizeof(SyncPacket) == 28, "SyncPacket size");

enum class SyncType : uint8_t {
    Start = 1,
    Stop = 2,
    Resume = 3,
    Discover = 4,
    Ping = 5,
    Ack = 6,
    TimeSync = 7,
    InputEcho = 8,
    FrameBeacon = 9,
    /** Live press with absolute device target µs32 (timestampMs) — absorbs net jitter. */
    SchedPress = 10,
};

enum class SyncMode : uint8_t {
    Wireless = 0,
    Light = 1,
    Both = 2, // wireless start + light fine-correction
};

inline constexpr uint16_t kSyncUdpPort = 42150;
inline constexpr char const* kSyncMdnsHost = "pekopresser.local";
inline constexpr char const* kSyncMagic = "PKS1";

inline bool syncMagicOk(SyncPacket const& p) {
    return std::memcmp(p.magic, kSyncMagic, 4) == 0;
}

inline SyncPacket makeSyncPacket(
    SyncType type,
    uint16_t seq,
    uint32_t attempt,
    uint32_t levelId,
    uint32_t startFrame,
    uint8_t startPct,
    int16_t latencyCompMs,
    uint32_t timestampMs,
    uint8_t flags = 0
) {
    SyncPacket p{};
    std::memcpy(p.magic, kSyncMagic, 4);
    p.type = static_cast<uint8_t>(type);
    p.flags = flags;
    p.seq = seq;
    p.attempt = attempt;
    p.levelId = levelId;
    p.startFrame = startFrame;
    p.startPct = startPct;
    p.latencyCompMs = latencyCompMs;
    p.timestampMs = timestampMs;
    return p;
}

} // namespace peko
