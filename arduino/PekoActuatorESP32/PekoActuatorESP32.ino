/*
 * Peko Actuator — ESP32 primary firmware (3 solenoid channels)
 *
 * Hardware (DevKit V1 / custom PCB):
 *   CH0/1/2 MOSFET gates  GPIO 25 / 26 / 27  (3.3V → logic-level MOSFETs)
 *   Buttons UP/DN/SEL     GPIO 32 / 33 / 34  (34 input-only, use external pull-up)
 *   OLED I2C              SDA 21, SCL 22
 *   microSD SPI           CS 5, MOSI 23, MISO 19, SCK 18
 *   Optical sync (TEMT6000 / LDR module analog)  GPIO 36 (ADC1_CH0)
 *   Optional servo        GPIO 13 (ENABLE_SERVO)
 *
 * Power: 12V solenoids on ≥3A PSU; buck 12→5V for ESP32 5V pin (or USB).
 *        Common GND. Never drive coils from ESP32 3.3V rail.
 *
 * Libraries: U8g2, SD, WiFi, WebServer, ESPmDNS, WiFiUdp, BLE (built-in)
 * Board: ESP32 Dev Module, 115200 baud.
 *
 * Web UI: SoftAP "PekoActuator" / pass "pekopeko"  →  http://192.168.4.1
 *         or STA if /wifi.cfg on SD contains ssid/pass (mDNS pekopresser.local).
 *         Serves polished PWA from SD /www (copy from web/dist or data/www).
 *         JSON API + CORS + WebSocket status on :81. Full OLED menu (v2.5) mirrors web UI. UDP 42150. BLE GATT sync.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClient.h>
#include <WiFiServer.h>
#include <WiFiUdp.h>
#include <ESPmDNS.h>
#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <string.h>
#include <math.h>
#include "mbedtls/sha1.h"
#include "PekoSync.h"
#include "PekoSchedule.h"

// #define ENABLE_SERVO 1
#ifdef ENABLE_SERVO
#include <ESP32Servo.h>
Servo g_servo;
static const uint8_t PIN_SERVO = 13;
#endif

static const uint8_t PIN_CH[3] = {25, 26, 27};
static const uint8_t PIN_BTN_UP = 32, PIN_BTN_DOWN = 33, PIN_BTN_SEL = 34;
static const uint8_t PIN_SD_CS = 5;
static const uint8_t PIN_OPTICAL = 36; // ADC
static const uint8_t NUM_CH = 3;

U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
WebServer server(80);
WiFiUDP g_udp;
WiFiServer g_wsServer(81);
WiFiClient g_wsClient;
bool g_wsActive = false;

// Wireless sync
uint8_t g_syncMode = SYNC_BOTH; // Wireless / Light / Both
int16_t g_wirelessLatencyMs = 0; // compensation applied on wireless START
uint32_t g_wirelessStartFrame = 0;
bool g_bleConnected = false;
BLECharacteristic* g_bleChar = nullptr;
bool g_fineCorrectArm = false;
unsigned long g_fineCorrectUntil = 0;

PekoSchedule g_sched;
bool g_usePreciseSched = true;
uint32_t g_releaseLeadUs = 0;
uint16_t g_fixedBufferMs = 10; // 0=off; absorb net jitter
IPAddress g_syncPeerIp;
uint16_t g_syncPeerPort = 0;
bool g_haveSyncPeer = false;

uint8_t g_pressDurationMs = 35;
uint16_t g_latencyMs[3] = {40, 40, 40};
bool g_down[3] = {false, false, false};
uint8_t g_mapBtn[3] = {2, 3, 1};
uint8_t g_mapP2[3] = {0, 0, 0};
uint8_t g_preset = 0;

char g_hostMacro[21] = "-";
uint8_t g_hostState = 0;
uint32_t g_hostFrame = 0, g_pressCount = 0;
uint32_t g_chPresses[3] = {0, 0, 0};
bool g_hostConnected = false;
unsigned long g_lastHostMs = 0;

bool g_sdOk = false;
enum PlayMode : uint8_t { MODE_IDLE, MODE_HOST_SYNC, MODE_STANDALONE };
PlayMode g_playMode = MODE_IDLE;
bool g_soloPaused = false;

File g_macroFile;
float g_macroFps = 240.f;
uint32_t g_macroCount = 0, g_eventIndex = 0;
uint32_t g_nextFrame = 0;
uint8_t g_nextFlags = 0, g_nextCh = 0xFF;
bool g_haveNext = false, g_pam2 = false;
unsigned long g_startMicros = 0;
char g_localMacro[21] = "";

// Practice mode
uint32_t g_pracStartFrame = 0, g_pracEndFrame = 0xFFFFFFFFu;
float g_slowMo = 1.0f; // 1.0 = realtime, 0.5 = half speed
uint8_t g_pracStartPct = 0, g_pracEndPct = 100;

// Optical sync
bool g_opticalEnabled = true;
uint16_t g_opticalThreshold = 1800; // ADC mid; tune on device
bool g_waitingFlash = false;
unsigned long g_flashWaitStart = 0;

// Stats
uint32_t g_attempts = 0;
uint8_t g_bestPercent = 0;
uint8_t g_lastPercent = 0;

static const uint8_t MAX_FILES = 16, NAME_LEN = 24;
char g_files[MAX_FILES][NAME_LEN];
uint8_t g_fileCount = 0, g_fileSel = 0;

enum Page : uint8_t {
  PAGE_STATUS, PAGE_MACROS, PAGE_TEST, PAGE_MAP, PAGE_DURATION,
  PAGE_LAT, PAGE_PRACTICE, PAGE_STATS, PAGE_CTRL, PAGE_COUNT
};
const char* const PAGE_TITLE[PAGE_COUNT] = {
  "Status", "Macros", "Test", "Map", "Duration",
  "Latency", "Practice", "Stats", "Control"
};
uint8_t g_page = 0, g_editCh = 0, g_pracField = 0; // g_page unused (OLED menu owns nav)
bool g_dirty = true;
bool g_wsPushNow = false;
bool g_bleEnabled = true;
uint8_t g_btnPrev = 0x07;
unsigned long g_btnMs = 0;
unsigned long g_testReleaseAt = 0;
uint8_t g_testCh = 0;
const char* FIRMWARE_VERSION = "2.6.2";

struct CfgBlob {
  char magic[4]; // CFG5 (CFG4 still loadable)
  uint8_t duration, preset;
  uint8_t mapBtn[3], mapP2[3];
  uint16_t latency[3];
  char lastMacro[21];
  uint8_t pracStartPct, pracEndPct;
  float slowMo;
  uint8_t opticalEn;
  uint16_t opticalThr;
  uint8_t syncMode;
  int16_t wirelessLatencyMs;
  // CFG5 timing
  uint32_t leadUs[3];
  uint16_t kickMs;
  uint8_t holdDuty;
  uint8_t kickHoldEn;
  uint32_t releaseLeadUs;
  uint8_t preciseSched;
  // CFG6
  uint16_t fixedBufferMs;
  // CFG7 quiet mode
  uint8_t quietEn[3];
  uint16_t quietKickMs;
  uint8_t quietHoldPct;
  uint16_t quietRampMs;
  uint8_t quietSoftPct;
  uint16_t quietSoftAfterMs;
};

struct StatsBlob {
  char magic[4]; // STA1
  uint32_t attempts;
  uint32_t chPresses[3];
  uint8_t bestPercent;
};

void applyCh(uint8_t ch, bool down) {
  if (ch >= NUM_CH) return;
  g_sched.drive(ch, down);
  g_down[ch] = down;
}

void releaseAll() {
  g_sched.releaseAll();
  for (uint8_t i = 0; i < NUM_CH; i++) g_down[i] = false;
}

void doTest(uint8_t ch) {
  applyCh(ch, true);
  delay(g_pressDurationMs);
  applyCh(ch, false);
  g_pressCount++;
  g_chPresses[ch]++;
  g_dirty = true;
}

void applyPreset(uint8_t p) {
  g_preset = p;
  if (p == 1) {
    g_mapBtn[0] = 1; g_mapP2[0] = 0;
    g_mapBtn[1] = 1; g_mapP2[1] = 1;
    g_mapBtn[2] = 2; g_mapP2[2] = 0;
  } else {
    g_mapBtn[0] = 2; g_mapP2[0] = 0;
    g_mapBtn[1] = 3; g_mapP2[1] = 0;
    g_mapBtn[2] = 1; g_mapP2[2] = 0;
  }
}

uint8_t resolveChannel(uint8_t flags, uint8_t storedCh) {
  if (storedCh < NUM_CH) return storedCh;
  uint8_t btn = ((flags >> 2) & 3) + 1;
  uint8_t p2 = (flags & 0x02) ? 1 : 0;
  for (uint8_t ch = 0; ch < NUM_CH; ch++) {
    if (g_mapBtn[ch] == btn && g_mapP2[ch] == p2) return ch;
  }
  return 0xFF;
}

void saveStats() {
  if (!g_sdOk) return;
  StatsBlob s;
  memcpy(s.magic, "STA1", 4);
  s.attempts = g_attempts;
  memcpy(s.chPresses, g_chPresses, sizeof(g_chPresses));
  s.bestPercent = g_bestPercent;
  File f = SD.open("/stats.bin", FILE_WRITE);
  if (!f) return;
  f.seek(0);
  f.write((uint8_t*)&s, sizeof(s));
  f.close();
}

void loadStats() {
  if (!g_sdOk) return;
  File f = SD.open("/stats.bin", FILE_READ);
  if (!f) return;
  StatsBlob s;
  if (f.read((uint8_t*)&s, sizeof(s)) == (int)sizeof(s) && memcmp(s.magic, "STA1", 4) == 0) {
    g_attempts = s.attempts;
    memcpy(g_chPresses, s.chPresses, sizeof(g_chPresses));
    g_bestPercent = s.bestPercent;
  }
  f.close();
}

void saveConfig() {
  if (!g_sdOk) return;
  CfgBlob c;
  memset(&c, 0, sizeof(c));
  memcpy(c.magic, "CFG7", 4);
  c.duration = g_pressDurationMs;
  c.preset = g_preset;
  memcpy(c.mapBtn, g_mapBtn, 3);
  memcpy(c.mapP2, g_mapP2, 3);
  // Keep ms latency mirror for older UIs
  for (uint8_t i = 0; i < 3; i++) g_latencyMs[i] = g_sched.leadMs(i);
  memcpy(c.latency, g_latencyMs, sizeof(g_latencyMs));
  strncpy(c.lastMacro, g_localMacro, 20);
  c.pracStartPct = g_pracStartPct;
  c.pracEndPct = g_pracEndPct;
  c.slowMo = g_slowMo;
  c.opticalEn = g_opticalEnabled ? 1 : 0;
  c.opticalThr = g_opticalThreshold;
  c.syncMode = g_syncMode;
  c.wirelessLatencyMs = g_wirelessLatencyMs;
  memcpy(c.leadUs, g_sched.leadUs, sizeof(c.leadUs));
  c.kickMs = g_sched.kickMs;
  c.holdDuty = g_sched.holdDuty;
  c.kickHoldEn = g_sched.kickHoldEn ? 1 : 0;
  c.releaseLeadUs = g_sched.releaseLeadUs;
  c.preciseSched = g_usePreciseSched ? 1 : 0;
  c.fixedBufferMs = g_fixedBufferMs;
  for (uint8_t i = 0; i < 3; i++) c.quietEn[i] = g_sched.quietEn[i] ? 1 : 0;
  c.quietKickMs = g_sched.quietKickMs;
  c.quietHoldPct = g_sched.quietHoldPct;
  c.quietRampMs = g_sched.quietRampMs;
  c.quietSoftPct = g_sched.quietSoftPct;
  c.quietSoftAfterMs = g_sched.quietSoftAfterMs;
  File f = SD.open("/peko.cfg", FILE_WRITE);
  if (!f) return;
  f.seek(0);
  f.write((uint8_t*)&c, sizeof(c));
  f.close();
}

void loadConfig() {
  if (!g_sdOk) return;
  File f = SD.open("/peko.cfg", FILE_READ);
  if (!f) { applyPreset(0); return; }
  CfgBlob c;
  int n = f.read((uint8_t*)&c, sizeof(c));
  f.close();
  bool ok = n >= 20 && (memcmp(c.magic, "CFG7", 4) == 0 || memcmp(c.magic, "CFG6", 4) == 0 || memcmp(c.magic, "CFG5", 4) == 0 || memcmp(c.magic, "CFG4", 4) == 0 || memcmp(c.magic, "CFG3", 4) == 0 || memcmp(c.magic, "CFG2", 4) == 0);
  if (ok) {
    g_pressDurationMs = c.duration;
    g_preset = c.preset;
    memcpy(g_mapBtn, c.mapBtn, 3);
    memcpy(g_mapP2, c.mapP2, 3);
    memcpy(g_latencyMs, c.latency, sizeof(g_latencyMs));
    for (uint8_t i = 0; i < 3; i++) g_sched.setLeadMs(i, g_latencyMs[i]);
    strncpy(g_localMacro, c.lastMacro, 20);
    g_localMacro[20] = 0;
    if (memcmp(c.magic, "CFG2", 4) != 0) {
      g_pracStartPct = c.pracStartPct;
      g_pracEndPct = c.pracEndPct ? c.pracEndPct : 100;
      g_slowMo = (c.slowMo > 0.05f && c.slowMo <= 2.0f) ? c.slowMo : 1.0f;
      g_opticalEnabled = c.opticalEn != 0;
      if (c.opticalThr > 100) g_opticalThreshold = c.opticalThr;
    }
    if ((memcmp(c.magic, "CFG4", 4) == 0 || memcmp(c.magic, "CFG5", 4) == 0) && n >= 48) {
      if (c.syncMode <= SYNC_BOTH) g_syncMode = c.syncMode;
      g_wirelessLatencyMs = c.wirelessLatencyMs;
    }
    if ((memcmp(c.magic, "CFG5", 4) == 0 || memcmp(c.magic, "CFG6", 4) == 0) && n >= 48) {
      memcpy(g_sched.leadUs, c.leadUs, sizeof(g_sched.leadUs));
      for (uint8_t i = 0; i < 3; i++) g_latencyMs[i] = g_sched.leadMs(i);
      g_sched.kickMs = c.kickMs ? c.kickMs : 8;
      g_sched.holdDuty = c.holdDuty ? c.holdDuty : 140;
      g_sched.kickHoldEn = c.kickHoldEn != 0;
      g_sched.releaseLeadUs = c.releaseLeadUs;
      g_usePreciseSched = c.preciseSched != 0;
      if ((memcmp(c.magic, "CFG6", 4) == 0 || memcmp(c.magic, "CFG7", 4) == 0) && n >= 52) {
        if (c.fixedBufferMs <= 50) g_fixedBufferMs = c.fixedBufferMs;
      }
      if (memcmp(c.magic, "CFG7", 4) == 0 && n >= (int)sizeof(CfgBlob)) {
        for (uint8_t i = 0; i < 3; i++) g_sched.quietEn[i] = c.quietEn[i] != 0;
        if (c.quietKickMs <= 40) g_sched.quietKickMs = c.quietKickMs ? c.quietKickMs : 6;
        if (c.quietHoldPct <= 100) g_sched.quietHoldPct = c.quietHoldPct ? c.quietHoldPct : 45;
        if (c.quietRampMs <= 40) g_sched.quietRampMs = c.quietRampMs;
        if (c.quietSoftPct <= 100) g_sched.quietSoftPct = c.quietSoftPct ? c.quietSoftPct : 28;
        if (c.quietSoftAfterMs <= 80) g_sched.quietSoftAfterMs = c.quietSoftAfterMs ? c.quietSoftAfterMs : 10;
      }
    }
  } else {
    applyPreset(0);
  }
}

void refreshFileList() {
  g_fileCount = 0;
  if (!g_sdOk) return;
  File dir = SD.open("/macros");
  if (!dir) { SD.mkdir("/macros"); dir = SD.open("/macros"); }
  if (!dir) return;
  while (true) {
    File e = dir.openNextFile();
    if (!e) break;
    if (!e.isDirectory()) {
      const char* n = e.name();
      size_t len = strlen(n);
      if (len >= 4) {
        const char* ext = n + len - 4;
        if (strcasecmp(ext, ".pam") == 0 && g_fileCount < MAX_FILES) {
          strncpy(g_files[g_fileCount], n, NAME_LEN - 1);
          g_files[g_fileCount][NAME_LEN - 1] = 0;
          g_fileCount++;
        }
      }
    }
    e.close();
  }
  dir.close();
  if (g_fileSel >= g_fileCount) g_fileSel = 0;
}

void closeMacro() {
  if (g_macroFile) g_macroFile.close();
  g_haveNext = false;
  g_playMode = MODE_IDLE;
  g_soloPaused = false;
  g_waitingFlash = false;
  g_sched.stop();
  g_sched.clear();
  g_sched.clearLive();
  releaseAll();
}

bool readNextEvent() {
  if (!g_macroFile) return false;
  if (g_pam2) {
    uint8_t buf[6];
    if (g_macroFile.read(buf, 6) != 6) { g_haveNext = false; return false; }
    g_nextFrame = (uint32_t)buf[0] | ((uint32_t)buf[1]<<8) | ((uint32_t)buf[2]<<16) | ((uint32_t)buf[3]<<24);
    g_nextFlags = buf[4];
    g_nextCh = buf[5];
  } else {
    uint8_t buf[5];
    if (g_macroFile.read(buf, 5) != 5) { g_haveNext = false; return false; }
    g_nextFrame = (uint32_t)buf[0] | ((uint32_t)buf[1]<<8) | ((uint32_t)buf[2]<<16) | ((uint32_t)buf[3]<<24);
    g_nextFlags = buf[4];
    g_nextCh = 0xFF;
  }
  g_haveNext = true;
  g_eventIndex++;
  return true;
}

void computePracticeWindow() {
  // Approximate end from event count if pct-based
  uint32_t last = 0;
  // Use already-known count: assume frames roughly span 0..count*avg — better: scan if needed
  // For pct we use last loaded macro's max frame from header scan when opened
  g_pracStartFrame = 0;
  g_pracEndFrame = 0xFFFFFFFFu;
}

bool openLocalMacro(const char* name) {
  closeMacro();
  char path[40];
  snprintf(path, sizeof(path), "/macros/%s", name);
  g_macroFile = SD.open(path, FILE_READ);
  if (!g_macroFile) return false;
  char magic[4];
  if (g_macroFile.read((uint8_t*)magic, 4) != 4) { closeMacro(); return false; }
  g_pam2 = (memcmp(magic, "PAM2", 4) == 0);
  if (!g_pam2 && memcmp(magic, "PAM1", 4) != 0) { closeMacro(); return false; }
  uint8_t hdr[8];
  if (g_macroFile.read(hdr, 8) != 8) { closeMacro(); return false; }
  memcpy(&g_macroFps, hdr, 4);
  memcpy(&g_macroCount, hdr + 4, 4);
  if (g_macroFps < 1.f) g_macroFps = 240.f;
  g_eventIndex = 0;

  // Find max frame for practice % window (scan events)
  uint32_t maxFrame = 0;
  size_t evSize = g_pam2 ? 6 : 5;
  size_t dataStart = g_macroFile.position();
  for (uint32_t i = 0; i < g_macroCount; i++) {
    uint8_t b[6];
    if (g_macroFile.read(b, evSize) != (int)evSize) break;
    uint32_t fr = (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
    if (fr > maxFrame) maxFrame = fr;
  }
  g_macroFile.seek(dataStart);
  g_pracStartFrame = (uint32_t)((g_pracStartPct / 100.0f) * maxFrame);
  g_pracEndFrame = (g_pracEndPct >= 100) ? 0xFFFFFFFFu
                  : (uint32_t)((g_pracEndPct / 100.0f) * maxFrame);

  // Skip events before practice start
  g_eventIndex = 0;
  g_haveNext = false;
  while (readNextEvent()) {
    if (g_nextFrame >= g_pracStartFrame) break;
  }
  if (!g_haveNext) { closeMacro(); return false; }

  strncpy(g_localMacro, name, 20); g_localMacro[20] = 0;
  saveConfig();
  return true;
}

void fireEvent(uint8_t flags, uint8_t storedCh) {
  uint8_t ch = resolveChannel(flags, storedCh);
  if (ch >= NUM_CH) return;
  bool down = (flags & 0x01) != 0;
  applyCh(ch, down);
  if (down) { g_pressCount++; g_chPresses[ch]++; }
}

/** Precompute absolute-relative schedule from the currently opened macro. */
bool buildScheduleFromOpenMacro() {
  g_sched.clear();
  if (!g_macroFile) return false;
  size_t dataStart = 12;
  g_macroFile.seek(dataStart);
  size_t evSize = g_pam2 ? 6 : 5;
  float fpsEff = g_macroFps * g_slowMo;
  if (fpsEff < 1.f) fpsEff = 1.f;
  double usPerFrame = 1000000.0 / fpsEff;
  for (uint32_t i = 0; i < g_macroCount; i++) {
    uint8_t b[6];
    if (g_macroFile.read(b, evSize) != (int)evSize) break;
    uint32_t fr = (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
    uint8_t flags = b[4];
    uint8_t stored = g_pam2 ? b[5] : 0xFF;
    if (fr < g_pracStartFrame) continue;
    if (fr > g_pracEndFrame) break;
    uint8_t ch = resolveChannel(flags, stored);
    if (ch >= NUM_CH) continue;
    bool down = (flags & 0x01) != 0;
    int64_t lead = down ? (int64_t)g_sched.leadUs[ch] : (int64_t)g_sched.releaseLeadUs;
    int64_t dueRel = (int64_t)(((double)((int64_t)fr - (int64_t)g_pracStartFrame) * usPerFrame) - (double)lead);
    if (dueRel < 0) dueRel = 0;
    if (!g_sched.pushRelative(dueRel, ch, down, fr)) break;
  }
  g_sched.sortByDue();
  // Rewind file cursor for legacy path compatibility
  g_macroFile.seek(dataStart);
  g_eventIndex = 0;
  g_haveNext = false;
  while (readNextEvent()) {
    if (g_nextFrame >= g_pracStartFrame) break;
  }
  return g_sched.count > 0;
}


bool opticalFlashSeen() {
  int v = analogRead(PIN_OPTICAL);
  // TEMT6000 / LDR modules: flash = bright = higher ADC (or invert if module inverted)
  return v >= (int)g_opticalThreshold;
}

void beginAttemptClock() {
  g_waitingFlash = false;
  g_attempts++;
  saveStats();
  int64_t start = esp_timer_get_time();
  int32_t compUs = (int32_t)g_wirelessLatencyMs * 1000;
  if (compUs != 0) start -= (int64_t)compUs;
  g_startMicros = (unsigned long)start;
  if (g_usePreciseSched) {
    if (g_sched.count == 0) buildScheduleFromOpenMacro();
    // Re-relativize if needed: clear and rebuild for clean relative dues
    buildScheduleFromOpenMacro();
    g_sched.armAbsolute(start);
  }
  g_dirty = true;
}

void startStandalone() {
  if (!g_localMacro[0]) return;
  char name[21]; strncpy(name, g_localMacro, 20); name[20]=0;
  if (!openLocalMacro(name)) return;
  g_playMode = MODE_STANDALONE;
  g_soloPaused = false;
  g_pressCount = 0;
  g_wirelessStartFrame = g_pracStartFrame;
  // Manual/web start: Light or Both wait for flash; Wireless-only starts immediately
  bool waitLight = g_opticalEnabled && (g_syncMode == SYNC_LIGHT || g_syncMode == SYNC_BOTH);
  if (waitLight && g_syncMode == SYNC_LIGHT) {
    g_waitingFlash = true;
    g_flashWaitStart = millis();
  } else if (waitLight && g_syncMode == SYNC_BOTH) {
    // Both without wireless packet yet: wait for light (web/OLED manual)
    g_waitingFlash = true;
    g_flashWaitStart = millis();
  } else {
    beginAttemptClock();
  }
  g_dirty = true;
}

void sendSyncAck(IPAddress ip, uint16_t port, const PekoSyncPacket& req) {
  PekoSyncPacket ack = req;
  ack.type = PKS_ACK;
  // Keep req.timestampMs so the PC can measure RTT (echo).
  // Stash device millis into latencyCompMs only for DISCOVER/PING replies.
  if (req.type == PKS_DISCOVER || req.type == PKS_PING) {
    ack.latencyCompMs = (int16_t)(millis() & 0x7FFF);
  }
  g_udp.beginPacket(ip, port);
  g_udp.write((uint8_t*)&ack, sizeof(ack));
  g_udp.endPacket();
}

void applyWirelessStart(const PekoSyncPacket& pkt) {
  if (g_syncMode == SYNC_LIGHT) return; // light-only: ignore wireless start
  if (!g_localMacro[0]) return;
  char name[21]; strncpy(name, g_localMacro, 20); name[20]=0;
  // Override practice start from packet when practice checkpoint / start frame provided
  if (pkt.startPct > 0 && pkt.startPct < 100) g_pracStartPct = pkt.startPct;
  if (!openLocalMacro(name)) return;
  if (pkt.startFrame > 0) {
    // Seek to wireless start frame within already-opened macro
    g_macroFile.seek(12); // after PAM header
    g_eventIndex = 0;
    g_haveNext = false;
    g_pracStartFrame = pkt.startFrame;
    while (readNextEvent()) {
      if (g_nextFrame >= g_pracStartFrame) break;
    }
  }
  g_wirelessStartFrame = g_pracStartFrame;
  g_playMode = MODE_STANDALONE;
  g_soloPaused = false;
  g_pressCount = 0;
  g_sched.lateCount = 0;
  g_sched.clearLive();
  // Map START onto device clock. Prefer NTP offset when available.
  int32_t packetCompUs = (int32_t)(pkt.latencyCompMs + g_wirelessLatencyMs) * 1000;
  buildScheduleFromOpenMacro();
  int64_t start;
  if (g_sched.clockSynced && pkt.timestampMs != 0) {
    // timestampMs on START is still client ms; convert with offset from TimeSync (µs)
    // Approximate: treat packet time as "now on client" → device start = now_device
    // and apply lead compensation only (offset already aligns ongoing beacons).
    start = esp_timer_get_time() - (int64_t)packetCompUs;
  } else {
    start = esp_timer_get_time() - (int64_t)packetCompUs;
  }
  g_startMicros = (unsigned long)start;
  g_waitingFlash = false;
  g_attempts++;
  saveStats();
  if (g_usePreciseSched) g_sched.armAbsolute(start);
  if (g_syncMode == SYNC_BOTH && g_opticalEnabled) {
    g_fineCorrectArm = true;
    g_fineCorrectUntil = millis() + 400;
  } else {
    g_fineCorrectArm = false;
  }
  g_dirty = true;
}

void applyWirelessStop(bool hard) {
  (void)hard;
  g_soloPaused = true;
  g_sched.setPaused(true);
  releaseAll();
  if (hard) closeMacro();
  g_dirty = true;
}

void applyWirelessResume() {
  g_soloPaused = false;
  g_sched.setPaused(false);
  if (g_playMode == MODE_STANDALONE && !g_usePreciseSched) g_startMicros = micros();
  g_dirty = true;
}

void handleUdpSync() {
  int n = g_udp.parsePacket();
  if (n < (int)sizeof(PekoSyncPacket)) {
    if (n > 0) { while (g_udp.available()) g_udp.read(); }
    return;
  }
  PekoSyncPacket pkt;
  if (g_udp.read((uint8_t*)&pkt, sizeof(pkt)) != (int)sizeof(pkt)) return;
  if (!pekoMagicOk(pkt)) return;
  IPAddress rip = g_udp.remoteIP();
  uint16_t rport = g_udp.remotePort();
  g_syncPeerIp = rip; g_syncPeerPort = rport; g_haveSyncPeer = true;

  if (pkt.type == PKS_DISCOVER || pkt.type == PKS_PING) {
    sendSyncAck(rip, rport, pkt);
    return;
  }
  if (pkt.type == PKS_TIMESYNC) {
    // t1 = pkt.timestampMs (client send us32)
    uint32_t t1 = pkt.timestampMs;
    uint32_t t2 = pekoUs32();
    PekoSyncPacket ack = pkt;
    ack.type = PKS_ACK;
    ack.timestampMs = t1;
    uint32_t t3 = pekoUs32();
    ack.attempt = t2;
    ack.levelId = t3;
    g_udp.beginPacket(rip, rport);
    g_udp.write((uint8_t*)&ack, sizeof(ack));
    g_udp.endPacket();
    return;
  }
  if (pkt.type == PKS_INPUTECHO) {
    // Calib echo: flags low 3 bits = channel
    if (g_sched.calibActive && g_sched.calibAwaitEdge) {
      g_sched.noteEcho(esp_timer_get_time());
    }
    sendSyncAck(rip, rport, pkt);
    return;
  }
  if (pkt.type == PKS_FRAMEBEACON) {
    // Drift correction: client frame/time → nudge schedule if mid-attempt
    if (g_sched.running && g_sched.clockSynced && g_macroFps > 1.f) {
      // expected device time for this frame relative to attempt
      float fpsEff = g_macroFps * g_slowMo;
      if (fpsEff < 1.f) fpsEff = 1.f;
      int64_t expectedRel = (int64_t)(((double)((int64_t)pkt.startFrame - (int64_t)g_pracStartFrame) * 1000000.0) / fpsEff);
      int64_t expectedAbs = g_sched.attemptStartUs + expectedRel;
      int64_t now = esp_timer_get_time();
      int64_t err = now - expectedAbs;
      // Only gently correct large drift (>2 ms)
      if (err > 2000 || err < -2000) {
        g_sched.shiftStart(g_sched.attemptStartUs + err / 2);
      }
    }
    return;
  }
  if (pkt.type == PKS_SCHEDPRESS) {
    uint8_t ch = pkt.flags & 0x07;
    bool down = (pkt.flags & 0x80) != 0;
    acceptSchedPress(ch, down, pkt.timestampMs, pkt.startFrame);
    sendSyncAck(rip, rport, pkt);
    return;
  }
  if (pkt.type == PKS_START) {
    applyWirelessStart(pkt);
    sendSyncAck(rip, rport, pkt);
    return;
  }
  if (pkt.type == PKS_STOP) {
    applyWirelessStop((pkt.flags & 0x01) != 0);
    g_sched.stop();
    sendSyncAck(rip, rport, pkt);
    return;
  }
  if (pkt.type == PKS_RESUME) {
    applyWirelessResume();
    g_sched.setPaused(false);
    sendSyncAck(rip, rport, pkt);
    return;
  }
}

// BLE GATT — Nordic-UART-like custom UUIDs (documented in README)
#define PEKO_BLE_SERVICE_UUID        "70656b6f-0001-4000-8000-00805f9b34fb"
#define PEKO_BLE_CHAR_UUID           "70656b6f-0002-4000-8000-00805f9b34fb"

class PekoBleCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {
    String v = c->getValue();
    if (v.length() < (int)sizeof(PekoSyncPacket)) return;
    PekoSyncPacket pkt;
    memcpy(&pkt, v.c_str(), sizeof(pkt));
    if (!pekoMagicOk(pkt)) return;
    if (pkt.type == PKS_START) applyWirelessStart(pkt);
    else if (pkt.type == PKS_STOP) applyWirelessStop((pkt.flags & 0x01) != 0);
    else if (pkt.type == PKS_RESUME) applyWirelessResume();
    // Keep original timestampMs for client RTT if any
    pkt.type = PKS_ACK;
    c->setValue((uint8_t*)&pkt, sizeof(pkt));
    c->notify();
  }
};

class PekoBleServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer*) override { g_bleConnected = true; g_dirty = true; }
  void onDisconnect(BLEServer* s) override {
    g_bleConnected = false; g_dirty = true;
    s->startAdvertising();
  }
};

void setupBle() {
  BLEDevice::init("PekoPresser");
  BLEServer* server = BLEDevice::createServer();
  server->setCallbacks(new PekoBleServerCallbacks());
  BLEService* svc = server->createService(PEKO_BLE_SERVICE_UUID);
  g_bleChar = svc->createCharacteristic(
    PEKO_BLE_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_WRITE_NR | BLECharacteristic::PROPERTY_NOTIFY
  );
  g_bleChar->setCallbacks(new PekoBleCallbacks());
  g_bleChar->addDescriptor(new BLE2902());
  svc->start();
  BLEAdvertising* adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(PEKO_BLE_SERVICE_UUID);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
}

void serviceStandalone() {
  if (g_playMode != MODE_STANDALONE || g_soloPaused) {
    if (g_soloPaused) g_sched.setPaused(true);
    return;
  }
  g_sched.setPaused(false);
  if (g_waitingFlash) {
    if (opticalFlashSeen() || (millis() - g_flashWaitStart > 8000)) {
      beginAttemptClock();
    }
    return;
  }
  if (g_fineCorrectArm && millis() < g_fineCorrectUntil && opticalFlashSeen()) {
    // Light fine-correct: re-zero the schedule clock
    int64_t now = esp_timer_get_time();
    g_sched.shiftStart(now);
    g_startMicros = (unsigned long)now;
    g_fineCorrectArm = false;
  } else if (g_fineCorrectArm && millis() >= g_fineCorrectUntil) {
    g_fineCorrectArm = false;
  }

  // Precise path: FreeRTOS task owns firing; just watch completion + calib/optical
  if (g_usePreciseSched) {
    if (g_sched.calibActive) {
      if (strncmp(g_sched.lastCalib.mode, "echo", 4) != 0) {
        if (g_sched.calibAwaitEdge && opticalFlashSeen()) g_sched.noteOpticalEdge();
      }
      g_sched.tickCalib();
      if (!g_sched.calibActive && g_sched.lastCalib.ok) {
        for (uint8_t i = 0; i < 3; i++) g_latencyMs[i] = g_sched.leadMs(i);
        saveConfig();
        g_dirty = true;
      }
      return;
    }
    if (!g_sched.running && g_sched.cursor >= g_sched.count && g_sched.count > 0) {
      releaseAll();
      g_playMode = MODE_IDLE;
      g_dirty = true;
    }
    return;
  }

  // Legacy polling path (fallback)
  if (!g_haveNext) return;
  if (g_nextFrame > g_pracEndFrame) {
    releaseAll(); g_playMode = MODE_IDLE; g_dirty = true; return;
  }
  uint8_t ch = resolveChannel(g_nextFlags, g_nextCh);
  uint32_t lead = (ch < NUM_CH) ? g_sched.leadUs[ch] : g_sched.leadUs[0];
  float fpsEff = g_macroFps * g_slowMo;
  if (fpsEff < 1.f) fpsEff = 1.f;
  double usPerFrame = 1000000.0 / fpsEff;
  int64_t dueRel = (int64_t)(((double)((int64_t)g_nextFrame - (int64_t)g_pracStartFrame) * usPerFrame) - (double)lead);
  if (dueRel < 0) dueRel = 0;
  if ((int64_t)(esp_timer_get_time() - (int64_t)g_startMicros) < dueRel) return;
  fireEvent(g_nextFlags, g_nextCh);
  if (!readNextEvent() || g_nextFrame > g_pracEndFrame) {
    releaseAll(); g_playMode = MODE_IDLE; g_dirty = true;
  }
}

void serviceHostSync(uint32_t frame) {
  if (g_playMode != MODE_HOST_SYNC || !g_haveNext) return;
  while (g_haveNext) {
    if (g_nextFrame > g_pracEndFrame) { releaseAll(); g_playMode = MODE_IDLE; break; }
    uint8_t ch = resolveChannel(g_nextFlags, g_nextCh);
    uint16_t lat = (ch < NUM_CH) ? g_latencyMs[ch] : g_latencyMs[0];
    float fpsEff = g_macroFps * g_slowMo;
    if (fpsEff < 1.f) fpsEff = 1.f;
    int32_t lead = (int32_t)((lat / 1000.0f) * fpsEff + 0.5f);
    int32_t sendAt = (int32_t)g_nextFrame - lead;
    if ((int32_t)frame < sendAt) break;
    fireEvent(g_nextFlags, g_nextCh);
    if (!readNextEvent()) { releaseAll(); g_playMode = MODE_IDLE; break; }
  }
  g_dirty = true;
}

bool readExact(uint8_t* buf, int n, unsigned long timeoutMs) {
  unsigned long start = millis();
  int got = 0;
  while (got < n) {
    if (Serial.available() > 0) buf[got++] = (uint8_t)Serial.read();
    else if (millis() - start > timeoutMs) return false;
  }
  return true;
}

uint8_t readChannelOr0() {
  uint8_t ch = 0;
  if (!readExact(&ch, 1, 30)) ch = 0;
  if (ch >= NUM_CH) ch = 0;
  return ch;
}

bool handleFileUploadSerial() {
  uint8_t n;
  if (!readExact(&n, 1, 80) || n == 0 || n > 20) return false;
  char name[21];
  if (!readExact((uint8_t*)name, n, 100)) return false;
  name[n] = 0;
  uint8_t szb[4];
  if (!readExact(szb, 4, 80)) return false;
  uint32_t size = (uint32_t)szb[0]|((uint32_t)szb[1]<<8)|((uint32_t)szb[2]<<16)|((uint32_t)szb[3]<<24);
  if (!g_sdOk || size == 0 || size > 1024000UL) return false;
  SD.mkdir("/macros");
  char path[40];
  snprintf(path, sizeof(path), "/macros/%s", name);
  if (!strstr(name, ".pam") && !strstr(name, ".PAM"))
    snprintf(path, sizeof(path), "/macros/%s.pam", name);
  File out = SD.open(path, FILE_WRITE);
  if (!out) return false;
  out.seek(0);
  Serial.println(F("ACK"));
  uint32_t left = size;
  uint8_t chunk[64];
  while (left) {
    uint8_t want = left > sizeof(chunk) ? sizeof(chunk) : (uint8_t)left;
    if (!readExact(chunk, want, 800)) { out.close(); return false; }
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
        g_hostConnected = true; g_lastHostMs = millis();
        Serial.println(F("ACK3")); g_dirty = true; break;
      case 'P': {
        uint8_t ch = readChannelOr0();
        applyCh(ch, true); g_pressCount++; g_chPresses[ch]++;
        g_lastHostMs = millis(); g_hostConnected = true;
        Serial.println(F("OK")); g_dirty = true; break;
      }
      case 'R': {
        uint8_t ch = readChannelOr0();
        applyCh(ch, false); g_lastHostMs = millis(); Serial.println(F("OK")); break;
      }
      case 'E': {
        uint8_t flags; uint8_t body[8];
        if (!readExact(&flags,1,50)||!readExact(body,8,50)){Serial.println(F("ERR"));break;}
        uint8_t ch = flags & 0x07;
        bool down = (flags & 0x80) != 0;
        uint32_t tgt = (uint32_t)body[0]|((uint32_t)body[1]<<8)|((uint32_t)body[2]<<16)|((uint32_t)body[3]<<24);
        uint32_t fr = (uint32_t)body[4]|((uint32_t)body[5]<<8)|((uint32_t)body[6]<<16)|((uint32_t)body[7]<<24);
        acceptSchedPress(ch, down, tgt, fr);
        g_lastHostMs = millis(); g_hostConnected = true;
        Serial.println(F("OK")); g_dirty = true; break;
      }
      case 'T': {
        uint8_t ch = readChannelOr0();
        doTest(ch); g_lastHostMs = millis(); Serial.println(F("OK")); break;
      }
      case 'D': {
        uint8_t v; if (!readExact(&v,1,50)||v<10){Serial.println(F("ERR"));break;}
        g_pressDurationMs=v; saveConfig(); Serial.println(F("ACK")); g_dirty=true; break;
      }
      case 'L': {
        uint8_t ch; uint8_t ms[2];
        if (!readExact(&ch,1,50)||!readExact(ms,2,50)||ch>=NUM_CH){Serial.println(F("ERR"));break;}
        g_latencyMs[ch]=(uint16_t)ms[0]|((uint16_t)ms[1]<<8);
        g_sched.setLeadMs(ch, g_latencyMs[ch]);
        saveConfig(); Serial.println(F("ACK")); g_dirty=true; break;
      }
      case 'M': {
        uint8_t buf[3];
        if (!readExact(buf,3,50)||buf[0]>=NUM_CH||buf[1]<1||buf[1]>3){Serial.println(F("ERR"));break;}
        g_mapBtn[buf[0]]=buf[1]; g_mapP2[buf[0]]=buf[2]?1:0; g_preset=2;
        saveConfig(); Serial.println(F("ACK")); g_dirty=true; break;
      }
      case 'C': {
        uint8_t p; if (!readExact(&p,1,50)){Serial.println(F("ERR"));break;}
        applyPreset(p==1?1:0); saveConfig(); Serial.println(F("ACK")); g_dirty=true; break;
      }
      case 'N': {
        uint8_t n; if (!readExact(&n,1,50)){Serial.println(F("ERR"));break;}
        if (n>20) n=20;
        uint8_t tmp[20];
        if (n && !readExact(tmp,n,80)){Serial.println(F("ERR"));break;}
        memcpy(g_hostMacro,tmp,n); g_hostMacro[n]=0;
        if (!n){g_hostMacro[0]='-';g_hostMacro[1]=0;}
        g_lastHostMs=millis(); g_hostConnected=true;
        Serial.println(F("ACK")); g_dirty=true; break;
      }
      case 'U': {
        uint8_t buf[9];
        if (!readExact(buf,9,50)){Serial.println(F("ERR"));break;}
        g_hostState=buf[0];
        g_hostFrame=(uint32_t)buf[1]|((uint32_t)buf[2]<<8)|((uint32_t)buf[3]<<16)|((uint32_t)buf[4]<<24);
        g_pressCount=(uint32_t)buf[5]|((uint32_t)buf[6]<<8)|((uint32_t)buf[7]<<16)|((uint32_t)buf[8]<<24);
        g_lastHostMs=millis(); g_hostConnected=true;
        if (g_playMode==MODE_HOST_SYNC) serviceHostSync(g_hostFrame);
        g_dirty=true; break;
      }
      case 'F':
        if (handleFileUploadSerial()) Serial.println(F("OK")); else Serial.println(F("ERR"));
        break;
      case 'Q': { // practice: startPct, endPct, slowMo*100
        uint8_t b[3];
        if (!readExact(b,3,50)){Serial.println(F("ERR"));break;}
        g_pracStartPct=b[0]; g_pracEndPct=b[1]?b[1]:100;
        g_slowMo = b[2] / 100.0f; if (g_slowMo < 0.1f) g_slowMo=0.1f;
        saveConfig(); Serial.println(F("ACK")); g_dirty=true; break;
      }
      case 'G': { // progress percent from mod
        uint8_t p; if (!readExact(&p,1,50)){Serial.println(F("ERR"));break;}
        g_lastPercent=p;
        if (p > g_bestPercent) { g_bestPercent=p; saveStats(); }
        Serial.println(F("ACK")); g_dirty=true; break;
      }
      case 'Y': { // optical enable 0/1 + threshold u16
        uint8_t en; uint8_t thr[2];
        if (!readExact(&en,1,50)||!readExact(thr,2,50)){Serial.println(F("ERR"));break;}
        g_opticalEnabled = en!=0;
        g_opticalThreshold = (uint16_t)thr[0]|((uint16_t)thr[1]<<8);
        saveConfig(); Serial.println(F("ACK")); g_dirty=true; break;
      }
      case 'Z': // arm optical wait (mod about to flash)
        g_waitingFlash = g_opticalEnabled;
        g_flashWaitStart = millis();
        Serial.println(F("ACK")); g_dirty=true; break;
      case 'W': // start/arm solo from loaded local macro
        startStandalone();
        Serial.println(F("ACK")); g_dirty=true; break;
      case 'K': // kill/stop
        closeMacro();
        Serial.println(F("ACK")); g_dirty=true; break;
      case 'O':
        Serial.println(F("ACK")); break;
      case '\r': case '\n': break;
      default: Serial.println(F("ERR")); break;
    }
  }
}

const char* stateName(uint8_t s) {
  switch (s) { case 1: return "READY"; case 2: return "PLAY"; case 3: return "DONE";
    case 4: return "PAUSE"; case 5: return "ERR"; default: return "IDLE"; }
}
const char* btnName(uint8_t b) {
  switch (b) { case 2: return "L"; case 3: return "R"; default: return "J"; }
}



/** targetUs32 = low 32 bits of absolute device µs for the intended press (before lead). */
void acceptSchedPress(uint8_t ch, bool down, uint32_t targetUs32, uint32_t frame) {
  if (ch >= NUM_CH) return;
  int64_t now = esp_timer_get_time();
  int64_t target = (now & ~0xFFFFFFFFLL) | (int64_t)targetUs32;
  // unwrap near wrap
  if (target - now > 0x40000000LL) target -= 0x100000000LL;
  if (now - target > 0x40000000LL) target += 0x100000000LL;
  int64_t lead = down ? (int64_t)g_sched.leadUs[ch] : (int64_t)g_sched.releaseLeadUs;
  int64_t due = target - lead;
  g_sched.enqueueLiveAbsolute(due, ch, down, frame);
  if (down) { g_pressCount++; g_chPresses[ch]++; }
  g_dirty = true;
}

void notifyUi() {
  g_dirty = true;
  g_wsPushNow = true;
}

void notifyConfigChanged() {
  saveConfig();
  notifyUi();
}

void factoryReset() {
  if (g_sdOk) {
    if (SD.exists("/peko.cfg")) SD.remove("/peko.cfg");
    if (SD.exists("/wifi.cfg")) SD.remove("/wifi.cfg");
    if (SD.exists("/peko.sta")) SD.remove("/peko.sta");
  }
  applyPreset(0);
  g_pressDurationMs = 35;
  g_pracStartPct = 0; g_pracEndPct = 100; g_slowMo = 1.0f;
  g_opticalEnabled = true; g_opticalThreshold = 1800;
  g_syncMode = SYNC_BOTH; g_wirelessLatencyMs = 0;
  for (uint8_t i = 0; i < 3; i++) { g_sched.leadUs[i] = 40000; g_latencyMs[i] = 40; g_chPresses[i] = 0; }
  g_sched.kickMs = 8; g_sched.holdDuty = 140; g_sched.kickHoldEn = true;
  for (uint8_t i = 0; i < 3; i++) g_sched.quietEn[i] = false;
  g_sched.quietKickMs = 6; g_sched.quietHoldPct = 45; g_sched.quietRampMs = 5;
  g_sched.quietSoftPct = 28; g_sched.quietSoftAfterMs = 10;
  g_sched.releaseLeadUs = 0; g_usePreciseSched = true;
  g_fixedBufferMs = 10;
  g_sched.lateCount = 0;
  g_attempts = 0; g_bestPercent = 0; g_lastPercent = 0;
  g_localMacro[0] = 0;
  closeMacro();
  saveConfig();
  saveStats();
  g_wsPushNow = true;
  g_dirty = true;
}

void setBleAdvertising(bool on) {
  g_bleEnabled = on;
  if (on) BLEDevice::startAdvertising();
  else {
    BLEDevice::getAdvertising()->stop();
  }
}

void switchWifiAp() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP("PekoActuator", "pekopeko");
  g_wsPushNow = true;
  g_dirty = true;
}

void switchWifiStaFromCfg() {
  if (!g_sdOk || !SD.exists("/wifi.cfg")) return;
  File f = SD.open("/wifi.cfg", FILE_READ);
  if (!f) return;
  String ssid = f.readStringUntil('\n'); ssid.trim();
  String pass = f.readStringUntil('\n'); pass.trim();
  f.close();
  if (!ssid.length()) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  g_wsPushNow = true;
  g_dirty = true;
}

#include "PekoOledMenu.h"

void drawScreen() { PekoOled::tick(); /* tick draws when dirty */ }

void handleButtons() {
  // Button polling lives inside PekoOled::tick()
}

// --------------- Web UI ---------------
static const char PAGE_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head><meta name=viewport content="width=device-width,initial-scale=1">
<title>Peko Actuator</title>
<style>
body{font-family:system-ui,sans-serif;background:#0f1419;color:#e7ecf1;margin:0;padding:16px}
h1{font-size:1.2rem;margin:0 0 12px}
.card{background:#1a2332;border-radius:10px;padding:12px;margin:0 0 12px}
button,select,input{font-size:1rem;padding:8px 12px;margin:4px 4px 4px 0;border-radius:8px;border:0}
button{background:#3d8bfd;color:#fff}
button.danger{background:#c44}
label{display:block;margin:8px 0 4px;font-size:.85rem;opacity:.8}
input[type=range]{width:100%}
.row{display:flex;flex-wrap:wrap;gap:6px;align-items:center}
pre{white-space:pre-wrap;font-size:.8rem;opacity:.9}
</style></head><body>
<h1>Peko Actuator</h1>
<div class=card><div class=row>
<button onclick="api('/api/start')">Start</button>
<button onclick="api('/api/stop')" class=danger>Stop</button>
<button onclick="api('/api/pause')">Pause</button>
<button onclick="api('/api/resume')">Resume</button>
</div></div>
<div class=card>
<label>Macro</label>
<select id=macro></select>
<button onclick="pick()">Load</button>
<label>Upload .pam</label>
<input type=file id=file accept=.pam>
<button onclick="upload()">Upload</button>
</div>
<div class=card>
<label>Practice start % <span id=ps></span></label>
<input type=range id=pracStart min=0 max=99 value=0 oninput="ps.textContent=this.value">
<label>Practice end % <span id=pe></span></label>
<input type=range id=pracEnd min=1 max=100 value=100 oninput="pe.textContent=this.value">
<label>Slow-mo × <span id=sm></span></label>
<input type=range id=slow min=10 max=200 value=100 oninput="sm.textContent=(this.value/100).toFixed(2)">
<label>Map preset</label>
<select id=preset><option value=0>Platformer L/R/J</option><option value=1>2-player jumps</option></select>
<label><input type=checkbox id=opt checked> Optical sync (light sensor)</label>
<label>Sync mode</label>
<select id=syncMode>
<option value=0>Wireless (UDP/BLE start)</option>
<option value=1>Light sensor only</option>
<option value=2>Both (wireless start + light fine-correct)</option>
</select>
<label>Wireless latency compensation (ms) <span id=wl></span></label>
<input type=range id=wlat min=-100 max=200 value=0 oninput="wl.textContent=this.value">
<button onclick="saveSettings()">Save settings</button>
</div>
<div class=card><pre id=st>…</pre></div>
<script>
async function api(u,opt){await fetch(u,opt||{}); refresh()}
async function refresh(){
  const j=await (await fetch('/api/status')).json();
  st.textContent=JSON.stringify(j,null,2);
  const sel=document.getElementById('macro');
  if(j.files && sel.options.length!==j.files.length){
    sel.innerHTML=j.files.map(f=>`<option>${f}</option>`).join('');
  }
  pracStart.value=j.pracStart; ps.textContent=j.pracStart;
  pracEnd.value=j.pracEnd; pe.textContent=j.pracEnd;
  slow.value=Math.round(j.slowMo*100); sm.textContent=j.slowMo.toFixed(2);
  preset.value=j.preset; opt.checked=!!j.optical;
  syncMode.value=j.syncMode; wlat.value=j.wirelessLatencyMs; wl.textContent=j.wirelessLatencyMs;
}
function pick(){api('/api/load?name='+encodeURIComponent(macro.value))}
async function upload(){
  const f=file.files[0]; if(!f) return;
  const fd=new FormData(); fd.append('file',f,f.name);
  await fetch('/api/upload',{method:'POST',body:fd}); refresh();
}
async function saveSettings(){
  const q=new URLSearchParams({
    start:pracStart.value,end:pracEnd.value,slow:slow.value,
    preset:preset.value,optical:opt.checked?'1':'0',
    syncMode:syncMode.value,wlat:wlat.value
  });
  await api('/api/settings?'+q.toString());
}
setInterval(refresh,2000); refresh();
</script></body></html>
)HTML";

void sendCors() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS,DELETE");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void handleOptions() {
  sendCors();
  server.send(204);
}

String contentTypeFor(const String& path) {
  if (path.endsWith(".html")) return "text/html";
  if (path.endsWith(".js")) return "application/javascript";
  if (path.endsWith(".css")) return "text/css";
  if (path.endsWith(".json") || path.endsWith(".webmanifest")) return "application/json";
  if (path.endsWith(".png")) return "image/png";
  if (path.endsWith(".svg")) return "image/svg+xml";
  if (path.endsWith(".ico")) return "image/x-icon";
  if (path.endsWith(".map")) return "application/json";
  return "text/plain";
}

bool serveWwwFile(String path) {
  if (!g_sdOk) return false;
  if (path == "/" || path == "") path = "/index.html";
  if (!path.startsWith("/")) path = "/" + path;
  // map URL path → /www/...
  String full = "/www" + path;
  if (!SD.exists(full)) {
    // SPA fallback
    if (!path.endsWith(".html") && path.indexOf('.') < 0) full = "/www/index.html";
    if (!SD.exists(full)) return false;
  }
  File f = SD.open(full, FILE_READ);
  if (!f) return false;
  sendCors();
  server.streamFile(f, contentTypeFor(full));
  f.close();
  return true;
}

void handleRoot() {
  if (serveWwwFile("/")) return;
  sendCors();
  server.send_P(200, "text/html", PAGE_HTML);
}

void handleStatic() {
  if (serveWwwFile(server.uri())) return;
  sendCors();
  server.send(404, "text/plain", "not found");
}

String statusJson() {
  String json = "{";
  json += "\"macro\":\"" + String(g_localMacro) + "\",";
  json += "\"playing\":" + String(g_playMode != MODE_IDLE ? "true" : "false") + ",";
  json += "\"paused\":" + String(g_soloPaused ? "true" : "false") + ",";
  json += "\"armed\":" + String((g_playMode != MODE_IDLE && !g_soloPaused) ? "true" : "false") + ",";
  json += "\"attempts\":" + String(g_attempts) + ",";
  json += "\"best\":" + String(g_bestPercent) + ",";
  json += "\"lastPercent\":" + String(g_lastPercent) + ",";
  json += "\"presses\":[" + String(g_chPresses[0]) + "," + String(g_chPresses[1]) + "," + String(g_chPresses[2]) + "],";
  json += "\"pracStart\":" + String(g_pracStartPct) + ",";
  json += "\"pracEnd\":" + String(g_pracEndPct) + ",";
  json += "\"slowMo\":" + String(g_slowMo, 2) + ",";
  json += "\"preset\":" + String(g_preset) + ",";
  json += "\"mapBtn\":[" + String(g_mapBtn[0]) + "," + String(g_mapBtn[1]) + "," + String(g_mapBtn[2]) + "],";
  json += "\"mapP2\":[" + String(g_mapP2[0]) + "," + String(g_mapP2[1]) + "," + String(g_mapP2[2]) + "],";
  json += "\"latency\":[" + String(g_latencyMs[0]) + "," + String(g_latencyMs[1]) + "," + String(g_latencyMs[2]) + "],";
  json += "\"optical\":" + String(g_opticalEnabled ? "true" : "false") + ",";
  json += "\"waitingFlash\":" + String(g_waitingFlash ? "true" : "false") + ",";
  json += "\"syncMode\":" + String(g_syncMode) + ",";
  json += "\"wirelessLatencyMs\":" + String(g_wirelessLatencyMs) + ",";
  json += "\"leadUs\":[" + String(g_sched.leadUs[0]) + "," + String(g_sched.leadUs[1]) + "," + String(g_sched.leadUs[2]) + "],";
  json += "\"kickMs\":" + String(g_sched.kickMs) + ",";
  json += "\"holdDuty\":" + String(g_sched.holdDuty) + ",";
  json += "\"kickHold\":" + String(g_sched.kickHoldEn ? "true" : "false") + ",";
  json += "\"releaseLeadUs\":" + String(g_sched.releaseLeadUs) + ",";
  json += "\"preciseSched\":" + String(g_usePreciseSched ? "true" : "false") + ",";
  json += "\"clockSynced\":" + String(g_sched.clockSynced ? "true" : "false") + ",";
  json += "\"clockRttUs\":" + String((int)g_sched.clockRttUs) + ",";
  json += "\"schedEvents\":" + String(g_sched.count) + ",";
  json += "\"calib\":{";
  json += "\"ok\":" + String(g_sched.lastCalib.ok ? "true" : "false") + ",";
  json += "\"active\":" + String(g_sched.calibActive ? "true" : "false") + ",";
  json += "\"ch\":" + String(g_sched.lastCalib.ch) + ",";
  json += "\"n\":" + String(g_sched.lastCalib.samples) + ",";
  json += "\"meanUs\":" + String(g_sched.lastCalib.meanUs) + ",";
  json += "\"stdUs\":" + String(g_sched.lastCalib.stdUs) + ",";
  json += "\"minUs\":" + String(g_sched.lastCalib.minUs) + ",";
  json += "\"maxUs\":" + String(g_sched.lastCalib.maxUs) + ",";
  json += "\"mode\":\"" + String(g_sched.lastCalib.mode) + "\"";
  json += "},";
  json += "\"ble\":" + String(g_bleConnected ? "true" : "false") + ",";
  json += "\"bleAdv\":" + String(g_bleEnabled ? "true" : "false") + ",";
  json += "\"opticalThr\":" + String(g_opticalThreshold) + ",";
  json += "\"version\":\"" + String(FIRMWARE_VERSION) + "\",";
  json += "\"frame\":" + String(g_hostFrame) + ",";
  json += "\"fixedBufferMs\":" + String(g_fixedBufferMs) + ",";
  json += "\"lateCount\":" + String(g_sched.lateCount) + ",";
  json += "\"quietEn\":[" + String(g_sched.quietEn[0] ? 1 : 0) + "," + String(g_sched.quietEn[1] ? 1 : 0) + "," + String(g_sched.quietEn[2] ? 1 : 0) + "],";
  json += "\"quietKickMs\":" + String(g_sched.quietKickMs) + ",";
  json += "\"quietHoldPct\":" + String(g_sched.quietHoldPct) + ",";
  json += "\"quietRampMs\":" + String(g_sched.quietRampMs) + ",";
  json += "\"quietSoftPct\":" + String(g_sched.quietSoftPct) + ",";
  json += "\"quietSoftAfterMs\":" + String(g_sched.quietSoftAfterMs) + ",";
  json += "\"ssid\":\"" + String(WiFi.getMode()==WIFI_AP ? "PekoActuator" : WiFi.SSID()) + "\",";
  json += "\"mdns\":\"pekopresser.local\",";
  json += "\"wifiMode\":\"" + String(WiFi.getMode()==WIFI_AP ? "AP" : "STA") + "\",";
  json += "\"ip\":\"" + (WiFi.getMode()==WIFI_AP ? WiFi.softAPIP().toString() : WiFi.localIP().toString()) + "\",";
  json += "\"files\":[";
  for (uint8_t i = 0; i < g_fileCount; i++) {
    if (i) json += ",";
    json += "\"" + String(g_files[i]) + "\"";
  }
  json += "]}";
  return json;
}

void handleStatus() {
  sendCors();
  server.send(200, "application/json", statusJson());
}

void handleApiStart() { startStandalone(); sendCors(); server.send(200, "application/json", "{\"ok\":true}"); }
void handleApiArm() {
  // Arm = load current macro + wait for wireless/light start without firing clock yet
  if (g_localMacro[0]) {
    char name[21]; strncpy(name, g_localMacro, 20); name[20]=0;
    openLocalMacro(name);
    g_playMode = MODE_STANDALONE;
    g_soloPaused = true;
    g_waitingFlash = false;
  }
  sendCors(); server.send(200, "application/json", "{\"ok\":true}");
}
void handleApiStop() { closeMacro(); sendCors(); server.send(200, "application/json", "{\"ok\":true}"); }
void handleApiPause() { g_soloPaused = true; releaseAll(); sendCors(); server.send(200, "application/json", "{\"ok\":true}"); }
void handleApiResume() { g_soloPaused = false; if (g_playMode==MODE_STANDALONE) g_startMicros = micros(); sendCors(); server.send(200, "application/json", "{\"ok\":true}"); }

void handleApiDelete() {
  sendCors();
  if (!server.hasArg("name")) { server.send(400, "application/json", "{\"ok\":false}"); return; }
  String name = server.arg("name");
  String path = "/macros/" + name;
  if (g_sdOk && SD.exists(path)) SD.remove(path);
  if (String(g_localMacro) == name) { g_localMacro[0] = 0; closeMacro(); }
  refreshFileList();
  g_dirty = true;
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleApiWifi() {
  sendCors();
  if (!g_sdOk) { server.send(500, "application/json", "{\"ok\":false,\"err\":\"no sd\"}"); return; }
  String ssid = server.hasArg("ssid") ? server.arg("ssid") : "";
  String pass = server.hasArg("pass") ? server.arg("pass") : "";
  if (!ssid.length()) { server.send(400, "application/json", "{\"ok\":false}"); return; }
  if (SD.exists("/wifi.cfg")) SD.remove("/wifi.cfg");
  File f = SD.open("/wifi.cfg", FILE_WRITE);
  if (!f) { server.send(500, "application/json", "{\"ok\":false}"); return; }
  f.println(ssid);
  f.println(pass);
  f.close();
  server.send(200, "application/json", "{\"ok\":true,\"reboot\":\"reconnect on next boot or STA join\"}");
  // Try joining now
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
}

void handleApiPress() {
  sendCors();
  int ch = server.hasArg("ch") ? server.arg("ch").toInt() : 0;
  int down = server.hasArg("down") ? server.arg("down").toInt() : 1;
  if (ch < 0 || ch >= NUM_CH) { server.send(400, "application/json", "{\"ok\":false}"); return; }
  applyCh((uint8_t)ch, down != 0);
  if (down) { g_pressCount++; g_chPresses[ch]++; }
  g_dirty = true;
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleUploadRaw() {
  sendCors();
  if (!g_sdOk) { server.send(500, "application/json", "{\"ok\":false}"); return; }
  String name = server.hasArg("name") ? server.arg("name") : "upload.pam";
  if (!name.endsWith(".pam") && !name.endsWith(".PAM")) name += ".pam";
  if (name.length() > 24) name = name.substring(0, 20) + ".pam";
  SD.mkdir("/macros");
  String path = "/macros/" + name;
  if (SD.exists(path)) SD.remove(path);
  File out = SD.open(path, FILE_WRITE);
  if (!out) { server.send(500, "text/plain", "open"); return; }
  // Body already in server — WebServer buffers small posts; use raw client when large
  WiFiClient client = server.client();
  // Prefer arg body if present
  if (server.hasArg("plain")) {
    out.print(server.arg("plain"));
  } else {
    // Read remaining content-length bytes
    int len = server.header("Content-Length").toInt();
    // After handler entry, body may already be consumed; use upload API path for big files.
    // For WinHTTP POST octet-stream, collect from current client buffer:
    unsigned long start = millis();
    int got = 0;
    while ((len <= 0 || got < len) && millis() - start < 8000) {
      while (client.available()) {
        out.write((uint8_t)client.read());
        got++;
        if (len > 0 && got >= len) break;
      }
      if (len > 0 && got >= len) break;
      if (len <= 0 && !client.available() && got > 0) break;
      delay(1);
    }
  }
  out.close();
  refreshFileList();
  strncpy(g_localMacro, name.c_str(), 20); g_localMacro[20] = 0;
  saveConfig();
  g_dirty = true;
  server.send(200, "text/plain", "OK");
}

void handleApiLoad() {
  sendCors();
  if (!server.hasArg("name")) { server.send(400, "application/json", "{\"ok\":false}"); return; }
  String name = server.arg("name");
  if (openLocalMacro(name.c_str())) server.send(200, "application/json", "{\"ok\":true}");
  else server.send(500, "application/json", "{\"ok\":false}");
  g_dirty = true;
}

void handleApiCalib() {
  sendCors();
  int ch = server.hasArg("ch") ? server.arg("ch").toInt() : 0;
  int n = server.hasArg("n") ? server.arg("n").toInt() : 10;
  String mode = server.hasArg("mode") ? server.arg("mode") : "optical";
  if (ch < 0 || ch > 2) { server.send(400, "application/json", "{\"ok\":false}"); return; }
  g_sched.stop();
  g_playMode = MODE_STANDALONE;
  g_soloPaused = false;
  g_waitingFlash = false;
  g_sched.startCalib((uint8_t)ch, (uint16_t)n, mode.c_str());
  g_dirty = true;
  server.send(200, "application/json", "{\"ok\":true,\"msg\":\"calib started\"}");
}


void handleApiFactory() {
  sendCors();
  factoryReset();
  String body = String("{\"ok\":true,\"version\":\"") + FIRMWARE_VERSION + "\"}";
  server.send(200, "application/json", body);
}

void handleApiSettings() {
  sendCors();
  if (server.hasArg("start")) g_pracStartPct = constrain(server.arg("start").toInt(), 0, 99);
  if (server.hasArg("end")) g_pracEndPct = constrain(server.arg("end").toInt(), 1, 100);
  if (server.hasArg("slow")) g_slowMo = constrain(server.arg("slow").toInt(), 10, 200) / 100.0f;
  if (server.hasArg("preset")) applyPreset(server.arg("preset").toInt() == 1 ? 1 : 0);
  if (server.hasArg("optical")) g_opticalEnabled = server.arg("optical") == "1";
  if (server.hasArg("syncMode")) g_syncMode = constrain(server.arg("syncMode").toInt(), 0, 2);
  if (server.hasArg("wlat")) g_wirelessLatencyMs = constrain(server.arg("wlat").toInt(), -200, 200);
  if (server.hasArg("lat0")) { g_latencyMs[0] = constrain(server.arg("lat0").toInt(), 0, 250); g_sched.setLeadMs(0, g_latencyMs[0]); }
  if (server.hasArg("lat1")) { g_latencyMs[1] = constrain(server.arg("lat1").toInt(), 0, 250); g_sched.setLeadMs(1, g_latencyMs[1]); }
  if (server.hasArg("lat2")) { g_latencyMs[2] = constrain(server.arg("lat2").toInt(), 0, 250); g_sched.setLeadMs(2, g_latencyMs[2]); }
  if (server.hasArg("lead0")) g_sched.leadUs[0] = (uint32_t)constrain(server.arg("lead0").toInt(), 0, 250000);
  if (server.hasArg("lead1")) g_sched.leadUs[1] = (uint32_t)constrain(server.arg("lead1").toInt(), 0, 250000);
  if (server.hasArg("lead2")) g_sched.leadUs[2] = (uint32_t)constrain(server.arg("lead2").toInt(), 0, 250000);
  if (server.hasArg("kickMs")) g_sched.kickMs = constrain(server.arg("kickMs").toInt(), 0, 50);
  if (server.hasArg("holdDuty")) g_sched.holdDuty = constrain(server.arg("holdDuty").toInt(), 0, 255);
  if (server.hasArg("kickHold")) g_sched.kickHoldEn = server.arg("kickHold") == "1";
  if (server.hasArg("releaseLeadUs")) g_sched.releaseLeadUs = (uint32_t)constrain(server.arg("releaseLeadUs").toInt(), 0, 50000);
  if (server.hasArg("precise")) g_usePreciseSched = server.arg("precise") != "0";
  if (server.hasArg("opticalThr")) g_opticalThreshold = constrain(server.arg("opticalThr").toInt(), 100, 4000);
  if (server.hasArg("bleAdv")) setBleAdvertising(server.arg("bleAdv") != "0");
  if (server.hasArg("duration")) g_pressDurationMs = constrain(server.arg("duration").toInt(), 10, 200);
  if (server.hasArg("fixedBuffer")) g_fixedBufferMs = constrain(server.arg("fixedBuffer").toInt(), 0, 50);
  if (server.hasArg("quiet0")) g_sched.quietEn[0] = server.arg("quiet0") == "1";
  if (server.hasArg("quiet1")) g_sched.quietEn[1] = server.arg("quiet1") == "1";
  if (server.hasArg("quiet2")) g_sched.quietEn[2] = server.arg("quiet2") == "1";
  if (server.hasArg("quietKick")) g_sched.quietKickMs = constrain(server.arg("quietKick").toInt(), 0, 40);
  if (server.hasArg("quietHold")) g_sched.quietHoldPct = constrain(server.arg("quietHold").toInt(), 10, 100);
  if (server.hasArg("quietRamp")) g_sched.quietRampMs = constrain(server.arg("quietRamp").toInt(), 0, 40);
  if (server.hasArg("quietSoft")) g_sched.quietSoftPct = constrain(server.arg("quietSoft").toInt(), 5, 80);
  if (server.hasArg("quietSoftAfter")) g_sched.quietSoftAfterMs = constrain(server.arg("quietSoftAfter").toInt(), 0, 80);
  for (uint8_t i = 0; i < 3; i++) g_latencyMs[i] = g_sched.leadMs(i);
  saveConfig();
  g_dirty = true;
  server.send(200, "application/json", "{\"ok\":true}");
}

File g_uploadFile;
void handleUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    String fname = up.filename;
    if (!fname.endsWith(".pam") && !fname.endsWith(".PAM")) fname += ".pam";
    SD.mkdir("/macros");
    String path = "/macros/" + fname;
    if (SD.exists(path)) SD.remove(path);
    g_uploadFile = SD.open(path, FILE_WRITE);
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (g_uploadFile) g_uploadFile.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END) {
    if (g_uploadFile) g_uploadFile.close();
    refreshFileList();
    g_dirty = true;
  }
}

void setupWifi() {
  // Optional STA from SD
  bool sta = false;
  if (g_sdOk && SD.exists("/wifi.cfg")) {
    File f = SD.open("/wifi.cfg", FILE_READ);
    if (f) {
      String ssid = f.readStringUntil('\n'); ssid.trim();
      String pass = f.readStringUntil('\n'); pass.trim();
      f.close();
      if (ssid.length()) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid.c_str(), pass.c_str());
        unsigned long t0 = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - t0 < 8000) delay(100);
        sta = WiFi.status() == WL_CONNECTED;
      }
    }
  }
  if (!sta) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("PekoActuator", "pekopeko");
  }
  if (MDNS.begin("pekopresser")) {
    MDNS.addService("peko-sync", "udp", PEKO_SYNC_PORT);
    MDNS.addService("http", "tcp", 80);
  }
  g_udp.begin(PEKO_SYNC_PORT);
  server.on("/", handleRoot);
  server.on("/api/status", handleStatus);
  server.on("/api/start", handleApiStart);
  server.on("/api/arm", handleApiArm);
  server.on("/api/stop", handleApiStop);
  server.on("/api/pause", handleApiPause);
  server.on("/api/resume", handleApiResume);
  server.on("/api/press", handleApiPress);
  server.on("/api/load", handleApiLoad);
  server.on("/api/delete", handleApiDelete);
  server.on("/api/wifi", handleApiWifi);
  server.on("/api/settings", handleApiSettings);
  server.on("/api/calib", handleApiCalib);
  server.on("/api/factory", handleApiFactory);
  server.on("/api/upload", HTTP_POST, []() { sendCors(); server.send(200, "application/json", "{\"ok\":true}"); }, handleUpload);
  server.on("/api/upload_raw", HTTP_POST, handleUploadRaw);
  // CORS preflight
  server.on("/api/status", HTTP_OPTIONS, handleOptions);
  server.on("/api/settings", HTTP_OPTIONS, handleOptions);
  server.on("/api/upload_raw", HTTP_OPTIONS, handleOptions);
  // Static PWA assets from SD /www
  server.onNotFound(handleStatic);
  server.begin();
  g_wsServer.begin();
}

// Minimal WebSocket (text frames) for live status on port 81
static void wsSendText(WiFiClient& c, const String& msg) {
  size_t n = msg.length();
  if (n < 126) {
    uint8_t hdr[2] = { 0x81, (uint8_t)n };
    c.write(hdr, 2);
  } else {
    uint8_t hdr[4] = { 0x81, 126, (uint8_t)((n >> 8) & 0xff), (uint8_t)(n & 0xff) };
    c.write(hdr, 4);
  }
  c.print(msg);
}

void serviceWebSocket() {
  if (!g_wsActive) {
    WiFiClient c = g_wsServer.available();
    if (!c) return;
    // Read HTTP upgrade request
    String req;
    unsigned long t0 = millis();
    while (c.connected() && millis() - t0 < 2000) {
      while (c.available()) {
        char ch = c.read();
        req += ch;
        if (req.endsWith("\r\n\r\n")) break;
      }
      if (req.endsWith("\r\n\r\n")) break;
      delay(1);
    }
    int idx = req.indexOf("Sec-WebSocket-Key:");
    if (idx < 0) { c.stop(); return; }
    int end = req.indexOf("\r\n", idx);
    String key = req.substring(idx + 18, end); key.trim();
    // Compute Sec-WebSocket-Accept = base64(sha1(key + GUID))
    const char* guid = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    String src = key + guid;
    unsigned char sha[20];
    mbedtls_sha1((const unsigned char*)src.c_str(), src.length(), sha);
    // base64 encode 20 bytes
    static const char b64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    String accept;
    int i = 0;
    for (; i + 2 < 20; i += 3) {
      accept += b64[(sha[i] >> 2) & 63];
      accept += b64[((sha[i] & 3) << 4) | (sha[i+1] >> 4)];
      accept += b64[((sha[i+1] & 15) << 2) | (sha[i+2] >> 6)];
      accept += b64[sha[i+2] & 63];
    }
    // 20 = 6*3 + 2 remainder
    accept += b64[(sha[18] >> 2) & 63];
    accept += b64[((sha[18] & 3) << 4) | (sha[19] >> 4)];
    accept += b64[((sha[19] & 15) << 2)];
    accept += '=';
    c.print("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n");
    c.print("Sec-WebSocket-Accept: "); c.print(accept); c.print("\r\n\r\n");
    g_wsClient = c;
    g_wsActive = true;
    wsSendText(g_wsClient, statusJson());
    return;
  }
  if (!g_wsClient.connected()) { g_wsActive = false; g_wsClient.stop(); return; }
  // Drop incoming frames (client pings / close)
  while (g_wsClient.available()) (void)g_wsClient.read();
  static unsigned long lastWs = 0;
  if (g_wsPushNow || millis() - lastWs > 1000) {
    lastWs = millis();
    g_wsPushNow = false;
    wsSendText(g_wsClient, statusJson());
  }
}

void setup() {
  g_sched.begin(PIN_CH);
  pinMode(PIN_BTN_UP, INPUT_PULLUP);
  pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
  pinMode(PIN_BTN_SEL, INPUT); // GPIO34: external pull-up on PCB / module
  analogReadResolution(12);
  applyPreset(0);
  Wire.begin(21, 22);
  u8g2.begin();
  u8g2.setFont(u8g2_font_5x8_tr);
  Serial.begin(115200);
  delay(200);
  SPI.begin(18, 19, 23, PIN_SD_CS);
  g_sdOk = SD.begin(PIN_SD_CS);
  if (g_sdOk) {
    SD.mkdir("/macros");
    SD.mkdir("/www");
    loadConfig();
    loadStats();
    refreshFileList();
    if (g_localMacro[0]) { openLocalMacro(g_localMacro); g_playMode = MODE_IDLE; }
  }
  setupWifi();
  setupBle();
  Serial.println(F("ACK3"));
  PekoOled::begin();
  g_dirty = true;
}

void loop() {
  server.handleClient();
  serviceWebSocket();
  handleUdpSync();
  handleSerial();
  serviceStandalone();
  if (g_hostConnected && millis() - g_lastHostMs > 3000) { g_hostConnected = false; g_dirty = true; }
  // OLED menu: buttons + throttled draw (never blocks µs scheduler task)
  PekoOled::tick();
}
