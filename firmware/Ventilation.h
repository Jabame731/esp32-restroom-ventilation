#pragma once
#include <stdint.h>

// Provisional bench settings. Validate against local readings before field trials.
namespace cfg {
constexpr uint8_t MQ = 4, TGS = 5, SDA_PIN = 8, SCL_PIN = 9;
constexpr uint8_t GREEN = 10, RED_PIN = 11, YELLOW = 12, FAN = 13;
constexpr uint8_t SHT_ADDRESS = 0x44;
constexpr uint32_t SAMPLE_MS = 1000, MIN_RUN_MS = 10000, MAX_RUN_MS = 900000;
constexpr uint32_t TEST_MS = 5000, ANALOG_SETTLE_MS = 180000;
constexpr unsigned CAL_SAMPLES = 60;
constexpr unsigned ON_SAMPLES = 3, OFF_SAMPLES = 3;
constexpr int MIN_MV = 30, MAX_MV = 2650;  // After the two equal resistors.
constexpr int GAS_WARN = 30, GAS_ON = 60, GAS_OFF = 20;  // % above each baseline
constexpr int VOC_WARN = 150, VOC_ON = 220, VOC_OFF = 125;
constexpr int NOX_WARN = 60, NOX_ON = 120, NOX_OFF = 30;
constexpr int RH_WARN = 70, RH_ON = 80, RH_OFF = 65;
}

inline bool plausible(int mv) { return mv >= cfg::MIN_MV && mv <= cfg::MAX_MV; }

struct Baseline {
  uint16_t mq, tgs;
  bool valid() const { return plausible(mq) && plausible(tgs); }
};

inline int rise(int mv, int base) {
  return base > 0 && mv > base ? ((mv - base) * 100 + base / 2) / base : 0;
}

struct Filter {
  int data[3] = {};
  unsigned next = 0, count = 0;
  int add(int mv) {
    if (!plausible(mv)) { next = count = 0; return 0; }
    data[next] = mv;
    next = (next + 1) % 3;
    if (count < 3) ++count;
    int sum = 0;
    for (unsigned i = 0; i < count; ++i) sum += data[i];
    return (sum + count / 2) / count;
  }
};

struct Reading {
  float rh = 0;
  int voc = 0, nox = 0, mq = 0, tgs = 0;
  bool climate = false, indices = false, analogReady = false;
  bool fault = false, warming = false;
};

struct Controller {
  bool fan = false, testing = false, locked = false;
  uint32_t started = 0;
  unsigned highs = 0, lows = 0;
  const char* state = "STARTUP";

  void test(uint32_t now) {
    if (fan || locked) return;
    fan = testing = true;
    started = now;
    highs = lows = 0;
    state = "FAN_TEST";
  }

  void tick(uint32_t now, const Reading& r) {
    using namespace cfg;
    const uint32_t elapsed = now - started;
    if (testing && elapsed < TEST_MS) return;
    if (testing) { fan = testing = false; }
    if (fan && elapsed >= MAX_RUN_MS) { fan = false; locked = true; }
    if (locked) { state = "RUN_LIMIT"; return; }

    // Unavailable channels never contribute zero-valued votes for recovery.
    const int votes = (r.climate && r.rh >= RH_WARN)
                    + (r.indices && r.voc >= VOC_WARN)
                    + (r.indices && r.nox >= NOX_WARN)
                    + (r.analogReady && r.mq >= GAS_WARN)
                    + (r.analogReady && r.tgs >= GAS_WARN);
    const bool high = votes >= 2 || (r.climate && r.rh >= RH_ON)
                    || (r.indices && (r.voc >= VOC_ON || r.nox >= NOX_ON))
                    || (r.analogReady && (r.mq >= GAS_ON || r.tgs >= GAS_ON));
    const bool clear = !r.fault && !r.warming && r.climate && r.indices
                    && r.rh <= RH_OFF && r.voc <= VOC_OFF && r.nox <= NOX_OFF
                    && (!r.analogReady || (r.mq <= GAS_OFF && r.tgs <= GAS_OFF));
    highs = high ? (highs < ON_SAMPLES ? highs + 1 : ON_SAMPLES) : 0;
    lows = clear ? (lows < OFF_SAMPLES ? lows + 1 : OFF_SAMPLES) : 0;
    if (!fan && highs == ON_SAMPLES) { fan = true; started = now; }
    if (fan && elapsed >= MIN_RUN_MS && lows == OFF_SAMPLES) fan = false;

    state = r.fault ? "FAULT" : r.warming ? "WARMUP" : high ? "POOR"
          : !clear ? "ELEVATED" : fan ? "RECOVERING"
          : !r.analogReady ? "BASELINE_NEEDED" : "NORMAL";
  }
};
