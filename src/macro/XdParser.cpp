#include "XdParser.hpp"

#include <asp/fs.hpp>

#include <sstream>

namespace peko {

static std::vector<std::string> splitPipe(std::string const& line) {
    std::vector<std::string> parts;
    std::string cur;
    for (char c : line) {
        if (c == '|') {
            parts.push_back(cur);
            cur.clear();
        }
        else {
            cur.push_back(c);
        }
    }
    parts.push_back(cur);
    return parts;
}

ParseResult parseXd(asp::fs::Path const& path) {
    ParseResult result;
    result.macro.sourcePath = path.string();
    result.macro.formatName = "xdBot/.xd (Pekobot legacy)";

    auto text = asp::fs::readToString(path);
    if (!text) {
        result.error = "Failed to open .xd file";
        return result;
    }

    std::vector<std::string> lines;
    std::istringstream in(text.unwrap());
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!line.empty()) {
            lines.push_back(line);
        }
    }

    if (lines.empty()) {
        result.error = "Empty .xd file";
        return result;
    }

    size_t start = 0;
    if (lines[0].find('|') == std::string::npos) {
        try {
            result.macro.fps = std::stod(lines[0]);
        }
        catch (...) {
            result.error = "Invalid FPS header in .xd file";
            return result;
        }
        start = 1;
    }
    else {
        // GUESS: some dumps omit the FPS line; orbitalcb defaults to 240.
        result.macro.fps = 240.0;
    }

    for (size_t i = start; i < lines.size(); ++i) {
        auto parts = splitPipe(lines[i]);
        if (parts.size() < 4) {
            continue;
        }

        InputEvent ev;
        try {
            ev.frame = static_cast<uint64_t>(std::stoull(parts[0]));
        }
        catch (...) {
            continue;
        }

        ev.down = (parts[1] == "1");

        int btn = 1;
        try {
            btn = std::stoi(parts[2]);
        }
        catch (...) {
            btn = 1;
        }
        if (btn < 1 || btn > 3) {
            btn = 1;
        }
        ev.button = static_cast<Button>(btn);

        // VERIFIED: "1" => player 1, anything else => player 2
        ev.player2 = (parts[3] != "1");

        result.macro.inputs.push_back(ev);
    }

    if (result.macro.inputs.empty()) {
        result.error = "No inputs found in .xd file";
        return result;
    }

    result.ok = true;
    return result;
}

} // namespace peko
