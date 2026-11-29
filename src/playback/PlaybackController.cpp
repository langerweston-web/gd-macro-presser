#include "PlaybackController.hpp"

#include "../macro/MacroLoader.hpp"
#include "../macro/PamFormat.hpp"

#include <Geode/loader/Mod.hpp>
#include <Geode/loader/Log.hpp>

#include <cstring>
#include <fstream>
#include <functional>
#include <vector>

using namespace geode::prelude;

namespace peko {
namespace {

void appendDeviceLines(
    SerialPort& serial,
    std::string& accum,
    std::function<void(std::string const&)> onLine
) {
    char buf[128];
    int n = serial.readAvailable(buf, 127, 0);
    if (n > 0) {
        accum.append(buf, n);
    }
    size_t pos;
    while ((pos = accum.find('\n')) != std::string::npos) {
        auto line = accum.substr(0, pos);
        accum.erase(0, pos + 1);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) onLine(line);
    }
}

} // namespace

PlaybackController& PlaybackController::get() {
    static PlaybackController inst;
    return inst;
}

std::filesystem::path PlaybackController::macrosDir() const {
    auto dir = Mod::get()->getSaveDir() / "macros";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir;
}

void PlaybackController::setStatus(std::string s) {
    m_status = std::move(s);
    log::info("[PekoActuator] {}", m_status);
}

void PlaybackController::setError(std::string s) {
    m_error = std::move(s);
    m_state = PlaybackState::Error;
    log::error("[PekoActuator] {}", m_error);
}

bool PlaybackController::jumpOnly() const {
    return Mod::get()->getSettingValue<bool>("jump-only");
}

double PlaybackController::minSpacingMs() const {
    return Mod::get()->getSettingValue<double>("min-press-spacing-ms");
}

double PlaybackController::latencyFrames() const {
    if (!m_hasMacro || m_macro.fps <= 0.0) return 0.0;
    double ms = Mod::get()->getSettingValue<double>("latency-offset-ms");
    return (ms / 1000.0) * m_macro.fps;
}

Macro const* PlaybackController::macro() const {
    return m_hasMacro ? &m_macro : nullptr;
}

ActuatorProtocol::State PlaybackController::protocolState() const {
    switch (m_state) {
        case PlaybackState::Ready: return ActuatorProtocol::State::Ready;
        case PlaybackState::Playing: return ActuatorProtocol::State::Playing;
        case PlaybackState::Finished: return ActuatorProtocol::State::Finished;
        case PlaybackState::Paused: return ActuatorProtocol::State::Paused;
        case PlaybackState::Error: return ActuatorProtocol::State::Error;
        default: return ActuatorProtocol::State::Idle;
    }
}

void PlaybackController::sendMacroName() {
    if (!m_serial.isOpen()) return;
    std::string name = m_hasMacro
        ? std::filesystem::path(m_macro.sourcePath).filename().string()
        : "-";
    if (name.size() > 20) name.resize(20);
    std::string packet;
    packet.push_back(ActuatorProtocol::SetMacroName);
    packet.push_back(static_cast<char>(name.size()));
    packet += name;
    m_serial.writeString(packet);
}

void PlaybackController::sendStatusUpdate(uint64_t frame) {
    if (!m_serial.isOpen()) return;
    auto now = std::chrono::steady_clock::now();
    bool force = (m_state != PlaybackState::Playing);
    if (!force && now - m_lastStatusSent < std::chrono::milliseconds(100)) {
        return;
    }
    m_lastStatusSent = now;
    m_lastFrame = frame;

    uint8_t buf[10];
    buf[0] = static_cast<uint8_t>(ActuatorProtocol::StatusUpdate);
    buf[1] = static_cast<uint8_t>(protocolState());
    uint32_t f = static_cast<uint32_t>(frame);
    uint32_t p = m_pressCount;
    std::memcpy(buf + 2, &f, 4);
    std::memcpy(buf + 6, &p, 4);
    m_serial.writeBytes(buf, sizeof(buf));
}

void PlaybackController::handleDeviceLine(std::string const& line) {
    if (line == "!STOP") {
        m_enabled = false;
        if (m_actuatorDown) sendPress(false);
        m_state = m_hasMacro ? PlaybackState::Ready : PlaybackState::Idle;
        setStatus("Stopped from Arduino menu");
        sendStatusUpdate(m_lastFrame);
    }
    else if (line == "!PAUSE") {
        if (m_enabled && m_hasMacro) {
            if (m_actuatorDown) sendPress(false);
            m_state = PlaybackState::Paused;
            setStatus("Paused from Arduino menu");
            sendStatusUpdate(m_lastFrame);
        }
    }
    else if (line == "!RESUME") {
        if (m_enabled && m_hasMacro && m_state == PlaybackState::Paused) {
            m_state = PlaybackState::Playing;
            setStatus("Resumed from Arduino menu");
            sendStatusUpdate(m_lastFrame);
        }
    }
}

bool PlaybackController::loadMacro(std::filesystem::path const& path) {
    std::lock_guard lock(m_mutex);
    auto parsed = MacroLoader::loadFile(path);
    if (!parsed.ok) {
        setError(parsed.error);
        m_hasMacro = false;
        return false;
    }

    m_macro = std::move(parsed.macro);
    m_hasMacro = true;
    m_tightCount = MacroLoader::findTightSpacings(m_macro, minSpacingMs()).size();
    m_skippedCount = MacroLoader::countUnsupportedEvents(m_macro, jumpOnly());
    m_nextIndex = 0;
    m_baseFrame = 0;
    m_pressCount = 0;
    m_state = PlaybackState::Ready;
    m_error.clear();

    std::string warn;
    if (m_tightCount > 0) {
        warn += fmt::format(" | WARN: {} inputs closer than hardware min spacing", m_tightCount);
    }
    if (m_skippedCount > 0) {
        warn += fmt::format(" | {} events skipped (non-jump / P2)", m_skippedCount);
    }
    if (m_macro.hasPhysicsFixes) {
        warn += " | file had physics/extension data (ignored)";
    }

    setStatus(fmt::format(
        "Loaded {} ({}): {} inputs @ {:.0f} TPS{}",
        std::filesystem::path(m_macro.sourcePath).filename().string(),
        m_macro.formatName,
        m_macro.inputs.size(),
        m_macro.fps,
        warn
    ));
    sendMacroName();
    sendStatusUpdate(0);
    return true;
}

void PlaybackController::clearMacro() {
    std::lock_guard lock(m_mutex);
    m_hasMacro = false;
    m_macro = {};
    m_enabled = false;
    m_state = PlaybackState::Idle;
    m_nextIndex = 0;
    m_pressCount = 0;
    setStatus("No macro loaded");
    sendMacroName();
    sendStatusUpdate(0);
}

void PlaybackController::setPaused(bool paused) {
    std::lock_guard lock(m_mutex);
    if (!m_enabled || !m_hasMacro) return;
    if (paused) {
        if (m_actuatorDown) sendPress(false);
        m_state = PlaybackState::Paused;
        setStatus("Playback paused");
    }
    else if (m_state == PlaybackState::Paused) {
        m_state = PlaybackState::Playing;
        setStatus("Playback resumed");
    }
    sendStatusUpdate(m_lastFrame);
}

void PlaybackController::setEnabled(bool on) {
    bool wantConnect = false;
    {
        std::lock_guard lock(m_mutex);
        m_enabled = on;
        if (on) {
            if (!m_hasMacro) {
                setError("Enable failed: no macro loaded");
                m_enabled = false;
                return;
            }
            wantConnect = Mod::get()->getSettingValue<bool>("auto-connect") && !m_serial.isOpen();
            m_state = PlaybackState::Ready;
            m_nextIndex = 0;
            m_baseFrame = 0;
            m_pressCount = 0;
            setStatus("Playback armed — enter a level");
            sendStatusUpdate(0);
        }
        else {
            if (m_actuatorDown) sendPress(false);
            m_state = m_hasMacro ? PlaybackState::Ready : PlaybackState::Idle;
            setStatus(m_hasMacro ? "Playback off" : "No macro loaded");
            sendStatusUpdate(m_lastFrame);
        }
    }
    if (wantConnect) {
        connectSerial();
    }
}

bool PlaybackController::connectSerial() {
    std::lock_guard lock(m_mutex);
    auto port = Mod::get()->getSettingValue<std::string>("com-port");
    auto baud = static_cast<int>(Mod::get()->getSettingValue<int64_t>("baud-rate"));
    if (port.empty()) {
        auto ports = SerialPort::listPorts();
        if (ports.empty()) {
            setError("No COM ports found");
            return false;
        }
        port = ports.front();
    }
    if (!m_serial.open(port, baud)) {
        setError(m_serial.lastError());
        return false;
    }
    if (!sendHandshakeAndConfig()) {
        return false;
    }
    sendMacroName();
    sendStatusUpdate(m_lastFrame);
    setStatus("Serial connected on " + port);
    return true;
}

void PlaybackController::disconnectSerial() {
    std::lock_guard lock(m_mutex);
    if (m_actuatorDown) sendPress(false);
    m_serial.close();
    setStatus("Serial disconnected");
}

bool PlaybackController::serialConnected() const {
    return m_serial.isOpen();
}

bool PlaybackController::sendHandshakeAndConfig() {
    if (!m_serial.isOpen()) return false;
    if (!m_serial.writeByte(ActuatorProtocol::Handshake)) {
        setError(m_serial.lastError());
        return false;
    }
    auto mode = Mod::get()->getSettingValue<std::string>("actuator-type");
    char modeCmd = (mode == "solenoid") ? ActuatorProtocol::ModeSolenoid : ActuatorProtocol::ModeServo;
    m_serial.writeByte(modeCmd);
    char buf[64]{};
    if (m_serial.readAvailable(buf, 63, 200) <= 0) {
        log::warn("[PekoActuator] No ACK from Arduino (continuing)");
    }
    return true;
}

bool PlaybackController::sendTestPress() {
    if (!m_serial.isOpen()) {
        if (!connectSerial()) return false;
    }
    std::lock_guard lock(m_mutex);
    if (!m_serial.writeByte(ActuatorProtocol::Test)) {
        setError(m_serial.lastError());
        return false;
    }
    ++m_pressCount;
    setStatus("Sent test press (T)");
    sendStatusUpdate(m_lastFrame);
    return true;
}

bool PlaybackController::sendPress(bool down) {
    if (!m_serial.isOpen()) return false;
    char cmd = down ? ActuatorProtocol::Press : ActuatorProtocol::Release;
    if (!m_serial.writeByte(cmd)) {
        setError(m_serial.lastError());
        return false;
    }
    if (down) ++m_pressCount;
    m_actuatorDown = down;
    return true;
}

void PlaybackController::pollDeviceCommands() {
    std::lock_guard lock(m_mutex);
    if (!m_serial.isOpen()) return;
    appendDeviceLines(m_serial, m_rxAccum, [this](std::string const& line) {
        this->handleDeviceLine(line);
    });
}

void PlaybackController::resetPlaybackCursor(uint64_t frame) {
    m_baseFrame = frame;
    m_nextIndex = 0;
    if (!m_hasMacro) return;
    double lead = latencyFrames();
    while (m_nextIndex < m_macro.inputs.size()) {
        auto const& ev = m_macro.inputs[m_nextIndex];
        double due = static_cast<double>(ev.frame) - lead;
        if (due >= static_cast<double>(frame)) break;
        ++m_nextIndex;
    }
    if (m_actuatorDown) sendPress(false);
}

void PlaybackController::onLevelReset() {
    std::lock_guard lock(m_mutex);
    if (!m_enabled || !m_hasMacro) return;
    if (m_state == PlaybackState::Paused) return;
    resetPlaybackCursor(0);
    m_state = PlaybackState::Playing;
    m_pressCount = 0;
    setStatus("Playback reset (level restart)");
    sendStatusUpdate(0);
}

void PlaybackController::onCheckpointLoad(uint64_t checkpointFrame) {
    std::lock_guard lock(m_mutex);
    if (!m_enabled || !m_hasMacro) return;
    if (m_state == PlaybackState::Paused) return;
    resetPlaybackCursor(checkpointFrame);
    m_state = PlaybackState::Playing;
    setStatus(fmt::format("Playback resumed from checkpoint frame {}", checkpointFrame));
    sendStatusUpdate(checkpointFrame);
}

void PlaybackController::dispatchDueEvents(uint64_t frame) {
    if (!m_enabled || !m_hasMacro) return;
    if (m_state == PlaybackState::Paused) {
        sendStatusUpdate(frame);
        return;
    }
    double lead = latencyFrames();
    bool onlyJump = jumpOnly();

    while (m_nextIndex < m_macro.inputs.size()) {
        auto const& ev = m_macro.inputs[m_nextIndex];
        double sendAt = static_cast<double>(ev.frame) - lead;
        if (static_cast<double>(frame) < sendAt) break;
        ++m_nextIndex;
        if (ev.player2) continue;
        if (onlyJump && ev.button != Button::Jump) continue;
        if (ev.button != Button::Jump) continue;
        sendPress(ev.down);
    }

    if (m_nextIndex >= m_macro.inputs.size()) {
        m_state = PlaybackState::Finished;
        setStatus("Macro finished");
    }
    else {
        m_state = PlaybackState::Playing;
    }
    sendStatusUpdate(frame);
}

void PlaybackController::onFrame(uint64_t frame) {
    std::lock_guard lock(m_mutex);
    if (m_serial.isOpen()) {
        appendDeviceLines(m_serial, m_rxAccum, [this](std::string const& line) {
            this->handleDeviceLine(line);
        });
    }
    if (!m_enabled || !m_hasMacro) return;
    dispatchDueEvents(frame);
}

void PlaybackController::startCalibration() {
    if (!m_serial.isOpen()) {
        if (!connectSerial()) return;
    }
    std::lock_guard lock(m_mutex);
    m_calib = CalibState::WaitingForGameInput;
    m_calibSentAt = std::chrono::steady_clock::now();
    if (!m_serial.writeByte(ActuatorProtocol::Test)) {
        m_calib = CalibState::Idle;
        setError(m_serial.lastError());
        return;
    }
    setStatus("Calibration: waiting for in-game jump…");
}

void PlaybackController::onPlayerJump(bool player2, bool down) {
    std::lock_guard lock(m_mutex);
    if (m_calib != CalibState::WaitingForGameInput) return;
    if (player2 || !down) return;
    auto now = std::chrono::steady_clock::now();
    m_measuredLatencyMs = std::chrono::duration<double, std::milli>(now - m_calibSentAt).count();
    m_calib = CalibState::Idle;
    (void)Mod::get()->setSettingValue("latency-offset-ms", m_measuredLatencyMs);
    setStatus(fmt::format(
        "Calibration done: {:.1f} ms (saved to latency offset)",
        m_measuredLatencyMs
    ));
}

bool PlaybackController::uploadPamToDevice(std::filesystem::path const& pamPath) {
    if (!m_serial.isOpen()) {
        if (!connectSerial()) return false;
    }

    std::ifstream in(pamPath, std::ios::binary);
    if (!in) {
        setError("Cannot open PAM for upload");
        return false;
    }
    in.seekg(0, std::ios::end);
    auto size = static_cast<uint32_t>(in.tellg());
    in.seekg(0, std::ios::beg);
    std::vector<uint8_t> data(size);
    in.read(reinterpret_cast<char*>(data.data()), size);

    std::string name = pamPath.filename().string();
    if (name.size() > 20) name.resize(20);

    std::lock_guard lock(m_mutex);
    std::string header;
    header.push_back(ActuatorProtocol::FileBegin);
    header.push_back(static_cast<char>(name.size()));
    header += name;
    uint8_t sz[4];
    std::memcpy(sz, &size, 4);
    header.append(reinterpret_cast<char*>(sz), 4);
    if (!m_serial.writeString(header)) {
        setError(m_serial.lastError());
        return false;
    }

    char ack[64]{};
    int n = m_serial.readAvailable(ack, 63, 800);
    std::string ackStr(ack, n > 0 ? n : 0);
    if (ackStr.find("ACK") == std::string::npos) {
        setError("Arduino did not ACK file upload (is SD inserted?)");
        return false;
    }

    // Chunked write
    size_t off = 0;
    while (off < data.size()) {
        size_t chunk = std::min<size_t>(64, data.size() - off);
        if (!m_serial.writeBytes(data.data() + off, chunk)) {
            setError(m_serial.lastError());
            return false;
        }
        off += chunk;
    }

    char done[64]{};
    n = m_serial.readAvailable(done, 63, 1500);
    std::string doneStr(done, n > 0 ? n : 0);
    if (doneStr.find("OK") == std::string::npos) {
        setError("Upload failed or timed out");
        return false;
    }
    setStatus(fmt::format("Uploaded {} ({} bytes) to SD /macros/", name, size));
    return true;
}

} // namespace peko
