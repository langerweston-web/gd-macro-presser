#pragma once

#include <cstdint>

namespace peko {

/**
 * Wire protocol for arduino/PekoActuator/PekoActuator.ino
 *
 * Host → Arduino:
 *   'H'                    handshake → "ACK\n"
 *   'P' / 'R' / 'T'        press / release / test
 *   'S' / 'O'              servo / solenoid mode
 *   'A' <u8> / 'B' <u8>    servo press / rest angle
 *   'D' <u8>               press duration ms
 *   'N' <u8 n> <bytes>     set macro name (display)
 *   'U' <u8> <u32LE>×2     status: state, frame, presses
 *   'F' <u8 n> <name> <u32LE size>   begin SD file write to /macros/<name>
 *       then raw <size> bytes of PAM payload
 *       Arduino → "ACK\n" after header, "OK\n" after body, "ERR\n" on failure
 *
 * Arduino → Host:
 *   ACK / OK / ERR
 *   !STOP / !PAUSE / !RESUME
 */
struct ActuatorProtocol {
    static constexpr char Handshake = 'H';
    static constexpr char Press = 'P';
    static constexpr char Release = 'R';
    static constexpr char Test = 'T';
    static constexpr char ModeServo = 'S';
    static constexpr char ModeSolenoid = 'O';
    static constexpr char SetPressAngle = 'A';
    static constexpr char SetRestAngle = 'B';
    static constexpr char SetDuration = 'D';
    static constexpr char SetMacroName = 'N';
    static constexpr char StatusUpdate = 'U';
    static constexpr char FileBegin = 'F';

    enum class State : uint8_t {
        Idle = 0,
        Ready = 1,
        Playing = 2,
        Finished = 3,
        Paused = 4,
        Error = 5,
    };
};

} // namespace peko
