// ------------------------------------------------------------------------------------------------
// ADDED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// part of a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
#include "Telemetry.h"
#include <stdarg.h>

volatile uint16_t TELEMETRY::power = 0;
volatile uint16_t TELEMETRY::cadence = 0;
volatile bool TELEMETRY::hasCrankData = false;
volatile uint32_t TELEMETRY::measurementCount = 0;
volatile uint32_t TELEMETRY::lastMeasurementMs = 0;
volatile float TELEMETRY::measurementHz = 0.0f;

volatile uint8_t TELEMETRY::mode = 0;
volatile int32_t TELEMETRY::zwiftGrade_x100 = 0;
volatile uint32_t TELEMETRY::zwiftRatio_x10000 = 0;
volatile uint16_t TELEMETRY::zwiftTargetPower = 0;
volatile float TELEMETRY::zwiftWeightKg = 0.0f;
volatile uint32_t TELEMETRY::lastZwiftCommandMs = 0;

volatile float TELEMETRY::sentGrade = 0.0f;
volatile float TELEMETRY::sentCircumferenceMm = 0.0f;
volatile uint16_t TELEMETRY::sentErgPower = 0;
volatile float TELEMETRY::sentWeightKg = 0.0f;
volatile float TELEMETRY::sentCrr = 0.0f;
volatile float TELEMETRY::sentCw = 0.0f;
volatile uint32_t TELEMETRY::commandsSent = 0;
volatile uint32_t TELEMETRY::commandsFailed = 0;
volatile uint16_t TELEMETRY::lastWriteMs = 0;
volatile uint16_t TELEMETRY::maxWriteMs = 0;

TELEMETRY::Event TELEMETRY::events[TELEMETRY_EVENTS] = {};
uint32_t TELEMETRY::nextSeq = 1;
portMUX_TYPE TELEMETRY::mux = portMUX_INITIALIZER_UNLOCKED;

void TELEMETRY::measurement(uint16_t newPower, uint16_t newCadence, bool hasCrank) {
  uint32_t now = millis();
  if (measurementCount > 0) {
    uint32_t dt = now - lastMeasurementMs;
    if (dt > 0 && dt < 5000) {
      float hz = 1000.0f / (float)dt;
      measurementHz = (measurementHz <= 0.0f) ? hz : (0.8f * measurementHz + 0.2f * hz);
    }
  }
  power = newPower;
  cadence = newCadence;
  hasCrankData = hasCrank;
  lastMeasurementMs = now;
  measurementCount = measurementCount + 1;
}

void TELEMETRY::writeDone(bool ok, uint32_t durationMs) {
  if (durationMs > 65535) durationMs = 65535;
  lastWriteMs = (uint16_t)durationMs;
  if (durationMs > maxWriteMs) maxWriteMs = (uint16_t)durationMs;
  if (ok) commandsSent = commandsSent + 1;
  else commandsFailed = commandsFailed + 1;
}

void TELEMETRY::log(uint8_t dir, const char* format, ...) {
  char text[TELEMETRY_EVENT_TEXT];
  va_list args;
  va_start(args, format);
  vsnprintf(text, sizeof(text), format, args);
  va_end(args);
  uint32_t now = millis();
  portENTER_CRITICAL(&mux);
  Event &e = events[nextSeq % TELEMETRY_EVENTS];
  e.seq = nextSeq++;
  e.ms = now;
  e.dir = dir;
  memcpy(e.text, text, sizeof(text));
  portEXIT_CRITICAL(&mux);
}

uint32_t TELEMETRY::latestSeq(void) {
  portENTER_CRITICAL(&mux);
  uint32_t s = nextSeq - 1;
  portEXIT_CRITICAL(&mux);
  return s;
}

size_t TELEMETRY::getEvents(uint32_t afterSeq, Event* out, size_t maxEvents) {
  size_t count = 0;
  portENTER_CRITICAL(&mux);
  uint32_t last = nextSeq - 1;
  uint32_t first = (last >= TELEMETRY_EVENTS) ? last - TELEMETRY_EVENTS + 1 : 1;
  if (afterSeq + 1 > first) first = afterSeq + 1;
  if (last >= first && (last - first + 1) > maxEvents) first = last - maxEvents + 1;
  for (uint32_t s = first; s <= last && s != 0; s++) {
    out[count++] = events[s % TELEMETRY_EVENTS];
  }
  portEXIT_CRITICAL(&mux);
  return count;
}
