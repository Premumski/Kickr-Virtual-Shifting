// ------------------------------------------------------------------------------------------------
// MODIFIED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Changes: see MODIFICATIONS.md. This file remains licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
#ifndef CONFIGDEBUG_H_
#define CONFIGDEBUG_H_

// ------------------------------------------------------------------------------------------------
// COMPILER DIRECTIVE to allow/suppress ALL DEBUG messages that help to debug code sections
// Uncomment general "#define GLOBAL_DEBUG" to activate the Tacx-Virtual-Shifting master switch...
// Switched OFF by default: every log line costs Serial output plus delay(2) inside the Bluetooth
// callbacks, which delays data to Zwift. Enable only for troubleshooting (with CDC_JTAG in the sketch).
//#define GLOBAL_DEBUG
// ------------------------------------------------------------------------------------------------

#include "Utilities.h"

// If global GLOBAL_DEBUG is defined and local file DEBUG is defined
#if defined(GLOBAL_DEBUG) && defined(DEBUG)
  #define LOG(...) UTILS::logF(__VA_ARGS__)  // Use logF instead of Serial.printf()
#else
  #undef DEBUG
  #define LOG(...)
#endif

#endif // CONFIGDEBUG_H_