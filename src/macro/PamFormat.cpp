#include "PamFormat.hpp"

#include <cstring>
#include <fstream>

namespace peko {

uint8_t PamFormat::packFlags(InputEvent const& ev) {
    uint8_t flags = 0;
    if (ev.down) flags |= 0x01;
    if (ev.player2) flags |= 0x02;
    uint8_t btn = 0;
    if (ev.button == Button::Left) btn = 1;
    else if (ev.button == Button::Right) btn = 2;
    flags |= static_cast<uint8_t>((btn & 0x03) << 2);
    return flags;
}

InputEvent PamFormat::unpackEvent(uint32_t frame, uint8_t flags) {
    InputEvent ev;
    ev.frame = frame;
    ev.down = (flags & 0x01) != 0;
    ev.player2 = (flags & 0x02) != 0;
    switch ((flags >> 2) & 0x03) {
        case 1: ev.button = Button::Left; break;
        case 2: ev.button = Button::Right; break;
        default: ev.button = Button::Jump; break;
    }
    return ev;
}

std::vector<uint8_t> PamFormat::encode(Macro const& macro) {
    std::vector<uint8_t> out;
    out.resize(HeaderSize + macro.inputs.size() * EventSize);
    std::memcpy(out.data(), Magic, 4);
    float fps = static_cast<float>(macro.fps);
    std::memcpy(out.data() + 4, &fps, 4);
    uint32_t count = static_cast<uint32_t>(macro.inputs.size());
    std::memcpy(out.data() + 8, &count, 4);
    size_t off = HeaderSize;
    for (auto const& ev : macro.inputs) {
        uint32_t frame = static_cast<uint32_t>(ev.frame);
        std::memcpy(out.data() + off, &frame, 4);
        out[off + 4] = packFlags(ev);
        off += EventSize;
    }
    return out;
}

ParseResult PamFormat::decode(std::vector<uint8_t> const& data, std::string const& sourceName) {
    ParseResult result;
    result.macro.sourcePath = sourceName;
    result.macro.formatName = "PAM1";
    if (data.size() < HeaderSize) {
        result.error = "PAM too small";
        return result;
    }
    if (std::memcmp(data.data(), Magic, 4) != 0) {
        result.error = "Bad PAM magic";
        return result;
    }
    float fps = 240.f;
    uint32_t count = 0;
    std::memcpy(&fps, data.data() + 4, 4);
    std::memcpy(&count, data.data() + 8, 4);
    result.macro.fps = fps;
    size_t need = HeaderSize + static_cast<size_t>(count) * EventSize;
    if (data.size() < need) {
        result.error = "PAM truncated";
        return result;
    }
    result.macro.inputs.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        size_t off = HeaderSize + static_cast<size_t>(i) * EventSize;
        uint32_t frame = 0;
        std::memcpy(&frame, data.data() + off, 4);
        result.macro.inputs.push_back(unpackEvent(frame, data[off + 4]));
    }
    result.ok = true;
    return result;
}

bool PamFormat::writeFile(Macro const& macro, std::filesystem::path const& path) {
    auto bytes = encode(macro);
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out.write(reinterpret_cast<char const*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

ParseResult PamFormat::readFile(std::filesystem::path const& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        ParseResult r;
        r.error = "Failed to open PAM";
        return r;
    }
    in.seekg(0, std::ios::end);
    auto size = in.tellg();
    in.seekg(0, std::ios::beg);
    std::vector<uint8_t> data(static_cast<size_t>(size));
    in.read(reinterpret_cast<char*>(data.data()), size);
    return decode(data, path.string());
}

} // namespace peko
