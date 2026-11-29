// Winsock must be included before any Geode / Windows headers that pull winsock.h.
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WINSOCKAPI_
#define _WINSOCKAPI_ // stop windows.h from including winsock.h
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

#include "UdpSyncClient.hpp"

#include <Geode/loader/Log.hpp>

#include <cstdio>
#include <cstring>
#include <fmt/format.h>

using namespace geode::prelude;

namespace peko {

UdpSyncClient::UdpSyncClient() = default;

UdpSyncClient::~UdpSyncClient() { close(); }

void UdpSyncClient::configure(std::string host, uint16_t port) {
    std::lock_guard lock(m_mutex);
    if (host.rfind("http://", 0) == 0) host = host.substr(7);
    if (host.rfind("https://", 0) == 0) host = host.substr(8);
    auto slash = host.find('/');
    if (slash != std::string::npos) host = host.substr(0, slash);
    auto colon = host.find(':');
    if (colon != std::string::npos) {
        try { port = static_cast<uint16_t>(std::stoi(host.substr(colon + 1))); } catch (...) {}
        host = host.substr(0, colon);
    }
    m_configuredHost = std::move(host);
    m_peerPort = port ? port : kSyncUdpPort;
}

uint32_t UdpSyncClient::nowUs32() {
    return static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );
}

#ifdef GEODE_IS_WINDOWS

uint32_t UdpSyncClient::nowMs() const {
    return static_cast<uint32_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );
}

uint16_t UdpSyncClient::nextSeq() {
    uint16_t s = m_seq++;
    if (m_seq == 0) m_seq = 1;
    return s;
}

bool UdpSyncClient::resolveHost(std::string const& host, uint32_t& outAddr) {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    addrinfo* res = nullptr;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) {
        m_error = "DNS/mDNS resolve failed for " + host;
        return false;
    }
    auto* sin = reinterpret_cast<sockaddr_in*>(res->ai_addr);
    outAddr = sin->sin_addr.s_addr;
    freeaddrinfo(res);
    return true;
}

bool UdpSyncClient::ensureOpen() {
    std::lock_guard lock(m_mutex);
    if (!m_wsa) {
        WSADATA wsa{};
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            m_error = "WSAStartup failed";
            return false;
        }
        m_wsa = true;
    }
    if (m_sock != INVALID_SOCKET) return true;
    m_sock = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (m_sock == INVALID_SOCKET) {
        m_error = "UDP socket() failed";
        return false;
    }
    BOOL yes = TRUE;
    setsockopt(m_sock, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<char*>(&yes), sizeof(yes));
    u_long nonblock = 1;
    ioctlsocket(m_sock, FIONBIO, &nonblock);

    // Bind ephemeral so we can receive ACKs
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = INADDR_ANY;
    local.sin_port = 0;
    ::bind(m_sock, reinterpret_cast<sockaddr*>(&local), sizeof(local));

    if (!m_configuredHost.empty() && m_configuredHost != "255.255.255.255"
        && m_configuredHost != "discover") {
        uint32_t addr = 0;
        if (resolveHost(m_configuredHost, addr)) {
            m_peerAddr = addr;
            m_peerHost = m_configuredHost;
        }
    }
    return true;
}

void UdpSyncClient::close() {
    std::lock_guard lock(m_mutex);
    if (m_sock != INVALID_SOCKET) {
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
    }
    if (m_wsa) {
        WSACleanup();
        m_wsa = false;
    }
}

bool UdpSyncClient::sendPacket(SyncPacket const& pkt) {
    if (!ensureOpen()) return false;
    std::lock_guard lock(m_mutex);
    if (m_peerAddr == 0) {
        m_error = "No peer — run Discover or set UDP host";
        return false;
    }
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(m_peerPort);
    dest.sin_addr.s_addr = m_peerAddr;
    int n = sendto(
        m_sock,
        reinterpret_cast<char const*>(&pkt),
        sizeof(pkt),
        0,
        reinterpret_cast<sockaddr*>(&dest),
        sizeof(dest)
    );
    if (n != sizeof(pkt)) {
        m_error = "UDP sendto failed";
        return false;
    }
    return true;
}

bool UdpSyncClient::discover(int timeoutMs) {
    if (!ensureOpen()) return false;
    SyncPacket disc = makeSyncPacket(SyncType::Discover, nextSeq(), 0, 0, 0, 0, 0, nowMs());
    {
        std::lock_guard lock(m_mutex);
        sockaddr_in dest{};
        dest.sin_family = AF_INET;
        dest.sin_port = htons(m_peerPort);
        dest.sin_addr.s_addr = INADDR_BROADCAST;
        sendto(m_sock, reinterpret_cast<char const*>(&disc), sizeof(disc), 0,
               reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
        // Also try configured host if any
        if (m_peerAddr != 0) {
            dest.sin_addr.s_addr = m_peerAddr;
            sendto(m_sock, reinterpret_cast<char const*>(&disc), sizeof(disc), 0,
                   reinterpret_cast<sockaddr*>(&dest), sizeof(dest));
        }
    }
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        poll(50);
        if (connected()) return true;
    }
    m_error = "No device answered UDP discovery on port " + std::to_string(m_peerPort);
    return false;
}

void UdpSyncClient::poll(int timeoutMs) {
    if (!ensureOpen()) return;
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(m_sock, &fds);
    timeval tv{};
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    if (select(0, &fds, nullptr, nullptr, &tv) <= 0) return;

    char buf[64];
    sockaddr_in from{};
    int fromLen = sizeof(from);
    int n = recvfrom(m_sock, buf, sizeof(buf), 0, reinterpret_cast<sockaddr*>(&from), &fromLen);
    if (n < static_cast<int>(sizeof(SyncPacket))) return;
    SyncPacket pkt{};
    std::memcpy(&pkt, buf, sizeof(pkt));
    if (!syncMagicOk(pkt)) return;

    std::lock_guard lock(m_mutex);
    m_peerAddr = from.sin_addr.s_addr;
    m_peerPort = ntohs(from.sin_port) ? ntohs(from.sin_port) : m_peerPort;
    char ipbuf[64];
    inet_ntop(AF_INET, &from.sin_addr, ipbuf, sizeof(ipbuf));
    m_peerHost = ipbuf;
    m_lastAck = std::chrono::steady_clock::now();

    if (pkt.type == static_cast<uint8_t>(SyncType::Ack)
        || pkt.type == static_cast<uint8_t>(SyncType::Ping)) {
        // TimeSync ACK: timestampMs=t1, attempt=t2, levelId=t3; t4 = now
        if (m_awaitTimeSync && pkt.timestampMs == m_timeSyncT1) {
            uint32_t t4 = nowUs32();
            m_timeSyncT4 = t4;
            auto unwrap = [](int64_t a, int64_t b) {
                int64_t d = b - a;
                if (d > 0x40000000LL) b -= 0x100000000LL;
                if (d < -0x40000000LL) b += 0x100000000LL;
                return b;
            };
            int64_t t1 = static_cast<int64_t>(m_timeSyncT1);
            int64_t t2 = unwrap(t1, static_cast<int64_t>(pkt.attempt));
            int64_t t3 = unwrap(t1, static_cast<int64_t>(pkt.levelId));
            int64_t t4v = unwrap(t1, static_cast<int64_t>(t4));
            int64_t rtt = (t4v - t1) - (t3 - t2);
            int64_t offset = ((t2 - t1) + (t3 - t4v)) / 2;
            m_clockOffsetUs = static_cast<double>(offset);
            m_clockRttUs = static_cast<double>(rtt);
            m_clockSynced = true;
            m_awaitTimeSync = false;
            m_latencyMs = m_clockRttUs / 2000.0; // one-way estimate in ms
        }
        else if (pkt.timestampMs != 0) {
            uint32_t now = nowMs();
            if (now >= pkt.timestampMs) {
                m_latencyMs = static_cast<double>(now - pkt.timestampMs);
            }
        }
        else if (m_pingStamp != 0) {
            m_latencyMs = static_cast<double>(nowMs() - m_pingStamp);
        }
    }
}

bool UdpSyncClient::sendStart(
    uint32_t attempt, uint32_t levelId, uint32_t startFrame,
    uint8_t startPct, int16_t latencyCompMs, bool practiceCheckpoint
) {
    uint8_t flags = practiceCheckpoint ? 0x02 : 0;
    auto pkt = makeSyncPacket(
        SyncType::Start, nextSeq(), attempt, levelId, startFrame,
        startPct, latencyCompMs, nowMs(), flags
    );
    bool ok = sendPacket(pkt);
    poll(5);
    return ok;
}

bool UdpSyncClient::sendStop(bool hard) {
    auto pkt = makeSyncPacket(
        SyncType::Stop, nextSeq(), 0, 0, 0, 0, 0, nowMs(),
        hard ? 0x01 : 0
    );
    return sendPacket(pkt);
}

bool UdpSyncClient::sendResume() {
    auto pkt = makeSyncPacket(SyncType::Resume, nextSeq(), 0, 0, 0, 0, 0, nowMs());
    return sendPacket(pkt);
}

bool UdpSyncClient::ping() {
    m_pingStamp = nowMs();
    auto pkt = makeSyncPacket(SyncType::Ping, nextSeq(), 0, 0, 0, 0, 0, m_pingStamp);
    if (!sendPacket(pkt)) return false;
    m_lastPingSent = std::chrono::steady_clock::now();
    poll(80);
    return connected();
}

bool UdpSyncClient::timeSync(int timeoutMs) {
    if (!ensureOpen()) return false;
    m_timeSyncT1 = nowUs32();
    m_awaitTimeSync = true;
    auto pkt = makeSyncPacket(
        SyncType::TimeSync, nextSeq(), 0, 0, 0, 0, 0, m_timeSyncT1
    );
    if (!sendPacket(pkt)) {
        m_awaitTimeSync = false;
        return false;
    }
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    while (std::chrono::steady_clock::now() < deadline) {
        poll(20);
        if (m_clockSynced && !m_awaitTimeSync) return true;
    }
    m_awaitTimeSync = false;
    m_error = "TimeSync timeout";
    return m_clockSynced;
}

bool UdpSyncClient::sendInputEcho(uint32_t frame, uint8_t channel, bool down) {
    uint8_t flags = static_cast<uint8_t>((channel & 0x07) | (down ? 0x80 : 0));
    auto pkt = makeSyncPacket(
        SyncType::InputEcho, nextSeq(), 0, 0, frame, 0, 0, nowUs32(), flags
    );
    return sendPacket(pkt);
}

bool UdpSyncClient::sendFrameBeacon(uint32_t frame) {
    auto pkt = makeSyncPacket(
        SyncType::FrameBeacon, nextSeq(), 0, 0, frame, 0, 0, nowUs32()
    );
    return sendPacket(pkt);
}

bool UdpSyncClient::sendSchedPress(uint32_t frame, uint8_t channel, bool down, uint32_t targetDeviceUs32) {
    uint8_t flags = static_cast<uint8_t>((channel & 0x07) | (down ? 0x80 : 0));
    auto pkt = makeSyncPacket(
        SyncType::SchedPress, nextSeq(), 0, 0, frame, 0, 0, targetDeviceUs32, flags
    );
    return sendPacket(pkt);
}

bool UdpSyncClient::connected() const {
    std::lock_guard lock(m_mutex);
    if (m_peerAddr == 0) return false;
    if (m_lastAck.time_since_epoch().count() == 0) return false;
    auto age = std::chrono::steady_clock::now() - m_lastAck;
    return age < std::chrono::seconds(5);
}

std::string UdpSyncClient::statusLine() const {
    std::lock_guard lock(m_mutex);
    if (m_peerAddr == 0) return "UDP: offline";
    char lat[32];
    if (m_latencyMs >= 0)
        std::snprintf(lat, sizeof(lat), "%.0fms", m_latencyMs);
    else
        std::snprintf(lat, sizeof(lat), "?");
    bool ok = false;
    if (m_lastAck.time_since_epoch().count() != 0) {
        ok = (std::chrono::steady_clock::now() - m_lastAck) < std::chrono::seconds(5);
    }
    if (m_clockSynced) {
        return fmt::format(
            "UDP: {} {} sync±{:.1f}ms @ {}:{}",
            ok ? "OK" : "stale", lat, m_clockRttUs / 2000.0, m_peerHost, m_peerPort
        );
    }
    return fmt::format("UDP: {} {} @ {}:{}", ok ? "OK" : "stale", lat, m_peerHost, m_peerPort);
}

#else

bool UdpSyncClient::ensureOpen() { m_error = "UDP sync is Windows-only"; return false; }
void UdpSyncClient::close() {}
bool UdpSyncClient::discover(int) { return false; }
bool UdpSyncClient::sendPacket(SyncPacket const&) { return false; }
bool UdpSyncClient::sendStart(uint32_t, uint32_t, uint32_t, uint8_t, int16_t, bool) { return false; }
bool UdpSyncClient::sendStop(bool) { return false; }
bool UdpSyncClient::sendResume() { return false; }
bool UdpSyncClient::ping() { return false; }
bool UdpSyncClient::timeSync(int) { return false; }
bool UdpSyncClient::sendInputEcho(uint32_t, uint8_t, bool) { return false; }
bool UdpSyncClient::sendFrameBeacon(uint32_t) { return false; }
bool UdpSyncClient::sendSchedPress(uint32_t, uint8_t, bool, uint32_t) { return false; }
void UdpSyncClient::poll(int) {}
bool UdpSyncClient::connected() const { return false; }
std::string UdpSyncClient::statusLine() const { return "UDP: n/a"; }
uint32_t UdpSyncClient::nowMs() const { return 0; }
uint16_t UdpSyncClient::nextSeq() { return 0; }
bool UdpSyncClient::resolveHost(std::string const&, uint32_t&) { return false; }

#endif

} // namespace peko
