#pragma once

#include "Macro.hpp"

#include <filesystem>
#include <vector>

namespace peko {

/**
 * GDR 2 compact binary (.gdr2) — magic "GDR", varint streams, delta frames.
 *
 * VERIFIED against maxnut/GDReplayFormat gdr2 headers:
 *   Input: frame, button (1/2/3), player2, down
 *   Metadata: framerate, platformer, author, bot, level, deaths, …
 *
 * This is the recommended open fallback format.
 */
ParseResult parseGdr2(std::filesystem::path const& path);
ParseResult parseGdr2Bytes(std::vector<uint8_t> const& data, std::string const& sourceName);

} // namespace peko
