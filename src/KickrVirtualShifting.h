// ------------------------------------------------------------------------------------------------
// MODIFIED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Changes: see MODIFICATIONS.md. This file remains licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
#ifndef KICKRSVIRTUALSHIFTING_H
#define KICKRSVIRTUALSHIFTING_H

static const char* CODE_VERSION = "1.0.0";

#include <NimBLEDevice.h>
#include <nimble/nimble/host/services/gap/include/services/gap/ble_svc_gap.h>

// Include the debug utility macros in all cases!
#include "config/configDebug.h"

// ------------------------------------------------------------------------------------------------
// Include all NimBLE related constants
#include "config/configNimBLE.h"

// ------------------------------------------------------------------------------------------------
// Include Tacx trainer specific settings
#include "config/configKickr.h"

// ------------------------------------------------------------------------------------------------
// Include some general component
#include "Utilities.h"

// ------------------------------------------------------------------------------------------------
// Include NimBLE Manager class
#include "NimBLEManager.h"
#include "Telemetry.h"
NimBLEManager* BLEmanager = NimBLEManager::getInstance();

#endif // KICKRSVIRTUALSHIFTING_H