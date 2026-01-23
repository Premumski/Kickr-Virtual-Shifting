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
  enum class TrainerMode : uint8_t {
        ERG_MODE = 0,
        SIM_MODE = 1,
        SIM_MODE_VIRTUAL_SHIFTING = 2
    };
 private:
};

#endif