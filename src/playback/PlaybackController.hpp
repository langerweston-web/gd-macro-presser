#pragma once

#include "../macro/Macro.hpp"
#include "../serial/ActuatorProtocol.hpp"
#include "../serial/SerialPort.hpp"

#include <chrono>
#include <filesystem>
#include <mutex>
#include <string>

namespace peko {

enum class PlaybackState {
    Idle,
    Ready,
    Playing,
    Finished,
    Paused,
    Error,
};

enum class CalibState {
    Idle,
    WaitingForCommand,
    WaitingForGameInput,
    Done,
};

class PlaybackController {
public:
    static PlaybackController& get();

    bool loadMacro(std::filesystem::path const& path);
    void clearMacro();
    Macro const* macro() const;
    std::string const& statusText() const { return m_status; }
    std::string const& lastError() const { return m_error; }
    size_t tightSpacingCount() const { return m_tightCount; }
    size_t skippedEventCount() const { return m_skippedCount; }

    void setEnabled(bool on);
    bool enabled() const { return m_enabled; }
    PlaybackState state() const { return m_state; }
    void setPaused(bool paused);
    bool paused() const { return m_state == PlaybackState::Paused; }

    void onLevelReset();
    void onCheckpointLoad(uint64_t checkpointFrame);
    void onFrame(uint64_t frame);
    void onPlayerJump(bool player2, bool down);

    bool connectSerial();
    void disconnectSerial();
    bool serialConnected() const;
    bool sendTestPress();
    bool sendHandshakeAndConfig();
    void pollDeviceCommands();

    void startCalibration();
    CalibState calibState() const { return m_calib; }
    double lastMeasuredLatencyMs() const { return m_measuredLatencyMs; }

    bool uploadPamToDevice(std::filesystem::path const& pamPath);
    std::filesystem::path macrosDir() const;

private:
    PlaybackController() = default;

    void setStatus(std::string s);
    void setError(std::string s);
    void resetPlaybackCursor(uint64_t frame);
    void dispatchDueEvents(uint64_t frame);
    bool sendPress(bool down);
    void sendMacroName();
    void sendStatusUpdate(uint64_t frame);
    void handleDeviceLine(std::string const& line);
    ActuatorProtocol::State protocolState() const;
    double latencyFrames() const;
    double minSpacingMs() const;
    bool jumpOnly() const;

    mutable std::mutex m_mutex;
    Macro m_macro;
    bool m_hasMacro = false;
    bool m_enabled = false;
    PlaybackState m_state = PlaybackState::Idle;
    size_t m_nextIndex = 0;
    uint64_t m_baseFrame = 0;
    uint64_t m_lastFrame = 0;
    size_t m_tightCount = 0;
    size_t m_skippedCount = 0;
    uint32_t m_pressCount = 0;
    bool m_actuatorDown = false;

    SerialPort m_serial;
    std::string m_status = "No macro loaded";
    std::string m_error;
    std::string m_rxAccum;
    std::chrono::steady_clock::time_point m_lastStatusSent{};

    CalibState m_calib = CalibState::Idle;
    std::chrono::steady_clock::time_point m_calibSentAt{};
    double m_measuredLatencyMs = 0.0;
};

} // namespace peko
