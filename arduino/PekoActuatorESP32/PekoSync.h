#pragma once
// Shared wireless sync packet (must match mod src/sync/SyncProtocol.hpp)
#include <stdint.h>
#include <string.h>
#include <esp_timer.h>

static const uint16_t PEKO_SYNC_PORT = 42150;
static const char PEKO_SYNC_MAGIC[4] = {'P','K','S','1'};

enum PekoSyncType : uint8_t {
  PKS_START = 1,
  PKS_STOP = 2,
  PKS_RESUME = 3,
  PKS_DISCOVER = 4,
  PKS_PING = 5,
  PKS_ACK = 6,
  /** NTP-style time sync. Client→device: timestampMs=t1_us32.
   *  Device ACK: timestampMs=t1 echo, attempt=t2_us32, levelId=t3_us32. */
  PKS_TIMESYNC = 7,
  /** Mod reports GD registered an input (calib echo / accuracy).
   *  startFrame=game frame, timestampMs=client_us32, flags=ch|(down<<7). */
  PKS_INPUTECHO = 8,
  /** Periodic frame/time beacon during an attempt.
   *  startFrame=game frame, timestampMs=client_us32. */
  PKS_FRAMEBEACON = 9,
  /** Scheduled live press: fire at timestampMs (device µs32) − lead.
   *  flags=ch|(down<<7), startFrame=game frame. */
  PKS_SCHEDPRESS = 10
};

enum PekoSyncMode : uint8_t {
  SYNC_WIRELESS = 0,
  SYNC_LIGHT = 1,
  SYNC_BOTH = 2
};

struct __attribute__((packed)) PekoSyncPacket {
  char magic[4];
  uint8_t type;
  uint8_t flags;
  uint16_t seq;
  uint32_t attempt;
  uint32_t levelId;
  uint32_t startFrame;
  uint8_t startPct;
  uint8_t reserved;
  int16_t latencyCompMs;
  uint32_t timestampMs;
};

static inline bool pekoMagicOk(const PekoSyncPacket& p) {
  return memcmp(p.magic, PEKO_SYNC_MAGIC, 4) == 0;
}

static inline uint32_t pekoUs32() {
  return (uint32_t)esp_timer_get_time();
}
