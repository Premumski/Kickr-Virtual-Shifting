// ------------------------------------------------------------------------------------------------
// MODIFIED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Changes: see MODIFICATIONS.md. This file remains licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
#include <cstdint>
#ifndef UTILITIES_H
#define UTILITIES_H

#include <Arduino.h>
#include <string>
// Include specific settings of the Tacx trainer
#include "config/configKickr.h"

class UTILS {
 public:

  static double calculateGearedZwiftGrade(double realGrade, double gearRatio);
  static int getGearNumberFromRatio(float gearRatio);
  static bool matchesTrainerFilter(const std::string& name, const std::string& address);

  static void logF(const char* format, ...);
  static std::string getHexString(const uint8_t* data, size_t length);
  static std::string getHexString(const std::string& str);
  static std::string getHexString(std::vector<uint8_t> data);
  static std::string getHexString(std::vector<uint8_t>* data);
  static void ConvertMacAddress(char *fullAddress, uint8_t addr[6], bool NativeFormat);

  static double const pi;
  static double const gravity;
  static double rollingResistanceCoefficient;
  static void setTrainerCrr(double trainerCrr);
  static double windResistanceCoefficient;
  static void setTrainerCw(double trainerCw);
  // Perceptual scaling exponent (tunable)
  static const double alpha;
  static double const wheelDiameter;    // Wheel diameter in m
  static uint16_t const difficulty;     // INTERNAL Difficulty in percentage (0-200%)
  static double const defaultGearRatio; // Default gear ratio of the bike (chainring / sprocket)
  static const std::vector<float> knownRatios;
  // --- Wheel circumference method support ---
  static volatile double totalWeightKg;  // rider + bike as sent by Zwift (kg)
  static volatile int currentGear;       // 1..24 (Zwift 'Mixed Terrain' range), 0 = off/unknown
  static volatile float currentGearRatio; // gear ratio sent by Zwift, 0 = Virtual Shifting off
  static double getEffectiveCrr(void);   // plausibility-checked Crr (Zwift or default)
  static double getEffectiveCw(void);    // plausibility-checked Cw  (Zwift or default)
  enum class TrainerMode : uint8_t {
        ERG_MODE = 0,
        SIM_MODE = 1,
        SIM_MODE_VIRTUAL_SHIFTING = 2
    };
 private:
};

#endif