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

#endif // CONFIG_KICKR_H