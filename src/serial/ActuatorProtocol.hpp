#pragma once

#include <cstdint>

namespace peko {

/**
 * 3-channel solenoid protocol (arduino/PekoActuator).
 *
 * Host → Arduino:
 *   'H'                         handshake → "ACK3\n" (3-channel firmware)
 *   'P' <u8 ch>                 press channel 0..2
 *   'R' <u8 ch>                 release channel 0..2
 *   'E' <u8 flags> <u32LE tgt> <u32LE frame>
 *                               scheduled press: flags=ch|(down<<7), tgt=device µs32
 *   'T' <u8 ch>                 test press on channel
 *   'D' <u8>                    press duration ms (all channels)
 *   'L' <u8 ch> <u16LE ms>      per-channel latency hint (device display / solo)
 *   'M' <u8 ch> <u8 btn> <u8 p2>  map channel ← (button 1/2/3, player2 0/1)
 *   'C' <u8 preset>             0=platformer, 1=twoplayer (applies default map)
 *   'N' <u8 n> <bytes>          macro name
 *   'U' <u8 state> <u32 frame> <u32 presses>
 *   'F' <u8 n> <name> <u32 size>  SD file upload (PAM1/PAM2 body)
 *   'Q' <u8 startPct> <u8 endPct> <u8 slowMo×100>   practice window
 *   'G' <u8 percent>              progress / best-% report
 *   'Y' <u8 enable> <u16LE thr>   optical sync enable + ADC threshold
 *   'Z'                           arm optical wait (host about to flash)
 *   'W'                           start/arm device solo playback (from SD)
 *   'K'                           stop/kill — release all, end solo/sync
 *
 * Legacy single-actuator: if a second byte is not available within a short
 * timeout after P/R/T, channel 0 is assumed.
 *
 * Arduino → Host: ACK / ACK3 / OK / ERR / !STOP / !PAUSE / !RESUME
 *
 * Wi-Fi (ESP32): GET /api/start|/api/stop|/api/press?ch=&down=
 *                POST /api/upload_raw?name=  (PAM body)
 */
struct ActuatorProtocol {
    static constexpr char Handshake = 'H';
    static constexpr char Press = 'P';
    static constexpr char Release = 'R';
    static constexpr char SchedPress = 'E';
    static constexpr char Test = 'T';
    static constexpr char SetDuration = 'D';
    static constexpr char SetChannelLatency = 'L';
    static constexpr char SetMapping = 'M';
    static constexpr char SetPreset = 'C';
    static constexpr char SetMacroName = 'N';
    static constexpr char StatusUpdate = 'U';
    static constexpr char FileBegin = 'F';
    static constexpr char SetPractice = 'Q';
    static constexpr char ProgressReport = 'G';
    static constexpr char SetOptical = 'Y';
    static constexpr char ArmOptical = 'Z';
    static constexpr char StartArm = 'W';
    static constexpr char KillStop = 'K';

    // Optional legacy servo (disabled by default on 3-ch boards)
    static constexpr char ModeServo = 'S';
    static constexpr char ModeSolenoid = 'O';
    static constexpr char SetPressAngle = 'A';
    static constexpr char SetRestAngle = 'B';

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
