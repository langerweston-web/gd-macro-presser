#pragma once

#include "Macro.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace peko {

/**
 * Isolated front door for all macro formats.
 * Swap or fix a single parser without touching playback/serial code.
 */
class MacroLoader {
public:
    static ParseResult loadFile(std::filesystem::path const& path);
    static std::vector<std::filesystem::path> listMacros(std::filesystem::path const& dir);

    /// Returns indices of jump events whose spacing is below minSpacingMs.
    static std::vector<size_t> findTightSpacings(Macro const& macro, double minSpacingMs);

    /// Count events that a single jump actuator cannot physically produce.
    static size_t countUnsupportedEvents(Macro const& macro, bool jumpOnly);
};

} // namespace peko
