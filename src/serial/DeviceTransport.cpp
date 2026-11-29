#include "DeviceTransport.hpp"

#include <Geode/loader/Log.hpp>

#include <sstream>

#ifdef GEODE_IS_WINDOWS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")
#endif

using namespace geode::prelude;

namespace peko {

bool DeviceTransport::connectSerial(std::string const& port, int baud) {
    if (!m_serial.open(port, baud)) {
        m_error = m_serial.lastError();
        return false;
    }
    return true;
}

void DeviceTransport::disconnectSerial() { m_serial.close(); }

void DeviceTransport::setWifiHost(std::string host) {
    // strip scheme / trailing slash
    if (host.rfind("http://", 0) == 0) host = host.substr(7);
    if (host.rfind("https://", 0) == 0) host = host.substr(8);
    while (!host.empty() && host.back() == '/') host.pop_back();
    auto slash = host.find('/');
    if (slash != std::string::npos) host = host.substr(0, slash);
    m_wifiHost = std::move(host);
}

bool DeviceTransport::writeBytes(void const* data, size_t len) {
    bool ok = true;
    if (m_serial.isOpen()) {
        if (!m_serial.writeBytes(data, len)) {
            m_error = m_serial.lastError();
            ok = false;
        }
    }
    return ok;
}

bool DeviceTransport::writeByte(char c) {
    return writeBytes(&c, 1);
}

bool DeviceTransport::writeString(std::string const& s) {
    return writeBytes(s.data(), s.size());
}

int DeviceTransport::readAvailable(char* buf, int maxLen, int timeoutMs) {
    if (!m_serial.isOpen()) return 0;
    return m_serial.readAvailable(buf, maxLen, timeoutMs);
}

#ifdef GEODE_IS_WINDOWS

static bool winHttpRequest(
    std::string const& host,
    std::wstring const& method,
    std::string const& path,
    void const* body,
    size_t bodyLen,
    std::wstring const& contentType,
    std::string* responseOut,
    std::string& err
) {
    auto toWide = [](std::string const& s) {
        if (s.empty()) return std::wstring();
        int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
        std::wstring w(n, 0);
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), w.data(), n);
        return w;
    };

    HINTERNET session = WinHttpOpen(
        L"PekoActuator/2.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );
    if (!session) { err = "WinHttpOpen failed"; return false; }

    // host may include :port
    std::string hostname = host;
    INTERNET_PORT port = 80;
    auto colon = hostname.find(':');
    if (colon != std::string::npos) {
        port = static_cast<INTERNET_PORT>(std::stoi(hostname.substr(colon + 1)));
        hostname = hostname.substr(0, colon);
    }

    auto whost = toWide(hostname);
    HINTERNET connect = WinHttpConnect(session, whost.c_str(), port, 0);
    if (!connect) {
        err = "WinHttpConnect failed (is ESP32 AP up?)";
        WinHttpCloseHandle(session);
        return false;
    }

    auto wpath = toWide(path);
    HINTERNET request = WinHttpOpenRequest(
        connect,
        method.c_str(),
        wpath.c_str(),
        nullptr,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        0
    );
    if (!request) {
        err = "WinHttpOpenRequest failed";
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    DWORD timeout = 3000;
    WinHttpSetTimeouts(request, timeout, timeout, timeout, timeout);

    BOOL sent = FALSE;
    if (body && bodyLen > 0) {
        std::wstring headers = L"Content-Type: " + contentType + L"\r\n";
        sent = WinHttpSendRequest(
            request,
            headers.c_str(),
            (DWORD)-1,
            (LPVOID)body,
            (DWORD)bodyLen,
            (DWORD)bodyLen,
            0
        );
    }
    else {
        sent = WinHttpSendRequest(
            request,
            WINHTTP_NO_ADDITIONAL_HEADERS,
            0,
            WINHTTP_NO_REQUEST_DATA,
            0,
            0,
            0
        );
    }

    if (!sent || !WinHttpReceiveResponse(request, nullptr)) {
        err = "HTTP request failed";
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    if (responseOut) {
        responseOut->clear();
        DWORD avail = 0;
        while (WinHttpQueryDataAvailable(request, &avail) && avail > 0) {
            std::string chunk(avail, '\0');
            DWORD read = 0;
            if (!WinHttpReadData(request, chunk.data(), avail, &read)) break;
            chunk.resize(read);
            responseOut->append(chunk);
            avail = 0;
        }
    }

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return true;
}

bool DeviceTransport::httpGet(std::string const& path, std::string* bodyOut) {
    if (!wifiEnabled()) return false;
    return winHttpRequest(m_wifiHost, L"GET", path, nullptr, 0, L"", bodyOut, m_error);
}

bool DeviceTransport::httpPost(
    std::string const& path,
    std::string const& body,
    std::string const& contentType
) {
    if (!wifiEnabled()) return false;
    auto ct = std::wstring(contentType.begin(), contentType.end());
    return winHttpRequest(
        m_wifiHost, L"POST", path,
        body.data(), body.size(), ct, nullptr, m_error
    );
}

bool DeviceTransport::httpUploadPam(std::string const& filename, void const* data, size_t len) {
    if (!wifiEnabled()) return false;
    // Multipart is heavy; ESP32 accepts raw POST body with ?name=
    std::string path = "/api/upload_raw?name=" + filename;
    return winHttpRequest(
        m_wifiHost, L"POST", path,
        data, len,
        L"application/octet-stream",
        nullptr, m_error
    );
}

bool DeviceTransport::wifiStart() {
    return httpGet("/api/start");
}

bool DeviceTransport::wifiStop() {
    return httpGet("/api/stop");
}

bool DeviceTransport::wifiPress(uint8_t channel, bool down) {
    std::ostringstream os;
    os << "/api/press?ch=" << int(channel) << "&down=" << (down ? 1 : 0);
    return httpGet(os.str());
}

#else

bool DeviceTransport::httpGet(std::string const&, std::string*) {
    m_error = "Wi-Fi control is Windows-only in this build";
    return false;
}
bool DeviceTransport::httpPost(std::string const&, std::string const&, std::string const&) {
    return false;
}
bool DeviceTransport::httpUploadPam(std::string const&, void const*, size_t) { return false; }
bool DeviceTransport::wifiStart() { return false; }
bool DeviceTransport::wifiStop() { return false; }
bool DeviceTransport::wifiPress(uint8_t, bool) { return false; }

#endif

} // namespace peko
