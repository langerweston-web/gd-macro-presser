#pragma once

#include "SyncProtocol.hpp"

#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>

namespace peko {

/**
 * Windows Winsock2 UDP client for ESP32 wireless sync.
 * Supports direct IP, pekopresser.local (getaddrinfo), and broadcast discovery.
 */
class UdpSyncClient {
public:
    UdpSyncClient();
    ~UdpSyncClient();

    UdpSyncClient(UdpSyncClient const&) = delete;
    UdpSyncClient& operator=(UdpSyncClient const&) = delete;

    void configure(std::string host, uint16_t port = kSyncUdpPort);
    bool ensureOpen();
    void close();

    bool discover(int timeoutMs = 800);
    bool sendPacket(SyncPacket const& pkt);
    bool sendStart(uint32_t attempt, uint32_t levelId, uint32_t startFrame,
                   uint8_t startPct, int16_t latencyCompMs, bool practiceCheckpoint);
    bool sendStop(bool hard);
    bool sendResume();
    bool ping();

    /// Poll for ACK/PING replies; updates latency estimate.
    void poll(int timeoutMs = 0);

    bool connected() const;
    double lastLatencyMs() const { return m_latencyMs; }
    std::string const& peerHost() const { return m_peerHost; }
    uint16_t peerPort() const { return m_peerPort; }
    std::string statusLine() const;
    std::string const& lastError() const { return m_error; }

private:
    bool resolveHost(std::string const& host, uint32_t& outAddr);
    uint32_t nowMs() const;
    uint16_t nextSeq();

    mutable std::mutex m_mutex;
#ifdef GEODE_IS_WINDOWS
    uintptr_t m_sock = ~uintptr_t(0); // SOCKET
#endif
    bool m_wsa = false;
    std::string m_configuredHost;
    std::string m_peerHost;
    uint32_t m_peerAddr = 0;
    uint16_t m_peerPort = kSyncUdpPort;
    uint16_t m_seq = 1;
    double m_latencyMs = -1.0;
    std::chrono::steady_clock::time_point m_lastAck{};
    std::chrono::steady_clock::time_point m_lastPingSent{};
    uint32_t m_pingStamp = 0;
    std::string m_error;
};

} // namespace peko
