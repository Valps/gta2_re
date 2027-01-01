#pragma once

#include "Function.hpp"

class Fix16;
class Sprite;
class Car;

extern Fix16 GetAveragePosition(Fix16 x1, Fix16 x2, Fix16 weight);

extern bool IsSpriteInPlayerCamOrClose(Sprite* pSprt);

extern void ScareAllDrivers(Fix16 x, Fix16 y, Fix16 z);

extern void ScareAllNPCs(Fix16 x, Fix16 y, Fix16 z);

extern const wchar_t* GetEffectName(u16 effect_idx);

extern void GetIniItem_4B48D0(u8 type, char_type* ppRet, FILE* hIniFile);

extern void ClampXYpos(Fix16& xpos, Fix16& ypos);

extern char_type GetGangRemapFromIdx(u8 gang_idx);

extern u16 GetGangCarModelFromIdx(u8 gang_idx);

extern char_type GetGangCarRemapFromIdx(u8 gang_idx);

extern u32 GetGangAngryWeaponFromIdx(u8 gang_idx);

extern u32 GetGangHateWeaponFromIdx(u8 gang_idx);

extern u8 ChooseValidRandomCarModel();

extern void TriggerCarBombInCar(Car* pCar, bool doBleepSound);
