// ------------------------------------------------------------------------------------------------
// MODIFIED 2026-12-06 by Premumski (https://github.com/Premumski/Kickr-Virtual-Shifting),
// a modified version of Kickr-Virtual-Shifting by J. van den Berg (Berg0162), GPL-3.0.
// Changes: see MODIFICATIONS.md. This file remains licensed under GPL-3.0 (see LICENSE).
// ------------------------------------------------------------------------------------------------
#ifndef CONFIG_KICKR_H
#define CONFIG_KICKR_H

// To calculate the speed we assume a default wheel diameter of 0.7m and take the current 
// cadence from the trainer
#define WHEELDIAMETER 0.7  // Wheel diameter in m

// Internal "difficulty" setting used to modify some calculations
#define DIFFICULTY 100  // Difficulty in percentage (0-200%)

// As the Zwift Cog has 14 teeth and a standard chainring 34 teeth the default ratio is 
// defined at 2.4 which roughly matches Zwift Gear 12
// Calculated as Chainring/Sprocket --> 2.4 equals gear 12 
#define DEFAULTGEARRATIO 2.4  // Default gear ratio of the bike (chainring / sprocket)

// Perceptual scaling exponent ALPHA (tunable)
//  1.0	  Linear, harsh
//  0.9	  Sharp, race-oriented
//  0.8	  Natural, cassette-like (recommended)
//  0.7	  Softer, forgiving
//  0.6	  Very smooth, ERG-like
// Check repo documentation: /docs/Alpha_Explained.md
#define ALPHA 0.8

// ================================================================================================
//  VIRTUAL SHIFTING VIA WAHOO WHEEL CIRCUMFERENCE (recommended for KICKR v4 / v5)
// ================================================================================================
// Instead of scaling Zwift's grade, the bridge tells the KICKR a different wheel circumference
// on every shift (Wahoo opcode 0x48). The KICKR computes its simulated speed as
//      v = cadence * physicalRatio * circumference
// Setting  circumference' = circumference * zwiftRatio / physicalRatio  gives exactly the speed
// the rider would have in the virtual gear. The KICKR firmware then applies the complete road
// physics (grade, weight, rolling + air resistance) itself, in its own fast control loop.
// Grade, weight, Crr and Cw from Zwift are passed on unchanged.
// Comment out the next line to go back to the original grade-scaling method (ALPHA above).
#define VS_WHEEL_CIRCUMFERENCE_METHOD

// Physical drivetrain ON the trainer: chainring teeth / cog teeth
// Zwift Cog (Wahoo / multi-trainer version) = 14 teeth, Elite version = 18 teeth
#define CHAINRING_TEETH 52
#define COG_TEETH 14
#define PHYSICAL_GEAR_RATIO ((double)CHAINRING_TEETH / (double)COG_TEETH)  // 52/14 = 3.714

// Reference wheel circumference in mm used for the virtual speed (2096 = 700x23C, 2105 = 700x25C)
// Also restored on the trainer when Zwift disconnects or Virtual Shifting is switched off.
#define WHEEL_CIRCUMFERENCE_MM 2096.0

// Optional global gear scaling: 1.0 = Zwift's gear ratios exactly.
// > 1.0 makes every virtual gear heavier, < 1.0 lighter (e.g. 0.9 = 10% lighter).
#define VS_GEAR_SCALE 1.0

// Wahoo "Set Simulation Mode" (0x43) scaling factors. Wahoo does not publish its protocol and
// open-source projects disagree here: GoldenCheetah uses Crr*10000 / Cw*1000,
// qdomyos-zwift uses Crr*1000 / Cw*1000. Default follows GoldenCheetah.
// Test: flat road (0%), gear ~12, 90 rpm. If it feels absurdly heavy try CRR scale 1000.0
#define WAHOO_CRR_SCALE 10000.0
#define WAHOO_CW_SCALE   1000.0

// Fallback simulation parameters, used until Zwift has sent its own (or when Zwift's values
// are implausible). Weight = rider + bike.
#define DEFAULT_TOTAL_WEIGHT_KG 85.0
#define DEFAULT_CRR 0.004   // asphalt road
#define DEFAULT_CW  0.51    // kg/m, road bike (F_air = 0.5 * Cw * v^2)
// true = use Crr/Cw values sent by Zwift (if plausible), false = always use the defaults above
#define USE_ZWIFT_CRR_CW true

#endif // CONFIG_KICKR_H