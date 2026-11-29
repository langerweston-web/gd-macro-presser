#pragma once

#include "Macro.hpp"

#include <filesystem>

namespace peko {

/**
 * xdBot / Pekobot legacy text format (.xd)
 *
 * VERIFIED against peonii/nat-converter and thisisignitedoreo/orbitalcb:
 *   line 0: FPS as float/int  (if the first line contains '|', FPS defaults to 240)
 *   later:  frame|hold|button|player
 *     hold   "1" = press/down, else release
 *     button "1" = jump (other buttons may appear in newer dumps; treated as button id)
 *     player "1" = player 1, else player 2
 *
 * GUESS / UNVERIFIED:
 *   - Whether Pekobot ever wrote button values other than 1 into .xd (platformer left/right).
 *   - Whether some forks omit the FPS header.
 */
ParseResult parseXd(std::filesystem::path const& path);

} // namespace peko
