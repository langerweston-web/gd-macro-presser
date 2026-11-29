#include "MacroLoader.hpp"

#include "Gdr2Parser.hpp"
#include "GdrJsonParser.hpp"
#include "GdrMsgpackParser.hpp"
#include "PamFormat.hpp"
#include "XdParser.hpp"

#include <asp/fs.hpp>

#include <algorithm>
#include <cctype>

namespace peko {

// asp::fs::extension() returns the extension WITHOUT the leading dot.
static std::string lowerExt(asp::fs::PathView path) {
    auto ext = std::string(path.extension().value_or(""));
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return ext;
}

static std::string pathFilename(asp::fs::PathView path) {
    return std::string(path.filename().value_or(path.string()));
}

static bool looksLikeJson(asp::fs::PathView path) {
    auto text = asp::fs::readToString(path);
    if (!text) return false;
    for (char c : text.unwrap()) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            return c == '{';
        }
    }
    return false;
}

ParseResult MacroLoader::loadFile(asp::fs::Path const& path) {
    ParseResult result;
    if (!path.exists()) {
        result.error = "File not found: " + path.string();
        return result;
    }

    auto name = pathFilename(path);
    auto ext = lowerExt(path);

    // .gdr.json double extension
    if (name.size() >= 9) {
        auto lowerName = name;
        std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        if (lowerName.ends_with(".gdr.json")) {
            return parseGdrJson(path);
        }
    }

    if (ext == "xd") {
        return parseXd(path);
    }
    if (ext == "pam") {
        return PamFormat::readFile(path);
    }
    if (ext == "gdr2") {
        return parseGdr2(path);
    }
    if (ext == "json") {
        return parseGdrJson(path);
    }
    if (ext == "gdr") {
        // Could be msgpack GDR1 or misnamed GDR2 / JSON.
        auto headRes = asp::fs::read(path);
        if (headRes) {
            auto const& head = headRes.unwrap();
            if (head.size() >= 3 && head[0] == 'G' && head[1] == 'D' && head[2] == 'R') {
                return parseGdr2(path);
            }
        }
        if (looksLikeJson(path)) {
            return parseGdrJson(path);
        }
        auto mp = parseGdrMsgpack(path);
        if (mp.ok) return mp;
        // Fallback attempt: JSON
        auto js = parseGdrJson(path);
        if (js.ok) return js;
        return mp;
    }

    // Sniff unknown extensions
    if (looksLikeJson(path)) {
        return parseGdrJson(path);
    }
    auto headRes = asp::fs::read(path);
    if (headRes) {
        auto const& head = headRes.unwrap();
        if (head.size() >= 3 && head[0] == 'G' && head[1] == 'D' && head[2] == 'R') {
            return parseGdr2(path);
        }
    }

    result.error = "Unrecognized macro format for " + pathFilename(path)
        + " (supported: .xd, .gdr, .gdr.json, .gdr2)";
    return result;
}

std::vector<asp::fs::Path> MacroLoader::listMacros(asp::fs::Path const& dir) {
    std::vector<asp::fs::Path> out;
    if (!dir.exists()) {
        return out;
    }
    auto iterator = asp::fs::iterDir(dir);
    if (!iterator) {
        return out;
    }
    for (auto result : iterator.unwrap()) {
        if (!result) continue;
        auto& entry = result.unwrap();
        if (!entry.isFile()) continue;
        auto const& path = entry.path;
        auto ext = lowerExt(path);
        auto name = pathFilename(path);
        auto lowerName = name;
        std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        if (ext == "xd" || ext == "gdr" || ext == "gdr2" || ext == "json" || ext == "pam"
            || lowerName.ends_with(".gdr.json")) {
            out.push_back(path);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<size_t> MacroLoader::findTightSpacings(Macro const& macro, double minSpacingMs) {
    std::vector<size_t> bad;
    if (macro.fps <= 0.0) return bad;
    double minFrames = (minSpacingMs / 1000.0) * macro.fps;

    // Per-channel down-event spacing (3 solenoids can fire in parallel).
    for (uint8_t ch = 0; ch < 3; ++ch) {
        uint64_t last = 0;
        bool have = false;
        for (size_t i = 0; i < macro.inputs.size(); ++i) {
            auto const& ev = macro.inputs[i];
            if (!ev.down || ev.channel != ch) continue;
            if (have) {
                double delta = static_cast<double>(ev.frame - last);
                if (delta < minFrames) bad.push_back(i);
            }
            last = ev.frame;
            have = true;
        }
    }
    return bad;
}

size_t MacroLoader::countUnsupportedEvents(Macro const& macro, bool jumpOnly) {
    size_t n = 0;
    for (auto const& ev : macro.inputs) {
        if (ev.channel <= 2) continue;
        if (jumpOnly && ev.button != Button::Jump) {
            ++n;
            continue;
        }
        ++n;
    }
    return n;
}

} // namespace peko
