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

InputEvent PamFormat::unpackEvent(uint32_t frame, uint8_t flags, uint8_t channel) {
    InputEvent ev;
    ev.frame = frame;
    ev.down = (flags & 0x01) != 0;
    ev.player2 = (flags & 0x02) != 0;
    switch ((flags >> 2) & 0x03) {
        case 1: ev.button = Button::Left; break;
        case 2: ev.button = Button::Right; break;
        default: ev.button = Button::Jump; break;
    }
    ev.channel = channel;
    return ev;
}

std::vector<uint8_t> PamFormat::encode(Macro const& macro) {
    std::vector<uint8_t> out;
    out.resize(HeaderSize + macro.inputs.size() * EventSize2);
    std::memcpy(out.data(), Magic2, 4);
    float fps = static_cast<float>(macro.fps);
    std::memcpy(out.data() + 4, &fps, 4);
    uint32_t count = static_cast<uint32_t>(macro.inputs.size());
    std::memcpy(out.data() + 8, &count, 4);
    size_t off = HeaderSize;
    for (auto const& ev : macro.inputs) {
        uint32_t frame = static_cast<uint32_t>(ev.frame);
        std::memcpy(out.data() + off, &frame, 4);
        out[off + 4] = packFlags(ev);
        out[off + 5] = ev.channel; // usually 0xFF until mapped
        off += EventSize2;
    }
    return out;
}

ParseResult PamFormat::decode(std::vector<uint8_t> const& data, std::string const& sourceName) {
    ParseResult result;
    result.macro.sourcePath = sourceName;
    if (data.size() < HeaderSize) {
        result.error = "PAM too small";
        return result;
    }

    bool pam2 = std::memcmp(data.data(), Magic2, 4) == 0;
    bool pam1 = std::memcmp(data.data(), Magic1, 4) == 0;
    if (!pam1 && !pam2) {
        result.error = "Bad PAM magic (want PAM1 or PAM2)";
        return result;
    }

    result.macro.formatName = pam2 ? "PAM2" : "PAM1";
    float fps = 240.f;
    uint32_t count = 0;
    std::memcpy(&fps, data.data() + 4, 4);
    std::memcpy(&count, data.data() + 8, 4);
    result.macro.fps = fps;

    size_t evSize = pam2 ? EventSize2 : EventSize1;
    size_t need = HeaderSize + static_cast<size_t>(count) * evSize;
    if (data.size() < need) {
        result.error = "PAM truncated";
        return result;
    }

    result.macro.inputs.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        size_t off = HeaderSize + static_cast<size_t>(i) * evSize;
        uint32_t frame = 0;
        std::memcpy(&frame, data.data() + off, 4);
        uint8_t flags = data[off + 4];
        uint8_t ch = pam2 ? data[off + 5] : ChannelUnresolved;
        result.macro.inputs.push_back(unpackEvent(frame, flags, ch));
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
