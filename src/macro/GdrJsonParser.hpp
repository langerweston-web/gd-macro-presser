#pragma once

#include "Macro.hpp"

#include <filesystem>
#include <string>

namespace peko {

/**
 * GDR 1 JSON (.gdr.json) — also accepted as plain .json when it looks like GDR.
 *
 * VERIFIED against prevter/maxnut GDReplayFormat docs and nat-converter gdr.rs:
 *   framerate, author, description, duration, gameVersion, seed, coins, ldm
 *   bot { name, version }, level { id, name }
 *   inputs[]: { frame, btn|button, "2p"|p2, down }
 *     button: 1=Jump, 2=Left, 3=Right
 *
 * No physics/position correction fields in the base schema; bots may add
 * extensions which this parser ignores (hasPhysicsFixes stays false).
 */
ParseResult parseGdrJson(std::filesystem::path const& path);
ParseResult parseGdrJsonString(std::string const& text, std::string const& sourceName);

} // namespace peko
