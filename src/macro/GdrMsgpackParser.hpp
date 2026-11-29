#pragma once

#include "Macro.hpp"

#include <asp/fs/Path.hpp>
#include <vector>

namespace peko {

/**
 * GDR 1 binary (.gdr) — MessagePack encoding of the same object as .gdr.json.
 *
 * VERIFIED: extension and schema from GDReplayFormat / nat-converter (rmp_serde).
 * Parser: minimal MessagePack walker in GdrMsgpackParser.cpp.
 *
 * UNVERIFIED against real Pekobot dumps in this repo (none shipped with source).
 * If a file fails, convert to .gdr.json or .gdr2 and retry — parsers are isolated.
 */
ParseResult parseGdrMsgpack(asp::fs::Path const& path);
ParseResult parseGdrMsgpackBytes(std::vector<uint8_t> const& data, std::string const& sourceName);

} // namespace peko
