#include "ChannelMap.hpp"

#include <fmt/format.h>

namespace peko {

size_t ChannelMap::indexFor(Button button, bool player2) {
    size_t b = 0;
    if (button == Button::Left) b = 1;
    else if (button == Button::Right) b = 2;
    return (player2 ? 3u : 0u) + b;
}

ChannelMap ChannelMap::platformer() {
    ChannelMap m;
    m.preset = MapPreset::Platformer;
    m.set(Button::Left, false, 0);
    m.set(Button::Right, false, 1);
    m.set(Button::Jump, false, 2);
    return m;
}

ChannelMap ChannelMap::twoPlayer() {
    ChannelMap m;
    m.preset = MapPreset::TwoPlayer;
    m.set(Button::Jump, false, 0);
    m.set(Button::Jump, true, 1);
    m.set(Button::Left, false, 2); // spare / hybrid
    return m;
}

ChannelMap ChannelMap::fromPreset(MapPreset p) {
    switch (p) {
        case MapPreset::TwoPlayer: return twoPlayer();
        case MapPreset::Custom: {
            ChannelMap m;
            m.preset = MapPreset::Custom;
            return m;
        }
        default: return platformer();
    }
}

uint8_t ChannelMap::channelFor(Button button, bool player2) const {
    return table[indexFor(button, player2)];
}

void ChannelMap::set(Button button, bool player2, uint8_t channel) {
    table[indexFor(button, player2)] = channel;
}

void ChannelMap::applyTo(Macro& macro) const {
    for (auto& ev : macro.inputs) {
        if (ev.channel != 0xFF && ev.channel <= 2) continue;
        ev.channel = channelFor(ev.button, ev.player2);
    }
}

std::string ChannelMap::describe() const {
    auto name = [](Button b) {
        switch (b) {
            case Button::Left: return "L";
            case Button::Right: return "R";
            default: return "J";
        }
    };
    std::string s;
    for (bool p2 : {false, true}) {
        for (Button b : {Button::Jump, Button::Left, Button::Right}) {
            auto ch = channelFor(b, p2);
            if (ch == Unmapped) continue;
            if (!s.empty()) s += ' ';
            s += fmt::format("{}{}→ch{}", p2 ? "P2" : "P1", name(b), ch);
        }
    }
    return s.empty() ? "(empty map)" : s;
}

} // namespace peko
