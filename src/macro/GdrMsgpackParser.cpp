#include "GdrMsgpackParser.hpp"

#include <cmath>
#include <cstring>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

namespace peko {

/*
 * Minimal MessagePack reader sufficient for GDR1 maps/arrays.
 * Isolated so it can be replaced with rmp_serde / nlohmann::json::from_msgpack
 * without touching playback code.
 */

namespace {

enum class MpType {
    Nil, Bool, Int, Float, Str, Bin, Array, Map, Ext, Unsupported
};

struct MpValue;

struct MpValue {
    MpType type = MpType::Nil;
    bool b = false;
    int64_t i = 0;
    double f = 0.0;
    std::string s;
    std::vector<MpValue> arr;
    std::vector<std::pair<std::string, MpValue>> map;
};

class MpReader {
public:
    explicit MpReader(std::vector<uint8_t> const& data) : m_data(data) {}

    bool done() const { return m_pos >= m_data.size(); }

    bool readValue(MpValue& out) {
        if (done()) return false;
        uint8_t b = m_data[m_pos++];

        // positive fixint
        if (b <= 0x7f) {
            out.type = MpType::Int;
            out.i = b;
            return true;
        }
        // fixmap
        if ((b & 0xf0) == 0x80) {
            return readMap(out, b & 0x0f);
        }
        // fixarray
        if ((b & 0xf0) == 0x90) {
            return readArray(out, b & 0x0f);
        }
        // fixstr
        if ((b & 0xe0) == 0xa0) {
            return readStr(out, b & 0x1f);
        }
        // negative fixint
        if (b >= 0xe0) {
            out.type = MpType::Int;
            out.i = static_cast<int8_t>(b);
            return true;
        }

        switch (b) {
            case 0xc0: out.type = MpType::Nil; return true;
            case 0xc2: out.type = MpType::Bool; out.b = false; return true;
            case 0xc3: out.type = MpType::Bool; out.b = true; return true;
            case 0xcc: {
                uint8_t v = 0;
                if (!readRaw(&v, 1)) return false;
                out.type = MpType::Int; out.i = v; return true;
            }
            case 0xcd: {
                uint16_t v = 0;
                if (!readBE(&v)) return false;
                out.type = MpType::Int; out.i = v; return true;
            }
            case 0xce: {
                uint32_t v = 0;
                if (!readBE(&v)) return false;
                out.type = MpType::Int; out.i = v; return true;
            }
            case 0xcf: {
                uint64_t v = 0;
                if (!readBE(&v)) return false;
                out.type = MpType::Int; out.i = static_cast<int64_t>(v); return true;
            }
            case 0xd0: {
                int8_t v = 0;
                if (!readRaw(&v, 1)) return false;
                out.type = MpType::Int; out.i = v; return true;
            }
            case 0xd1: {
                int16_t v = 0;
                if (!readBE(&v)) return false;
                out.type = MpType::Int; out.i = v; return true;
            }
            case 0xd2: {
                int32_t v = 0;
                if (!readBE(&v)) return false;
                out.type = MpType::Int; out.i = v; return true;
            }
            case 0xd3: {
                int64_t v = 0;
                if (!readBE(&v)) return false;
                out.type = MpType::Int; out.i = v; return true;
            }
            case 0xca: {
                float v = 0;
                uint32_t bits = 0;
                if (!readBE(&bits)) return false;
                std::memcpy(&v, &bits, 4);
                out.type = MpType::Float; out.f = v; return true;
            }
            case 0xcb: {
                double v = 0;
                uint64_t bits = 0;
                if (!readBE(&bits)) return false;
                std::memcpy(&v, &bits, 8);
                out.type = MpType::Float; out.f = v; return true;
            }
            case 0xd9: {
                uint8_t n = 0;
                if (!readRaw(&n, 1)) return false;
                return readStr(out, n);
            }
            case 0xda: {
                uint16_t n = 0;
                if (!readBE(&n)) return false;
                return readStr(out, n);
            }
            case 0xdb: {
                uint32_t n = 0;
                if (!readBE(&n)) return false;
                return readStr(out, n);
            }
            case 0xdc: {
                uint16_t n = 0;
                if (!readBE(&n)) return false;
                return readArray(out, n);
            }
            case 0xdd: {
                uint32_t n = 0;
                if (!readBE(&n)) return false;
                return readArray(out, n);
            }
            case 0xde: {
                uint16_t n = 0;
                if (!readBE(&n)) return false;
                return readMap(out, n);
            }
            case 0xdf: {
                uint32_t n = 0;
                if (!readBE(&n)) return false;
                return readMap(out, n);
            }
            default:
                out.type = MpType::Unsupported;
                return false;
        }
    }

private:
    template <class T>
    bool readRaw(T* dst, size_t n) {
        if (m_pos + n > m_data.size()) return false;
        std::memcpy(dst, m_data.data() + m_pos, n);
        m_pos += n;
        return true;
    }

    template <class T>
    bool readBE(T* out) {
        uint8_t buf[sizeof(T)];
        if (!readRaw(buf, sizeof(T))) return false;
        T v = 0;
        for (size_t i = 0; i < sizeof(T); ++i) {
            v = static_cast<T>((v << 8) | buf[i]);
        }
        *out = v;
        return true;
    }

    bool readStr(MpValue& out, size_t n) {
        if (m_pos + n > m_data.size()) return false;
        out.type = MpType::Str;
        out.s.assign(reinterpret_cast<char const*>(m_data.data() + m_pos), n);
        m_pos += n;
        return true;
    }

    bool readArray(MpValue& out, size_t n) {
        out.type = MpType::Array;
        out.arr.resize(n);
        for (size_t i = 0; i < n; ++i) {
            if (!readValue(out.arr[i])) return false;
        }
        return true;
    }

    bool readMap(MpValue& out, size_t n) {
        out.type = MpType::Map;
        out.map.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            MpValue key, val;
            if (!readValue(key) || !readValue(val)) return false;
            std::string k;
            if (key.type == MpType::Str) k = key.s;
            else if (key.type == MpType::Int) k = std::to_string(key.i);
            else k = "?";
            out.map.emplace_back(std::move(k), std::move(val));
        }
        return true;
    }

    std::vector<uint8_t> const& m_data;
    size_t m_pos = 0;
};

MpValue const* mapGet(MpValue const& m, char const* key) {
    if (m.type != MpType::Map) return nullptr;
    for (auto const& kv : m.map) {
        if (kv.first == key) return &kv.second;
    }
    return nullptr;
}

double asNumber(MpValue const* v, double def = 0.0) {
    if (!v) return def;
    if (v->type == MpType::Int) return static_cast<double>(v->i);
    if (v->type == MpType::Float) return v->f;
    return def;
}

bool asBool(MpValue const* v, bool def = false) {
    if (!v) return def;
    if (v->type == MpType::Bool) return v->b;
    if (v->type == MpType::Int) return v->i != 0;
    return def;
}

std::string asString(MpValue const* v) {
    if (!v) return {};
    if (v->type == MpType::Str) return v->s;
    return {};
}

} // namespace

ParseResult parseGdrMsgpackBytes(std::vector<uint8_t> const& data, std::string const& sourceName) {
    ParseResult result;
    result.macro.sourcePath = sourceName;
    result.macro.formatName = "GDR1 MessagePack";

    // GDR2 also uses .gdr sometimes; detect magic first.
    if (data.size() >= 3 && data[0] == 'G' && data[1] == 'D' && data[2] == 'R') {
        result.error = "File looks like GDR2 (magic GDR); use the GDR2 parser";
        return result;
    }

    MpReader reader(data);
    MpValue root;
    if (!reader.readValue(root) || root.type != MpType::Map) {
        result.error = "Not a MessagePack map (invalid GDR1 .gdr?)";
        return result;
    }

    result.macro.fps = asNumber(mapGet(root, "framerate"), 240.0);
    result.macro.author = asString(mapGet(root, "author"));
    result.macro.description = asString(mapGet(root, "description"));
    result.macro.duration = static_cast<float>(asNumber(mapGet(root, "duration")));
    result.macro.platformer = asBool(mapGet(root, "platformer"));

    double gv = asNumber(mapGet(root, "gameVersion"));
    if (gv > 1000.0) result.macro.gameVersion = static_cast<int>(gv);
    else if (gv > 0.0) result.macro.gameVersion = static_cast<int>(gv * 10000.0 + 0.5);

    auto const* inputs = mapGet(root, "inputs");
    if (!inputs || inputs->type != MpType::Array) {
        result.error = "GDR1 msgpack missing inputs array";
        return result;
    }

    for (auto const& item : inputs->arr) {
        if (item.type != MpType::Map) continue;
        InputEvent ev;
        ev.frame = static_cast<uint64_t>(asNumber(mapGet(item, "frame")));
        int btn = static_cast<int>(asNumber(mapGet(item, "btn"), asNumber(mapGet(item, "button"), 1)));
        if (btn == 2) ev.button = Button::Left;
        else if (btn == 3) ev.button = Button::Right;
        else ev.button = Button::Jump;
        ev.player2 = asBool(mapGet(item, "2p"), asBool(mapGet(item, "player2")));
        ev.down = asBool(mapGet(item, "down"));
        if (mapGet(item, "x") || mapGet(item, "y") || mapGet(item, "xpos")) {
            result.macro.hasPhysicsFixes = true;
        }
        result.macro.inputs.push_back(ev);
    }

    if (result.macro.inputs.empty()) {
        result.error = "GDR1 msgpack has no inputs";
        return result;
    }

    result.ok = true;
    return result;
}

ParseResult parseGdrMsgpack(std::filesystem::path const& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        ParseResult r;
        r.error = "Failed to open .gdr file";
        return r;
    }
    in.seekg(0, std::ios::end);
    auto size = in.tellg();
    in.seekg(0, std::ios::beg);
    std::vector<uint8_t> data(static_cast<size_t>(size));
    in.read(reinterpret_cast<char*>(data.data()), size);
    return parseGdrMsgpackBytes(data, path.string());
}

} // namespace peko
