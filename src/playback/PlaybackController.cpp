#include "PlaybackController.hpp"

#include "../macro/MacroLoader.hpp"
#include "../macro/PamFormat.hpp"

#include <Geode/loader/Mod.hpp>
#include <Geode/loader/Log.hpp>

#include <asp/fs.hpp>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <functional>
#include <vector>

using namespace geode::prelude;

namespace peko {
namespace {

void appendDeviceLines(DeviceTransport& serial, std::string& accum, std::function<void(std::string const&)> onLine) {
    char buf[128];
    int n = serial.readAvailable(buf, 127, 0);
    if (n > 0) accum.append(buf, n);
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

std::string PlaybackController::AccuracyReport::summary() const {
    if (total == 0) return "Accuracy: no presses logged";
    return fmt::format(
        "Accuracy: {}/{} exact ({:.0f}%), ±1: {} ({:.0f}%), ±2: {}, mean |err| {:.2f} frames",
        exact, total, 100.0 * exact / total,
        within1, 100.0 * within1 / total,
        within2, meanAbsErr
    );
}

bool PlaybackController::accuracyLogEnabled() const {
    return Mod::get()->getSettingValue<bool>("frame-accuracy-log");
}

bool PlaybackController::syncClock() {
    configureWirelessFromSettings();
    if (!m_udp.ensureOpen()) return false;
    bool ok = m_udp.timeSync(250);
    if (ok) {
        m_lastTimeSync = std::chrono::steady_clock::now();
        setStatus(fmt::format(
            "Clock sync OK — RTT {:.2f} ms, offset {:.2f} ms",
            m_udp.clockRttUs() / 1000.0, m_udp.clockOffsetUs() / 1000.0
        ));
    }
    return ok;
}

asp::fs::Path PlaybackController::macrosDir() const {
    auto dir = Mod::get()->getSaveDir() / "macros";
    (void)asp::fs::createDirAll(dir);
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

void PlaybackController::reloadMapFromSettings() {
    auto preset = Mod::get()->getSettingValue<std::string>("map-preset");
    m_map = (preset == "twoplayer") ? ChannelMap::twoPlayer() : ChannelMap::platformer();
}

void PlaybackController::reloadPracticeFromSettings() {
    auto startPct = Mod::get()->getSettingValue<int64_t>("prac-start-pct");
    auto endPct = Mod::get()->getSettingValue<int64_t>("prac-end-pct");
    if (endPct < 1) endPct = 100;
    if (startPct < 0) startPct = 0;
    if (startPct >= endPct) startPct = endPct > 1 ? endPct - 1 : 0;
    m_pracStartFrame = 0;
    m_pracEndFrame = UINT64_MAX;
    if (m_hasMacro && m_macroMaxFrame > 0) {
        m_pracStartFrame = static_cast<uint64_t>((startPct / 100.0) * m_macroMaxFrame);
        if (endPct >= 100) m_pracEndFrame = UINT64_MAX;
        else m_pracEndFrame = static_cast<uint64_t>((endPct / 100.0) * m_macroMaxFrame);
    }
}

double PlaybackController::slowMo() const {
    return Mod::get()->getSettingValue<double>("slow-mo");
}

double PlaybackController::minSpacingMs() const {
    return Mod::get()->getSettingValue<double>("min-press-spacing-ms");
}

bool PlaybackController::eventInPracticeWindow(InputEvent const& ev) const {
    if (ev.frame < m_pracStartFrame) return false;
    if (m_pracEndFrame != UINT64_MAX && ev.frame > m_pracEndFrame) return false;
    return true;
}

bool PlaybackController::opticalFlashActive() const {
    return std::chrono::steady_clock::now() < m_opticalFlashUntil;
}

double PlaybackController::latencyMsForChannel(uint8_t ch) const {
    switch (ch) {
        case 0: return Mod::get()->getSettingValue<double>("latency-ch0-ms");
        case 1: return Mod::get()->getSettingValue<double>("latency-ch1-ms");
        default: return Mod::get()->getSettingValue<double>("latency-ch2-ms");
    }
}

double PlaybackController::latencyFramesFor(InputEvent const& ev) const {
    if (!m_hasMacro || m_macro.fps <= 0.0) return 0.0;
    uint8_t ch = ev.channel;
    if (ch > 2) ch = m_map.channelFor(ev.button, ev.player2);
    if (ch > 2) ch = 0;
    double fpsEff = m_macro.fps * slowMo();
    if (fpsEff < 1.0) fpsEff = 1.0;
    return (latencyMsForChannel(ch) / 1000.0) * fpsEff;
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
    if (!m_dev.serialOpen()) return;
    std::string name = m_hasMacro
        ? std::string(asp::fs::Path(m_macro.sourcePath).filename().value_or(m_macro.sourcePath))
        : "-";
    if (name.size() > 20) name.resize(20);
    std::string packet;
    packet.push_back(ActuatorProtocol::SetMacroName);
    packet.push_back(static_cast<char>(name.size()));
    packet += name;
    m_dev.writeString(packet);
}

void PlaybackController::sendMappingToDevice() {
    if (!m_dev.serialOpen()) return;
    auto preset = Mod::get()->getSettingValue<std::string>("map-preset");
    uint8_t p = (preset == "twoplayer") ? 1 : 0;
    uint8_t buf[2] = { static_cast<uint8_t>(ActuatorProtocol::SetPreset), p };
    m_dev.writeBytes(buf, 2);

    for (uint8_t ch = 0; ch < 3; ++ch) {
        double ms = latencyMsForChannel(ch);
        uint16_t v = static_cast<uint16_t>(ms + 0.5);
        uint8_t lb[4] = {
            static_cast<uint8_t>(ActuatorProtocol::SetChannelLatency),
            ch,
            static_cast<uint8_t>(v & 0xff),
            static_cast<uint8_t>((v >> 8) & 0xff)
        };
        m_dev.writeBytes(lb, 4);
    }
    sendPracticeToDevice();
    sendOpticalToDevice();
}

void PlaybackController::sendPracticeToDevice() {
    if (!m_dev.serialOpen()) return;
    auto startPct = static_cast<uint8_t>(Mod::get()->getSettingValue<int64_t>("prac-start-pct"));
    auto endPct = static_cast<uint8_t>(Mod::get()->getSettingValue<int64_t>("prac-end-pct"));
    auto slow = Mod::get()->getSettingValue<double>("slow-mo");
    uint8_t slowByte = static_cast<uint8_t>(std::max(10.0, std::min(200.0, slow * 100.0)) + 0.5);
    uint8_t pkt[4] = {
        static_cast<uint8_t>(ActuatorProtocol::SetPractice),
        startPct,
        endPct ? endPct : static_cast<uint8_t>(100),
        slowByte
    };
    m_dev.writeBytes(pkt, 4);
}

void PlaybackController::sendOpticalToDevice() {
    if (!m_dev.serialOpen()) return;
    bool en = Mod::get()->getSettingValue<bool>("optical-sync");
    auto thr = static_cast<uint16_t>(Mod::get()->getSettingValue<int64_t>("optical-threshold"));
    uint8_t pkt[4] = {
        static_cast<uint8_t>(ActuatorProtocol::SetOptical),
        static_cast<uint8_t>(en ? 1 : 0),
        static_cast<uint8_t>(thr & 0xff),
        static_cast<uint8_t>((thr >> 8) & 0xff)
    };
    m_dev.writeBytes(pkt, 4);
}

void PlaybackController::armOpticalSync() {
    if (!m_dev.serialOpen()) return;
    if (!Mod::get()->getSettingValue<bool>("optical-sync")) return;
    m_dev.writeByte(ActuatorProtocol::ArmOptical);
    m_opticalFlashUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(350);
}

void PlaybackController::sendStatusUpdate(uint64_t frame) {
    if (!m_dev.serialOpen()) return;
    auto now = std::chrono::steady_clock::now();
    bool force = (m_state != PlaybackState::Playing);
    if (!force && now - m_lastStatusSent < std::chrono::milliseconds(100)) return;
    m_lastStatusSent = now;
    m_lastFrame = frame;
    uint8_t buf[10];
    buf[0] = static_cast<uint8_t>(ActuatorProtocol::StatusUpdate);
    buf[1] = static_cast<uint8_t>(protocolState());
    uint32_t f = static_cast<uint32_t>(frame);
    uint32_t p = m_pressCount;
    std::memcpy(buf + 2, &f, 4);
    std::memcpy(buf + 6, &p, 4);
    m_dev.writeBytes(buf, sizeof(buf));
}

void PlaybackController::handleDeviceLine(std::string const& line) {
    if (line == "!STOP") {
        m_enabled = false;
        for (uint8_t ch = 0; ch < 3; ++ch) if (m_actuatorDown[ch]) sendPress(ch, false);
        m_state = m_hasMacro ? PlaybackState::Ready : PlaybackState::Idle;
        setStatus("Stopped from Arduino menu");
        sendStatusUpdate(m_lastFrame);
    }
    else if (line == "!PAUSE") {
        if (m_enabled && m_hasMacro) {
            for (uint8_t ch = 0; ch < 3; ++ch) if (m_actuatorDown[ch]) sendPress(ch, false);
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

bool PlaybackController::loadMacro(asp::fs::Path const& path) {
    std::lock_guard lock(m_mutex);
    auto parsed = MacroLoader::loadFile(path);
    if (!parsed.ok) {
        setError(parsed.error);
        m_hasMacro = false;
        return false;
    }
    reloadMapFromSettings();
    m_macro = std::move(parsed.macro);
    m_map.applyTo(m_macro);
    m_hasMacro = true;
    m_macroMaxFrame = 0;
    for (auto const& ev : m_macro.inputs) {
        if (ev.frame > m_macroMaxFrame) m_macroMaxFrame = ev.frame;
    }
    reloadPracticeFromSettings();
    m_tightCount = MacroLoader::findTightSpacings(m_macro, minSpacingMs()).size();
    m_skippedCount = 0;
    for (auto const& ev : m_macro.inputs) {
        if (ev.channel > 2) ++m_skippedCount;
    }
    m_nextIndex = 0;
    m_pressCount = 0;
    m_state = PlaybackState::Ready;
    m_error.clear();

    std::string warn;
    if (m_tightCount > 0) warn += fmt::format(" | WARN: {} tight spacings", m_tightCount);
    if (m_skippedCount > 0) warn += fmt::format(" | {} unmapped events skipped", m_skippedCount);

    setStatus(fmt::format(
        "Loaded {} ({}): {} inputs @ {:.0f} TPS | {}{}",
        std::string(asp::fs::Path(m_macro.sourcePath).filename().value_or(m_macro.sourcePath)),
        m_macro.formatName,
        m_macro.inputs.size(),
        m_macro.fps,
        m_map.describe(),
        warn
    ));
    sendMacroName();
    sendMappingToDevice();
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
        for (uint8_t ch = 0; ch < 3; ++ch) if (m_actuatorDown[ch]) sendPress(ch, false);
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
        reloadMapFromSettings();
        if (m_hasMacro) m_map.applyTo(m_macro);
        m_enabled = on;
        if (on) {
            if (!m_hasMacro) {
                setError("Enable failed: no macro loaded");
                m_enabled = false;
                return;
            }
            wantConnect = Mod::get()->getSettingValue<bool>("auto-connect") && !m_dev.serialOpen();
            m_state = PlaybackState::Ready;
            m_nextIndex = 0;
            m_pressCount = 0;
            setStatus("Playback armed — enter a level");
            sendMappingToDevice();
            sendStatusUpdate(0);
        }
        else {
            for (uint8_t ch = 0; ch < 3; ++ch) if (m_actuatorDown[ch]) sendPress(ch, false);
            m_state = m_hasMacro ? PlaybackState::Ready : PlaybackState::Idle;
            setStatus(m_hasMacro ? "Playback off" : "No macro loaded");
            sendStatusUpdate(m_lastFrame);
        }
    }
    if (wantConnect) connectSerial();
}

void PlaybackController::configureTransportFromSettings() {
    m_dev.setWifiEnabled(Mod::get()->getSettingValue<bool>("wifi-control"));
    m_dev.setWifiHost(Mod::get()->getSettingValue<std::string>("wifi-host"));
}

void PlaybackController::configureWirelessFromSettings() {
    auto host = Mod::get()->getSettingValue<std::string>("sync-host");
    auto port = static_cast<uint16_t>(Mod::get()->getSettingValue<int64_t>("sync-port"));
    m_udp.configure(host, port);
}

bool PlaybackController::autoStartEnabled() const {
    return Mod::get()->getSettingValue<bool>("auto-start");
}

bool PlaybackController::wirelessSyncEnabled() const {
    return Mod::get()->getSettingValue<bool>("wireless-sync");
}

int16_t PlaybackController::wirelessLatencyCompMs() const {
    return static_cast<int16_t>(Mod::get()->getSettingValue<double>("wireless-latency-ms"));
}

void PlaybackController::sendWirelessStart(uint32_t startFrame, uint8_t startPct, bool practiceCheckpoint) {
    if (!wirelessSyncEnabled()) return;
    configureWirelessFromSettings();
    // Refresh NTP offset before START when stale
    auto now = std::chrono::steady_clock::now();
    if (!m_udp.clockSynced() || now - m_lastTimeSync > std::chrono::seconds(10)) {
        m_udp.timeSync(200);
        m_lastTimeSync = now;
    }
    ++m_attemptNumber;
    if (accuracyLogEnabled()) {
        m_accuracyAcc = {};
        m_accuracy = {};
    }
    m_udp.sendStart(
        m_attemptNumber,
        static_cast<uint32_t>(m_levelId),
        startFrame,
        startPct,
        wirelessLatencyCompMs(),
        practiceCheckpoint
    );
}

void PlaybackController::sendWirelessStop(bool hard) {
    if (!wirelessSyncEnabled()) return;
    configureWirelessFromSettings();
    m_udp.sendStop(hard);
}

void PlaybackController::sendWirelessResume() {
    if (!wirelessSyncEnabled()) return;
    configureWirelessFromSettings();
    m_udp.sendResume();
}

bool PlaybackController::wirelessConnected() const {
    return m_udp.connected();
}

double PlaybackController::wirelessLatencyMs() const {
    return m_udp.lastLatencyMs();
}

std::string PlaybackController::wirelessStatusLine() const {
    if (!wirelessSyncEnabled()) return "UDP: off";
    return m_udp.statusLine();
}

void PlaybackController::pollWireless() {
    if (!wirelessSyncEnabled()) return;
    auto now = std::chrono::steady_clock::now();
    if (now - m_lastWirelessPoll < std::chrono::milliseconds(200)) return;
    m_lastWirelessPoll = now;
    m_udp.poll(0);
    static auto lastPing = std::chrono::steady_clock::time_point{};
    if (now - lastPing > std::chrono::seconds(2)) {
        lastPing = now;
        m_udp.ping();
    }
    if (Mod::get()->getSettingValue<bool>("clock-sync")
        && (now - m_lastTimeSync > std::chrono::seconds(15))) {
        m_udp.timeSync(150);
        m_lastTimeSync = now;
    }
}

bool PlaybackController::discoverWireless() {
    configureWirelessFromSettings();
    return m_udp.discover(800);
}

bool PlaybackController::connectSerial() {
    std::lock_guard lock(m_mutex);
    configureTransportFromSettings();
    auto port = Mod::get()->getSettingValue<std::string>("com-port");
    auto baud = static_cast<int>(Mod::get()->getSettingValue<int64_t>("baud-rate"));
    if (port.empty()) {
        auto ports = SerialPort::listPorts();
        if (ports.empty()) {
            if (m_dev.wifiEnabled()) {
                setStatus("No COM port — Wi-Fi control only");
                return true;
            }
            setError("No COM ports found");
            return false;
        }
        port = ports.front();
    }
    if (!m_dev.connectSerial(port, baud)) {
        if (m_dev.wifiEnabled()) {
            setStatus("Serial failed; using Wi-Fi " + m_dev.wifiHost());
            return true;
        }
        setError(m_dev.lastError());
        return false;
    }
    if (!sendHandshakeAndConfig()) return false;
    sendMacroName();
    sendMappingToDevice();
    sendStatusUpdate(m_lastFrame);
    setStatus("Serial connected on " + port + (m_dev.wifiEnabled() ? " (+Wi-Fi)" : ""));
    return true;
}

void PlaybackController::disconnectSerial() {
    std::lock_guard lock(m_mutex);
    for (uint8_t ch = 0; ch < 3; ++ch) if (m_actuatorDown[ch]) sendPress(ch, false);
    m_dev.disconnectSerial();
    setStatus("Serial disconnected");
}

bool PlaybackController::serialConnected() const {
    return m_dev.serialOpen() || m_dev.wifiEnabled();
}

bool PlaybackController::sendHandshakeAndConfig() {
    if (!m_dev.serialOpen()) return m_dev.wifiEnabled();
    if (!m_dev.writeByte(ActuatorProtocol::Handshake)) {
        setError(m_dev.lastError());
        return false;
    }
    m_dev.writeByte(ActuatorProtocol::ModeSolenoid);
    char buf[64]{};
    int n = m_dev.readAvailable(buf, 63, 300);
    std::string ack(buf, n > 0 ? n : 0);
    if (ack.find("ACK") == std::string::npos) {
        log::warn("[PekoActuator] No ACK/ACK3 from device (continuing)");
    }
    return true;
}

int PlaybackController::fixedBufferMs() const {
    auto v = static_cast<int>(Mod::get()->getSettingValue<int64_t>("fixed-buffer-ms"));
    if (v < 0) return 0;
    if (v > 50) return 50;
    return v;
}

bool PlaybackController::useSchedBuffer() const {
    return fixedBufferMs() > 0 && wirelessSyncEnabled() && m_udp.clockSynced();
}

bool PlaybackController::sendSchedPress(uint8_t channel, bool down, uint32_t frame, uint32_t targetDeviceUs32) {
    if (channel > 2) return false;
    bool ok = false;
    if (wirelessSyncEnabled()) {
        ok = m_udp.sendSchedPress(frame, channel, down, targetDeviceUs32) || ok;
    }
    if (m_dev.serialOpen()) {
        uint8_t pkt[10] = {
            static_cast<uint8_t>(ActuatorProtocol::SchedPress),
            static_cast<uint8_t>((channel & 0x07) | (down ? 0x80 : 0)),
            static_cast<uint8_t>(targetDeviceUs32 & 0xFF),
            static_cast<uint8_t>((targetDeviceUs32 >> 8) & 0xFF),
            static_cast<uint8_t>((targetDeviceUs32 >> 16) & 0xFF),
            static_cast<uint8_t>((targetDeviceUs32 >> 24) & 0xFF),
            static_cast<uint8_t>(frame & 0xFF),
            static_cast<uint8_t>((frame >> 8) & 0xFF),
            static_cast<uint8_t>((frame >> 16) & 0xFF),
            static_cast<uint8_t>((frame >> 24) & 0xFF),
        };
        ok = m_dev.writeBytes(pkt, 10) || ok;
    }
    if (!ok) return false;
    if (down) ++m_pressCount;
    m_actuatorDown[channel] = down;
    return true;
}

bool PlaybackController::sendPress(uint8_t channel, bool down) {
    if (channel > 2) return false;
    bool ok = false;
    if (m_dev.serialOpen()) {
        uint8_t pkt[2] = {
            static_cast<uint8_t>(down ? ActuatorProtocol::Press : ActuatorProtocol::Release),
            channel
        };
        ok = m_dev.writeBytes(pkt, 2);
        if (!ok) setError(m_dev.lastError());
    }
    if (m_dev.wifiEnabled()) {
        ok = m_dev.wifiPress(channel, down) || ok;
    }
    if (!ok && !m_dev.serialOpen() && !m_dev.wifiEnabled()) return false;
    if (down) ++m_pressCount;
    m_actuatorDown[channel] = down;
    return true;
}

bool PlaybackController::sendTestPress() {
    if (!m_dev.serialOpen() && !connectSerial()) return false;
    std::lock_guard lock(m_mutex);
    auto ch = static_cast<uint8_t>(Mod::get()->getSettingValue<int64_t>("calib-channel"));
    if (ch > 2) ch = 0;
    uint8_t pkt[2] = { static_cast<uint8_t>(ActuatorProtocol::Test), ch };
    if (!m_dev.writeBytes(pkt, 2)) { setError(m_dev.lastError()); return false; }
    ++m_pressCount;
    setStatus(fmt::format("Test press CH{}", ch));
    sendStatusUpdate(m_lastFrame);
    return true;
}

void PlaybackController::pollDeviceCommands() {
    std::lock_guard lock(m_mutex);
    if (!m_dev.serialOpen()) return;
    appendDeviceLines(m_dev, m_rxAccum, [this](std::string const& line) { this->handleDeviceLine(line); });
}

void PlaybackController::resetPlaybackCursor(uint64_t frame) {
    m_nextIndex = 0;
    if (!m_hasMacro) return;
    while (m_nextIndex < m_macro.inputs.size()) {
        auto const& ev = m_macro.inputs[m_nextIndex];
        double due = static_cast<double>(ev.frame) - latencyFramesFor(ev);
        if (due >= static_cast<double>(frame)) break;
        ++m_nextIndex;
    }
    for (uint8_t ch = 0; ch < 3; ++ch) if (m_actuatorDown[ch]) sendPress(ch, false);
}

void PlaybackController::onLevelReset() {
    bool doAuto = autoStartEnabled();
    uint32_t startFrame = 0;
    uint8_t startPct = static_cast<uint8_t>(Mod::get()->getSettingValue<int64_t>("prac-start-pct"));
    bool didLocal = false;
    {
        std::lock_guard lock(m_mutex);
        bool skipLocal = !doAuto && (!m_enabled || !m_hasMacro || m_state == PlaybackState::Paused);
        if (!skipLocal && m_hasMacro) {
            reloadPracticeFromSettings();
            resetPlaybackCursor(m_pracStartFrame);
            m_state = PlaybackState::Playing;
            m_enabled = true;
            m_pressCount = 0;
            m_lastReportedPercent = 0;
            startFrame = static_cast<uint32_t>(m_pracStartFrame);
            if (Mod::get()->getSettingValue<bool>("optical-sync")) {
                m_dev.writeByte(ActuatorProtocol::ArmOptical);
                m_opticalFlashUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(350);
            }
            m_dev.writeByte(ActuatorProtocol::StartArm);
            setStatus("Playback reset (attempt restart)");
            sendStatusUpdate(m_pracStartFrame);
            didLocal = true;
        }
    }
    if (didLocal && doAuto && m_dev.wifiEnabled()) m_dev.wifiStart();
    // Always fire wireless START on every respawn when enabled (SD standalone sync)
    sendWirelessStart(startFrame, startPct, false);
}

void PlaybackController::onCheckpointLoad(uint64_t checkpointFrame) {
    uint8_t pct = 0;
    {
        std::lock_guard lock(m_mutex);
        if (m_enabled && m_hasMacro && m_state != PlaybackState::Paused) {
            resetPlaybackCursor(checkpointFrame);
            m_state = PlaybackState::Playing;
            if (m_macroMaxFrame > 0) {
                pct = static_cast<uint8_t>(std::min<uint64_t>(
                    100, (checkpointFrame * 100) / m_macroMaxFrame
                ));
            }
            setStatus(fmt::format("Checkpoint frame {}", checkpointFrame));
            sendStatusUpdate(checkpointFrame);
        }
        else if (m_macroMaxFrame > 0) {
            pct = static_cast<uint8_t>(std::min<uint64_t>(
                100, (checkpointFrame * 100) / m_macroMaxFrame
            ));
        }
    }
    sendWirelessStart(static_cast<uint32_t>(checkpointFrame), pct, true);
}

void PlaybackController::dispatchDueEvents(uint64_t frame) {
    if (!m_enabled || !m_hasMacro) return;
    if (m_state == PlaybackState::Paused) { sendStatusUpdate(frame); return; }

    m_accuracyFrame = frame;
    // Scale wall-clock vs frames with slow-mo by stretching send times relative to practice start
    double sm = slowMo();
    if (sm < 0.1) sm = 0.1;

    double fpsEff = m_macro.fps > 1.0 ? m_macro.fps : 240.0;
    fpsEff *= sm;
    if (fpsEff < 1.0) fpsEff = 1.0;
    int bufMs = fixedBufferMs();
    bool sched = useSchedBuffer();
    double bufferFrames = (static_cast<double>(bufMs) / 1000.0) * fpsEff;

    while (m_nextIndex < m_macro.inputs.size()) {
        auto const& ev = m_macro.inputs[m_nextIndex];
        if (!eventInPracticeWindow(ev)) {
            ++m_nextIndex;
            continue;
        }
        // Ideal physical press frame under slow-mo (device applies lead on SchedPress)
        double relative = static_cast<double>(ev.frame - m_pracStartFrame) / sm;
        double dueIdeal = static_cast<double>(m_pracStartFrame) + relative;
        double leadFrames = latencyFramesFor(ev);
        // Send early by lead (+ buffer when SchedPress) so the packet arrives before fire time
        double sendAt = dueIdeal - leadFrames - (sched ? bufferFrames : 0.0);
        if (static_cast<double>(frame) < sendAt) break;
        ++m_nextIndex;

        uint8_t ch = ev.channel;
        if (ch > 2) ch = m_map.channelFor(ev.button, ev.player2);
        if (ch > 2) continue;

        if (accuracyLogEnabled() && ev.down) {
            double err = static_cast<double>(frame) - static_cast<double>(ev.frame);
            double absErr = err < 0 ? -err : err;
            m_accuracyAcc.total++;
            m_accuracyAcc.meanAbsErr += absErr;
            if (absErr < 0.5) m_accuracyAcc.exact++;
            if (absErr <= 1.0) m_accuracyAcc.within1++;
            if (absErr <= 2.0) m_accuracyAcc.within2++;
        }

        if (sched) {
            double framesUntil = dueIdeal - static_cast<double>(frame);
            double usUntil = framesUntil * 1e6 / fpsEff;
            if (usUntil < 0) usUntil = 0;
            uint32_t clientNow = UdpSyncClient::nowUs32();
            uint32_t targetClient = clientNow + static_cast<uint32_t>(usUntil);
            int64_t targetDev = static_cast<int64_t>(targetClient)
                + static_cast<int64_t>(m_udp.clockOffsetUs());
            uint32_t targetUs32 = static_cast<uint32_t>(targetDev);
            if (!sendSchedPress(ch, ev.down, static_cast<uint32_t>(ev.frame), targetUs32)) {
                sendPress(ch, ev.down);
            }
        }
        else {
            sendPress(ch, ev.down);
        }
    }

    // Periodic frame beacon for device drift correction
    if (wirelessSyncEnabled() && Mod::get()->getSettingValue<bool>("frame-beacons")) {
        auto now = std::chrono::steady_clock::now();
        if (now - m_lastBeacon > std::chrono::milliseconds(50)) {
            m_lastBeacon = now;
            m_udp.sendFrameBeacon(static_cast<uint32_t>(frame));
        }
    }

    if (m_nextIndex >= m_macro.inputs.size()
        || (m_pracEndFrame != UINT64_MAX && frame > m_pracEndFrame)) {
        m_state = PlaybackState::Finished;
        if (accuracyLogEnabled() && m_accuracyAcc.total > 0) {
            m_accuracy = m_accuracyAcc;
            m_accuracy.meanAbsErr /= static_cast<double>(m_accuracy.total);
            setStatus(m_accuracy.summary());
            log::info("[PekoActuator] {}", m_accuracy.summary());
        }
        else {
            setStatus("Macro finished (practice window)");
        }
    }
    else {
        m_state = PlaybackState::Playing;
    }
    sendStatusUpdate(frame);
}

void PlaybackController::onFrame(uint64_t frame) {
    std::lock_guard lock(m_mutex);
    pollWireless();
    if (m_dev.serialOpen()) {
        appendDeviceLines(m_dev, m_rxAccum, [this](std::string const& line) { this->handleDeviceLine(line); });
    }
    if (!m_enabled || !m_hasMacro) return;
    dispatchDueEvents(frame);
    // Approximate level percent from macro frame span for device stats
    if (m_macroMaxFrame > 0 && m_dev.serialOpen()) {
        uint8_t pct = static_cast<uint8_t>(std::min<uint64_t>(100, (frame * 100) / m_macroMaxFrame));
        if (pct != m_lastReportedPercent) {
            auto now = std::chrono::steady_clock::now();
            if (now - m_lastProgressSent >= std::chrono::milliseconds(250) || pct >= 100) {
                m_lastProgressSent = now;
                m_lastReportedPercent = pct;
                uint8_t pkt[2] = { static_cast<uint8_t>(ActuatorProtocol::ProgressReport), pct };
                m_dev.writeBytes(pkt, 2);
            }
        }
    }
}

void PlaybackController::startCalibration() {
    if (!m_dev.serialOpen() && !connectSerial()) return;
    std::lock_guard lock(m_mutex);
    m_calibChannel = static_cast<uint8_t>(Mod::get()->getSettingValue<int64_t>("calib-channel"));
    if (m_calibChannel > 2) m_calibChannel = 2;
    m_calib = CalibState::WaitingForGameInput;
    m_calibSentAt = std::chrono::steady_clock::now();
    uint8_t pkt[2] = { static_cast<uint8_t>(ActuatorProtocol::Test), m_calibChannel };
    if (!m_dev.writeBytes(pkt, 2)) {
        m_calib = CalibState::Idle;
        setError(m_dev.lastError());
        return;
    }
    setStatus(fmt::format("Calibration CH{}: waiting for in-game jump…", m_calibChannel));
}

void PlaybackController::onPlayerJump(bool player2, bool down) {
    std::lock_guard lock(m_mutex);
    // Echo GD-registered input to device for hardware auto-calib / accuracy
    if (wirelessSyncEnabled() && Mod::get()->getSettingValue<bool>("input-echo")) {
        uint8_t ch = m_map.channelFor(Button::Jump, player2);
        if (ch <= 2) {
            m_udp.sendInputEcho(static_cast<uint32_t>(m_accuracyFrame), ch, down);
        }
    }
    if (m_calib != CalibState::WaitingForGameInput || !down) return;
    auto now = std::chrono::steady_clock::now();
    m_measuredLatencyMs = std::chrono::duration<double, std::milli>(now - m_calibSentAt).count();
    m_calib = CalibState::Idle;
    char const* key = "latency-ch2-ms";
    if (m_calibChannel == 0) key = "latency-ch0-ms";
    else if (m_calibChannel == 1) key = "latency-ch1-ms";
    (void)Mod::get()->setSettingValue(key, m_measuredLatencyMs);
    uint16_t v = static_cast<uint16_t>(m_measuredLatencyMs + 0.5);
    uint8_t lb[4] = {
        static_cast<uint8_t>(ActuatorProtocol::SetChannelLatency),
        m_calibChannel,
        static_cast<uint8_t>(v & 0xff),
        static_cast<uint8_t>((v >> 8) & 0xff)
    };
    m_dev.writeBytes(lb, 4);
    setStatus(fmt::format("Calib CH{}: {:.1f} ms saved", m_calibChannel, m_measuredLatencyMs));
}

void PlaybackController::onProgressPercent(uint8_t percent) {
    std::lock_guard lock(m_mutex);
    if (!m_dev.serialOpen()) return;
    if (percent == m_lastReportedPercent) return;
    auto now = std::chrono::steady_clock::now();
    if (now - m_lastProgressSent < std::chrono::milliseconds(200) && percent < 100) return;
    m_lastProgressSent = now;
    m_lastReportedPercent = percent;
    uint8_t pkt[2] = { static_cast<uint8_t>(ActuatorProtocol::ProgressReport), percent };
    m_dev.writeBytes(pkt, 2);
}

bool PlaybackController::uploadPamToDevice(asp::fs::Path const& pamPath) {
    configureTransportFromSettings();
    if (!m_dev.serialOpen() && !m_dev.wifiEnabled()) {
        if (!connectSerial()) return false;
    }
    auto fileData = asp::fs::read(pamPath);
    if (!fileData) { setError("Cannot open PAM for upload"); return false; }
    auto data = std::move(fileData).unwrap();
    auto size = static_cast<uint32_t>(data.size());
    std::string name = std::string(pamPath.filename().value_or(pamPath.string()));
    if (name.size() > 20) name.resize(20);

    std::lock_guard lock(m_mutex);
    bool ok = false;
    if (m_dev.serialOpen()) {
        std::string header;
        header.push_back(ActuatorProtocol::FileBegin);
        header.push_back(static_cast<char>(name.size()));
        header += name;
        uint8_t sz[4];
        std::memcpy(sz, &size, 4);
        header.append(reinterpret_cast<char*>(sz), 4);
        if (m_dev.writeString(header)) {
            char ack[64]{};
            int n = m_dev.readAvailable(ack, 63, 800);
            if (std::string(ack, n > 0 ? n : 0).find("ACK") != std::string::npos) {
                size_t off = 0;
                bool wrote = true;
                while (off < data.size()) {
                    size_t chunk = std::min<size_t>(64, data.size() - off);
                    if (!m_dev.writeBytes(data.data() + off, chunk)) { wrote = false; break; }
                    off += chunk;
                }
                char done[64]{};
                n = m_dev.readAvailable(done, 63, 1500);
                if (wrote && std::string(done, n > 0 ? n : 0).find("OK") != std::string::npos) {
                    ok = true;
                }
            }
        }
    }
    if (!ok && m_dev.wifiEnabled()) {
        ok = m_dev.httpUploadPam(name, data.data(), data.size());
    }
    if (!ok) {
        setError(m_dev.lastError().empty() ? "Upload failed (serial/Wi-Fi)" : m_dev.lastError());
        return false;
    }
    m_lastUploadedStem = std::string(asp::fs::Path(name).stem().value_or(name));
    setStatus(fmt::format("Uploaded {} ({} bytes) to SD", name, size));
    return true;
}

std::string PlaybackController::sanitizeLevelStem(int levelId, std::string const& levelName) {
    std::string stem;
    if (levelId > 0) stem = std::to_string(levelId);
    else stem = "lvl";
    stem.push_back('_');
    for (char c : levelName) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_') {
            stem.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        }
        else if (c == ' ') stem.push_back('_');
        if (stem.size() >= 18) break; // leave room for .pam on 8.3-ish SD names
    }
    if (stem.size() < 3) stem += "macro";
    return stem;
}

bool PlaybackController::tryAutoLoadMacroForLevel(int levelId, std::string const& levelName) {
    auto dir = macrosDir();
    auto stem = sanitizeLevelStem(levelId, levelName);
    // Prefer exact stem matches, then id-only, then already-loaded
    std::vector<asp::fs::Path> candidates = {
        dir / (stem + ".pam"),
        dir / (stem + ".xd"),
        dir / (std::to_string(levelId) + ".pam"),
        dir / (std::to_string(levelId) + ".xd"),
    };
    for (auto const& c : candidates) {
        if (c.exists()) {
            // unlock then load (loadMacro takes lock)
            return false; // signal caller to load outside
        }
    }
    return false;
}

bool PlaybackController::uploadCurrentMacroForLevel(int levelId, std::string const& levelName) {
    if (!m_hasMacro) {
        // Try discover by level name without holding incorrect state
        auto dir = macrosDir();
        auto stem = sanitizeLevelStem(levelId, levelName);
        asp::fs::Path found;
        for (auto const& c : {
            dir / (stem + ".pam"), dir / (stem + ".xd"),
            dir / (std::to_string(levelId) + ".pam"), dir / (std::to_string(levelId) + ".xd")
        }) {
            if (c.exists()) { found = c; break; }
        }
        if (found.empty()) {
            setError("No macro for this level — drop files named <id>_<name>.xd/.pam in macros/");
            return false;
        }
        if (!loadMacro(found)) return false;
    }
    auto stem = sanitizeLevelStem(levelId, levelName);
    auto pamPath = macrosDir() / (stem + ".pam");
    {
        std::lock_guard lock(m_mutex);
        if (!PamFormat::writeFile(m_macro, pamPath)) {
            setError("Failed to write level PAM");
            return false;
        }
    }
    return uploadPamToDevice(pamPath);
}

bool PlaybackController::armAndStartDevice() {
    configureTransportFromSettings();
    if (!m_dev.serialOpen() && !m_dev.wifiEnabled()) {
        if (!connectSerial()) return false;
    }
    std::lock_guard lock(m_mutex);
    sendMappingToDevice();
    if (Mod::get()->getSettingValue<bool>("optical-sync")) {
        m_dev.writeByte(ActuatorProtocol::ArmOptical);
        m_opticalFlashUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(350);
    }
    m_dev.writeByte(ActuatorProtocol::StartArm);
    if (m_dev.wifiEnabled()) m_dev.wifiStart();
    m_enabled = true;
    m_state = PlaybackState::Playing;
    resetPlaybackCursor(m_pracStartFrame);
    m_pressCount = 0;
    setStatus("Device armed / started");
    sendStatusUpdate(m_pracStartFrame);
    return true;
}

bool PlaybackController::stopDevice() {
    std::lock_guard lock(m_mutex);
    for (uint8_t ch = 0; ch < 3; ++ch) if (m_actuatorDown[ch]) sendPress(ch, false);
    m_dev.writeByte(ActuatorProtocol::KillStop);
    if (m_dev.wifiEnabled()) m_dev.wifiStop();
    m_state = m_hasMacro ? PlaybackState::Ready : PlaybackState::Idle;
    setStatus("Device stopped");
    sendStatusUpdate(m_lastFrame);
    return true;
}

void PlaybackController::onLevelEnter(int levelId, std::string const& levelName) {
    m_levelId = levelId;
    m_levelName = levelName;
    m_attemptNumber = 0;

    if (wirelessSyncEnabled()) {
        configureWirelessFromSettings();
        if (Mod::get()->getSettingValue<bool>("sync-discover-on-enter")) {
            if (!m_udp.connected()) {
                m_udp.discover(600);
            }
        }
    }

    if (!autoStartEnabled()) {
        // Still arm wireless START for SD-side playback even if PC serial auto-start is off
        if (wirelessSyncEnabled()) {
            uint8_t pct = static_cast<uint8_t>(Mod::get()->getSettingValue<int64_t>("prac-start-pct"));
            sendWirelessStart(0, pct, false);
        }
        return;
    }

    configureTransportFromSettings();
    if (!m_dev.serialOpen() && Mod::get()->getSettingValue<bool>("auto-connect")) {
        connectSerial();
    }
    if (!uploadCurrentMacroForLevel(levelId, levelName)) {
        log::warn("[PekoActuator] auto-upload skipped: {}", m_error);
    }
    armAndStartDevice();
    {
        uint8_t pct = static_cast<uint8_t>(Mod::get()->getSettingValue<int64_t>("prac-start-pct"));
        uint32_t sf = 0;
        {
            std::lock_guard lock(m_mutex);
            sf = static_cast<uint32_t>(m_pracStartFrame);
        }
        sendWirelessStart(sf, pct, false);
    }
}

void PlaybackController::onPlayerDeath() {
    sendWirelessStop(false);
    if (!autoStartEnabled()) return;
    stopDevice();
}

void PlaybackController::onLevelExit() {
    sendWirelessStop(true);
    stopDevice();
    std::lock_guard lock(m_mutex);
    m_enabled = false;
}

void PlaybackController::onPause(bool paused) {
    if (paused) {
        sendWirelessStop(false);
        setPaused(true);
    }
    else {
        sendWirelessResume();
        setPaused(false);
    }
}

} // namespace peko
