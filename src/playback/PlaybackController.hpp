#pragma once

#include "../macro/ChannelMap.hpp"
#include "../macro/Macro.hpp"
#include "../serial/ActuatorProtocol.hpp"
#include "../serial/DeviceTransport.hpp"
#include "../sync/UdpSyncClient.hpp"

#include <asp/fs/Path.hpp>

#include <array>
#include <chrono>
#include <mutex>
#include <string>

namespace peko {

enum class PlaybackState {
    Idle, Ready, Playing, Finished, Paused, Error,
};

enum class CalibState {
    Idle, WaitingForGameInput,
};

class PlaybackController {
public:
    static PlaybackController& get();

    bool loadMacro(asp::fs::Path const& path);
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

    void onLevelEnter(int levelId, std::string const& levelName);
    void onLevelReset();
    void onCheckpointLoad(uint64_t checkpointFrame);
    void onFrame(uint64_t frame);
    void onPlayerJump(bool player2, bool down);
    void onProgressPercent(uint8_t percent);
    void onPlayerDeath();
    void onLevelExit();
    void onPause(bool paused);

    bool connectSerial();
    void disconnectSerial();
    bool serialConnected() const;
    bool sendTestPress();
    bool sendHandshakeAndConfig();
    void pollDeviceCommands();
    bool uploadPamToDevice(asp::fs::Path const& pamPath);
    bool uploadCurrentMacroForLevel(int levelId, std::string const& levelName);
    bool armAndStartDevice();
    bool stopDevice();

    void startCalibration();
    CalibState calibState() const { return m_calib; }
    double lastMeasuredLatencyMs() const { return m_measuredLatencyMs; }

    bool opticalFlashActive() const;
    void armOpticalSync();

    /// UDP sync status for HUD / panel
    bool wirelessConnected() const;
    double wirelessLatencyMs() const;
    std::string wirelessStatusLine() const;
    void pollWireless();
    bool discoverWireless();
    bool syncClock();

    /// Frame-accuracy report from the last attempt (mod-side PC playback).
    struct AccuracyReport {
        uint32_t total = 0;
        uint32_t exact = 0;
        uint32_t within1 = 0;
        uint32_t within2 = 0;
        double meanAbsErr = 0;
        std::string summary() const;
    };
    AccuracyReport const& lastAccuracy() const { return m_accuracy; }
    bool accuracyLogEnabled() const;

    ChannelMap const& channelMap() const { return m_map; }
    asp::fs::Path macrosDir() const;
    static std::string sanitizeLevelStem(int levelId, std::string const& levelName);

private:
    PlaybackController() = default;

    void setStatus(std::string s);
    void setError(std::string s);
    void resetPlaybackCursor(uint64_t frame);
    void dispatchDueEvents(uint64_t frame);
    bool sendPress(uint8_t channel, bool down);
    bool sendSchedPress(uint8_t channel, bool down, uint32_t frame, uint32_t targetDeviceUs32);
    int fixedBufferMs() const;
    bool useSchedBuffer() const;
    void sendMacroName();
    void sendStatusUpdate(uint64_t frame);
    void sendMappingToDevice();
    void sendPracticeToDevice();
    void sendOpticalToDevice();
    void configureTransportFromSettings();
    void configureWirelessFromSettings();
    void handleDeviceLine(std::string const& line);
    void reloadMapFromSettings();
    void reloadPracticeFromSettings();
    bool tryAutoLoadMacroForLevel(int levelId, std::string const& levelName);
    double latencyMsForChannel(uint8_t ch) const;
    double latencyFramesFor(InputEvent const& ev) const;
    double minSpacingMs() const;
    double slowMo() const;
    bool eventInPracticeWindow(InputEvent const& ev) const;
    bool autoStartEnabled() const;
    bool wirelessSyncEnabled() const;
    int16_t wirelessLatencyCompMs() const;
    void sendWirelessStart(uint32_t startFrame, uint8_t startPct, bool practiceCheckpoint);
    void sendWirelessStop(bool hard);
    void sendWirelessResume();
    ActuatorProtocol::State protocolState() const;

    mutable std::mutex m_mutex;
    Macro m_macro;
    ChannelMap m_map = ChannelMap::platformer();
    bool m_hasMacro = false;
    bool m_enabled = false;
    PlaybackState m_state = PlaybackState::Idle;
    size_t m_nextIndex = 0;
    uint64_t m_lastFrame = 0;
    uint64_t m_macroMaxFrame = 0;
    uint64_t m_pracStartFrame = 0;
    uint64_t m_pracEndFrame = UINT64_MAX;
    size_t m_tightCount = 0;
    size_t m_skippedCount = 0;
    uint32_t m_pressCount = 0;
    std::array<bool, 3> m_actuatorDown{{false, false, false}};

    DeviceTransport m_dev;
    std::string m_status = "No macro loaded";
    std::string m_error;
    std::string m_rxAccum;
    std::chrono::steady_clock::time_point m_lastStatusSent{};
    std::chrono::steady_clock::time_point m_lastProgressSent{};
    std::chrono::steady_clock::time_point m_opticalFlashUntil{};

    CalibState m_calib = CalibState::Idle;
    uint8_t m_calibChannel = 2;
    std::chrono::steady_clock::time_point m_calibSentAt{};
    double m_measuredLatencyMs = 0.0;
    uint8_t m_lastReportedPercent = 0;

    int m_levelId = 0;
    std::string m_levelName;
    std::string m_lastUploadedStem;

    UdpSyncClient m_udp;
    uint32_t m_attemptNumber = 0;
    std::chrono::steady_clock::time_point m_lastWirelessPoll{};
    std::chrono::steady_clock::time_point m_lastTimeSync{};
    std::chrono::steady_clock::time_point m_lastBeacon{};

    AccuracyReport m_accuracy{};
    AccuracyReport m_accuracyAcc{};
    uint64_t m_accuracyFrame = 0;
};

} // namespace peko
