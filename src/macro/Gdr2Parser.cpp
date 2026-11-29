#include "Gdr2Parser.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>

namespace peko {

namespace {

class ByteReader {
public:
    explicit ByteReader(std::vector<uint8_t> const& data) : m_data(data) {}

    bool empty() const { return m_pos >= m_data.size(); }
    size_t remaining() const { return m_data.size() - m_pos; }

    bool readBytes(void* dst, size_t n) {
        if (remaining() < n) return false;
        std::memcpy(dst, m_data.data() + m_pos, n);
        m_pos += n;
        return true;
    }

    bool readU8(uint8_t& v) { return readBytes(&v, 1); }

    // Binarystream in GDR2 uses varints for most integers / strings.
    bool readVarUint(uint64_t& out) {
        out = 0;
        int shift = 0;
        while (true) {
            uint8_t b = 0;
            if (!readU8(b)) return false;
            out |= static_cast<uint64_t>(b & 0x7f) << shift;
            if ((b & 0x80) == 0) return true;
            shift += 7;
            if (shift > 63) return false;
        }
    }

    bool readVarInt(int64_t& out) {
        uint64_t zig = 0;
        if (!readVarUint(zig)) return false;
        // protobuf-style zigzag
        out = static_cast<int64_t>((zig >> 1) ^ (~(zig & 1) + 1));
        // Actually GDR binarystream may use plain signed — see below.
        return true;
    }

    bool readString(std::string& out) {
        uint64_t len = 0;
        if (!readVarUint(len)) return false;
        if (len > remaining()) return false;
        out.assign(reinterpret_cast<char const*>(m_data.data() + m_pos), static_cast<size_t>(len));
        m_pos += static_cast<size_t>(len);
        return true;
    }

    bool readF32(float& v) {
        uint32_t bits = 0;
        if (!readBytes(&bits, 4)) return false;
        std::memcpy(&v, &bits, 4);
        return true;
    }

    bool readF64(double& v) {
        uint64_t bits = 0;
        if (!readBytes(&bits, 8)) return false;
        std::memcpy(&v, &bits, 8);
        return true;
    }

    bool readBool(bool& v) {
        uint8_t b = 0;
        if (!readU8(b)) return false;
        v = b != 0;
        return true;
    }

    bool skip(size_t n) {
        if (remaining() < n) return false;
        m_pos += n;
        return true;
    }

private:
    std::vector<uint8_t> const& m_data;
    size_t m_pos = 0;
};

/*
 * GDR2 binary_stream encoding (from maxnut headers) uses operator<< for
 * string/int/float/bool. The exact varint scheme matches their binarystream.hpp.
 * We implement a tolerant reader: try common patterns and fail clearly.
 *
 * NOTE: Without vendoring the full binarystream.hpp, some edge-case
 * integer encodings may differ. Prefer .gdr.json when in doubt.
 * Marked partially verified in the README.
 */

bool readGdrString(ByteReader& r, std::string& out) {
    // Many GDR2 writers store length as uint64 varint then raw bytes.
    return r.readString(out);
}

bool readGdrInt(ByteReader& r, int64_t& out) {
    uint64_t v = 0;
    if (!r.readVarUint(v)) return false;
    out = static_cast<int64_t>(v);
    return true;
}

} // namespace

ParseResult parseGdr2Bytes(std::vector<uint8_t> const& data, std::string const& sourceName) {
    ParseResult result;
    result.macro.sourcePath = sourceName;
    result.macro.formatName = "GDR2";

    if (data.size() < 4) {
        result.error = "File too small for GDR2";
        return result;
    }
    if (!(data[0] == 'G' && data[1] == 'D' && data[2] == 'R')) {
        result.error = "Missing GDR magic (not GDR2)";
        return result;
    }

    ByteReader r(data);
    // consume magic
    r.skip(3);

    int64_t version = 0;
    std::string inputTag;
    if (!readGdrInt(r, version) || !readGdrString(r, inputTag)) {
        result.error = "Failed to read GDR2 header";
        return result;
    }

    std::string author, description;
    float duration = 0.f;
    int64_t gameVersion = 0;
    double framerate = 240.0;
    int64_t seed = 0, coins = 0;
    bool ldm = false, platformer = false;
    std::string botName;
    int64_t botVersion = 0;
    int64_t levelId = 0;
    std::string levelName;

    if (!readGdrString(r, author) || !readGdrString(r, description)) {
        result.error = "Failed to read GDR2 author/description";
        return result;
    }
    if (!r.readF32(duration)) {
        result.error = "Failed to read GDR2 duration";
        return result;
    }
    if (!readGdrInt(r, gameVersion) || !r.readF64(framerate)) {
        result.error = "Failed to read GDR2 gameVersion/framerate";
        return result;
    }
    if (!readGdrInt(r, seed) || !readGdrInt(r, coins) || !r.readBool(ldm) || !r.readBool(platformer)) {
        result.error = "Failed to read GDR2 seed/coins/flags";
        return result;
    }
    if (!readGdrString(r, botName) || !readGdrInt(r, botVersion)) {
        result.error = "Failed to read GDR2 bot info";
        return result;
    }
    if (!readGdrInt(r, levelId) || !readGdrString(r, levelName)) {
        result.error = "Failed to read GDR2 level info";
        return result;
    }

    uint64_t extSize = 0;
    if (!r.readVarUint(extSize) || !r.skip(static_cast<size_t>(extSize))) {
        result.error = "Failed to skip GDR2 extension blob";
        return result;
    }

    uint64_t deathCount = 0;
    if (!r.readVarUint(deathCount)) {
        result.error = "Failed to read GDR2 death count";
        return result;
    }
    for (uint64_t i = 0; i < deathCount; ++i) {
        uint64_t delta = 0;
        if (!r.readVarUint(delta)) {
            result.error = "Failed to read GDR2 death delta";
            return result;
        }
    }

    uint64_t inputCount = 0;
    if (!r.readVarUint(inputCount)) {
        result.error = "Failed to read GDR2 input count";
        return result;
    }

    uint64_t p1Inputs = 0;
    if (!r.readVarUint(p1Inputs)) {
        result.error = "Failed to read GDR2 p1 input count";
        return result;
    }

    result.macro.author = author;
    result.macro.description = description;
    result.macro.duration = duration;
    result.macro.gameVersion = static_cast<int>(gameVersion);
    result.macro.fps = framerate;
    result.macro.platformer = platformer;

    uint64_t remainingP1 = p1Inputs;
    uint64_t prevFrame = 0;
    bool hasInputExt = !inputTag.empty();

    while (!r.empty() && result.macro.inputs.size() < inputCount) {
        uint64_t packed = 0;
        if (!r.readVarUint(packed)) {
            result.error = "Failed to read packed GDR2 input";
            return result;
        }

        InputEvent ev;
        if (platformer) {
            // [ ...delta | button(2) | down(1) ]
            ev.down = (packed & 1) != 0;
            ev.button = static_cast<Button>((packed >> 1) & 3);
            if (static_cast<uint8_t>(ev.button) == 0) {
                ev.button = Button::Jump;
            }
            uint64_t delta = packed >> 3;
            ev.frame = delta + prevFrame;
        }
        else {
            // [ ...delta | down(1) ], button defaults to jump
            ev.down = (packed & 1) != 0;
            ev.button = Button::Jump;
            uint64_t delta = packed >> 1;
            ev.frame = delta + prevFrame;
        }
        ev.player2 = (remainingP1 == 0);

        if (hasInputExt) {
            uint64_t inExt = 0;
            if (!r.readVarUint(inExt) || !r.skip(static_cast<size_t>(inExt))) {
                result.error = "Failed to skip GDR2 input extension";
                return result;
            }
            if (inExt > 0) {
                result.macro.hasPhysicsFixes = true;
            }
        }

        result.macro.inputs.push_back(ev);
        prevFrame = ev.frame;

        if (remainingP1 > 0) {
            --remainingP1;
            if (remainingP1 == 0) {
                prevFrame = 0;
            }
        }
    }

    // Interleave was already sequential p1 then p2; sort by frame.
    std::stable_sort(
        result.macro.inputs.begin(),
        result.macro.inputs.end(),
        [](InputEvent const& a, InputEvent const& b) { return a.frame < b.frame; }
    );

    if (result.macro.inputs.empty()) {
        result.error = "GDR2 contained no inputs";
        return result;
    }

    result.ok = true;
    return result;
}

ParseResult parseGdr2(std::filesystem::path const& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        ParseResult r;
        r.error = "Failed to open GDR2 file";
        return r;
    }
    in.seekg(0, std::ios::end);
    auto size = in.tellg();
    in.seekg(0, std::ios::beg);
    std::vector<uint8_t> data(static_cast<size_t>(size));
    in.read(reinterpret_cast<char*>(data.data()), size);
    return parseGdr2Bytes(data, path.string());
}

} // namespace peko
