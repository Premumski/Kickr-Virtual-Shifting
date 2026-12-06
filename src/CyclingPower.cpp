// ------------------------------------------------------------------------------------------------
// MODIFIED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Changes: see MODIFICATIONS.md. This file remains licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
#include "CyclingPower.h"
#include "NimBLEManager.h"
#include "Utilities.h"
#include "VirtualShifting.h"
#include "Telemetry.h"
#include "config/configNimBLE.h"
// ------------------------------------------------------------------------------------------------
// COMPILER DIRECTIVE to allow/suppress DEBUG messages that help debugging...
// Uncomment general "#define DEBUG" to activate debug messages for this class
#define DEBUG
// Include these debug utility macros in all cases!
#include "config/configDebug.h"

#ifdef DEBUG
//  Restrict activating one or more of the following DEBUG directives --> process intensive 
//  The overhead can lead to spurious side effects and a loss of quality of service handling!!
//#define DEBUG_CP_MEASUREMENT  // If defined allows for parsing and decoding the Cycling Power Measurement Data
//#define DEBUG_CP_DECODE
#define DEBUG_CPS_CONTROLPOINT_RESPONSE
#endif

/* Cycling Power Service ---------------------------------------------------------------
 * CP Service: 0x1818  
 * CP Characteristic: 0x2A63 (Measurement)    Mandatory
 * CP Characteristic: 0x2A65 (Feature)        Mandatory
 * CP Characteristic: 0x2A5D (Location)       Optional
*/
#define UUID16_SVC_CYCLING_POWER                              NimBLEUUID((uint16_t)0x1818)
#define UUID16_CHR_CYCLING_POWER_MEASUREMENT                  NimBLEUUID((uint16_t)0x2A63)
#define UUID16_CHR_CYCLING_POWER_FEATURE                      NimBLEUUID((uint16_t)0x2A65)
#define UUID16_CHR_CYCLING_POWER_CONTROL_POINT                NimBLEUUID("A026E005-0A7D-4AB3-97FA-F1500F9FEB8B")
#define UUID16_CHR_SENSOR_LOCATION                            NimBLEUUID((uint16_t)0x2A5D)

#ifdef DEBUG
const uint8_t client_CP_Feature_Len = 20; // Num. of Feature elements
const char* client_CP_Feature_Str[client_CP_Feature_Len] = { 
      "Pedal power balance supported",
      "Accumulated torque supported",
      "Wheel revolution data supported",
      "Crank revolution data supported",
      "Extreme magnitudes supported",
      "Extreme angles supported",
      "Top/bottom dead angle supported",
      "Accumulated energy supported",
      "Offset compensation indicator supported",
      "Offset compensation supported",
      "Cycling power measurement characteristic content masking supported",
      "Multiple sensor locations supported",
      "Crank length adj. supported",
      "Chain length adj. supported",
      "Chain weight adj. supported",
      "Span length adj. supported",
      "Sensor measurement context",
      "Instantaineous measurement direction supported",
      "Factory calibrated date supported",
      "Enhanced offset compensation supported" };

const uint8_t client_CP_Sensor_Location_Str_Len = 17;       
const char* client_CP_Sensor_Location_Str[client_CP_Sensor_Location_Str_Len] = { "Other", "Top of shoe", "In shoe", "Hip", 
    "Front wheel", "Left crank", "Right crank", "Left pedal", "Right pedal", "Front hub", 
    "Rear dropout", "Chainstay", "Rear wheel", "Rear hub", "Chest", "Spider", "Chain ring"};
#endif

/*  We only define onSubscribe !!!
    void onRead(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo);
    void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo);  
    void onNotify(NimBLECharacteristic* pCharacteristic);    
*/
class server_CP_Measurement_Chr_callback final : public NimBLECharacteristicCallbacks {
private:
    CPS* cpsInstance;  // LOCAL Pointer to the CPS class instance
public:
    // Constructor to accept a pointer to the CPS class instance
    server_CP_Measurement_Chr_callback(CPS* instance) : cpsInstance(instance) {}
protected:
    inline void onSubscribe(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo, uint16_t subValue) override {
        cpsInstance->serverCPMeasurementOnSubscribe(pCharacteristic, connInfo, subValue);
    }
};

// Initialize the static member
CPS* CPS::instance = nullptr;

void CPS::serverCPMeasurementOnSubscribe(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& connInfo, uint16_t subValue) {
        std::string str = std::string(pCharacteristic->getUUID());
        if(subValue == 0) {
          LOG("Central Unsubscribed: [%s] CPS Measurement", str.c_str());
          isServerCPMeasurementNotifyEnabled = false;
        } else { 
          LOG("Central Subscribed: [%s] CPS Measurement", str.c_str());
          isServerCPMeasurementNotifyEnabled = true;
        }
}

void CPS::server_CP_Measurement_Chr_Notify(uint8_t* pData, size_t length) {
  if(isServerCPMeasurementNotifyEnabled) {
    server_CP_Measurement_Chr->setValue(pData, length);
    server_CP_Measurement_Chr->notify();
  }
}

void CPS::client_CP_Measurement_Notify_Callback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, \
                                                              uint8_t* pData, size_t length, bool isNotify) {
  // Client CP Measurement data is transferred to the Server
  if(NimBLEManager::getInstance()->serverIsConnected) {
    server_CP_Measurement_Chr_Notify(pData, length);
  }
  uint8_t buffer[length]= {}; 
  // Transfer first the contents of data to buffer (array of chars)
  memcpy(buffer, pData, length);
  // Set Trainer Instant Power value UINT16
  memcpy(&trainerInstantPower, &buffer[2], 2); // Transfer buffer fields to variable
  // Cadence from crank revolution data (if the KICKR sends it)
  parseCrankCadence(buffer, length);
  TELEMETRY::measurement(trainerInstantPower, getInstantCadence(), haveCrankData);
  // Push fresh power/cadence to Zwift's Virtual Shifting channel on EVERY trainer measurement.
  // The original only did this when Zwift happened to send a grade/ERG command, so Zwift
  // received power on that channel late and irregularly, and cadence always as 0.
  if(NimBLEManager::getInstance()->serverIsConnected) {
    ZVS::getInstance()->notifyZwiftAsyncTrainerData();
  }

#ifdef DEBUG_CP_MEASUREMENT
  std::string hexString = UTILS::getHexString(buffer, static_cast<uint8_t>(length));
  LOG(" -> Client Rec'd Raw CP Measurement Data: [%d] [%s]", length, hexString.c_str());
  uint8_t offset = 0;
  // Get flags field
  uint16_t flags = 0;
  memcpy(&flags, &buffer[offset], 2); // Transfer buffer fields to variable
  offset += 2;  // UINT16
  // Get Instantaneous Power values UINT16
  uint16_t PowerValue = 0;
  memcpy(&PowerValue, &buffer[offset], 2); // Transfer buffer fields to variable
  offset += 2;  // UINT16
  LOG("Instantaneous Power: %4d", PowerValue);
  // Get the other CP measurement values
  if ((flags & 1) != 0) {
    //  Power Balance Present
    LOG("Pedal Power Balance!");
  }
  if ((flags & 2) != 0) {
    // Accumulated Torque
    LOG("Accumulated Torque!");
  }
  // etcetera...
#endif
} // End cpmc_notify_callback

void CPS::Static_CP_Measurement_Notify_Callback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, \
                                                            uint8_t* pData, size_t length, bool isNotify) {
    if (CPS::instance) {
        CPS::instance->client_CP_Measurement_Notify_Callback(pBLERemoteCharacteristic, pData, length, isNotify);
    }
}

// Constructor
CPS::CPS() { }

// Destructor
CPS::~CPS() { }

CPS* CPS::getInstance() {
    if (CPS::instance == nullptr) {
        CPS::instance = new CPS();
    }
    return CPS::instance;
}

void CPS::server_setupCPS(NimBLEServer* pServer) {
    server_CyclingPower_Service = pServer->createService(UUID16_SVC_CYCLING_POWER);
    server_CP_Measurement_Chr = server_CyclingPower_Service->createCharacteristic(UUID16_CHR_CYCLING_POWER_MEASUREMENT, 
                                                                            NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
    server_CP_Measurement_Chr->setCallbacks(new server_CP_Measurement_Chr_callback(this));

    server_CP_Feature_Chr = server_CyclingPower_Service->createCharacteristic(UUID16_CHR_CYCLING_POWER_FEATURE, 
                                                                            NIMBLE_PROPERTY::READ);
    // Set server CP Feature Flags field                                                                       
    server_CP_Feature_Chr->setValue(client_CP_Feature_Flags);  // Set default                                                                       
    server_CP_Location_Chr = server_CyclingPower_Service->createCharacteristic(UUID16_CHR_SENSOR_LOCATION, 
                                                                            NIMBLE_PROPERTY::READ);
    // Set server_CP_Location for sensor
    server_CP_Location_Chr->setValue(&client_CP_Location_Value, 1); // Set default 
    server_CyclingPower_Service->start();   
}

bool CPS::client_CyclingPower_Connect(NimBLEClient* pClient) {
    // Obtain a reference to the remote CP service.
    pRemote_CyclingPower_Service = pClient->getService(UUID16_SVC_CYCLING_POWER);
    if (pRemote_CyclingPower_Service == nullptr) {
      LOG("Mandatory Cycling Power Service: Not Found!");
      return false;
    }
    LOG("Client_CyclingPower_Service: Found!");
    pRemote_CP_ControlPoint_Chr = pRemote_CyclingPower_Service->getCharacteristic(UUID16_CHR_CYCLING_POWER_CONTROL_POINT);
    if (pRemote_CP_ControlPoint_Chr == nullptr) {
      LOG("Client_CP_ControlPoint_Chr: Not Found!");
      return false;
    }
    LOG("Client_CP_ControlPoint_Chr: Found!"); 
    if(!pRemote_CP_ControlPoint_Chr->canIndicate()) {
      LOG("Mandatory Client_CP_ControlPoint_Chr: Cannot Indicate!");
      return false;
    }  
    if(!pRemote_CP_ControlPoint_Chr->canWrite()) {
      LOG("Mandatory Client_CP_ControlPoint_Chr: Cannot Write!");
      return false;
    }  
    // -----------------------------------------------------------------------------------------------------------------------------------------
    // Start a CRITICAL task pRemote_CP_ControlPoint_Chr write-with-response -> Pin task to core 0 and high priority for best results!
    if(writeQueue == NULL) { // Check first if writeQueue does not exist
      writeQueue = xQueueCreate(8, sizeof(CPSWriteItem)); 
    }  
    // Check first if xTaskClientWriteWithResponse does not exist
    if(xTaskClientWriteWithResponseHandle == NULL) {//                                        24 ?
      xTaskCreatePinnedToCore(CPS::xTaskClientWriteWithResponse, "CPS_WriteTask", 4096, this, 15, &xTaskClientWriteWithResponseHandle, 1);
      LOG("Client CPS ControlPoint xTask Write-With-Response created!");  
    } 
    pRemote_CP_Measurement_Chr = pRemote_CyclingPower_Service->getCharacteristic(UUID16_CHR_CYCLING_POWER_MEASUREMENT);
    if (pRemote_CP_Measurement_Chr == nullptr) {
      LOG("Mandatory client_CP_Measurement_Chr: Not Found!");
      return false;
    } 
    LOG("Client_CP_Measurement_Chr: Found!");  
    if(!pRemote_CP_Measurement_Chr->canNotify()) {
      LOG("Mandatory Client_CP_Measurement_Chr: Cannot Notify!");
      return false;
    } 
    pRemote_CP_Feature_Chr = pRemote_CyclingPower_Service->getCharacteristic(UUID16_CHR_CYCLING_POWER_FEATURE);
    if (pRemote_CP_Feature_Chr == nullptr) {
      LOG("Mandatory Client_CP_Feature_Chr: Not Found!");
      return false;     
    }
    LOG("Client_CP_Feature_Chr: Found!");
    // Read the value of the characteristic.
    if(pRemote_CP_Feature_Chr->canRead()) {
       // Read 32-bit client_CP_Feature_Chr value
      client_CP_Feature_Flags = pRemote_CP_Feature_Chr->readValue<uint32_t>();
      if(server_CP_Feature_Chr) {
        server_CP_Feature_Chr->setValue(client_CP_Feature_Flags); // Transfer/Update the value to the server side
      }
#ifdef DEBUG_CP_DECODE
      const uint8_t CPFC_FIXED_DATALEN = 4;
      uint8_t cpfcData[CPFC_FIXED_DATALEN] = {static_cast<uint8_t>(client_CP_Feature_Flags & 0xff), \
                                              static_cast<uint8_t>(client_CP_Feature_Flags >> 8), \
                                              static_cast<uint8_t>(client_CP_Feature_Flags >> 16), \
                                              static_cast<uint8_t>(client_CP_Feature_Flags >> 24)};
      std::string hexString = UTILS::getHexString(cpfcData, CPFC_FIXED_DATALEN);                                    
      LOG(" -> Client Reads Raw CP Feature bytes: [4] [%s]", hexString.c_str());
      for (int i = 0; i < client_CP_Feature_Len; i++) {
        if ( client_CP_Feature_Flags & (1 << i) )
          LOG("  %s", client_CP_Feature_Str[i]);
      }
#endif
      } // canRead Feature
    pRemote_CP_Location_Chr = pRemote_CyclingPower_Service->getCharacteristic(UUID16_CHR_SENSOR_LOCATION);
    if (pRemote_CP_Location_Chr == nullptr) {
      LOG("Client_CP_Location_Chr: Not Found!");
    } else {
      LOG("Client_CP_Location_Chr: Found!");
      // Read the value of the characteristic.
      if(pRemote_CP_Location_Chr->canRead()) {
        client_CP_Location_Value = pRemote_CP_Location_Chr->readValue<uint8_t>(); 
        if(server_CP_Location_Chr)
          server_CP_Location_Chr->setValue(&client_CP_Location_Value, 1); // Transfer/Update to the server side
        // CP sensor location value is 8 bit
#ifdef DEBUG_CP_DECODE
        if(client_CP_Location_Value <= client_CP_Sensor_Location_Str_Len) 
          LOG(" -> Client Reads CP Location Sensor: Loc#: %d %s", client_CP_Location_Value, \
                                                        client_CP_Sensor_Location_Str[client_CP_Location_Value]);
        else 
          LOG(" -> Client Reads CP Location Sensor: Loc#: %d", client_CP_Location_Value); 
#endif
      }
    }   
    return true;    
}

void CPS::client_CP_ControlPoint_Indicate_Callback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, \
                                                            uint8_t* pData, size_t length, bool isNotify) {
  // The receipt of Control Point settings is acknowledged by the trainer: handle it
  // No pass-on to the server-side !!!!
  if (length == 0) return;  // Prevent buffer overflow

#ifdef DEBUG_CPS_CONTROLPOINT_RESPONSE
  // Convert first the contents of data (array of chars) to HEX presentation
  std::string hexString = UTILS::getHexString(pData, static_cast<uint8_t>(length));
  LOG("CPS Control Point Rsp: [%s]", hexString.c_str());
#endif  
}

void CPS::Static_CP_ControlPoint_Indicate_Callback(NimBLERemoteCharacteristic* pBLERemoteCharacteristic, \
                                                              uint8_t* pData, size_t length, bool isNotify) {
    if (CPS::instance) {
        CPS::instance->client_CP_ControlPoint_Indicate_Callback(pBLERemoteCharacteristic, pData, length, isNotify);
    }
};

void CPS::client_CP_Subscribe(void) { 
  if ( pRemote_CP_ControlPoint_Chr != nullptr )
    if( !pRemote_CP_ControlPoint_Chr->subscribe(indications, Static_CP_ControlPoint_Indicate_Callback) )
      LOG(">>> ERROR remote CP Control Point Subscribe failed!");
  if ( pRemote_CP_Measurement_Chr != nullptr )
    if( !pRemote_CP_Measurement_Chr->subscribe(notifications, Static_CP_Measurement_Notify_Callback) )
      LOG(">>> ERROR remote CP Measure Subscribe failed!");            
  // --------------------------Unlock the Wahoo trainer ------------------------------------
  delay(5); // Time to settle after subscribe
  write_UnlockCommand();
  LOG("Client sends CP Control Point: [20 EE FC] -> Wahoo Unlock Command Key");
  resetWheelMethodState();  // send SIM parameters, wheel size and grade again after (re)connect
  delay(50); // Give the Wahoo trainer some time to wake up
  // -------------------------------------------------------------------------------------- 
};

void CPS::client_CP_Unsubscribe(void) {
  if ( pRemote_CP_ControlPoint_Chr != nullptr )
    if( !pRemote_CP_ControlPoint_Chr->unsubscribe(false) )
      LOG(">>> ERROR remote CP Control Point UNsubscribe failed!");

  if ( pRemote_CP_Measurement_Chr != nullptr )
    if( !pRemote_CP_Measurement_Chr->unsubscribe(false) )
      LOG(">>> ERROR remote CP Measure UNsubscribe failed!");
};

uint16_t CPS::getInstantPower(void) {
  return trainerInstantPower;
};

uint16_t CPS::getInstantCadence(void) {
  // No new crank event for 3 s -> rider stopped pedalling
  if (haveCrankData && (millis() - lastCrankChangeMillis > 3000)) trainerInstantCadence = 0;
  return trainerInstantCadence;
};

void CPS::parseCrankCadence(const uint8_t* data, size_t length) {
  // Bluetooth Cycling Power Measurement: flags(2) power(2) then optional fields in this order
  if (length < 4) return;
  uint16_t flags = data[0] | (data[1] << 8);
  if (!(flags & 0x20)) return;                // bit 5: crank revolution data present
  size_t offset = 4;
  if (flags & 0x01) offset += 1;              // bit 0: pedal power balance
  if (flags & 0x04) offset += 2;              // bit 2: accumulated torque
  if (flags & 0x10) offset += 6;              // bit 4: wheel revolution data (uint32 + uint16)
  if (length < offset + 4) return;
  uint16_t crankRevs = data[offset] | (data[offset + 1] << 8);
  uint16_t eventTime = data[offset + 2] | (data[offset + 3] << 8);  // 1/1024 s
  if (haveCrankData) {
    uint16_t dRevs = (uint16_t)(crankRevs - lastCrankRevs);   // uint16 roll-over safe
    uint16_t dTime = (uint16_t)(eventTime - lastCrankEventTime);
    if (dRevs > 0 && dTime > 0) {
      uint32_t rpm = ((uint32_t)dRevs * 60u * 1024u) / dTime;
      if (rpm < 250) trainerInstantCadence = (uint16_t)rpm;
      lastCrankChangeMillis = millis();
    }
  } else {
    lastCrankChangeMillis = millis();
  }
  lastCrankRevs = crankRevs;
  lastCrankEventTime = eventTime;
  haveCrankData = true;
};

void CPS::xTaskClientWriteWithResponse(void* parameter) {
  CPS* cps = static_cast<CPS*>(parameter);
  CPSWriteItem item;
  // Give Wahoo trainer at least 50 ms to process previous CP-command
  const TickType_t kPostWriteDelay = pdMS_TO_TICKS(50);

  while (true) {
    if (xQueueReceive(cps->writeQueue, &item, portMAX_DELAY) == pdTRUE) {
      // sanity check
      if (!cps->pRemote_CP_ControlPoint_Chr) {
        LOG(">>> CPS CP Error: characteristic not writable");
        continue;
      }

      uint32_t writeStart = millis();
      bool ok = cps->pRemote_CP_ControlPoint_Chr->writeValue(item.data, item.length, true);
      TELEMETRY::writeDone(ok, millis() - writeStart);
      if (!ok) {
        TELEMETRY::log(TELEMETRY::INFO, "KICKR: Befehl 0x%02X fehlgeschlagen", item.data[0]);
        LOG(">>> CPS CP Error: write failed");
      }

      // ---- TRAINER THROTTLE ---- 
      vTaskDelay(kPostWriteDelay);
    }
  }
};

bool CPS::client_WriteWithResponse(uint8_t* data, size_t length) {
    if (!writeQueue || length > CPS_MAX_PAYLOAD) return false;

    CPSWriteItem item;
    memcpy(item.data, data, length);
    item.length = length;

    // Wait briefly if the queue is full instead of silently dropping the command
    if (xQueueSend(writeQueue, &item, pdMS_TO_TICKS(100)) != pdTRUE) {
      LOG(">>> CPS CP Error: write queue full, command dropped");
      TELEMETRY::commandsFailed = TELEMETRY::commandsFailed + 1;
      TELEMETRY::log(TELEMETRY::INFO, "Warteschlange voll: Befehl 0x%02X verworfen", data[0]);
      return false;
    }
    return true;
};

void CPS::write_UnlockCommand(void) {
  uint8_t unlockCommand[3] = {0x20, 0xEE, 0xFC}; // Wahoo Unlock command
  // Write with response (required by legacy Kickr firmware)
  client_WriteWithResponse(unlockCommand, sizeof(unlockCommand));
};

void CPS::write_WheelCircumference(double wheelDiameter_m) {
  // Legacy signature (diameter in m) -> circumference in mm
  write_WheelCircumference_mm((double)UTILS::pi * wheelDiameter_m * 1000.0);
};

bool CPS::write_WheelCircumference_mm(double circumference_mm) {
  // Wahoo CPS opcode for Set Wheel Circumference
  // Unit is 0.1 mm (confirmed by GoldenCheetah, qdomyos-zwift and a sniff of the Wahoo app),
  // so the maximum is 6553.5 mm. The original code sent whole mm, i.e. a 10x too small wheel.
  const uint8_t OPCODE_SET_WHEEL_CIRCUMFERENCE = 0x48;

  double value = circumference_mm * 10.0;
  if (value < 1.0) value = 1.0;
  if (value > 65535.0) value = 65535.0;
  uint16_t circumference_01mm = (uint16_t)lround(value);

  uint8_t cpwtData[3];
  cpwtData[0] = OPCODE_SET_WHEEL_CIRCUMFERENCE;
  cpwtData[1] = circumference_01mm & 0xFF;         // LSB
  cpwtData[2] = (circumference_01mm >> 8) & 0xFF;  // MSB

  LOG("Client sends to Wahoo Control Point: [ %02X %02X %02X ] --> Set wheel circumference: %.1f mm",
    cpwtData[0], cpwtData[1], cpwtData[2], circumference_01mm / 10.0);

  // Legacy KICKR requires write-with-response
  bool queued = client_WriteWithResponse(cpwtData, sizeof(cpwtData));
  if (queued) {
    TELEMETRY::sentCircumferenceMm = circumference_01mm / 10.0f;
    TELEMETRY::log(TELEMETRY::TO_KICKR, "Radumfang %.1f mm", circumference_01mm / 10.0);
  }
  return queued;
};

bool CPS::write_SimParameters(double totalWeightKg, double crr, double cw) {
  // Wahoo 0x43: weight in kg*100, Crr and Cw scaled as configured in configKickr.h
  double w = totalWeightKg * 100.0;  if (w < 0) w = 0;  if (w > 65535.0) w = 65535.0;
  double r = crr * WAHOO_CRR_SCALE;  if (r < 0) r = 0;  if (r > 65535.0) r = 65535.0;
  double c = cw  * WAHOO_CW_SCALE;   if (c < 0) c = 0;  if (c > 65535.0) c = 65535.0;
  LOG("Sim parameters: weight %.1f kg, Crr %.4f, Cw %.3f kg/m", totalWeightKg, crr, cw);
  bool queued = write_SimMode((uint16_t)lround(w), (uint16_t)lround(r), (uint16_t)lround(c));
  if (queued) {
    TELEMETRY::sentWeightKg = totalWeightKg; TELEMETRY::sentCrr = crr; TELEMETRY::sentCw = cw;
    TELEMETRY::log(TELEMETRY::TO_KICKR, "Sim-Modus: %.1f kg, Crr %.4f, Cw %.3f", totalWeightKg, crr, cw);
  }
  return queued;
};

void CPS::resetWheelMethodState(void) {
  lastSentCircumference_01mm = 0;
  lastSentGrade = NAN;
  simParamsNeeded = true;
};

bool CPS::write_SimMode(uint16_t riderWeight, uint16_t RRC, uint16_t WRC) {
  // riderWeight: kg * 100  (e.g. 72.0 kg -> 7200)
  // RRC: rolling resistance coefficient * 10^5
  // WRC: wind resistance coefficient * 10^4

  uint8_t cpwtData[7];

  cpwtData[0] = 0x43;                  // Set Simulation Mode opcode

  // Rider weight (uint16, little endian)
  cpwtData[1] = riderWeight & 0xFF;
  cpwtData[2] = (riderWeight >> 8) & 0xFF;

  // Rolling Resistance Coefficient (uint16, little endian)
  cpwtData[3] = RRC & 0xFF;
  cpwtData[4] = (RRC >> 8) & 0xFF;

  // Wind Resistance Coefficient (uint16, little endian)
  cpwtData[5] = WRC & 0xFF;
  cpwtData[6] = (WRC >> 8) & 0xFF;

  LOG("Client sends to Wahoo Control Point: [ %02X %02X %02X %02X %02X %02X %02X ] --> Set Simulation Mode",
    cpwtData[0], cpwtData[1], cpwtData[2], cpwtData[3], cpwtData[4], cpwtData[5], cpwtData[6]);

  // Write with response (required by legacy Kickr firmware)
  return client_WriteWithResponse(cpwtData, sizeof(cpwtData));
};

bool CPS::write_SimGrade(float grade) {
  // grade is provided in percent (e.g. 6.5 for 6.5%)
  // Wahoo expects a normalized value in range [-1.0 .. +1.0]

  float normalized = grade / 100.0f;

  // Clamp to valid range
  if (normalized >  1.0f) normalized =  1.0f;
  if (normalized < -1.0f) normalized = -1.0f;

  // Map [-1.0 .. +1.0] to [0 .. 65535]
  uint16_t encoded =
    (uint16_t)(((normalized + 1.0f) * 65535.0f) / 2.0f);

  uint8_t cpwtData[3];
  cpwtData[0] = 0x46;                 // Set Sim Grade opcode
  cpwtData[1] = encoded & 0xFF;       // LSB
  cpwtData[2] = (encoded >> 8) & 0xFF;// MSB

  LOG("Client sends to Wahoo Control Point: [ %02X %02X %02X ] --> Set Grade: %5.2f%%",
    cpwtData[0], cpwtData[1], cpwtData[2], grade);

  // Legacy Kickr requires write-with-response
  bool queued = client_WriteWithResponse(cpwtData, sizeof(cpwtData));
  if (queued) TELEMETRY::sentGrade = grade;  // too frequent for the event log
  return queued;
};

void CPS::setTrainerInNeutral(void) {
#ifdef VS_WHEEL_CIRCUMFERENCE_METHOD
    // Leave the trainer with its normal wheel size, so riding without the dongle feels normal
    write_WheelCircumference_mm(WHEEL_CIRCUMFERENCE_MM);
    resetWheelMethodState();
#endif
    write_SimGrade(0.0f);
};

void CPS::write_SimWindResistance(uint16_t WRC) {
const uint8_t CPS_OP_SET_SIM_WIND_RESISTANCE = 0x45; // decimal 69

    uint8_t cpwtData[3];
    cpwtData[0] = CPS_OP_SET_SIM_WIND_RESISTANCE;
    cpwtData[1] = static_cast<uint8_t>(WRC & 0xFF);        // LSB
    cpwtData[2] = static_cast<uint8_t>((WRC >> 8) & 0xFF); // MSB

    LOG("Client sends to Wahoo Control Point: [ %02X %02X %02X ] --> Set Wind Resistance: %.3f",
        cpwtData[0], cpwtData[1], cpwtData[2], (float)WRC / 10000.0);
	
    client_WriteWithResponse(cpwtData, sizeof(cpwtData));
};

void CPS::write_ErgMode(uint16_t targetPower_W) {
  const uint8_t OPCODE_SET_ERG_MODE = 0x42;

  uint8_t cpwtData[3];
  cpwtData[0] = OPCODE_SET_ERG_MODE;
  cpwtData[1] = targetPower_W & 0xFF;         // LSB
  cpwtData[2] = (targetPower_W >> 8) & 0xFF;  // MSB

  LOG("Client sends to Wahoo Control Point: [ %02X %02X %02X ] --> Set Target Power: %u W",
    cpwtData[0], cpwtData[1], cpwtData[2], targetPower_W
  );

  // Legacy KICKR requires write-with-response
  if (client_WriteWithResponse(cpwtData, sizeof(cpwtData))) {
    if (TELEMETRY::sentErgPower != targetPower_W)
      TELEMETRY::log(TELEMETRY::TO_KICKR, "ERG %u W", targetPower_W);
    TELEMETRY::sentErgPower = targetPower_W;
  }
};

void CPS::updateTrainerResistance(UTILS::TrainerMode zwiftTrainerMode, uint64_t zwiftPower, int64_t zwiftGrade, uint64_t zwiftGearRatio) {
#ifdef VS_WHEEL_CIRCUMFERENCE_METHOD
  // ---------------- Wheel circumference method ----------------
  if (zwiftTrainerMode == UTILS::TrainerMode::ERG_MODE) {
    write_ErgMode((uint16_t)zwiftPower);
    // ERG overrides SIM: SIM parameters and grade must be sent again when leaving ERG
    simParamsNeeded = true;
    lastSentGrade = NAN;
    return;
  }

  // SIM mode (gear ratio 0) or SIM mode + Virtual Shifting
  double weightKg = UTILS::totalWeightKg;
  double crr = UTILS::getEffectiveCrr();
  double cw  = UTILS::getEffectiveCw();
  if (simParamsNeeded || fabs(weightKg - lastSentWeightKg) > 0.05 ||
      fabs(crr - lastSentCrr) > 0.00005 || fabs(cw - lastSentCw) > 0.0005) {
    if (write_SimParameters(weightKg, crr, cw)) {
      lastSentWeightKg = weightKg; lastSentCrr = crr; lastSentCw = cw;
      simParamsNeeded = false;
    }
    lastSentGrade = NAN;  // grade has to follow 0x43
  }

  // circumference' = circumference * virtualRatio / physicalRatio
  double circumference_mm = WHEEL_CIRCUMFERENCE_MM;
  if (zwiftTrainerMode == UTILS::TrainerMode::SIM_MODE_VIRTUAL_SHIFTING && zwiftGearRatio > 0) {
    double virtualRatio = ((double)zwiftGearRatio / 10000.0) * VS_GEAR_SCALE;
    circumference_mm = WHEEL_CIRCUMFERENCE_MM * virtualRatio / PHYSICAL_GEAR_RATIO;
  }
  double c01 = circumference_mm * 10.0;
  if (c01 > 65535.0) c01 = 65535.0;
  uint16_t circumference_01mm = (uint16_t)lround(c01);
  if (circumference_01mm != lastSentCircumference_01mm) {
    if (write_WheelCircumference_mm(circumference_mm))
      lastSentCircumference_01mm = circumference_01mm;
    lastSentGrade = NAN;  // resend grade after a shift, as qdomyos-zwift does
  }

  // Zwift grade (0.01 %) passed on unchanged, only the DIFFICULTY setting is applied
  float grade = ((float)zwiftGrade / 100.0f) * ((float)UTILS::difficulty / 100.0f);
  if (isnan(lastSentGrade) || fabsf(grade - lastSentGrade) >= 0.01f) {
    if (write_SimGrade(grade))
      lastSentGrade = grade;
  }
  return;
#else

  // SIM Mode (NO VS), use simple Track Resistance
  if (zwiftTrainerMode == UTILS::TrainerMode::SIM_MODE) {
    float grade = (float)zwiftGrade / 100.0f;
    write_SimGrade(grade);
    uint16_t WRC = (uint16_t)round(UTILS::windResistanceCoefficient * 10000.0);
    write_SimWindResistance(WRC);
    return;
  }
  if (zwiftTrainerMode == UTILS::TrainerMode::SIM_MODE_VIRTUAL_SHIFTING) {
    // SIM Mode + VS -> use calculated Track Resistance
    float grade = (float)UTILS::calculateGearedZwiftGrade(zwiftGrade/100.0f, zwiftGearRatio/10000.0f);
    write_SimGrade(grade);
    uint16_t WRC = (uint16_t)round(UTILS::windResistanceCoefficient * 10000.0);
    write_SimWindResistance(WRC);
    return;
  }
  if (zwiftTrainerMode == UTILS::TrainerMode::ERG_MODE) { 
    // ERG Mode -> Write Target Power 
    write_ErgMode((uint16_t)zwiftPower);
  }
#endif
};


