#include "SerialPort.hpp"

#ifdef GEODE_IS_WINDOWS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace peko {

SerialPort::~SerialPort() {
    close();
}

#ifdef GEODE_IS_WINDOWS

bool SerialPort::open(std::string const& portName, int baud) {
    close();
    m_portName = portName;
    m_lastError.clear();

    std::string path = portName;
    // COM10+ requires \\.\ prefix
    if (path.rfind("\\\\.\\", 0) != 0) {
        path = "\\\\.\\" + portName;
    }

    HANDLE h = CreateFileA(
        path.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr
    );
    if (h == INVALID_HANDLE_VALUE) {
        m_lastError = "CreateFile failed for " + portName + " (err " + std::to_string(GetLastError()) + ")";
        return false;
    }

    DCB dcb{};
    dcb.DCBlength = sizeof(DCB);
    if (!GetCommState(h, &dcb)) {
        m_lastError = "GetCommState failed";
        CloseHandle(h);
        return false;
    }
    dcb.BaudRate = static_cast<DWORD>(baud);
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary = TRUE;
    dcb.fParity = FALSE;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fRtsControl = RTS_CONTROL_ENABLE;
    dcb.fOutX = FALSE;
    dcb.fInX = FALSE;
    if (!SetCommState(h, &dcb)) {
        m_lastError = "SetCommState failed";
        CloseHandle(h);
        return false;
    }

    COMMTIMEOUTS timeouts{};
    timeouts.ReadIntervalTimeout = 20;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 100;
    timeouts.WriteTotalTimeoutMultiplier = 10;
    SetCommTimeouts(h, &timeouts);

    PurgeComm(h, PURGE_RXCLEAR | PURGE_TXCLEAR);
    m_handle = h;
    return true;
}

void SerialPort::close() {
    if (m_handle) {
        CloseHandle(static_cast<HANDLE>(m_handle));
        m_handle = nullptr;
    }
}

bool SerialPort::isOpen() const {
    return m_handle != nullptr;
}

bool SerialPort::writeBytes(void const* data, size_t len) {
    if (!m_handle) {
        m_lastError = "Port not open";
        return false;
    }
    DWORD written = 0;
    if (!WriteFile(static_cast<HANDLE>(m_handle), data, static_cast<DWORD>(len), &written, nullptr)) {
        m_lastError = "WriteFile failed (err " + std::to_string(GetLastError()) + ")";
        return false;
    }
    return written == len;
}

bool SerialPort::writeByte(char c) {
    return writeBytes(&c, 1);
}

bool SerialPort::writeString(std::string const& s) {
    return writeBytes(s.data(), s.size());
}

int SerialPort::readAvailable(char* buf, int maxLen, int timeoutMs) {
    if (!m_handle || maxLen <= 0) return 0;

    COMMTIMEOUTS timeouts{};
    GetCommTimeouts(static_cast<HANDLE>(m_handle), &timeouts);
    timeouts.ReadTotalTimeoutConstant = static_cast<DWORD>(timeoutMs);
    SetCommTimeouts(static_cast<HANDLE>(m_handle), &timeouts);

    DWORD read = 0;
    if (!ReadFile(static_cast<HANDLE>(m_handle), buf, static_cast<DWORD>(maxLen), &read, nullptr)) {
        return 0;
    }
    return static_cast<int>(read);
}

std::vector<std::string> SerialPort::listPorts() {
    std::vector<std::string> ports;
    for (int i = 1; i <= 32; ++i) {
        std::string name = "COM" + std::to_string(i);
        std::string path = "\\\\.\\" + name;
        HANDLE h = CreateFileA(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
            ports.push_back(name);
        }
        else {
            DWORD err = GetLastError();
            // ACCESS_DENIED often means the port exists but is busy — still list it.
            if (err == ERROR_ACCESS_DENIED) {
                ports.push_back(name);
            }
        }
    }
    return ports;
}

#else // !GEODE_IS_WINDOWS

bool SerialPort::open(std::string const& portName, int) {
    m_portName = portName;
    m_lastError = "Serial is only implemented on Windows (Win32 CreateFile/WriteFile)";
    return false;
}

void SerialPort::close() {}

bool SerialPort::isOpen() const { return false; }

bool SerialPort::writeBytes(void const*, size_t) {
    m_lastError = "Serial is only implemented on Windows";
    return false;
}

bool SerialPort::writeByte(char) {
    m_lastError = "Serial is only implemented on Windows";
    return false;
}

bool SerialPort::writeString(std::string const&) {
    m_lastError = "Serial is only implemented on Windows";
    return false;
}

int SerialPort::readAvailable(char*, int, int) { return 0; }

std::vector<std::string> SerialPort::listPorts() { return {}; }

#endif

} // namespace peko
