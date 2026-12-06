// ------------------------------------------------------------------------------------------------
// MODIFIED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Changes: see MODIFICATIONS.md. This file remains licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
#ifndef CONFIG_NIMBLE_H_
#define CONFIG_NIMBLE_H_

// ---------------------------------------------------------------------------------------
// NimBLE Client, Server related settings ------------------------------------------------
#define BLE_APPEARANCE_GENERIC_CYCLING 0 // Wahoo sets this always to zero!
// Name this dongle advertises to Zwift. With two dongles give each its own name, e.g. "KICKRS1" / "KICKRS2"
#define THISDEVICENAME "KICKRS" // Shortname 

// ---------------------------------------------------------------------------------------
// Select ONE specific KICKR when several trainers are in Bluetooth range.
// ""  = connect to the first KICKR found (original behaviour).
// Otherwise (not case-sensitive) either a part of the trainer's Bluetooth name as shown in the
// Wahoo app or on the Zwift pairing screen, e.g. "KICKR 1A2B" or just "1A2B",
// or its MAC address, e.g. "f4:12:fa:3b:9c:01".
// Tip: the dongle display shows the ID of the connected KICKR ("1A2B") in the Kickr row.
// For a list of all trainers found: enable "#define GLOBAL_DEBUG" in config/configDebug.h and
// "#define CDC_JTAG" in the sketch, then open the Serial Monitor.
#define TRAINER_FILTER "86F8"   // only connect to "KICKR 86F8"

// ---------------------------------------------------------------------------------------
// Wahoo has realeased KICKR (firmware) versions that expose FTMS in addition to CPS
// Consult repository documentation to check in what rare cases this is usefull!
// Uncomment "#define FTMS_ENABLE" to activate, ONLY when this is applicable to your setup!
//#define FTMS_ENABLE

// ---------------------------------------------------------------------------------------
// Training Apps set MTU after connection from 23 to 255, this allows for max data throughput!
const uint8_t MAX_PAYLOAD = 20;  // Max 20 (23-3) byte size for array DATA and strings
// Preferred Connection Parameters for max data throughput: Client-side (!) AND Server-side !
const uint16_t ConnectionMinInterval = 6; 	// Min interval (7.5ms)  
const uint16_t ConnectionMaxInterval = 12;	// Max interval (15ms)  
const uint16_t ConnectionLatency = 0;   	// No slave latency (immediate response)
const uint16_t ConnectionTimeout = 200; 	// Supervision timeout (2 seconds before disconnect)
const uint16_t ScanInterval = 160;		// Scan every 100ms (160 * 0.625ms)
const uint16_t ScanWindow = 160;		// Active scanning for 100ms (160 * 0.625ms)
const uint16_t ConnectionMTU = 255;     	// ATT (Attribute Protocol) Maximum Transmission Unit
const uint16_t AdvertiseMinInterval = 160;	// 100ms (160 * 0.625ms)
const uint16_t AdvertiseMaxInterval = 240;	// 150ms (240 * 0.625ms)

// ---------------------------------------------------------------------------------------
const bool indications = false;  //false as first argument to subscribe (!) to indications
const bool notifications = true; //true as first argument to subscribe to notifications

// ---------------------------------------------------------------------------------------
// Set Arduino IDE Tools Menu --> Events Run On: "Core 1"
// Set Arduino IDE Tools Menu --> Arduino Runs On: "Core 1"
// xTask constants to set xTasks to run on "Core 0" or "Core 1"
const BaseType_t xTaskCoreID0 = 0;
const BaseType_t xTaskCoreID1 = 1;

#endif // CONFIG_NIMBLE_H_
