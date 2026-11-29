#pragma once

#include "Macro.hpp"

#include <filesystem>
#include <vector>

namespace peko {

/**
 * Compact on-card format for the Arduino SD player (.pam).
 *
 * PAM1 (legacy, still readable):
 *   "PAM1" | float32 fps | uint32 count
 *   events: uint32 frame, uint8 flags   (5 bytes)
 *   flags: bit0=down, bit1=player2, bits2-3=button(0=J,1=L,2=R)
 *   Channel is inferred later from mapping (not stored).
 *
 * PAM2 (current write format):
 *   "PAM2" | float32 fps | uint32 count
 *   events: uint32 frame, uint8 flags, uint8 channel  (6 bytes)
 *   channel 0..2 = solenoid index (pre-resolved or 0xFF = unmapped / resolve on device)
 *
 * When encoding from a Macro, channel is left as 0xFF so the device/mod
 * mapping table assigns Left/Right/Jump × P1/P2 → channel at play time.
 * Optionally encodeChannel=true stores a resolved channel using a mapper.
 */
struct PamFormat {
    static constexpr char const* Magic1 = "PAM1";
    static constexpr char const* Magic2 = "PAM2";
    static constexpr size_t HeaderSize = 12;
    static constexpr size_t EventSize1 = 5;
    static constexpr size_t EventSize2 = 6;
    static constexpr uint8_t ChannelUnresolved = 0xFF;

    static std::vector<uint8_t> encode(Macro const& macro);
    static ParseResult decode(std::vector<uint8_t> const& data, std::string const& sourceName = "memory.pam");
    static bool writeFile(Macro const& macro, std::filesystem::path const& path);
    static ParseResult readFile(std::filesystem::path const& path);

    static uint8_t packFlags(InputEvent const& ev);
    static InputEvent unpackEvent(uint32_t frame, uint8_t flags, uint8_t channel = ChannelUnresolved);
};

} // namespace peko
