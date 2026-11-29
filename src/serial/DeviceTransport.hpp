#pragma once

#include "SerialPort.hpp"

#include <cstdint>
#include <string>

namespace peko {

/**
 * Sends actuator commands over USB serial and optionally mirrors them
 * to the ESP32 SoftAP/STA HTTP API (http://<host>/api/...).
 */
class DeviceTransport {
public:
    SerialPort& serial() { return m_serial; }
    SerialPort const& serial() const { return m_serial; }

    bool connectSerial(std::string const& port, int baud);
    void disconnectSerial();
    bool serialOpen() const { return m_serial.isOpen(); }

    void setWifiHost(std::string host); // e.g. "192.168.4.1"
    void setWifiEnabled(bool on) { m_wifi = on; }
    bool wifiEnabled() const { return m_wifi && !m_wifiHost.empty(); }
    std::string const& wifiHost() const { return m_wifiHost; }
    std::string const& lastError() const { return m_error; }

    bool writeBytes(void const* data, size_t len);
    bool writeByte(char c);
    bool writeString(std::string const& s);
    int readAvailable(char* buf, int maxLen, int timeoutMs = 50);

    /// HTTP helpers (WinHTTP on Windows; no-op stub elsewhere)
    bool httpGet(std::string const& path, std::string* bodyOut = nullptr);
    bool httpPost(std::string const& path, std::string const& body = "",
                  std::string const& contentType = "application/octet-stream");
    bool httpUploadPam(std::string const& filename, void const* data, size_t len);

    bool wifiStart();
    bool wifiStop();
    bool wifiPress(uint8_t channel, bool down);

private:
    SerialPort m_serial;
    std::string m_wifiHost;
    bool m_wifi = false;
    std::string m_error;
};

} // namespace peko
