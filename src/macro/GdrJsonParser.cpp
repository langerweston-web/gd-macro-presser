#include "GdrJsonParser.hpp"

#include <fstream>
#include <sstream>

#include <matjson.hpp>

namespace peko {

static Button buttonFromInt(int v) {
    if (v == 2) return Button::Left;
    if (v == 3) return Button::Right;
    return Button::Jump;
}

ParseResult parseGdrJsonString(std::string const& text, std::string const& sourceName) {
    ParseResult result;
    result.macro.sourcePath = sourceName;
    result.macro.formatName = "GDR1 JSON";

    auto parsed = matjson::parse(text);
    if (!parsed) {
        result.error = "Invalid JSON: " + parsed.unwrapErr();
        return result;
    }
    auto root = parsed.unwrap();
    if (!root.isObject()) {
        result.error = "GDR JSON root must be an object";
        return result;
    }

    if (root.contains("framerate")) {
        result.macro.fps = root["framerate"].asDouble().unwrapOr(240.0);
    }
    if (root.contains("author")) {
        result.macro.author = root["author"].asString().unwrapOr("");
    }
    if (root.contains("description")) {
        result.macro.description = root["description"].asString().unwrapOr("");
    }
    if (root.contains("duration")) {
        result.macro.duration = static_cast<float>(root["duration"].asDouble().unwrapOr(0.0));
    }
    if (root.contains("gameVersion")) {
        // May be float (2.207) or int (22074) depending on writer.
        if (root["gameVersion"].isNumber()) {
            auto gv = root["gameVersion"].asDouble().unwrapOr(0.0);
            if (gv > 1000.0) {
                result.macro.gameVersion = static_cast<int>(gv);
            }
            else {
                result.macro.gameVersion = static_cast<int>(gv * 10000.0 + 0.5);
            }
        }
    }
    if (root.contains("platformer")) {
        result.macro.platformer = root["platformer"].asBool().unwrapOr(false);
    }

    if (!root.contains("inputs") || !root["inputs"].isArray()) {
        result.error = "GDR JSON missing inputs array";
        return result;
    }

    for (auto const& item : root["inputs"]) {
        if (!item.isObject()) continue;
        InputEvent ev;
        ev.frame = static_cast<uint64_t>(item.contains("frame")
            ? item["frame"].asInt().unwrapOr(0)
            : 0);

        int btn = 1;
        if (item.contains("btn")) {
            btn = static_cast<int>(item["btn"].asInt().unwrapOr(1));
        }
        else if (item.contains("button")) {
            btn = static_cast<int>(item["button"].asInt().unwrapOr(1));
        }
        ev.button = buttonFromInt(btn);

        if (item.contains("2p")) {
            ev.player2 = item["2p"].asBool().unwrapOr(false);
        }
        else if (item.contains("player2")) {
            ev.player2 = item["player2"].asBool().unwrapOr(false);
        }

        if (item.contains("down")) {
            ev.down = item["down"].asBool().unwrapOr(false);
        }

        // Ignore unknown extension keys (xpos, etc.) — mark if present.
        if (item.contains("x") || item.contains("y") || item.contains("xpos") || item.contains("frameFix")) {
            result.macro.hasPhysicsFixes = true;
        }

        result.macro.inputs.push_back(ev);
    }

    if (result.macro.inputs.empty()) {
        result.error = "GDR JSON has no inputs";
        return result;
    }

    result.ok = true;
    return result;
}

ParseResult parseGdrJson(std::filesystem::path const& path) {
    std::ifstream in(path);
    if (!in) {
        ParseResult r;
        r.error = "Failed to open GDR JSON file";
        return r;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return parseGdrJsonString(ss.str(), path.string());
}

} // namespace peko
