#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace peko {

/**
 * Windows serial port via Win32 CreateFile / WriteFile / ReadFile.
 * No extra dependencies. Non-Windows builds compile a stub that always fails.
 */
class SerialPort {
public:
    SerialPort() = default;
    ~SerialPort();

    SerialPort(SerialPort const&) = delete;
    SerialPort& operator=(SerialPort const&) = delete;

    bool open(std::string const& portName, int baud);
    void close();
    bool isOpen() const;

    bool writeBytes(void const* data, size_t len);
    bool writeByte(char c);
    bool writeString(std::string const& s);

    /// Non-blocking-ish read with timeout (ms). Returns bytes read.
    int readAvailable(char* buf, int maxLen, int timeoutMs = 50);

    std::string const& portName() const { return m_portName; }
    std::string const& lastError() const { return m_lastError; }

    /// Enumerate COMx on Windows; empty elsewhere.
    static std::vector<std::string> listPorts();

private:
    std::string m_portName;
    std::string m_lastError;
#ifdef GEODE_IS_WINDOWS
    void* m_handle = nullptr; // HANDLE
#endif
};

} // namespace peko
