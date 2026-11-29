#pragma once

#include "Macro.hpp"

#include <filesystem>
#include <vector>

namespace peko {

/**
 * Compact on-card / transfer format for the Arduino SD player (.pam).
 *
 * Layout (little-endian):
 *   0..3   magic "PAM1"
 *   4..7   float32 fps
 *   8..11  uint32 event_count
 *   12..   events: uint32 frame, uint8 flags
 *          flags bit0 = down
 *                bit1 = player2
 *                bits2-3 = button (0=Jump, 1=Left, 2=Right)
 *
 * 5 bytes per event — stream-friendly for Uno (2KB RAM).
 */
struct PamFormat {
    static constexpr char const* Magic = "PAM1";
    static constexpr size_t HeaderSize = 12;
    static constexpr size_t EventSize = 5;

    static std::vector<uint8_t> encode(Macro const& macro);
    static ParseResult decode(std::vector<uint8_t> const& data, std::string const& sourceName = "memory.pam");
    static bool writeFile(Macro const& macro, std::filesystem::path const& path);
    static ParseResult readFile(std::filesystem::path const& path);

    static uint8_t packFlags(InputEvent const& ev);
    static InputEvent unpackEvent(uint32_t frame, uint8_t flags);
};

} // namespace peko
