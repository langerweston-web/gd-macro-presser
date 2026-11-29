/*
 * Peko Actuator — Arduino Uno (tight RAM) / Mega / Nano Every
 *
 * Pin map (SPI SD does not clash with actuator/buttons):
 *   D2  Button UP
 *   D3  Button DOWN
 *   D4  Button SELECT / START
 *   D8  Solenoid MOSFET gate
 *   D9  Servo signal (SG90/MG90S)
 *   D10 microSD CS (Catalex SPI module)
 *   D11 MOSI / D12 MISO / D13 SCK
 *   A4  OLED SDA / A5 OLED SCL  (I2C 0x3C)
 *
 * Libraries:
 *   U8g2            (page buffer — required on Uno; Adafruit full-frame is too big)
 *   SD              (Arduino built-in / SdFat lite)
 *   Servo
 *
 * If sketch size/RAM fails on classic Uno (2KB SRAM):
 *   - Prefer Arduino Mega 2560, Nano Every, or ESP32 DevKit
 *   - Keep U8g2_*_1_ (page) constructors; never use full-buffer *_F_
 *
 * SD layout:
 *   /macros/*.pam   compact macros (see tools/convert_to_pam.py)
 *   /peko.cfg       binary settings + last macro name
 */

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <Servo.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <string.h>

// ---- Pins ----
static const uint8_t PIN_BTN_UP = 2;
static const uint8_t PIN_BTN_DOWN = 3;
static const uint8_t PIN_BTN_SEL = 4;
static const uint8_t PIN_SOLENOID = 8;
static const uint8_t PIN_SERVO = 9;
static const uint8_t PIN_SD_CS = 10;

// Page-mode SSD1306 128x64 HW I2C — ~128B buffer
U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

Servo g_servo;
bool g_useServo = true;
bool g_pressed = false;
uint8_t g_pressAngle = 70;
uint8_t g_restAngle = 20;
uint8_t g_pressDurationMs = 40;
uint16_t g_latencyMs = 40;

// Host mirror
char g_hostMacro[21] = "-";
uint8_t g_hostState = 0;
uint32_t g_hostFrame = 0;
uint32_t g_pressCount = 0;
bool g_hostConnected = false;
unsigned long g_lastHostMs = 0;

// SD / standalone
bool g_sdOk = false;
enum PlayMode : uint8_t { MODE_IDLE, MODE_HOST_SYNC, MODE_STANDALONE };
PlayMode g_playMode = MODE_IDLE;
bool g_standalonePaused = false;

File g_macroFile;
float g_macroFps = 240.0f;
uint32_t g_macroCount = 0;
uint32_t g_nextFrame = 0;
uint8_t g_nextFlags = 0;
bool g_haveNext = false;
uint32_t g_eventIndex = 0;
unsigned long g_startMicros = 0;
int32_t g_latencyFrames = 0;
char g_localMacro[21] = "";

// File list (tiny — Uno RAM)
static const uint8_t MAX_FILES = 8;
static const uint8_t NAME_LEN = 13; // 8.3 + NUL
char g_files[MAX_FILES][NAME_LEN];
uint8_t g_fileCount = 0;
uint8_t g_fileSel = 0;

// UI
enum Page : uint8_t {
  PAGE_STATUS = 0,
  PAGE_MACROS,
  PAGE_TEST,
  PAGE_DURATION,
  PAGE_LATENCY,
  PAGE_ANGLES,
  PAGE_CONTROL,
  PAGE_COUNT
};
const char* const PAGE_TITLE[PAGE_COUNT] = {
  "Status", "Macros", "Test", "Duration", "Latency", "Angles", "Control"
};
uint8_t g_page = PAGE_STATUS;
bool g_dirty = true;
uint8_t g_angleEdit = 0; // 0 press, 1 rest

uint8_t g_btnPrev = 0x07;
unsigned long g_btnMs = 0;

// ---- Actuator ----
void applyRelease() {
  if (g_useServo) g_servo.write(g_restAngle);
  else digitalWrite(PIN_SOLENOID, LOW);
  g_pressed = false;
}

void applyPress() {
  if (g_useServo) g_servo.write(g_pressAngle);
  else digitalWrite(PIN_SOLENOID, HIGH);
  g_pressed = true;
}

void doTestPress() {
  applyPress();
  delay(g_pressDurationMs);
  applyRelease();
  g_pressCount++;
  g_dirty = true;
}

// ---- Config on SD ----
struct CfgBlob {
  char magic[4]; // CFG1
  uint16_t latencyMs;
  uint8_t duration;
  uint8_t pressAng;
  uint8_t restAng;
  uint8_t mode; // 1 servo
  char lastMacro[21];
};

void saveConfig() {
  if (!g_sdOk) return;
  CfgBlob c;
  memcpy(c.magic, "CFG1", 4);
  c.latencyMs = g_latencyMs;
  c.duration = g_pressDurationMs;
  c.pressAng = g_pressAngle;
  c.restAng = g_restAngle;
  c.mode = g_useServo ? 1 : 0;
  memset(c.lastMacro, 0, sizeof(c.lastMacro));
  strncpy(c.lastMacro, g_localMacro, 20);
  File f = SD.open("/peko.cfg", FILE_WRITE);
  if (!f) return;
  f.seek(0);
  f.write((uint8_t*)&c, sizeof(c));
  f.close();
}

void loadConfig() {
  if (!g_sdOk) return;
  File f = SD.open("/peko.cfg", FILE_READ);
  if (!f) return;
  CfgBlob c;
  if (f.read((uint8_t*)&c, sizeof(c)) == (int)sizeof(c) && memcmp(c.magic, "CFG1", 4) == 0) {
    g_latencyMs = c.latencyMs;
    g_pressDurationMs = c.duration;
    g_pressAngle = c.pressAng;
    g_restAngle = c.restAng;
    g_useServo = c.mode != 0;
    strncpy(g_localMacro, c.lastMacro, 20);
    g_localMacro[20] = 0;
  }
  f.close();
}

void refreshFileList() {
  g_fileCount = 0;
  if (!g_sdOk) return;
  File dir = SD.open("/macros");
  if (!dir) {
    SD.mkdir("/macros");
    dir = SD.open("/macros");
  }
  if (!dir) return;
  while (true) {
    File e = dir.openNextFile();
    if (!e) break;
    if (!e.isDirectory()) {
      const char* n = e.name();
      // Accept *.pam (8.3 names on some cards)
      size_t len = strlen(n);
      if (len >= 4) {
        const char* ext = n + len - 4;
        if ((ext[0] == '.' || ext[0] == '.') &&
            (ext[1] == 'p' || ext[1] == 'P') &&
            (ext[2] == 'a' || ext[2] == 'A') &&
            (ext[3] == 'm' || ext[3] == 'M')) {
          if (g_fileCount < MAX_FILES) {
            strncpy(g_files[g_fileCount], n, NAME_LEN - 1);
            g_files[g_fileCount][NAME_LEN - 1] = 0;
            g_fileCount++;
          }
        }
      }
    }
    e.close();
  }
  dir.close();
  if (g_fileSel >= g_fileCount) g_fileSel = 0;
}

bool readNextEvent() {
  if (!g_macroFile) return false;
  uint8_t buf[5];
  if (g_macroFile.read(buf, 5) != 5) {
    g_haveNext = false;
    return false;
  }
  g_nextFrame = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) | ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
  g_nextFlags = buf[4];
  g_haveNext = true;
  g_eventIndex++;
  return true;
}

void closeMacro() {
  if (g_macroFile) g_macroFile.close();
  g_haveNext = false;
  g_playMode = MODE_IDLE;
  g_standalonePaused = false;
  applyRelease();
}

bool openLocalMacro(const char* name) {
  closeMacro();
  char path[32];
  snprintf(path, sizeof(path), "/macros/%s", name);
  g_macroFile = SD.open(path, FILE_READ);
  if (!g_macroFile) return false;
  char magic[4];
  if (g_macroFile.read((uint8_t*)magic, 4) != 4 || memcmp(magic, "PAM1", 4) != 0) {
    closeMacro();
    return false;
  }
  uint8_t hdr[8];
  if (g_macroFile.read(hdr, 8) != 8) {
    closeMacro();
    return false;
  }
  memcpy(&g_macroFps, hdr, 4);
  memcpy(&g_macroCount, hdr + 4, 4);
  if (g_macroFps < 1.0f) g_macroFps = 240.0f;
  g_eventIndex = 0;
  g_latencyFrames = (int32_t)((g_latencyMs / 1000.0f) * g_macroFps + 0.5f);
  strncpy(g_localMacro, name, 20);
  g_localMacro[20] = 0;
  saveConfig();
  if (!readNextEvent()) {
    closeMacro();
    return false;
  }
  return true;
}

void startStandalone() {
  if (!g_haveNext && g_localMacro[0]) {
    if (!openLocalMacro(g_localMacro)) return;
  }
  if (!g_haveNext) return;
  // Rewind events: reopen
  char name[21];
  strncpy(name, g_localMacro, 20);
  name[20] = 0;
  if (!openLocalMacro(name)) return;
  g_playMode = MODE_STANDALONE;
  g_standalonePaused = false;
  g_pressCount = 0;
  g_startMicros = micros();
  g_dirty = true;
}

void fireFlags(uint8_t flags) {
  // Only jump + P1 for single actuator
  if (flags & 0x02) return; // p2
  if (((flags >> 2) & 0x03) != 0) return; // non-jump
  if (flags & 0x01) {
    applyPress();
    g_pressCount++;
  } else {
    applyRelease();
  }
}

void serviceStandalone() {
  if (g_playMode != MODE_STANDALONE || g_standalonePaused || !g_haveNext) return;
  unsigned long elapsed = micros() - g_startMicros;
  // target time for next event, minus latency
  int32_t dueFrame = (int32_t)g_nextFrame - g_latencyFrames;
  if (dueFrame < 0) dueFrame = 0;
  unsigned long dueUs = (unsigned long)((dueFrame * 1000000.0f) / g_macroFps);
  if (elapsed < dueUs) return;
  fireFlags(g_nextFlags);
  if (!readNextEvent()) {
    applyRelease();
    g_playMode = MODE_IDLE;
    g_dirty = true;
  }
}

void serviceHostSync(uint32_t frame) {
  if (g_playMode != MODE_HOST_SYNC || !g_haveNext) return;
  int32_t sendAt = (int32_t)g_nextFrame - g_latencyFrames;
  while (g_haveNext && (int32_t)frame >= sendAt) {
    fireFlags(g_nextFlags);
    if (!readNextEvent()) {
      applyRelease();
      g_playMode = MODE_IDLE;
      break;
    }
    sendAt = (int32_t)g_nextFrame - g_latencyFrames;
  }
  g_dirty = true;
}

// ---- Serial helpers ----
bool readExact(uint8_t* buf, int n, unsigned long timeoutMs) {
  unsigned long start = millis();
  int got = 0;
  while (got < n) {
    if (Serial.available() > 0) buf[got++] = (uint8_t)Serial.read();
    else if (millis() - start > timeoutMs) return false;
  }
  return true;
}

bool handleFileUpload() {
  uint8_t n;
  if (!readExact(&n, 1, 80)) return false;
  if (n == 0 || n > 20) return false;
  char name[21];
  if (!readExact((uint8_t*)name, n, 100)) return false;
  name[n] = 0;
  uint8_t szb[4];
  if (!readExact(szb, 4, 80)) return false;
  uint32_t size = (uint32_t)szb[0] | ((uint32_t)szb[1] << 8) | ((uint32_t)szb[2] << 16) | ((uint32_t)szb[3] << 24);
  if (size == 0 || size > 512000UL) return false;
  if (!g_sdOk) return false;
  SD.mkdir("/macros");
  char path[32];
  snprintf(path, sizeof(path), "/macros/%s", name);
  // Ensure .pam
  if (!strstr(name, ".pam") && !strstr(name, ".PAM")) {
    snprintf(path, sizeof(path), "/macros/%s.pam", name);
  }
  File out = SD.open(path, FILE_WRITE);
  if (!out) return false;
  out.seek(0);
  Serial.println(F("ACK"));
  uint32_t left = size;
  uint8_t chunk[32];
  while (left > 0) {
    uint8_t want = left > sizeof(chunk) ? sizeof(chunk) : (uint8_t)left;
    if (!readExact(chunk, want, 500)) {
      out.close();
      return false;
    }
    out.write(chunk, want);
    left -= want;
  }
  out.close();
  refreshFileList();
  g_dirty = true;
  return true;
}

void handleSerial() {
  while (Serial.available() > 0) {
    int cmd = Serial.read();
    if (cmd < 0) return;
    switch (cmd) {
      case 'H':
        g_hostConnected = true;
        g_lastHostMs = millis();
        Serial.println(F("ACK"));
        g_dirty = true;
        break;
      case 'P':
        applyPress(); g_pressCount++; g_lastHostMs = millis(); g_hostConnected = true;
        Serial.println(F("OK")); g_dirty = true; break;
      case 'R':
        applyRelease(); g_lastHostMs = millis(); Serial.println(F("OK")); break;
      case 'T':
        doTestPress(); g_lastHostMs = millis(); Serial.println(F("OK")); break;
      case 'S':
        g_useServo = true; applyRelease(); saveConfig(); Serial.println(F("ACK")); g_dirty = true; break;
      case 'O':
        g_useServo = false; applyRelease(); saveConfig(); Serial.println(F("ACK")); g_dirty = true; break;
      case 'A': {
        uint8_t v; if (!readExact(&v, 1, 50) || v > 180) { Serial.println(F("ERR")); break; }
        g_pressAngle = v; saveConfig(); Serial.println(F("ACK")); g_dirty = true; break;
      }
      case 'B': {
        uint8_t v; if (!readExact(&v, 1, 50) || v > 180) { Serial.println(F("ERR")); break; }
        g_restAngle = v; if (!g_pressed) g_servo.write(g_restAngle);
        saveConfig(); Serial.println(F("ACK")); g_dirty = true; break;
      }
      case 'D': {
        uint8_t v; if (!readExact(&v, 1, 50) || v < 10) { Serial.println(F("ERR")); break; }
        g_pressDurationMs = v; saveConfig(); Serial.println(F("ACK")); g_dirty = true; break;
      }
      case 'N': {
        uint8_t n; if (!readExact(&n, 1, 50)) { Serial.println(F("ERR")); break; }
        if (n > 20) n = 20;
        uint8_t tmp[20];
        if (n && !readExact(tmp, n, 80)) { Serial.println(F("ERR")); break; }
        memcpy(g_hostMacro, tmp, n); g_hostMacro[n] = 0;
        if (!n) { g_hostMacro[0] = '-'; g_hostMacro[1] = 0; }
        g_lastHostMs = millis(); g_hostConnected = true;
        Serial.println(F("ACK")); g_dirty = true; break;
      }
      case 'U': {
        uint8_t buf[9];
        if (!readExact(buf, 9, 50)) { Serial.println(F("ERR")); break; }
        g_hostState = buf[0];
        g_hostFrame = (uint32_t)buf[1] | ((uint32_t)buf[2] << 8) | ((uint32_t)buf[3] << 16) | ((uint32_t)buf[4] << 24);
        g_pressCount = (uint32_t)buf[5] | ((uint32_t)buf[6] << 8) | ((uint32_t)buf[7] << 16) | ((uint32_t)buf[8] << 24);
        g_lastHostMs = millis(); g_hostConnected = true;
        if (g_playMode == MODE_HOST_SYNC) serviceHostSync(g_hostFrame);
        g_dirty = true;
        break;
      }
      case 'F':
        if (handleFileUpload()) Serial.println(F("OK"));
        else Serial.println(F("ERR"));
        break;
      case '\r':
      case '\n':
        break;
      default:
        Serial.println(F("ERR"));
        break;
    }
  }
}

const char* stateName(uint8_t s) {
  switch (s) {
    case 1: return "READY";
    case 2: return "PLAY";
    case 3: return "DONE";
    case 4: return "PAUSE";
    case 5: return "ERR";
    default: return "IDLE";
  }
}

void drawScreen() {
  u8g2.firstPage();
  do {
    u8g2.setFont(u8g2_font_5x8_tr);
    u8g2.setCursor(0, 8);
    u8g2.print('>');
    u8g2.print(PAGE_TITLE[g_page]);
    u8g2.drawHLine(0, 9, 128);

    u8g2.setCursor(0, 20);
    switch (g_page) {
      case PAGE_STATUS:
        u8g2.print(F("Host:")); u8g2.print(g_hostConnected ? F("OK") : F("--"));
        u8g2.print(' '); u8g2.print(stateName(g_hostState));
        u8g2.setCursor(0, 30);
        u8g2.print(F("H:")); u8g2.print(g_hostMacro);
        u8g2.setCursor(0, 40);
        u8g2.print(F("L:")); u8g2.print(g_localMacro[0] ? g_localMacro : "-");
        u8g2.setCursor(0, 50);
        u8g2.print(F("F:")); u8g2.print(g_hostFrame);
        u8g2.print(F(" P:")); u8g2.print(g_pressCount);
        u8g2.setCursor(0, 60);
        if (g_playMode == MODE_STANDALONE) u8g2.print(F("Solo"));
        else if (g_playMode == MODE_HOST_SYNC) u8g2.print(F("Sync"));
        else u8g2.print(g_sdOk ? F("SD OK") : F("No SD"));
        if (g_standalonePaused) u8g2.print(F(" PAUSE"));
        break;
      case PAGE_MACROS:
        if (!g_sdOk) { u8g2.print(F("No SD card")); break; }
        if (!g_fileCount) { u8g2.print(F("Empty /macros")); break; }
        for (uint8_t i = 0; i < g_fileCount && i < 4; i++) {
          uint8_t idx = (g_fileSel + i) % g_fileCount;
          u8g2.setCursor(0, 20 + i * 10);
          u8g2.print(idx == g_fileSel ? '>' : ' ');
          u8g2.print(g_files[idx]);
        }
        u8g2.setCursor(0, 60);
        u8g2.print(F("Sel=load  hold=start"));
        break;
      case PAGE_TEST:
        u8g2.print(F("Sel = test press"));
        u8g2.setCursor(0, 30);
        u8g2.print(g_useServo ? F("SERVO") : F("SOLENOID"));
        u8g2.setCursor(0, 40);
        u8g2.print(F("Dur ")); u8g2.print(g_pressDurationMs); u8g2.print(F("ms"));
        break;
      case PAGE_DURATION:
        u8g2.print(F("Up/Dn duration"));
        u8g2.setCursor(0, 35);
        u8g2.print(g_pressDurationMs); u8g2.print(F(" ms"));
        u8g2.setCursor(0, 50); u8g2.print(F("Sel=save"));
        break;
      case PAGE_LATENCY:
        u8g2.print(F("Up/Dn latency"));
        u8g2.setCursor(0, 35);
        u8g2.print(g_latencyMs); u8g2.print(F(" ms"));
        u8g2.setCursor(0, 50); u8g2.print(F("Sel=save"));
        break;
      case PAGE_ANGLES:
        u8g2.print(g_angleEdit == 0 ? F("Edit PRESS") : F("Edit REST"));
        u8g2.setCursor(0, 30);
        u8g2.print(F("P ")); u8g2.print(g_pressAngle);
        u8g2.print(F("  R ")); u8g2.print(g_restAngle);
        u8g2.setCursor(0, 50); u8g2.print(F("Sel=toggle/save"));
        break;
      case PAGE_CONTROL:
        u8g2.print(F("Up=PAUSE Dn=RESUME"));
        u8g2.setCursor(0, 30);
        u8g2.print(F("Sel=STOP host"));
        u8g2.setCursor(0, 40);
        u8g2.print(F("Long Sel=solo START"));
        break;
    }
  } while (u8g2.nextPage());
  g_dirty = false;
}

void handleButtons() {
  unsigned long now = millis();
  if (now - g_btnMs < 35) return;
  uint8_t cur = 0;
  if (digitalRead(PIN_BTN_UP) == LOW) cur |= 1;
  if (digitalRead(PIN_BTN_DOWN) == LOW) cur |= 2;
  if (digitalRead(PIN_BTN_SEL) == LOW) cur |= 4;
  uint8_t pressed = cur & ~g_btnPrev;
  g_btnPrev = cur;
  if (!pressed) return;
  g_btnMs = now;

  if (pressed & 1) { // UP
    if (g_page == PAGE_MACROS && g_fileCount) {
      g_fileSel = (g_fileSel + g_fileCount - 1) % g_fileCount;
    } else if (g_page == PAGE_DURATION) {
      if (g_pressDurationMs < 200) g_pressDurationMs += 5;
    } else if (g_page == PAGE_LATENCY) {
      if (g_latencyMs < 250) g_latencyMs += 5;
    } else if (g_page == PAGE_ANGLES) {
      uint8_t& a = g_angleEdit ? g_restAngle : g_pressAngle;
      if (a < 180) a++;
    } else if (g_page == PAGE_CONTROL) {
      Serial.println(F("!PAUSE"));
      g_standalonePaused = true;
      if (g_playMode == MODE_STANDALONE) applyRelease();
    } else {
      g_page = (g_page + PAGE_COUNT - 1) % PAGE_COUNT;
    }
    g_dirty = true;
  }

  if (pressed & 2) { // DOWN
    if (g_page == PAGE_MACROS && g_fileCount) {
      g_fileSel = (g_fileSel + 1) % g_fileCount;
    } else if (g_page == PAGE_DURATION) {
      if (g_pressDurationMs > 10) g_pressDurationMs -= 5;
    } else if (g_page == PAGE_LATENCY) {
      if (g_latencyMs > 0) g_latencyMs -= 5;
    } else if (g_page == PAGE_ANGLES) {
      uint8_t& a = g_angleEdit ? g_restAngle : g_pressAngle;
      if (a > 0) a--;
    } else if (g_page == PAGE_CONTROL) {
      Serial.println(F("!RESUME"));
      g_standalonePaused = false;
      if (g_playMode == MODE_STANDALONE) g_startMicros = micros(); // rough resume
    } else {
      g_page = (g_page + 1) % PAGE_COUNT;
    }
    g_dirty = true;
  }

  if (pressed & 4) { // SELECT
    if (g_page == PAGE_TEST) {
      doTestPress();
    } else if (g_page == PAGE_DURATION || g_page == PAGE_LATENCY) {
      saveConfig();
    } else if (g_page == PAGE_ANGLES) {
      g_angleEdit ^= 1;
      saveConfig();
      applyRelease();
    } else if (g_page == PAGE_MACROS && g_fileCount) {
      if (openLocalMacro(g_files[g_fileSel])) {
        // Arm host-sync if PC connected, else wait for START
        if (g_hostConnected) g_playMode = MODE_HOST_SYNC;
        else g_playMode = MODE_IDLE;
        g_dirty = true;
      }
    } else if (g_page == PAGE_CONTROL) {
      Serial.println(F("!STOP"));
      closeMacro();
    } else if (g_page == PAGE_STATUS) {
      // START standalone from frame 0
      startStandalone();
    } else {
      g_page = (g_page + 1) % PAGE_COUNT;
    }
    g_dirty = true;
  }
}

void setup() {
  pinMode(PIN_SOLENOID, OUTPUT);
  digitalWrite(PIN_SOLENOID, LOW);
  pinMode(PIN_BTN_UP, INPUT_PULLUP);
  pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
  pinMode(PIN_BTN_SEL, INPUT_PULLUP);

  g_servo.attach(PIN_SERVO);
  g_servo.write(g_restAngle);

  u8g2.begin();
  u8g2.setFont(u8g2_font_5x8_tr);

  Serial.begin(115200);
  delay(150);

  g_sdOk = SD.begin(PIN_SD_CS);
  if (g_sdOk) {
    SD.mkdir("/macros");
    loadConfig();
    refreshFileList();
    if (g_localMacro[0]) {
      // Prefer last macro but don't auto-play
      openLocalMacro(g_localMacro);
      g_playMode = MODE_IDLE;
    }
  }

  Serial.println(F("ACK"));
  g_dirty = true;
}

void loop() {
  handleSerial();
  handleButtons();
  serviceStandalone();

  if (g_hostConnected && millis() - g_lastHostMs > 3000) {
    g_hostConnected = false;
    g_dirty = true;
  }
  if (g_dirty) drawScreen();
}
