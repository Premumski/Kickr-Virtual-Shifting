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
  void static xTaskClientWriteWithResponse(void *parameter);
  TaskHandle_t xTaskClientWriteWithResponseHandle = NULL;
  QueueHandle_t writeQueue = nullptr;

  #define CPS_MAX_PAYLOAD 20
  struct CPSWriteItem {
    uint8_t data[CPS_MAX_PAYLOAD];
    uint8_t length;
  };
  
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
  void client_WriteWithResponse(uint8_t* data, size_t length);
  void write_UnlockCommand(void);
  void write_WheelCircumference(double wheelDiameter_m);
  void write_SimMode(uint16_t riderWeight, uint16_t RRC, uint16_t WRC);
  void write_SimGrade(float grade);
  void write_SimWindResistance(uint16_t WRC);
  void setTrainerInNeutral(void);
  void write_ErgMode(uint16_t targetPower_W);
  void updateTrainerResistance(UTILS::TrainerMode zwiftTrainerMode, uint64_t zwiftPower, int64_t zwiftGrade, uint64_t zwiftGearRatio);  
};  // CPS -> Cycling Power Service

#endif  // CYCLINGPOWER_H