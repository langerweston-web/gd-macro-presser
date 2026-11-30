#pragma once
/**
 * High-precision press scheduler for ESP32.
 * Precomputes fire times (µs from attempt start) and drives solenoids from a
 * high-priority FreeRTOS task on core 1 using esp_timer_get_time().
 *
 * Kick-and-hold: LEDC PWM ≥20 kHz — 100% for kickMs, then holdDuty.
 * Quiet mode (per channel): same kick/hold, then soft-duty near end of
 * stroke and a PWM ramp-down on release (softer landing; adds latency).
 */
#include <Arduino.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <stdint.h>
#include <math.h>
#include <string.h>

#ifndef PEKO_MAX_SCHED
#define PEKO_MAX_SCHED 4096
#endif

struct PekoSchedEvent {
  int64_t dueUs;   // absolute esp_timer time, or relative when building
  uint8_t ch;
  uint8_t down;    // 1 = press, 0 = release
  uint32_t frame;  // macro frame (for logging)
};

struct PekoCalibResult {
  uint8_t ch;
  uint16_t samples;
  uint32_t meanUs;
  uint32_t stdUs;
  uint32_t minUs;
  uint32_t maxUs;
  bool ok;
  char mode[12]; // "optical" / "echo"
};

class PekoSchedule {
public:
  static constexpr uint8_t kChannels = 3;

  PekoSchedEvent events[PEKO_MAX_SCHED];
  uint32_t count = 0;
  uint32_t cursor = 0;
  volatile bool running = false;
  volatile bool paused = false;
  int64_t attemptStartUs = 0; // esp_timer absolute

  // Per-channel lead (fire this many µs early)
  uint32_t leadUs[kChannels] = {40000, 40000, 40000};
  // Release lead: release this many µs early (optional)
  uint32_t releaseLeadUs = 0;

  // Kick-and-hold PWM (always ≥20 kHz LEDC — no audible whine)
  bool kickHoldEn = true;
  uint16_t kickMs = 8;       // full-power window
  uint8_t holdDuty = 140;    // 0–255 after kick
  static constexpr uint32_t kPwmHz = 25000;

  // Quiet mode — per channel, default OFF (adds a few ms; recalibrate)
  bool quietEn[kChannels] = {false, false, false};
  uint16_t quietKickMs = 6;     // mild kick when quiet
  uint8_t quietHoldPct = 45;    // hold % of full (→ duty)
  uint16_t quietRampMs = 5;     // release soft-landing ramp
  uint8_t quietSoftPct = 28;    // near end-of-stroke soft hold %
  uint16_t quietSoftAfterMs = 10; // after kick+this → soft hold

  // Calibration
  volatile bool calibActive = false;
  volatile bool calibAwaitEdge = false;
  volatile int64_t calibFireUs = 0;
  volatile uint8_t calibCh = 0;
  uint16_t calibTargetN = 10;
  uint16_t calibGot = 0;
  uint32_t calibSamples[32];
  PekoCalibResult lastCalib{};
  // Echo path: set from UDP InputEcho handler
  volatile bool calibEchoHit = false;
  volatile int64_t calibEchoUs = 0;

  // Clock sync (device_us ≈ client_us + offsetUs)
  int64_t clockOffsetUs = 0;
  bool clockSynced = false;
  double clockRttUs = 0;

  SemaphoreHandle_t lock = nullptr;
  TaskHandle_t task = nullptr;
  uint8_t pwmCh[kChannels] = {0, 1, 2};
  uint8_t pins[kChannels] = {25, 26, 27};
  bool downState[kChannels] = {false, false, false};
  int64_t kickUntilUs[kChannels] = {0, 0, 0};
  int64_t pressStartUs[kChannels] = {0, 0, 0};
  int64_t softUntilUs[kChannels] = {0, 0, 0};
  bool rampActive[kChannels] = {false, false, false};
  int64_t rampStartUs[kChannels] = {0, 0, 0};
  uint8_t rampFromDuty[kChannels] = {0, 0, 0};
  uint8_t curDuty[kChannels] = {0, 0, 0};

  uint8_t quietHoldDuty() const {
    uint16_t d = (uint16_t)quietHoldPct * 255 / 100;
    if (d > 255) d = 255;
    return (uint8_t)d;
  }
  uint8_t quietSoftDuty() const {
    uint16_t d = (uint16_t)quietSoftPct * 255 / 100;
    if (d > 255) d = 255;
    return (uint8_t)d;
  }

  void begin(const uint8_t pinList[kChannels]) {
    memcpy(pins, pinList, kChannels);
    if (!lock) lock = xSemaphoreCreateMutex();
    for (uint8_t i = 0; i < kChannels; i++) {
      ledcSetup(pwmCh[i], kPwmHz, 8); // ≥20 kHz, 8-bit
      ledcAttachPin(pins[i], pwmCh[i]);
      ledcWrite(pwmCh[i], 0);
      downState[i] = false;
      rampActive[i] = false;
      curDuty[i] = 0;
    }
    if (!task) {
      xTaskCreatePinnedToCore(
        &PekoSchedule::taskTrampoline, "pekoSched", 4096, this,
        configMAX_PRIORITIES - 2, &task, 1
      );
    }
  }

  void setLeadMs(uint8_t ch, uint16_t ms) {
    if (ch < kChannels) leadUs[ch] = (uint32_t)ms * 1000u;
  }
  uint16_t leadMs(uint8_t ch) const {
    return ch < kChannels ? (uint16_t)((leadUs[ch] + 500) / 1000u) : 0;
  }

  void clear() {
    if (lock) xSemaphoreTake(lock, portMAX_DELAY);
    count = 0;
    cursor = 0;
    running = false;
    paused = false;
    if (lock) xSemaphoreGive(lock);
  }

  bool pushRelative(int64_t dueUsRel, uint8_t ch, bool down, uint32_t frame) {
    if (count >= PEKO_MAX_SCHED) return false;
    events[count].dueUs = dueUsRel;
    events[count].ch = ch;
    events[count].down = down ? 1 : 0;
    events[count].frame = frame;
    count++;
    return true;
  }

  void sortByDue() {
    // Insertion sort — schedules are mostly ordered already
    for (uint32_t i = 1; i < count; i++) {
      PekoSchedEvent key = events[i];
      int32_t j = (int32_t)i - 1;
      while (j >= 0 && events[j].dueUs > key.dueUs) {
        events[j + 1] = events[j];
        j--;
      }
      events[j + 1] = key;
    }
  }

  void armAbsolute(int64_t startUs) {
    if (lock) xSemaphoreTake(lock, portMAX_DELAY);
    attemptStartUs = startUs;
    for (uint32_t i = 0; i < count; i++) {
      events[i].dueUs = startUs + events[i].dueUs; // was relative
    }
    cursor = 0;
    running = true;
    paused = false;
    if (lock) xSemaphoreGive(lock);
  }

  /** Rebuild absolute times keeping relative offsets from a previous arm. */
  void shiftStart(int64_t newStartUs) {
    if (lock) xSemaphoreTake(lock, portMAX_DELAY);
    int64_t delta = newStartUs - attemptStartUs;
    attemptStartUs = newStartUs;
    for (uint32_t i = cursor; i < count; i++) events[i].dueUs += delta;
    if (lock) xSemaphoreGive(lock);
  }

  void stop() {
    running = false;
    paused = false;
    releaseAll();
  }

  void setPaused(bool p) { paused = p; if (p) releaseAll(); }

  uint32_t fireCount = 0;
  uint32_t lateCount = 0; // SchedPress/live events that arrived after target

  // Live fixed-buffer queue (absolute esp_timer times) — absorbs network jitter
  static constexpr uint32_t kLiveMax = 128;
  PekoSchedEvent liveQ[kLiveMax];
  uint32_t liveCount = 0;

  /** Queue a live press for absolute device time (already lead-compensated). */
  bool enqueueLiveAbsolute(int64_t dueAbs, uint8_t ch, bool down, uint32_t frame) {
    int64_t now = esp_timer_get_time();
    if (dueAbs <= now) {
      lateCount++;
      drive(ch, down);
      return false; // late — fired immediately
    }
    if (lock) xSemaphoreTake(lock, portMAX_DELAY);
    if (liveCount >= kLiveMax) {
      // Drop oldest
      for (uint32_t i = 1; i < liveCount; i++) liveQ[i - 1] = liveQ[i];
      liveCount--;
    }
    // Insert sorted by dueUs
    uint32_t i = liveCount;
    while (i > 0 && liveQ[i - 1].dueUs > dueAbs) {
      liveQ[i] = liveQ[i - 1];
      i--;
    }
    liveQ[i].dueUs = dueAbs;
    liveQ[i].ch = ch;
    liveQ[i].down = down ? 1 : 0;
    liveQ[i].frame = frame;
    liveCount++;
    running = true; // ensure task services live queue
    if (lock) xSemaphoreGive(lock);
    return true;
  }

  void clearLive() {
    if (lock) xSemaphoreTake(lock, portMAX_DELAY);
    liveCount = 0;
    if (lock) xSemaphoreGive(lock);
  }

  void setDuty(uint8_t ch, uint8_t duty) {
    curDuty[ch] = duty;
    ledcWrite(pwmCh[ch], duty);
  }

  void drive(uint8_t ch, bool down) {
    if (ch >= kChannels) return;
    if (down) {
      fireCount++;
      rampActive[ch] = false;
      downState[ch] = true;
      pressStartUs[ch] = esp_timer_get_time();
      bool q = quietEn[ch];
      uint16_t kMs = q ? quietKickMs : kickMs;
      uint8_t hold = q ? quietHoldDuty() : holdDuty;
      setDuty(ch, 255);
      if ((kickHoldEn || q) && kMs > 0) {
        kickUntilUs[ch] = pressStartUs[ch] + (int64_t)kMs * 1000;
        softUntilUs[ch] = q
          ? (kickUntilUs[ch] + (int64_t)quietSoftAfterMs * 1000)
          : 0;
      } else {
        kickUntilUs[ch] = 0;
        softUntilUs[ch] = 0;
        if (kickHoldEn || q) setDuty(ch, hold);
      }
    } else {
      // Soft release ramp in quiet mode; hard off otherwise
      if (quietEn[ch] && quietRampMs > 0 && curDuty[ch] > 0) {
        rampActive[ch] = true;
        rampStartUs[ch] = esp_timer_get_time();
        rampFromDuty[ch] = curDuty[ch];
        downState[ch] = false;
        kickUntilUs[ch] = 0;
        softUntilUs[ch] = 0;
      } else {
        rampActive[ch] = false;
        setDuty(ch, 0);
        downState[ch] = false;
        kickUntilUs[ch] = 0;
        softUntilUs[ch] = 0;
      }
    }
  }

  void releaseAll() {
    for (uint8_t i = 0; i < kChannels; i++) {
      rampActive[i] = false;
      drive(i, false);
      setDuty(i, 0);
    }
  }

  void serviceKickHold() {
    int64_t now = esp_timer_get_time();
    for (uint8_t i = 0; i < kChannels; i++) {
      // Release soft-landing ramp
      if (rampActive[i]) {
        int64_t dur = (int64_t)quietRampMs * 1000;
        if (dur < 1) dur = 1;
        int64_t elapsed = now - rampStartUs[i];
        if (elapsed >= dur) {
          rampActive[i] = false;
          setDuty(i, 0);
        } else {
          uint8_t d = (uint8_t)((int64_t)rampFromDuty[i] * (dur - elapsed) / dur);
          setDuty(i, d);
        }
        continue;
      }
      if (!downState[i]) continue;
      bool q = quietEn[i];
      uint8_t hold = q ? quietHoldDuty() : holdDuty;
      if (kickUntilUs[i] != 0 && now >= kickUntilUs[i]) {
        setDuty(i, hold);
        kickUntilUs[i] = 0;
      }
      // Near end of stroke: drop to soft duty (quiet only)
      if (q && softUntilUs[i] != 0 && now >= softUntilUs[i]) {
        setDuty(i, quietSoftDuty());
        softUntilUs[i] = 0;
      }
    }
  }

  // --- Calibration ---
  void startCalib(uint8_t ch, uint16_t n, const char* mode) {
    if (ch >= kChannels) ch = 0;
    if (n < 1) n = 1;
    if (n > 32) n = 32;
    calibCh = ch;
    calibTargetN = n;
    calibGot = 0;
    calibActive = true;
    calibAwaitEdge = false;
    calibEchoHit = false;
    strncpy(lastCalib.mode, mode ? mode : "optical", sizeof(lastCalib.mode) - 1);
    lastCalib.ok = false;
    lastCalib.ch = ch;
  }

  void noteOpticalEdge() {
    if (!calibActive || !calibAwaitEdge) return;
    int64_t now = esp_timer_get_time();
    if (now < calibFireUs) return;
    uint32_t dt = (uint32_t)(now - calibFireUs);
    if (calibGot < 32) calibSamples[calibGot++] = dt;
    calibAwaitEdge = false;
    drive(calibCh, false);
  }

  void noteEcho(int64_t echoDeviceUs) {
    if (!calibActive || !calibAwaitEdge) return;
    if (echoDeviceUs < calibFireUs) return;
    uint32_t dt = (uint32_t)(echoDeviceUs - calibFireUs);
    if (calibGot < 32) calibSamples[calibGot++] = dt;
    calibAwaitEdge = false;
    calibEchoHit = true;
    drive(calibCh, false);
  }

  void tickCalib() {
    if (!calibActive) return;
    static int64_t nextShot = 0;
    int64_t now = esp_timer_get_time();
    if (calibAwaitEdge) {
      // timeout 250 ms
      if (now - calibFireUs > 250000) {
        calibAwaitEdge = false;
        drive(calibCh, false);
      }
      return;
    }
    if (calibGot >= calibTargetN) {
      finishCalib();
      return;
    }
    if (now < nextShot) return;
    // Fire
    calibFireUs = esp_timer_get_time();
    drive(calibCh, true);
    calibAwaitEdge = true;
    calibEchoHit = false;
    nextShot = now + 400000; // 400 ms between shots
  }

  void finishCalib() {
    calibActive = false;
    calibAwaitEdge = false;
    releaseAll();
    lastCalib.samples = calibGot;
    lastCalib.ch = calibCh;
    if (calibGot == 0) { lastCalib.ok = false; return; }
    uint64_t sum = 0, sumsq = 0;
    uint32_t mn = calibSamples[0], mx = calibSamples[0];
    for (uint16_t i = 0; i < calibGot; i++) {
      uint32_t v = calibSamples[i];
      sum += v;
      sumsq += (uint64_t)v * v;
      if (v < mn) mn = v;
      if (v > mx) mx = v;
    }
    uint32_t mean = (uint32_t)(sum / calibGot);
    double var = (double)sumsq / calibGot - (double)mean * (double)mean;
    if (var < 0) var = 0;
    lastCalib.meanUs = mean;
    lastCalib.stdUs = (uint32_t)(sqrt(var) + 0.5);
    lastCalib.minUs = mn;
    lastCalib.maxUs = mx;
    lastCalib.ok = true;
    leadUs[calibCh] = mean;
  }

  // --- NTP-style offset update ---
  void applyTimeSync(uint32_t t1, uint32_t t2, uint32_t t3, uint32_t t4) {
    // All timestamps are µs truncated to uint32 (wrap-safe for RTT < 2^31)
    int64_t T1 = (int64_t)t1, T2 = (int64_t)t2, T3 = (int64_t)t3, T4 = (int64_t)t4;
    // Unwrap near wrap
    auto unwrap = [](int64_t a, int64_t b) {
      int64_t d = b - a;
      if (d > 0x40000000LL) b -= 0x100000000LL;
      if (d < -0x40000000LL) b += 0x100000000LL;
      return b;
    };
    T2 = unwrap(T1, T2); T3 = unwrap(T1, T3); T4 = unwrap(T1, T4);
    int64_t rtt = (T4 - T1) - (T3 - T2);
    int64_t offset = ((T2 - T1) + (T3 - T4)) / 2;
    clockOffsetUs = offset;
    clockRttUs = (double)rtt;
    clockSynced = true;
  }

  static void taskTrampoline(void* arg) {
    static_cast<PekoSchedule*>(arg)->taskLoop();
  }

  void taskLoop() {
    for (;;) {
      serviceKickHold();
      if (calibActive) {
        // optical poll left to main (ADC); echo via noteEcho
        vTaskDelay(pdMS_TO_TICKS(1));
        continue;
      }
      if (paused) {
        vTaskDelay(pdMS_TO_TICKS(1));
        continue;
      }
      // Keep servicing live SchedPress queue even if macro schedule finished
      bool haveMacro = running && cursor < count;
      bool haveLive = liveCount > 0;
      if (!haveMacro && !haveLive) {
        running = false;
        vTaskDelay(pdMS_TO_TICKS(1));
        continue;
      }

      int64_t dueMacro = haveMacro ? events[cursor].dueUs : INT64_MAX;
      int64_t dueLive = haveLive ? liveQ[0].dueUs : INT64_MAX;
      bool takeLive = dueLive <= dueMacro;
      int64_t due = takeLive ? dueLive : dueMacro;
      int64_t wait = due - esp_timer_get_time();
      if (wait > 2000) {
        uint32_t ms = (uint32_t)((wait - 1500) / 1000);
        if (ms > 20) ms = 20;
        vTaskDelay(pdMS_TO_TICKS(ms > 0 ? ms : 1));
        serviceKickHold();
        continue;
      }
      if (wait > 0) {
        while (esp_timer_get_time() < due) { /* spin */ }
      }
      if (takeLive) {
        if (lock) xSemaphoreTake(lock, portMAX_DELAY);
        PekoSchedEvent ev = liveQ[0];
        for (uint32_t i = 1; i < liveCount; i++) liveQ[i - 1] = liveQ[i];
        if (liveCount) liveCount--;
        if (lock) xSemaphoreGive(lock);
        drive(ev.ch, ev.down != 0);
      } else {
        PekoSchedEvent ev = events[cursor++];
        drive(ev.ch, ev.down != 0);
      }
      serviceKickHold();
      vTaskDelay(pdMS_TO_TICKS(0)); // yield
    }
  }
};
