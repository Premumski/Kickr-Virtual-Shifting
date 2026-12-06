// ------------------------------------------------------------------------------------------------
// MODIFIED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Changes: see MODIFICATIONS.md. This file remains licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
#include "Utilities.h"
#include "config/configNimBLE.h"
#include <cmath>

// -------------------------------------------------------------------------------------------
// COMPILER DIRECTIVE to allow/suppress DEBUG messages that help debugging...
// Uncomment general "#define DEBUG" to activate
//#define DEBUG
// Include these debug utility macros in all cases!
#include "config/configDebug.h"
// --------------------------------------------------------------------------------------------

double const UTILS::pi = 3.14159;
double const UTILS::gravity = 9.81;
double UTILS::rollingResistanceCoefficient = 0.00415; // defaul: Asphalt Road
double UTILS::windResistanceCoefficient = 0.51; // Road bike + touring position
double const UTILS::wheelDiameter = WHEELDIAMETER;
double const UTILS::alpha = ALPHA;
uint16_t const UTILS::difficulty = DIFFICULTY;
double const UTILS::defaultGearRatio = DEFAULTGEARRATIO;

// Known gear ratios for gears 1 to 24
const std::vector<float> UTILS::knownRatios = {0.75, 0.87, 0.99, 1.11, 1.23, 1.38, 1.53, 1.68, 1.86, 2.04, 2.22, 2.40, 2.61, 2.82, \
                                              3.03, 3.24, 3.49, 3.74, 3.99, 4.24, 4.54, 4.84, 5.14, 5.49};

volatile double UTILS::totalWeightKg = DEFAULT_TOTAL_WEIGHT_KG;
volatile int UTILS::currentGear = 0;
volatile float UTILS::currentGearRatio = 0.0f;

bool UTILS::matchesTrainerFilter(const std::string& name, const std::string& address) {
  std::string filter = TRAINER_FILTER;
  if (filter.empty()) return true;  // no filter: accept the first trainer
  auto lower = [](std::string s) { for (auto &c : s) c = (char)tolower((unsigned char)c); return s; };
  filter = lower(filter);
  if (lower(address) == filter) return true;                    // full MAC address
  return lower(name).find(filter) != std::string::npos;         // (part of) the name
}

double UTILS::getEffectiveCrr(void) {
  double crr = UTILS::rollingResistanceCoefficient;
  if (!USE_ZWIFT_CRR_CW || !(crr >= 0.001 && crr <= 0.02)) crr = DEFAULT_CRR;
  return crr;
}

double UTILS::getEffectiveCw(void) {
  double cw = UTILS::windResistanceCoefficient;
  if (!USE_ZWIFT_CRR_CW || !(cw >= 0.1 && cw <= 1.5)) cw = DEFAULT_CW;
  return cw;
}

void UTILS::setTrainerCrr(double trainerCrr) {
  UTILS::rollingResistanceCoefficient = trainerCrr;
}

void UTILS::setTrainerCw(double trainerCw){
  UTILS::windResistanceCoefficient = trainerCw;
}

void UTILS::logF(const char* format, ...) {
    static char buffer[256];  // Static buffer to prevent stack overflows
    va_list args;
    va_start(args, format);
    int len = vsnprintf(buffer, sizeof(buffer) - 2, format, args);  // Leave space for \n and \0
    va_end(args);

    if (len > 0) {
        buffer[len] = '\n';   // Append newline
        buffer[len + 1] = '\0'; // Null-terminate
    }

    Serial.print(buffer);  // Send buffer in one atomic operation
//    Serial.flush();        // Ensure output is fully written before continuing
    delay(2);              // Small delay to stabilize serial output
}

std::string UTILS::getHexString(const uint8_t* data, size_t length) {
  static char hexNumber[3];
  std::string hexString = "[";
  for (size_t index = 0; index < length; index++) {
    sprintf(hexNumber, "%02X", data[index]);
    hexString.append(hexNumber);
    if (index < (length - 1)) {
      hexString.append(" ");
    }
  }
  hexString.append("]");
  return hexString;
}

std::string UTILS::getHexString(const std::string& str) {
      return getHexString( reinterpret_cast<const uint8_t*>(str.data()), static_cast<uint8_t>(str.length()) );
}

std::string UTILS::getHexString(std::vector<uint8_t> data) {
  return getHexString(data.data(), data.size());
}

std::string UTILS::getHexString(std::vector<uint8_t>* data) {
  return getHexString(data->data(), data->size());
}

void UTILS::ConvertMacAddress(char *fullAddress, uint8_t addr[6], bool NativeFormat)
{ // Display byte by byte in HEX 
  if(NativeFormat) { // Unaltered: representation
    sprintf(fullAddress, "%02X:%02X:%02X:%02X:%02X:%02X", addr[0], addr[1], addr[2], \
      addr[3], addr[4], addr[5], HEX);   
  } else { // Altered: in reversed order
    sprintf(fullAddress, "%02X:%02X:%02X:%02X:%02X:%02X", addr[5], addr[4], addr[3], \
      addr[2], addr[1], addr[0], HEX);       
  }
}

int UTILS::getGearNumberFromRatio(float gearRatio) {
    const float epsilon = 0.01; // tolerance for floating-point comparison
    for (size_t i = 0; i < knownRatios.size(); ++i) {
        if (std::fabs(gearRatio - knownRatios[i]) < epsilon) {
            return static_cast<int>(i + 1); // gears are 1-based
        }
    }
    return 0; // Not found
}

/*---------------------------------------------
Alpha	--> Perceptual scaling exponent --> Feel
1.0	  Linear, harsh
0.9	  Sharp, race-oriented
0.8	  Natural, cassette-like (recommended)
0.7	  Softer, forgiving
0.6	  Very smooth, ERG-like
-----------------------------------------------*/
double UTILS::calculateGearedZwiftGrade(double realGrade, double gearRatio) {
  // defaultGearRatio --> (neutral) gear — Zwift Gear ~12

  // Safety limits for resistance amplification
  const double minFactor = 0.4;
  const double maxFactor = 1.6;

  // Normalize gear ratio around defaultGearRatio
  double gearFactor = gearRatio / UTILS::defaultGearRatio;

  // Non-linear perceptual scaling
  gearFactor = pow(gearFactor, alpha);

  // Clamp to safe operating range
  if (gearFactor < minFactor) gearFactor = minFactor;
  if (gearFactor > maxFactor) gearFactor = maxFactor;

  // Apply difficulty setting (0–100%)
  double difficultyFactor = UTILS::difficulty / 100.0;

  // Compute effective grade to feed Wahoo CPS
  double effectiveGrade = realGrade * gearFactor * difficultyFactor;
  return effectiveGrade;
};
