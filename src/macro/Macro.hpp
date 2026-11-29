#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace peko {

enum class Button : uint8_t {
    Jump = 1,
    Left = 2,
    Right = 3,
};

struct InputEvent {
    uint64_t frame = 0;
    Button button = Button::Jump;
    bool player2 = false;
    bool down = false;
    /// 0..2 solenoid channel, or 0xFF if unresolved (map at playback).
    uint8_t channel = 0xFF;
};

struct Macro {
    std::string sourcePath;
    std::string formatName;
    double fps = 240.0;
    std::string author;
    std::string description;
    float duration = 0.f;
    int gameVersion = 0;
    bool platformer = false;
    bool hasPhysicsFixes = false; // set when unverified/extension position data is present
    std::vector<InputEvent> inputs;
};

struct ParseResult {
    bool ok = false;
    std::string error;
    Macro macro;
};

} // namespace peko
