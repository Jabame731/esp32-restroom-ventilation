// Physical ESP32-S3, low-voltage bench fan only. See README.md before wiring.
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <SensirionI2cSht4x.h>
#include <SensirionI2CSgp41.h>
#include <VOCGasIndexAlgorithm.h>
#include <NOxGasIndexAlgorithm.h>
#include "Ventilation.h"

#if !defined(CONFIG_IDF_TARGET_ESP32S3)
#error Select an ESP32-S3 board. This sketch uses S3 GPIO numbers.
#endif

SensirionI2cSht4x sht;
SensirionI2CSgp41 sgp;
VOCGasIndexAlgorithm vocAlgorithm;
NOxGasIndexAlgorithm noxAlgorithm;
Preferences memory;
Baseline baseline = {};
Filter mqFilter, tgsFilter;
Controller control;
bool storageOK = false, settled = false, capturing = false;
uint32_t nextSample, bootMs, conditioningStart, calMQ, calTGS;
unsigned conditioning = 0, calCount = 0;
bool sgpStarted = false, gap = false;

int sampleMV(uint8_t pin) {
  analogReadMilliVolts(pin);  // Discard the first conversion after changing channels.
  uint32_t total = 0;
  for (int i = 0; i < 8; ++i) {
    total += analogReadMilliVolts(pin);
    delayMicroseconds(300);
  }
  return (total + 4) / 8;
}

void setOutputs(bool warning) {
  digitalWrite(cfg::FAN, control.fan ? HIGH : LOW);
  digitalWrite(cfg::RED_PIN, control.fan);
  digitalWrite(cfg::YELLOW, warning || control.locked || control.testing);
  digitalWrite(cfg::GREEN, !warning && !control.fan && !control.locked &&
                          strcmp(control.state, "NORMAL") == 0);
}

void handleSerial() {
  while (Serial.available()) {
    int cmd = Serial.read();
    if (cmd == '\r' || cmd == '\n') continue;
    if (control.locked) { Serial.println("RUN_LIMIT: inspect fan and air, then reset."); continue; }
    if (cmd == 'x') { capturing = false; Serial.println("Calibration cancelled."); continue; }
    if (control.fan || capturing) { Serial.println("Busy. Wait for idle or cancel calibration with x."); continue; }
    if (cmd == 't') {
      control.test(millis());
      setOutputs(true);
      Serial.println("FAN_TEST: five seconds. Check airflow.");
    } else if (cmd == 'c') {
      if (!storageOK || !settled) {
        Serial.println("Wait for analog settling and check NVS storage.");
        continue;
      }
      capturing = true;
      calCount = calMQ = calTGS = 0;
      Serial.println("Collecting 60 reference samples. Use x to cancel.");
    } else if (cmd == 'r') {
      if (storageOK && (!memory.isKey("base") || memory.remove("base"))) {
        baseline = {};
        Serial.println("Baseline cleared.");
      } else Serial.println("Baseline erase failed.");
    } else Serial.println("t fan test | c capture reference | x cancel | r reset reference");
  }
}

void calibrate(int m, int t, bool valid) {
  if (!capturing) return;
  if (!valid || control.fan || control.locked) {
    capturing = false;
    Serial.println("Reference aborted. Previous values kept.");
    return;
  }
  calMQ += m;
  calTGS += t;
  if (++calCount < cfg::CAL_SAMPLES) return;
  capturing = false;
  Baseline candidate = {uint16_t(calMQ / calCount), uint16_t(calTGS / calCount)};
  if (candidate.valid() && memory.putBytes("base", &candidate, sizeof candidate) == sizeof candidate) {
    baseline = candidate;
    Serial.printf("Saved baseline MQ=%u mV TGS=%u mV\n", baseline.mq, baseline.tgs);
  } else Serial.println("Reference write failed.");
}

void setup() {
  for (uint8_t pin : {cfg::FAN, cfg::RED_PIN, cfg::GREEN, cfg::YELLOW}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }
  digitalWrite(cfg::YELLOW, HIGH);
  Serial.begin(115200);
  storageOK = memory.begin("ventilation", false);
  if (storageOK && memory.isKey("base") && memory.getBytesLength("base") == sizeof baseline)
    memory.getBytes("base", &baseline, sizeof baseline);
  if (!baseline.valid()) baseline = {};
  analogReadResolution(12);
  analogSetPinAttenuation(cfg::MQ, ADC_11db);
  analogSetPinAttenuation(cfg::TGS, ADC_11db);
  if (!Wire.begin(cfg::SDA_PIN, cfg::SCL_PIN, 100000)) {
    while (true) { Serial.println("I2C startup failed. Inspect GPIO8/9 and reset."); delay(2000); }
  }
  Wire.setTimeOut(50);
  sht.begin(Wire, cfg::SHT_ADDRESS);
  sgp.begin(Wire);
  bootMs = millis();
  nextSample = bootMs + cfg::SAMPLE_MS;
  Serial.println("ESP32-S3 ventilation | t fan test | c clean reference | x cancel | r clear");
}

void loop() {
  handleSerial();
  const uint32_t now = millis();
  if (control.testing && now - control.started >= cfg::TEST_MS) {
    control.fan = control.testing = false;
    setOutputs(true);
  }
  if (int32_t(now - nextSample) < 0) { delay(2); return; }
  nextSample += cfg::SAMPLE_MS;
  // Never replay missed gas samples in a burst.
  if (int32_t(now - nextSample) >= 0) { nextSample = now + cfg::SAMPLE_MS; gap = true; }
  if (now - bootMs >= cfg::ANALOG_SETTLE_MS) settled = true;

  Reading r;
  float temp = 0, rh = 0;
  const int shtErr = sht.measureHighPrecision(temp, rh);
  r.climate = !shtErr && isfinite(temp) && isfinite(rh) && temp >= -40 && temp <= 125;
  if (r.climate) r.rh = constrain(rh, 0.0f, 100.0f);
  // Maintain SGP41 sampling if the SHT45 fails. Explicitly report the fault.
  uint16_t rhTicks = r.climate ? uint16_t(r.rh * 65535.f / 100.f) : 0x8000;
  uint16_t tTicks = r.climate ? uint16_t((temp + 45.f) * 65535.f / 175.f) : 0x6666;
  uint16_t rawVoc = 0, rawNox = 0;
  if (!sgpStarted) { sgpStarted = true; conditioningStart = now; }
  const bool conditioningNow = conditioning < 10 && now - conditioningStart < 10000;
  uint16_t sgpErr;
  if (conditioningNow) {
    ++conditioning; // Never extend the conditioning window on errors.
    sgpErr = sgp.executeConditioning(rhTicks, tTicks, rawVoc);
  } else {
    sgpErr = sgp.measureRawSignals(rhTicks, tTicks, rawVoc, rawNox);
    if (!sgpErr && (!rawVoc || !rawNox || rawVoc == 65535 || rawNox == 65535))
      sgpErr = 65535;
    if (!sgpErr) {
      if (gap) { vocAlgorithm.reset(); noxAlgorithm.reset(); gap = false; }
      r.voc = vocAlgorithm.process(rawVoc);
      r.nox = noxAlgorithm.process(rawNox);
      r.indices = r.voc > 0 && r.nox > 0;
    }
  }
  if (sgpErr) gap = true;

  int mqMV = sampleMV(cfg::MQ), tgsMV = sampleMV(cfg::TGS);
  int m = mqFilter.add(mqMV), t = tgsFilter.add(tgsMV);
  bool analogOK = plausible(mqMV) && plausible(tgsMV);
  r.analogReady = settled && baseline.valid() && analogOK &&
                  mqFilter.count == 3 && tgsFilter.count == 3;
  if (r.analogReady) {
    r.mq = rise(m, baseline.mq);
    r.tgs = rise(t, baseline.tgs);
  }
  r.fault = !storageOK || !r.climate || sgpErr || !analogOK;
  r.warming = !r.indices || (baseline.valid() && !r.analogReady);
  control.tick(now, r);
  calibrate(mqMV, tgsMV, !r.fault && !r.warming && r.rh < cfg::RH_ON &&
            r.voc <= cfg::VOC_OFF && r.nox <= cfg::NOX_OFF);
  setOutputs(r.fault || r.warming || !r.analogReady || capturing);

  Serial.printf("ms=%lu T=%.2f RH=%.1f VOC=%d NOx=%d MQ_mV=%d TGS_mV=%d "
                "MQ_rise_pct=%d TGS_rise_pct=%d shtErr=%d sgpErr=%u NVS=%d "
                "settled=%d base=%u/%u cal=%u state=%s fan_cmd=%d\n",
                (unsigned long)now, r.climate ? temp : NAN, r.climate ? r.rh : NAN,
                r.indices ? r.voc : -1, r.indices ? r.nox : -1, mqMV, tgsMV,
                r.analogReady ? r.mq : -1, r.analogReady ? r.tgs : -1, shtErr,
                sgpErr, storageOK, settled, baseline.mq, baseline.tgs,
                capturing ? calCount : 0, control.state, control.fan);
}
