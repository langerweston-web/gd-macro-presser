#include "MacroLoader.hpp"

#include "Gdr2Parser.hpp"
#include "GdrJsonParser.hpp"
#include "GdrMsgpackParser.hpp"
#include "PamFormat.hpp"
#include "XdParser.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>

namespace peko {

static std::string lowerExt(std::filesystem::path const& path) {
    auto ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return ext;
}

static bool looksLikeJson(std::filesystem::path const& path) {
    std::ifstream in(path);
    if (!in) return false;
    char c = 0;
    while (in.get(c)) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            return c == '{';
        }
    }
    return false;
}

ParseResult MacroLoader::loadFile(std::filesystem::path const& path) {
    ParseResult result;
    if (!std::filesystem::exists(path)) {
        result.error = "File not found: " + path.string();
        return result;
    }

    auto name = path.filename().string();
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

    if (ext == ".xd") {
        return parseXd(path);
    }
    if (ext == ".pam") {
        return PamFormat::readFile(path);
    }
    if (ext == ".gdr2") {
        return parseGdr2(path);
    }
    if (ext == ".json") {
        return parseGdrJson(path);
    }
    if (ext == ".gdr") {
        // Could be msgpack GDR1 or misnamed GDR2 / JSON.
        std::ifstream in(path, std::ios::binary);
        std::vector<uint8_t> head(4, 0);
        in.read(reinterpret_cast<char*>(head.data()), 4);
        in.close();
        if (head[0] == 'G' && head[1] == 'D' && head[2] == 'R') {
            return parseGdr2(path);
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
    std::ifstream in(path, std::ios::binary);
    char magic[3]{};
    in.read(magic, 3);
    if (magic[0] == 'G' && magic[1] == 'D' && magic[2] == 'R') {
        return parseGdr2(path);
    }

    result.error = "Unrecognized macro format for " + path.filename().string()
        + " (supported: .xd, .gdr, .gdr.json, .gdr2)";
    return result;
}

std::vector<std::filesystem::path> MacroLoader::listMacros(std::filesystem::path const& dir) {
    std::vector<std::filesystem::path> out;
    if (!std::filesystem::exists(dir)) {
        return out;
    }
    for (auto const& entry : std::filesystem::directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        auto ext = lowerExt(entry.path());
        auto name = entry.path().filename().string();
        auto lowerName = name;
        std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        if (ext == ".xd" || ext == ".gdr" || ext == ".gdr2" || ext == ".json" || ext == ".pam"
            || lowerName.ends_with(".gdr.json")) {
            out.push_back(entry.path());
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<size_t> MacroLoader::findTightSpacings(Macro const& macro, double minSpacingMs) {
    std::vector<size_t> bad;
    if (macro.fps <= 0.0) return bad;
    double minFrames = (minSpacingMs / 1000.0) * macro.fps;

    // Only consider jump events that the actuator would fire (p1 jump).
    std::vector<std::pair<uint64_t, size_t>> jumpFrames;
    for (size_t i = 0; i < macro.inputs.size(); ++i) {
        auto const& ev = macro.inputs[i];
        if (!ev.player2 && ev.button == Button::Jump) {
            jumpFrames.push_back({ev.frame, i});
        }
    }
    for (size_t i = 1; i < jumpFrames.size(); ++i) {
        double delta = static_cast<double>(jumpFrames[i].first - jumpFrames[i - 1].first);
        if (delta < minFrames) {
            bad.push_back(jumpFrames[i].second);
        }
    }
    return bad;
}

size_t MacroLoader::countUnsupportedEvents(Macro const& macro, bool jumpOnly) {
    size_t n = 0;
    for (auto const& ev : macro.inputs) {
        if (ev.player2) {
            ++n;
            continue;
        }
        if (jumpOnly && ev.button != Button::Jump) {
            ++n;
        }
    }
    return n;
}

} // namespace peko
