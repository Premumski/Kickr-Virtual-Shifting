// ------------------------------------------------------------------------------------------------
// MODIFIED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Changes: see MODIFICATIONS.md. This file remains licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
#ifndef CYCLINGPOWER_H
#define CYCLINGPOWER_H

#include <Arduino.h>
#include <string>

// Include all NimBLE constants
#include "config/configNimBLE.h"
#include "Utilities.h"
#include <NimBLEDevice.h>

// Cycling Power Service
class CPS {
private:
  CPS();
  static CPS* instance;  // Singleton class instance

  // Client Cycling Power Service --------------------------------------------------------
  NimBLERemoteService* pRemote_CyclingPower_Service = nullptr;
  NimBLERemoteCharacteristic* pRemote_CP_Measurement_Chr = nullptr;           // Notify, Read
  NimBLERemoteCharacteristic* pRemote_CP_Feature_Chr = nullptr;               // Read
  uint32_t client_CP_Feature_Flags = { 0b00000000000000010000011010001011 };  // Relevant Cycling Power features
  NimBLERemoteCharacteristic* pRemote_CP_Location_Chr = nullptr;              // Read
  uint8_t client_CP_Location_Value = { 0x0C };                                // rear wheel !

  // Server Cycling Power Service ---------------------------------------------------------------
  NimBLEService* server_CyclingPower_Service = nullptr; 
  NimBLECharacteristic* server_CP_Measurement_Chr = nullptr;   // Notify, Read
  NimBLECharacteristic* server_CP_Feature_Chr = nullptr;       // Read
  NimBLECharacteristic* server_CP_Location_Chr = nullptr;      // Read

  void client_CP_Measurement_Notify_Callback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, \
                                                                        uint8_t* pData, size_t length, bool isNotify);
  inline void static Static_CP_Measurement_Notify_Callback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, \
                                            uint8_t* pData, size_t length, bool isNotify) __attribute__((always_inline));
  void client_CP_ControlPoint_Indicate_Callback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, \
                                                                            uint8_t* pData, size_t length, bool isNotify);
  inline void static Static_CP_ControlPoint_Indicate_Callback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, \
                                              uint8_t* pData, size_t length, bool isNotify) __attribute__((always_inline));

  uint16_t trainerInstantPower = 0;
  uint16_t trainerInstantCadence = 0;     // rpm, from CP Measurement crank revolution data
  uint16_t lastCrankRevs = 0, lastCrankEventTime = 0;
  bool haveCrankData = false;
  unsigned long lastCrankChangeMillis = 0;
  void parseCrankCadence(const uint8_t* data, size_t length);
  void static xTaskClientWriteWithResponse(void *parameter);
  TaskHandle_t xTaskClientWriteWithResponseHandle = NULL;
  QueueHandle_t writeQueue = nullptr;

  #define CPS_MAX_PAYLOAD 20
  struct CPSWriteItem {
    uint8_t data[CPS_MAX_PAYLOAD];
    uint8_t length;
  };

  // State of the wheel circumference method (what was last sent to the trainer)
  uint16_t lastSentCircumference_01mm = 0;  // 0 = unknown -> send again
  float lastSentGrade = NAN;                // NAN = unknown -> send again
  bool simParamsNeeded = true;              // (re)send 0x43 before the next grade
  double lastSentWeightKg = 0, lastSentCrr = 0, lastSentCw = 0;
  void resetWheelMethodState(void);
  
public:
  ~CPS();
  static CPS* getInstance();  // Singleton access method
  NimBLERemoteCharacteristic* pRemote_CP_ControlPoint_Chr = nullptr;  // Indicate, Write -> Optional
  void serverCPMeasurementOnSubscribe(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo, uint16_t subValue);
  boolean isServerCPMeasurementNotifyEnabled = false;
  void server_CP_Measurement_Chr_Notify(uint8_t* pData, size_t length);

  void server_setupCPS(NimBLEServer* pServer);
  bool client_CyclingPower_Connect(NimBLEClient* pClient); 
  void client_CP_Subscribe(void); 
  void client_CP_Unsubscribe(void);
  uint16_t getInstantPower(void);
  uint16_t getInstantCadence(void);
  bool client_WriteWithResponse(uint8_t* data, size_t length);
  void write_UnlockCommand(void);
  void write_WheelCircumference(double wheelDiameter_m);
  bool write_WheelCircumference_mm(double circumference_mm);
  bool write_SimParameters(double totalWeightKg, double crr, double cw);
  bool write_SimMode(uint16_t riderWeight, uint16_t RRC, uint16_t WRC);
  bool write_SimGrade(float grade);
  void write_SimWindResistance(uint16_t WRC);
  void setTrainerInNeutral(void);
  void write_ErgMode(uint16_t targetPower_W);
  void updateTrainerResistance(UTILS::TrainerMode zwiftTrainerMode, uint64_t zwiftPower, int64_t zwiftGrade, uint64_t zwiftGearRatio);  
};  // CPS -> Cycling Power Service

#endif  // CYCLINGPOWER_H