#pragma once
/**
 * Full hierarchical OLED menu for Peko Actuator (128×64 U8g2).
 *
 * Buttons: UP/DN move, SEL choose; long-press SEL = back.
 * Hold UP/DN while editing numbers for auto-repeat.
 * Render is throttled during playback so the µs scheduler stays free.
 *
 * Requires globals/functions from PekoActuatorESP32.ino (extern below).
 */

#include <Arduino.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <SD.h>

extern U8G2_SSD1306_128X64_NONAME_1_HW_I2C u8g2;

extern char g_files[][24];
extern uint8_t g_fileCount, g_fileSel;
extern char g_localMacro[];
extern char g_hostMacro[];
extern bool g_sdOk, g_hostConnected, g_soloPaused, g_waitingFlash;
extern bool g_bleConnected, g_bleEnabled;
extern bool g_opticalEnabled, g_usePreciseSched, g_dirty;
extern bool g_wsPushNow;
extern uint8_t g_syncMode, g_preset, g_pressDurationMs, g_editCh;
extern uint8_t g_pracStartPct, g_pracEndPct, g_bestPercent, g_lastPercent;
extern uint8_t g_mapBtn[], g_mapP2[];
extern uint16_t g_latencyMs[], g_opticalThreshold;
extern int16_t g_wirelessLatencyMs;
extern uint16_t g_fixedBufferMs;
extern uint32_t g_hostFrame, g_pressCount, g_chPresses[], g_attempts;
extern uint32_t g_macroCount, g_releaseLeadUs;
extern float g_macroFps, g_slowMo;
extern PlayMode g_playMode;
extern PekoSchedule g_sched;

extern void saveConfig();
extern void loadConfig();
extern void refreshFileList();
extern void closeMacro();
extern bool openLocalMacro(const char* name);
extern void startStandalone();
extern void applyPreset(uint8_t p);
extern void applyCh(uint8_t ch, bool down);
extern void releaseAll();
extern void notifyConfigChanged();
extern void notifyUi();
extern void factoryReset();
extern void setBleAdvertising(bool on);
extern void switchWifiAp();
extern void switchWifiStaFromCfg();
extern const char* btnName(uint8_t b);
extern const char* FIRMWARE_VERSION;

// Non-blocking channel test
extern unsigned long g_testReleaseAt;
extern uint8_t g_testCh;
extern unsigned long g_startMicros;

namespace PekoOled {

enum Screen : uint8_t {
  SCR_HOME = 0,
  SCR_STATUS,
  SCR_MACROS,
  SCR_MACRO_ACT,
  SCR_MACRO_INFO,
  SCR_MACRO_DEL,
  SCR_PLAY,
  SCR_SYNC,
  SCR_CALIB,
  SCR_PRACTICE,
  SCR_TEST,
  SCR_MAP,
  SCR_STATS,
  SCR_WIFI,
  SCR_WIFI_SCAN,
  SCR_WIFI_KB,
  SCR_SYSTEM,
  SCR_CONFIRM,
};

enum ConfirmKind : uint8_t {
  CFM_NONE = 0,
  CFM_DELETE_MACRO,
  CFM_FACTORY,
  CFM_WIFI_JOIN,
};

static Screen g_scr = SCR_HOME;
static Screen g_prevScr = SCR_HOME;
static int16_t g_sel = 0;
static int16_t g_scroll = 0;
static bool g_editing = false;
static ConfirmKind g_cfm = CFM_NONE;
static char g_toast[28] = "";
static unsigned long g_toastUntil = 0;

// Buttons
static uint8_t g_btnPrev = 0x07;
static unsigned long g_btnEdgeMs = 0;
static unsigned long g_selDownMs = 0;
static bool g_selHeld = false;
static bool g_longHandled = false;
static unsigned long g_repeatMs = 0;
static uint8_t g_repeatBtn = 0;

// Wi-Fi scan / keyboard
static int16_t g_scanCount = -1; // -1 idle, -2 scanning
static int16_t g_scanSel = 0;
static char g_scanSsid[33] = "";
static char g_kbBuf[65] = "";
static uint8_t g_kbLen = 0;
static uint8_t g_kbCursor = 0; // index into charset grid
static bool g_kbUpper = true;
static bool g_kbForPass = true;

static const uint8_t ROW_H = 10;
static const uint8_t VIS_ROWS = 5; // below title
// Last 3 cells are special: Del, Aa, OK (drawn as symbols)
static const char* const KB =
  "ABCDEFGHIJKLM"
  "NOPQRSTUVWXYZ"
  "0123456789._-"
  " !@#$*/?\x7F\x01\x02"; // 0x7F=del 0x01=Aa 0x02=OK
static const uint8_t KB_N = 13 * 3 + 11;

static void toast(const char* msg) {
  strncpy(g_toast, msg, sizeof(g_toast) - 1);
  g_toast[sizeof(g_toast) - 1] = 0;
  g_toastUntil = millis() + 1600;
}

static void go(Screen s, int16_t sel = 0) {
  g_prevScr = g_scr;
  g_scr = s;
  g_sel = sel;
  g_scroll = 0;
  g_editing = false;
  g_dirty = true;
}

static void back() {
  g_editing = false;
  if (g_scr == SCR_HOME) return;
  if (g_scr == SCR_CONFIRM) {
    g_cfm = CFM_NONE;
    g_scr = g_prevScr;
    g_dirty = true;
    return;
  }
  if (g_scr == SCR_WIFI_KB || g_scr == SCR_WIFI_SCAN) {
    go(SCR_WIFI);
    return;
  }
  if (g_scr == SCR_MACRO_ACT || g_scr == SCR_MACRO_INFO || g_scr == SCR_MACRO_DEL) {
    go(SCR_MACROS, g_fileSel);
    return;
  }
  go(SCR_HOME);
}

static void clampSel(int16_t n) {
  if (n <= 0) { g_sel = 0; return; }
  if (g_sel < 0) g_sel = n - 1;
  if (g_sel >= n) g_sel = 0;
  if (g_sel < g_scroll) g_scroll = g_sel;
  if (g_sel >= g_scroll + VIS_ROWS) g_scroll = g_sel - VIS_ROWS + 1;
}

static void drawTitle(const char* t) {
  u8g2.setFont(u8g2_font_5x8_tr);
  u8g2.setCursor(0, 8);
  u8g2.print(t);
  u8g2.drawHLine(0, 9, 128);
}

static void drawToast() {
  if (!g_toast[0] || millis() > g_toastUntil) return;
  u8g2.setDrawColor(1);
  u8g2.drawBox(0, 54, 128, 10);
  u8g2.setDrawColor(0);
  u8g2.setCursor(2, 62);
  u8g2.print(g_toast);
  u8g2.setDrawColor(1);
}

static void drawListRow(uint8_t row, bool on, const char* text) {
  int y = 20 + row * ROW_H;
  if (on) {
    u8g2.drawBox(0, y - 8, 128, 9);
    u8g2.setDrawColor(0);
  }
  u8g2.setCursor(2, y);
  u8g2.print(on ? '>' : ' ');
  u8g2.print(text);
  if (on) u8g2.setDrawColor(1);
}

static void drawBar(int x, int y, int w, int h, float frac) {
  if (frac < 0) frac = 0;
  if (frac > 1) frac = 1;
  u8g2.drawFrame(x, y, w, h);
  int fill = (int)((w - 2) * frac);
  if (fill > 0) u8g2.drawBox(x + 1, y + 1, fill, h - 2);
}

// -------- Home --------
static const char* const HOME_ITEMS[] = {
  "Status", "Macros", "Playback", "Sync", "Calibrate",
  "Practice", "Test", "Mapping", "Stats", "Wi-Fi / BLE", "System"
};
static const uint8_t HOME_N = 11;
static const Screen HOME_GOTO[] = {
  SCR_STATUS, SCR_MACROS, SCR_PLAY, SCR_SYNC, SCR_CALIB,
  SCR_PRACTICE, SCR_TEST, SCR_MAP, SCR_STATS, SCR_WIFI, SCR_SYSTEM
};

static void drawHome() {
  drawTitle("Peko Menu");
  clampSel(HOME_N);
  for (uint8_t i = 0; i < VIS_ROWS; i++) {
    int idx = g_scroll + i;
    if (idx >= HOME_N) break;
    drawListRow(i, idx == g_sel, HOME_ITEMS[idx]);
  }
}

static void actHome() {
  if (g_sel >= 0 && g_sel < HOME_N) go(HOME_GOTO[g_sel]);
}

// -------- Status --------
static void drawStatus() {
  drawTitle("Status");
  char line[32];
  u8g2.setCursor(0, 20);
  if (g_playMode == MODE_STANDALONE) u8g2.print(g_soloPaused ? F("PAUSED") : F("PLAYING"));
  else if (g_playMode == MODE_HOST_SYNC) u8g2.print(F("HOST SYNC"));
  else u8g2.print(F("IDLE"));
  if (g_waitingFlash) u8g2.print(F(" flash"));

  u8g2.setCursor(0, 30);
  snprintf(line, sizeof(line), "M:%s", g_localMacro[0] ? g_localMacro : "-");
  u8g2.print(line);

  u8g2.setCursor(0, 40);
  uint8_t pct = g_lastPercent;
  snprintf(line, sizeof(line), "F:%lu P:%lu %u%%",
           (unsigned long)g_hostFrame, (unsigned long)g_pressCount, pct);
  u8g2.print(line);

  u8g2.setCursor(0, 50);
  if (g_syncMode == 0) u8g2.print(F("Sync WiFi"));
  else if (g_syncMode == 1) u8g2.print(F("Sync Light"));
  else u8g2.print(F("Sync Both"));
  if (g_bleConnected) u8g2.print(F(" BLE"));
  if (g_sched.clockSynced) u8g2.print(F(" CLK"));

  u8g2.setCursor(0, 60);
  snprintf(line, sizeof(line), "Wlat %d ms", (int)g_wirelessLatencyMs);
  u8g2.print(line);
}

// -------- Macros --------
static void drawMacros() {
  drawTitle("Macros /SD");
  if (!g_sdOk) { u8g2.setCursor(0, 28); u8g2.print(F("No SD card")); return; }
  if (!g_fileCount) { u8g2.setCursor(0, 28); u8g2.print(F("Empty /macros")); return; }
  clampSel(g_fileCount);
  g_fileSel = (uint8_t)g_sel;
  for (uint8_t i = 0; i < VIS_ROWS; i++) {
    int idx = g_scroll + i;
    if (idx >= g_fileCount) break;
    char line[28];
    bool loaded = (strcmp(g_files[idx], g_localMacro) == 0);
    snprintf(line, sizeof(line), "%s%s", loaded ? "*" : "", g_files[idx]);
    drawListRow(i, idx == g_sel, line);
  }
}

static void actMacros() {
  if (!g_fileCount) return;
  g_fileSel = (uint8_t)g_sel;
  go(SCR_MACRO_ACT, 0);
}

static void drawMacroAct() {
  char title[24];
  snprintf(title, sizeof(title), "%.18s", g_files[g_fileSel]);
  drawTitle(title);
  const char* items[] = { "Load", "Start", "Info", "Delete", "Refresh list" };
  clampSel(5);
  for (uint8_t i = 0; i < 5; i++) drawListRow(i, i == g_sel, items[i]);
}

static void actMacroAct() {
  switch (g_sel) {
    case 0:
      if (openLocalMacro(g_files[g_fileSel])) toast("Loaded");
      else toast("Load failed");
      notifyConfigChanged();
      break;
    case 1:
      if (openLocalMacro(g_files[g_fileSel])) {
        startStandalone();
        toast("Started");
        go(SCR_STATUS);
      } else toast("Start failed");
      break;
    case 2:
      openLocalMacro(g_files[g_fileSel]);
      go(SCR_MACRO_INFO);
      break;
    case 3:
      g_cfm = CFM_DELETE_MACRO;
      go(SCR_CONFIRM);
      break;
    case 4:
      refreshFileList();
      toast("Refreshed");
      go(SCR_MACROS);
      break;
  }
}

static void drawMacroInfo() {
  drawTitle("Macro info");
  char line[32];
  u8g2.setCursor(0, 22);
  u8g2.print(g_localMacro[0] ? g_localMacro : g_files[g_fileSel]);
  u8g2.setCursor(0, 34);
  snprintf(line, sizeof(line), "Events %lu", (unsigned long)g_macroCount);
  u8g2.print(line);
  u8g2.setCursor(0, 44);
  snprintf(line, sizeof(line), "FPS %.1f", g_macroFps);
  u8g2.print(line);
  u8g2.setCursor(0, 54);
  float secs = (g_macroFps > 1.f && g_macroCount) ? (g_hostFrame ? g_hostFrame : g_macroCount) / g_macroFps : 0;
  snprintf(line, sizeof(line), "~len %.1fs  SEL=back", secs);
  u8g2.print(line);
}

// -------- Playback --------
static void drawPlay() {
  drawTitle("Playback");
  const char* items[] = { "Start", "Arm (wait sync)", "Pause", "Resume", "Stop" };
  clampSel(5);
  for (uint8_t i = 0; i < 5; i++) drawListRow(i, i == g_sel, items[i]);
}

static void actPlay() {
  switch (g_sel) {
    case 0: startStandalone(); toast("Start"); go(SCR_STATUS); break;
    case 1:
      if (g_localMacro[0]) {
        openLocalMacro(g_localMacro);
        g_playMode = MODE_STANDALONE;
        g_soloPaused = true;
        toast("Armed");
      } else toast("No macro");
      break;
    case 2: g_soloPaused = true; releaseAll(); toast("Paused"); break;
    case 3:
      g_soloPaused = false;
      if (g_playMode == MODE_STANDALONE) g_startMicros = micros();
      toast("Resume");
      break;
    case 4: closeMacro(); toast("Stopped"); break;
  }
  g_dirty = true;
}

// -------- Sync --------
static void drawSync() {
  drawTitle(g_editing ? "Edit value" : "Sync");
  const char* mode =
    g_syncMode == 0 ? "Wireless" : g_syncMode == 1 ? "Light" : "Both";
  const char* items[6];
  char b0[36], b1[36], b2[36], b3[36], b4[36], b5[36];
  snprintf(b0, sizeof(b0), "Mode: %s", mode);
  snprintf(b1, sizeof(b1), "Optical: %s", g_opticalEnabled ? "ON" : "OFF");
  snprintf(b2, sizeof(b2), "Thr: %u", (unsigned)g_opticalThreshold);
  snprintf(b3, sizeof(b3), "Wlat: %d ms", (int)g_wirelessLatencyMs);
  snprintf(b4, sizeof(b4), "Buf: %u ms%s", (unsigned)g_fixedBufferMs,
           g_fixedBufferMs ? "" : " OFF");
  snprintf(b5, sizeof(b5), "CLK %s RTT%.1f",
           g_sched.clockSynced ? "OK" : "--", g_sched.clockRttUs / 1000.f);
  items[0] = b0; items[1] = b1; items[2] = b2;
  items[3] = b3; items[4] = b4; items[5] = b5;
  clampSel(6);
  for (uint8_t i = 0; i < VIS_ROWS; i++) {
    int idx = g_scroll + i;
    if (idx >= 6) break;
    drawListRow(i, idx == g_sel, items[idx]);
  }
}

static void nudgeSync(int dir) {
  if (g_sel == 0) {
    int m = (int)g_syncMode + dir;
    if (m < 0) m = 2;
    if (m > 2) m = 0;
    g_syncMode = (uint8_t)m;
  } else if (g_sel == 1) {
    g_opticalEnabled = !g_opticalEnabled;
  } else if (g_sel == 2) {
    int t = (int)g_opticalThreshold + dir * (g_editing ? 25 : 50);
    if (t < 100) t = 100;
    if (t > 4000) t = 4000;
    g_opticalThreshold = (uint16_t)t;
  } else if (g_sel == 3) {
    int v = (int)g_wirelessLatencyMs + dir * 5;
    if (v < -200) v = -200;
    if (v > 200) v = 200;
    g_wirelessLatencyMs = (int16_t)v;
  } else if (g_sel == 4) {
    int v = (int)g_fixedBufferMs + dir * (g_editing ? 1 : 5);
    if (v < 0) v = 0;
    if (v > 50) v = 50;
    g_fixedBufferMs = (uint16_t)v;
  }
  notifyUi();
}

static void actSync() {
  if (g_sel == 5) return; // status only
  if (g_sel == 1) { g_opticalEnabled = !g_opticalEnabled; notifyConfigChanged(); return; }
  if (g_sel == 0) { nudgeSync(1); return; }
  g_editing = !g_editing;
  toast(g_editing ? "UP/DN edit" : "Saved");
  if (!g_editing) notifyConfigChanged();
}

// -------- Calibrate --------
static void drawCalib() {
  drawTitle(g_editing ? "Edit lead/us" : "Calibrate");
  char b[14][36];
  const char* items[14];
  snprintf(b[0], 36, "Run CH0 optical");
  snprintf(b[1], 36, "Run CH1 optical");
  snprintf(b[2], 36, "Run CH2 optical");
  snprintf(b[3], 36, "Lead0 %lu", (unsigned long)g_sched.leadUs[0]);
  snprintf(b[4], 36, "Lead1 %lu", (unsigned long)g_sched.leadUs[1]);
  snprintf(b[5], 36, "Lead2 %lu", (unsigned long)g_sched.leadUs[2]);
  snprintf(b[6], 36, "RelLead %lu", (unsigned long)g_sched.releaseLeadUs);
  snprintf(b[7], 36, "Kick %s %ums d%u",
           g_sched.kickHoldEn ? "ON" : "OFF",
           (unsigned)g_sched.kickMs, (unsigned)g_sched.holdDuty);
  snprintf(b[8], 36, "Quiet0 %s", g_sched.quietEn[0] ? "ON" : "OFF");
  snprintf(b[9], 36, "Quiet1 %s", g_sched.quietEn[1] ? "ON" : "OFF");
  snprintf(b[10], 36, "Quiet2 %s", g_sched.quietEn[2] ? "ON" : "OFF");
  snprintf(b[11], 36, "QKick %ums", (unsigned)g_sched.quietKickMs);
  snprintf(b[12], 36, "QHold %u%%", (unsigned)g_sched.quietHoldPct);
  snprintf(b[13], 36, "QRamp %ums", (unsigned)g_sched.quietRampMs);
  for (int i = 0; i < 14; i++) items[i] = b[i];
  clampSel(14);
  for (uint8_t i = 0; i < VIS_ROWS; i++) {
    int idx = g_scroll + i;
    if (idx >= 14) break;
    drawListRow(i, idx == g_sel, items[idx]);
  }
  if (g_sched.lastCalib.ok) {
    char line[36];
    snprintf(line, sizeof(line), "μ%.1f σ%.2fms",
             g_sched.lastCalib.meanUs / 1000.f,
             g_sched.lastCalib.stdUs / 1000.f);
    // overwrite bottom if toast free
    if (!g_toast[0] || millis() > g_toastUntil) {
      u8g2.setCursor(0, 62);
      u8g2.print(line);
    }
  }
  if (g_sched.calibActive) toast("Calibrating…");
}

static void nudgeCalib(int dir) {
  if (g_sel >= 3 && g_sel <= 5) {
    int ch = g_sel - 3;
    int32_t v = (int32_t)g_sched.leadUs[ch] + dir * (g_editing ? 500 : 1000);
    if (v < 0) v = 0;
    if (v > 250000) v = 250000;
    g_sched.leadUs[ch] = (uint32_t)v;
    g_latencyMs[ch] = g_sched.leadMs(ch);
  } else if (g_sel == 6) {
    int32_t v = (int32_t)g_sched.releaseLeadUs + dir * 100;
    if (v < 0) v = 0;
    if (v > 50000) v = 50000;
    g_sched.releaseLeadUs = (uint32_t)v;
  } else if (g_sel == 7) {
    if (!g_editing) {
      g_sched.kickHoldEn = !g_sched.kickHoldEn;
    } else {
      int k = (int)g_sched.kickMs + dir;
      if (k < 0) k = 0;
      if (k > 40) k = 40;
      g_sched.kickMs = (uint16_t)k;
    }
  } else if (g_sel >= 8 && g_sel <= 10) {
    g_sched.quietEn[g_sel - 8] = !g_sched.quietEn[g_sel - 8];
  } else if (g_sel == 11) {
    int k = (int)g_sched.quietKickMs + dir;
    if (k < 0) k = 0;
    if (k > 40) k = 40;
    g_sched.quietKickMs = (uint16_t)k;
  } else if (g_sel == 12) {
    int k = (int)g_sched.quietHoldPct + dir * (g_editing ? 1 : 5);
    if (k < 10) k = 10;
    if (k > 100) k = 100;
    g_sched.quietHoldPct = (uint8_t)k;
  } else if (g_sel == 13) {
    int k = (int)g_sched.quietRampMs + dir;
    if (k < 0) k = 0;
    if (k > 40) k = 40;
    g_sched.quietRampMs = (uint16_t)k;
  }
  notifyUi();
}

static void actCalib() {
  if (g_sel <= 2) {
    g_sched.stop();
    g_playMode = MODE_STANDALONE;
    g_soloPaused = false;
    g_sched.startCalib((uint8_t)g_sel, 10, "optical");
    toast("Calib start");
    return;
  }
  if (g_sel == 7 && !g_editing) {
    g_sched.kickHoldEn = !g_sched.kickHoldEn;
    notifyConfigChanged();
    return;
  }
  if (g_sel >= 8 && g_sel <= 10) {
    g_sched.quietEn[g_sel - 8] = !g_sched.quietEn[g_sel - 8];
    notifyConfigChanged();
    toast(g_sched.quietEn[g_sel - 8] ? "Quiet ON (+lat)" : "Quiet OFF");
    return;
  }
  g_editing = !g_editing;
  toast(g_editing ? "Hold UP/DN" : "Saved");
  if (!g_editing) notifyConfigChanged();
}

// -------- Practice --------
static void drawPractice() {
  drawTitle(g_editing ? "Edit" : "Practice");
  char b[4][32];
  snprintf(b[0], 32, "Start %% %u", g_pracStartPct);
  snprintf(b[1], 32, "End %% %u", g_pracEndPct);
  snprintf(b[2], 32, "Slow x%.2f", g_slowMo);
  snprintf(b[3], 32, "Precise %s", g_usePreciseSched ? "ON" : "OFF");
  clampSel(4);
  for (uint8_t i = 0; i < 4; i++) drawListRow(i, i == g_sel, b[i]);
}

static void nudgePractice(int dir) {
  if (g_sel == 0) {
    int v = (int)g_pracStartPct + dir;
    if (v < 0) v = 0;
    if (v > 99) v = 99;
    g_pracStartPct = (uint8_t)v;
  } else if (g_sel == 1) {
    int v = (int)g_pracEndPct + dir;
    if (v < 1) v = 1;
    if (v > 100) v = 100;
    g_pracEndPct = (uint8_t)v;
  } else if (g_sel == 2) {
    float v = g_slowMo + dir * 0.05f;
    if (v < 0.1f) v = 0.1f;
    if (v > 2.0f) v = 2.0f;
    g_slowMo = v;
  } else if (g_sel == 3) {
    g_usePreciseSched = !g_usePreciseSched;
  }
  notifyUi();
}

static void actPractice() {
  if (g_sel == 3) { g_usePreciseSched = !g_usePreciseSched; notifyConfigChanged(); return; }
  g_editing = !g_editing;
  toast(g_editing ? "UP/DN edit" : "Saved");
  if (!g_editing) notifyConfigChanged();
}

// -------- Test --------
static void drawTest() {
  drawTitle(g_editing ? "Duration" : "Test fire");
  char b[4][28];
  snprintf(b[0], 28, "Fire CH0");
  snprintf(b[1], 28, "Fire CH1");
  snprintf(b[2], 28, "Fire CH2");
  snprintf(b[3], 28, "Duration %u ms", g_pressDurationMs);
  clampSel(4);
  for (uint8_t i = 0; i < 4; i++) drawListRow(i, i == g_sel, b[i]);
}

static void nudgeTest(int dir) {
  if (g_sel != 3) return;
  int v = (int)g_pressDurationMs + dir * 5;
  if (v < 10) v = 10;
  if (v > 200) v = 200;
  g_pressDurationMs = (uint8_t)v;
  notifyUi();
}

static void actTest() {
  if (g_sel <= 2) {
    // Non-blocking pulse
    g_testCh = (uint8_t)g_sel;
    applyCh(g_testCh, true);
    g_testReleaseAt = millis() + g_pressDurationMs;
    g_pressCount++;
    g_chPresses[g_testCh]++;
    toast("Fired");
    return;
  }
  g_editing = !g_editing;
  toast(g_editing ? "UP/DN ms" : "Saved");
  if (!g_editing) notifyConfigChanged();
}

// -------- Map --------
static void drawMap() {
  drawTitle("Mapping");
  char b[5][32];
  snprintf(b[0], 32, "Preset: %s", g_preset == 1 ? "2P" : "Plat");
  for (uint8_t ch = 0; ch < 3; ch++) {
    snprintf(b[ch + 1], 32, "CH%u %s%s", ch, g_mapP2[ch] ? "P2" : "P1", btnName(g_mapBtn[ch]));
  }
  snprintf(b[4], 32, "Toggle preset");
  clampSel(5);
  for (uint8_t i = 0; i < 5; i++) drawListRow(i, i == g_sel, b[i]);
}

static void actMap() {
  if (g_sel == 0 || g_sel == 4) {
    applyPreset(g_preset == 0 ? 1 : 0);
    notifyConfigChanged();
    toast(g_preset == 1 ? "2P" : "Plat");
    return;
  }
  uint8_t ch = (uint8_t)(g_sel - 1);
  // Cycle J/L/R then P1/P2
  uint8_t b = g_mapBtn[ch];
  if (b == 1) b = 2;
  else if (b == 2) b = 3;
  else { b = 1; g_mapP2[ch] = g_mapP2[ch] ? 0 : 1; }
  g_mapBtn[ch] = b;
  g_preset = 2; // custom
  notifyConfigChanged();
}

// -------- Stats --------
static void drawStats() {
  drawTitle("Stats");
  char line[36];
  u8g2.setCursor(0, 20);
  snprintf(line, sizeof(line), "Att %lu Best %u%%", (unsigned long)g_attempts, g_bestPercent);
  u8g2.print(line);
  u8g2.setCursor(0, 30);
  snprintf(line, sizeof(line), "Last %u%%", g_lastPercent);
  u8g2.print(line);
  u8g2.setCursor(0, 40);
  snprintf(line, sizeof(line), "CH %lu/%lu/%lu",
           (unsigned long)g_chPresses[0], (unsigned long)g_chPresses[1], (unsigned long)g_chPresses[2]);
  u8g2.print(line);
  u8g2.setCursor(0, 50);
  if (g_sched.lastCalib.ok) {
    snprintf(line, sizeof(line), "Calib CH%u μ%.1f σ%.2f",
             g_sched.lastCalib.ch,
             g_sched.lastCalib.meanUs / 1000.f,
             g_sched.lastCalib.stdUs / 1000.f);
    u8g2.print(line);
  } else {
    u8g2.print(F("No calib yet"));
  }
  u8g2.setCursor(0, 60);
  snprintf(line, sizeof(line), "Late %lu (buf)", (unsigned long)g_sched.lateCount);
  u8g2.print(line);
}

// -------- Wi-Fi --------
static void drawWifi() {
  drawTitle("Wi-Fi / BLE");
  char b[7][40];
  const char* mode = WiFi.getMode() == WIFI_AP ? "SoftAP" : "STA";
  IPAddress ip = WiFi.getMode() == WIFI_AP ? WiFi.softAPIP() : WiFi.localIP();
  snprintf(b[0], 40, "Mode %s", mode);
  snprintf(b[1], 40, "IP %s", ip.toString().c_str());
  snprintf(b[2], 40, "mDNS pekopresser");
  snprintf(b[3], 40, "→ SoftAP now");
  snprintf(b[4], 40, "→ STA wifi.cfg");
  snprintf(b[5], 40, "Scan / join Wi-Fi");
  snprintf(b[6], 40, "BLE adv %s", g_bleEnabled ? "ON" : "OFF");
  clampSel(7);
  for (uint8_t i = 0; i < VIS_ROWS; i++) {
    int idx = g_scroll + i;
    if (idx >= 7) break;
    drawListRow(i, idx == g_sel, b[idx]);
  }
}

static void actWifi() {
  switch (g_sel) {
    case 3: switchWifiAp(); toast("SoftAP"); break;
    case 4: switchWifiStaFromCfg(); toast("STA join"); break;
    case 5:
      g_scanCount = -2;
      go(SCR_WIFI_SCAN);
      break;
    case 6:
      g_bleEnabled = !g_bleEnabled;
      setBleAdvertising(g_bleEnabled);
      notifyConfigChanged();
      toast(g_bleEnabled ? "BLE on" : "BLE off");
      break;
    default:
      toast("Long SEL=back");
      break;
  }
}

static void drawWifiScan() {
  drawTitle(g_scanCount < 0 ? "Scanning…" : "Networks");
  if (g_scanCount == -2) {
    u8g2.setCursor(0, 28);
    u8g2.print(F("Please wait"));
    return;
  }
  if (g_scanCount <= 0) {
    u8g2.setCursor(0, 28);
    u8g2.print(F("None — check antenna"));
    return;
  }
  clampSel(g_scanCount);
  g_scanSel = g_sel;
  for (uint8_t i = 0; i < VIS_ROWS; i++) {
    int idx = g_scroll + i;
    if (idx >= g_scanCount) break;
    String ssid = WiFi.SSID(idx);
    char line[28];
    snprintf(line, sizeof(line), "%ddB %s", WiFi.RSSI(idx), ssid.c_str());
    drawListRow(i, idx == g_sel, line);
  }
}

static void serviceWifiScan() {
  if (g_scr != SCR_WIFI_SCAN || g_scanCount != -2) return;
  // Blocking scan — user-initiated; scheduler idle
  int n = WiFi.scanNetworks(/*async=*/false, /*hidden=*/false);
  g_scanCount = n < 0 ? 0 : n;
  g_sel = 0;
  g_scroll = 0;
  g_dirty = true;
}

static void actWifiScan() {
  if (g_scanCount <= 0) return;
  String ssid = WiFi.SSID(g_sel);
  strncpy(g_scanSsid, ssid.c_str(), 32);
  g_scanSsid[32] = 0;
  g_kbLen = 0;
  g_kbBuf[0] = 0;
  g_kbCursor = 0;
  g_kbUpper = true;
  g_kbForPass = true;
  go(SCR_WIFI_KB);
}

static void drawWifiKb() {
  drawTitle(g_kbForPass ? "Password" : "SSID");
  char shown[22];
  if (g_kbLen == 0) snprintf(shown, sizeof(shown), "_");
  else {
    int start = g_kbLen > 18 ? g_kbLen - 18 : 0;
    snprintf(shown, sizeof(shown), "%s", g_kbBuf + start);
  }
  u8g2.setCursor(0, 18);
  u8g2.print(g_scanSsid[0] ? g_scanSsid : "(ssid)");
  u8g2.setCursor(0, 28);
  u8g2.print(shown);

  // 13-wide grid
  for (uint8_t i = 0; i < KB_N; i++) {
    char ch = KB[i];
    const char* label = nullptr;
    char tmp[2] = {0,0};
    if ((uint8_t)ch == 0x7F) label = "<";
    else if ((uint8_t)ch == 0x01) label = g_kbUpper ? "ab" : "AB";
    else if ((uint8_t)ch == 0x02) label = "OK";
    else {
      if (!g_kbUpper && ch >= 'A' && ch <= 'Z') ch = ch - 'A' + 'a';
      tmp[0] = ch; label = tmp;
    }
    uint8_t col = i % 13;
    uint8_t row = i / 13;
    int x = col * 9;
    int y = 38 + row * 9;
    if (i == g_kbCursor) {
      u8g2.drawBox(x, y - 7, 9, 8);
      u8g2.setDrawColor(0);
    }
    u8g2.setCursor(x + 1, y);
    u8g2.print(label);
    if (i == g_kbCursor) u8g2.setDrawColor(1);
  }
  u8g2.setCursor(0, 62);
  u8g2.print(F("SEL type  hold=back"));
}

static void kbSpecial() {
  // Long-press cycles: Aa → OK → Del hint via toast; actual OK on double-long — simpler:
  // Long press = OK (join), short on last row special — use UP from end wraps to Aa toggle
}

static void actWifiKb() {
  char ch = KB[g_kbCursor];
  if ((uint8_t)ch == 0x7F) { wifiKbBackspace(); return; }
  if ((uint8_t)ch == 0x01) { g_kbUpper = !g_kbUpper; g_dirty = true; return; }
  if ((uint8_t)ch == 0x02) { wifiKbSubmit(); return; }
  if (!g_kbUpper && ch >= 'A' && ch <= 'Z') ch = ch - 'A' + 'a';
  if (g_kbLen < sizeof(g_kbBuf) - 1) {
    g_kbBuf[g_kbLen++] = ch;
    g_kbBuf[g_kbLen] = 0;
  }
}

static void wifiKbBackspace() {
  if (g_kbLen) { g_kbLen--; g_kbBuf[g_kbLen] = 0; }
}

static void wifiKbSubmit() {
  if (!g_sdOk) { toast("No SD"); return; }
  if (!g_scanSsid[0]) { toast("No SSID"); return; }
  if (SD.exists("/wifi.cfg")) SD.remove("/wifi.cfg");
  File f = SD.open("/wifi.cfg", FILE_WRITE);
  if (!f) { toast("Write fail"); return; }
  f.println(g_scanSsid);
  f.println(g_kbBuf);
  f.close();
  WiFi.mode(WIFI_STA);
  WiFi.begin(g_scanSsid, g_kbBuf);
  toast("Joining…");
  go(SCR_WIFI);
}

// -------- System --------
static void drawSystem() {
  drawTitle("System");
  char b[5][36];
  snprintf(b[0], 36, "Save config");
  snprintf(b[1], 36, "Reload config");
  snprintf(b[2], 36, "Factory reset");
  snprintf(b[3], 36, "FW %s", FIRMWARE_VERSION);
  snprintf(b[4], 36, "SD %s", g_sdOk ? "OK" : "MISSING");
  clampSel(5);
  for (uint8_t i = 0; i < 5; i++) drawListRow(i, i == g_sel, b[i]);
}

static void actSystem() {
  switch (g_sel) {
    case 0: saveConfig(); toast("Saved"); notifyConfigChanged(); break;
    case 1: loadConfig(); toast("Reloaded"); notifyConfigChanged(); break;
    case 2: g_cfm = CFM_FACTORY; go(SCR_CONFIRM); break;
    default: break;
  }
}

// -------- Confirm --------
static void drawConfirm() {
  drawTitle("Confirm?");
  u8g2.setCursor(0, 24);
  if (g_cfm == CFM_DELETE_MACRO) {
    u8g2.print(F("Delete macro:"));
    u8g2.setCursor(0, 34);
    u8g2.print(g_files[g_fileSel]);
  } else if (g_cfm == CFM_FACTORY) {
    u8g2.print(F("Factory reset"));
    u8g2.setCursor(0, 34);
    u8g2.print(F("Erase cfg+wifi+stats"));
  }
  clampSel(2);
  drawListRow(3, g_sel == 0, "Yes");
  drawListRow(4, g_sel == 1, "No / back");
}

static void actConfirm() {
  if (g_sel == 1) { back(); return; }
  if (g_cfm == CFM_DELETE_MACRO) {
    char path[40];
    snprintf(path, sizeof(path), "/macros/%s", g_files[g_fileSel]);
    if (g_sdOk && SD.exists(path)) SD.remove(path);
    if (strcmp(g_localMacro, g_files[g_fileSel]) == 0) {
      g_localMacro[0] = 0;
      closeMacro();
    }
    refreshFileList();
    toast("Deleted");
    g_cfm = CFM_NONE;
    go(SCR_MACROS);
    notifyConfigChanged();
  } else if (g_cfm == CFM_FACTORY) {
    factoryReset();
    toast("Reset done");
    g_cfm = CFM_NONE;
    go(SCR_HOME);
  }
}

// -------- Draw / input --------
static void draw() {
  u8g2.firstPage();
  do {
    switch (g_scr) {
      case SCR_HOME: drawHome(); break;
      case SCR_STATUS: drawStatus(); break;
      case SCR_MACROS: drawMacros(); break;
      case SCR_MACRO_ACT: drawMacroAct(); break;
      case SCR_MACRO_INFO: drawMacroInfo(); break;
      case SCR_PLAY: drawPlay(); break;
      case SCR_SYNC: drawSync(); break;
      case SCR_CALIB: drawCalib(); break;
      case SCR_PRACTICE: drawPractice(); break;
      case SCR_TEST: drawTest(); break;
      case SCR_MAP: drawMap(); break;
      case SCR_STATS: drawStats(); break;
      case SCR_WIFI: drawWifi(); break;
      case SCR_WIFI_SCAN: drawWifiScan(); break;
      case SCR_WIFI_KB: drawWifiKb(); break;
      case SCR_SYSTEM: drawSystem(); break;
      case SCR_CONFIRM: drawConfirm(); break;
      default: drawHome(); break;
    }
    drawToast();
  } while (u8g2.nextPage());
  g_dirty = false;
}

static void onUp() {
  if (g_scr == SCR_WIFI_KB) {
    if (g_kbCursor == 0) g_kbCursor = KB_N - 1;
    else g_kbCursor--;
    g_dirty = true;
    return;
  }
  if (g_editing) {
    if (g_scr == SCR_SYNC) nudgeSync(+1);
    else if (g_scr == SCR_CALIB) nudgeCalib(+1);
    else if (g_scr == SCR_PRACTICE) nudgePractice(+1);
    else if (g_scr == SCR_TEST) nudgeTest(+1);
    g_dirty = true;
    return;
  }
  g_sel--;
  g_dirty = true;
}

static void onDown() {
  if (g_scr == SCR_WIFI_KB) {
    g_kbCursor = (g_kbCursor + 1) % KB_N;
    g_dirty = true;
    return;
  }
  if (g_editing) {
    if (g_scr == SCR_SYNC) nudgeSync(-1);
    else if (g_scr == SCR_CALIB) nudgeCalib(-1);
    else if (g_scr == SCR_PRACTICE) nudgePractice(-1);
    else if (g_scr == SCR_TEST) nudgeTest(-1);
    g_dirty = true;
    return;
  }
  g_sel++;
  g_dirty = true;
}

static void onSelect() {
  switch (g_scr) {
    case SCR_HOME: actHome(); break;
    case SCR_STATUS: go(SCR_PLAY); break;
    case SCR_MACROS: actMacros(); break;
    case SCR_MACRO_ACT: actMacroAct(); break;
    case SCR_MACRO_INFO: back(); break;
    case SCR_PLAY: actPlay(); break;
    case SCR_SYNC: actSync(); break;
    case SCR_CALIB: actCalib(); break;
    case SCR_PRACTICE: actPractice(); break;
    case SCR_TEST: actTest(); break;
    case SCR_MAP: actMap(); break;
    case SCR_STATS: back(); break;
    case SCR_WIFI: actWifi(); break;
    case SCR_WIFI_SCAN: actWifiScan(); break;
    case SCR_WIFI_KB: actWifiKb(); break;
    case SCR_SYSTEM: actSystem(); break;
    case SCR_CONFIRM: actConfirm(); break;
    default: break;
  }
  g_dirty = true;
}

static void onLongSelect() {
  if (g_scr == SCR_WIFI_KB) {
    back(); // cancel keyboard
    return;
  }
  if (g_editing) {
    g_editing = false;
    notifyConfigChanged();
    toast("Done");
    g_dirty = true;
    return;
  }
  back();
}

static void pollButtons() {
  unsigned long now = millis();
  uint8_t cur = 0;
  if (digitalRead(32) == LOW) cur |= 1;
  if (digitalRead(33) == LOW) cur |= 2;
  if (digitalRead(34) == LOW) cur |= 4;

  // SEL long-press
  if ((cur & 4) && !(g_btnPrev & 4)) {
    g_selDownMs = now;
    g_longHandled = false;
  }
  if ((cur & 4) && !g_longHandled && (now - g_selDownMs > 550)) {
    g_longHandled = true;
    onLongSelect();
    g_btnEdgeMs = now;
  }
  if (!(cur & 4) && (g_btnPrev & 4) && !g_longHandled) {
    // short select on release
    if (now - g_selDownMs < 550) onSelect();
  }

  // Edge for up/down (short)
  uint8_t pressed = cur & ~g_btnPrev;
  if ((pressed & 1) && (now - g_btnEdgeMs > 30)) {
    onUp();
    g_btnEdgeMs = now;
    g_repeatMs = now + 380;
    g_repeatBtn = 1;
  }
  if ((pressed & 2) && (now - g_btnEdgeMs > 30)) {
    onDown();
    g_btnEdgeMs = now;
    g_repeatMs = now + 380;
    g_repeatBtn = 2;
  }

  // Hold-to-repeat (editing or list scroll)
  if (g_repeatBtn && (cur & g_repeatBtn)) {
    if (now >= g_repeatMs) {
      if (g_repeatBtn == 1) onUp();
      else onDown();
      g_repeatMs = now + (g_editing ? 40 : 90);
    }
  } else {
    g_repeatBtn = 0;
  }

  // Horizontal move on keyboard: treat held nothing — use wrap via sel on KB
  if (g_scr == SCR_WIFI_KB) {
    // Remap: while not using list sel, UP/DN already move rows; use repeat on left/right via… 
    // Additional: when short-press unused — cycle cursor with same up/down within row using editing false
    // Move within row: if only SEL not held, we use g_sel unused — instead nudge cursor left/right
    // On KB, onUp/onDown move rows; add left/right by pressing UP+DOWN? Simpler: SEL already types;
    // use fileSel style: Down within last action — actually move cursor with "virtual" :
    // Re-purpose: when KB, onDown/onUp move by 1 char when editing-like — change:
  }

  g_btnPrev = cur;
}

/** Call from loop(). Never blocks the schedule task. */
inline void tick() {
  pollButtons();
  serviceWifiScan();

  // Non-blocking test release
  if (g_testReleaseAt && (long)(millis() - g_testReleaseAt) >= 0) {
    applyCh(g_testCh, false);
    g_testReleaseAt = 0;
    g_dirty = true;
  }

  bool playing = (g_playMode != MODE_IDLE && !g_soloPaused);
  static unsigned long lastDraw = 0;
  unsigned long now = millis();

  if (playing) {
    // Freeze deep menus → bounce to status, throttle redraw
    if (g_scr != SCR_STATUS && g_scr != SCR_HOME && g_scr != SCR_PLAY) {
      // keep user on current if they navigated, but limit FPS
    }
    if (g_dirty || (now - lastDraw > 500)) {
      // Prefer status during play if on home
      draw();
      lastDraw = now;
    }
  } else {
    if (g_dirty || (g_toast[0] && now < g_toastUntil && now - lastDraw > 200)) {
      draw();
      lastDraw = now;
    } else if (g_scr == SCR_SYNC && now - lastDraw > 150) {
      // live light bar
      g_dirty = true;
      draw();
      lastDraw = now;
    }
  }
}

inline void begin() {
  g_scr = SCR_HOME;
  g_sel = 0;
  g_dirty = true;
}

} // namespace PekoOled
