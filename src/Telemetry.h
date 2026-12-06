// ------------------------------------------------------------------------------------------------
// ADDED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// part of a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
// Live telemetry of the bridge: what the KICKR measures, what Zwift asks for and what is sent to
// the KICKR. Written from the BLE tasks, read by a UI (e.g. the dongle's web page).
// All fields are plain values (single writer); the event log is protected by a spinlock.
// ------------------------------------------------------------------------------------------------
#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <Arduino.h>

#define TELEMETRY_EVENTS 48       // size of the event ring buffer
#define TELEMETRY_EVENT_TEXT 60   // max text length per event

class TELEMETRY {
  public:
  enum Dir : uint8_t { FROM_KICKR = 0, FROM_ZWIFT = 1, TO_KICKR = 2, INFO = 3 };
  struct Event {
    uint32_t seq;
    uint32_t ms;
    uint8_t dir;
    char text[TELEMETRY_EVENT_TEXT];
  };

  // --- KICKR -> dongle (Cycling Power Measurement) ---
  static volatile uint16_t power;            // W
  static volatile uint16_t cadence;          // rpm (0 if the KICKR sends no crank data)
  static volatile bool hasCrankData;
  static volatile uint32_t measurementCount;
  static volatile uint32_t lastMeasurementMs;
  static volatile float measurementHz;       // smoothed rate of CP measurements

  // --- Zwift -> dongle ---
  static volatile uint8_t mode;              // 0 = none, 1 = SIM, 2 = SIM + VS, 3 = ERG
  static volatile int32_t zwiftGrade_x100;   // 0.01 %
  static volatile uint32_t zwiftRatio_x10000;
  static volatile uint16_t zwiftTargetPower; // W (ERG)
  static volatile float zwiftWeightKg;       // rider + bike
  static volatile uint32_t lastZwiftCommandMs;

  // --- dongle -> KICKR ---
  static volatile float sentGrade;           // %
  static volatile float sentCircumferenceMm;
  static volatile uint16_t sentErgPower;
  static volatile float sentWeightKg, sentCrr, sentCw;
  static volatile uint32_t commandsSent;
  static volatile uint32_t commandsFailed;   // write failed or queue full
  static volatile uint16_t lastWriteMs;      // duration of the last write-with-response (KICKR ack)
  static volatile uint16_t maxWriteMs;

  static void measurement(uint16_t power, uint16_t cadence, bool hasCrank);
  static void writeDone(bool ok, uint32_t durationMs);
  static void log(uint8_t dir, const char* format, ...);
  // Copies events with seq > afterSeq (oldest first) into out; returns the number copied
  static size_t getEvents(uint32_t afterSeq, Event* out, size_t maxEvents);
  static uint32_t latestSeq(void);  // sequence number of the newest event (0 = none)

  private:
  static Event events[TELEMETRY_EVENTS];
  static uint32_t nextSeq;
  static portMUX_TYPE mux;
};

#endif // TELEMETRY_H
