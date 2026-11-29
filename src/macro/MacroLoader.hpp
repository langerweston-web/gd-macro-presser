#pragma once

#include "Macro.hpp"

#include <asp/fs/Path.hpp>
#include <string>
#include <vector>

namespace peko {

/**
 * Isolated front door for all macro formats.
 * Swap or fix a single parser without touching playback/serial code.
 */
class MacroLoader {
public:
    static ParseResult loadFile(asp::fs::Path const& path);
    static std::vector<asp::fs::Path> listMacros(asp::fs::Path const& dir);

    /// Returns indices of jump events whose spacing is below minSpacingMs.
    static std::vector<size_t> findTightSpacings(Macro const& macro, double minSpacingMs);

    /// Count events that a single jump actuator cannot physically produce.
    static size_t countUnsupportedEvents(Macro const& macro, bool jumpOnly);
};

} // namespace peko
