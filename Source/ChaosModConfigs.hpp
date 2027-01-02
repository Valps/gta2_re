#pragma once

#include "Function.hpp"
#include "fix16.hpp"

// Default timing

u16 gAllLightsPurpleSeconds = 85;
u16 gZoomPlayerSpriteSeconds = 75;

s16 gAirRaidAlarmTime = 75;
s16 gAirRaidExplosionTimeDur = 100; // shelling ticks duration
s16 gAirRaidRadius = 4;
u16 gAirRaidFramesBetweenShells = 10;
Fix16 gAirRaidShellingPosWeight_Car = Fix16(0.38f);  // bias towards the initial (siren) position
Fix16 gAirRaidShellingPosWeight_Foot = Fix16(0.8f);  // bias towards the initial (siren) position

u16 gFireAndWaterSeconds = 65;
u16 gLowFPSSeconds = 38;
u16 gRotateHUDSecondsBase = 25; // 25 * 3
u16 gMartialLawSeconds = 75;
u16 gBeybladeSeconds = 5;
u16 gTowTrucksEverySeconds = 65;
u16 gHonkAlwaysSeconds = 40;
u16 gBusyTrafficSeconds = 85;
u16 gNoTrafficSeconds = 50;
u16 gTeleportHighSeconds = 5;  
u16 gTeleportHighInvulTime = 75; // enable invulnerability if the player is falling on foot
u16 gKillOnPunchSeconds = 65;
u16 gTravelToTheFutureSeconds = 15;
u16 gOHKOSeconds = 75;
u16 gAllPowerupsSeconds = 75; // Only for deactivating the powerups at the end
u16 gAngryDrivers = 75;
u16 gUndecidedDriversSeconds = 85;
u16 gUndecidedDriversTicksBetween = 60; // ticks
u16 gCopCarsEverySeconds = 80;
u16 gAllExplosionsLargeSeconds = 45;
u16 gSuperstarSeconds = 45;
u16 gGangCarMarkingSeconds = 60;
u16 gNoGangCarMarksSeconds = 90;
u16 gDisableHUDSeconds = 55;
u16 gShowAllArrowsSeconds = 60;

u16 gSolarEclipseTransitionSeconds = 30; // Light to dark, and vice-versa
u16 gSolarEclipseFullDarkSeconds = 20;  // total: 30 + 20 + 30

u16 gHideAllArrowsSeconds = 65;
u16 gLockToCurrWeaponSeconds = 45;
u16 gAllPedsMuggersSeconds = 65;
u16 gGhostTownSeconds = 45;
u16 gPacifistModeSeconds = 45;
u16 gRainbowCarsSeconds = 75;
u16 gRainbowCarsTicksBetween = 10; // ticks
u16 gShapeshifterPedsSeconds = 65;
u16 gShapeshifterPedsTicksBetween = 10; // ticks
u16 gBackwardShootingSeconds = 65;
u16 gHellLightingSeconds = 70;
Fix16 gHellLightAmbient = Fix16(0.25f);
u16 gRandomizePickupsSeconds = 70;
u16 gOilSpinSeconds = 50;
u16 gOilSpinTicksBetween = 130; // ticks
u16 gDisableSteerAssistSeconds = 80;
u16 gEveryoneNakedSeconds = 70;
u16 gOpenAllDoors = 75;
u16 gOverpoweredElectroSeconds = 60;
u16 gFastClaudeSeconds = 50;
Fix16 gFastClaudeSpeed = Fix16(0xC50, 0);
u16 gSlowClaudeSeconds = 20;
Fix16 gSlowClaudeSpeed = Fix16(0x100, 0);
u16 gBountyPlayerSeconds = 30;
u16 gNoReloadTimeSeconds = 40;
u16 gRandomVocalsSeconds = 90;
u16 gRandomVocalsTicksBetween = 7 * 30; // ticks
u16 gRandomCarEnginesSeconds = 90;
u16 gTakeABreakSeconds = 5;
u16 gCarOHKOSeconds = 40;
u16 gGhostRiderSeconds = 60;
u16 gMiniCarsSeconds = 60;
u16 gAroundAroundSeconds = 30;
u16 gAroundAroundTicksBetween = 30; // 30 ticks = 1 second
u16 gJumpKillsSeconds = 30;
u16 gNoSpriteRenderSeconds = 20;
u16 gLockAllCarsSeconds = 40;
u16 gRandomizeCarModelPhysicsSeconds = 70;
u16 gFreeShoppingSeconds = 90;
u16 gNoCopsSeconds = 65;
u16 gRandomGangsSeconds = (2 * 60) + 30;  // 2 and half minutes 
u16 gFastForwardSeconds = 60;   // 60 seconds in-game, but in real life it's less than that
u16 gElectromanSeconds = 40;
Fix16 gElectromanRange = Fix16(4);
u16 gFakePauseSeconds = 40;

bool gPreserveOriginalGangs = false;
bool gDoBleepSoundOnCarBombTrigger = false;

// Rapid fire

s16 gRapidFireDurationSeconds = 10;
u16 gRapidFireTicksBetweenFires = 15 * 60 * 30; // 15 minutes
u16 gRapidFireTicksBetweenEffects = 30; // 1 second
