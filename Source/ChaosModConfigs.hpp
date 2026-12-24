#pragma once

#include "Function.hpp"
#include "fix16.hpp"

// Timing

u16 gAllLightsPurpleSeconds = 30;
u16 gZoomPlayerSpriteSeconds = 75;

s16 gAirRaidAlarmTime = 75;
s16 gAirRaidExplosionTimeDur = 100;
s16 gAirRaidRadius = 4;
u16 gAirRaidFramesBetweenShells = 10;
Fix16 gAirRaidShellingPosWeight_Car = Fix16(0.38f);  // bias towards the initial (siren) position
Fix16 gAirRaidShellingPosWeight_Foot = Fix16(0.8f);  // bias towards the initial (siren) position

u16 gFireAndWaterSeconds = 60;
u16 gLowFPSSeconds = 40;
u16 gRotateHUDSecondsBase = 25; // 25 * 3
u16 gMartialLawSeconds = 75;
u16 gBeybladeSeconds = 5;

