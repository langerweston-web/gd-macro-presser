#pragma once

#include "Macro.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace peko {

/**
 * Maps (button, player2) → solenoid channel 0..2.
 * Presets:
 *   Platformer: P1 Left→0, P1 Right→1, P1 Jump→2
 *   TwoPlayer:  P1 Jump→0, P2 Jump→1, P1 Left→2 (spare / platformer hybrid)
 */
enum class MapPreset : uint8_t {
    Platformer = 0,
    TwoPlayer = 1,
    Custom = 2,
};

struct ChannelMap {
    static constexpr uint8_t Unmapped = 0xFF;
    /// index = (player2 ? 3 : 0) + (button-1)  for Jump/Left/Right
    std::array<uint8_t, 6> table{{Unmapped, Unmapped, Unmapped, Unmapped, Unmapped, Unmapped}};
    MapPreset preset = MapPreset::Platformer;

    static ChannelMap platformer();
    static ChannelMap twoPlayer();
    static ChannelMap fromPreset(MapPreset p);

    static size_t indexFor(Button button, bool player2);
    uint8_t channelFor(Button button, bool player2) const;
    void set(Button button, bool player2, uint8_t channel);

    /// Resolve 0xFF channels on a macro copy using this map.
    void applyTo(Macro& macro) const;

    std::string describe() const;
};

} // namespace peko
