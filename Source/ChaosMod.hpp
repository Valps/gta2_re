#pragma once

#include "Function.hpp"

namespace ChaosEffects
{
enum
{
    increase_wanted_level_0 = 0,
    explode_all_cars_onscreen_1 = 1,
    electrocute_all_npcs_2 = 2,
};
}

struct ChaosSettings
{
    ChaosSettings()
    {
        mActived = true;
        //mOnTimeSeconds = 60;
        mWaitTimeSeconds = 10;
    }

    bool mActived;
    //u16 mOnTimeSeconds;
    u16 mWaitTimeSeconds;
};

struct ChaosEffectsStatus
{
    bool bDisableHud;
    bool bInvisibility;
};

class ChaosManager
{
    public:
    ChaosManager();
    ~ChaosManager();
    void SetupChaosManager();
    void Service();

    void IncreaseWantedLevel();
    void ExplodeAllCarsOnScreen();
    void ElectrocuteAllNpcs();

    bool mIsActive;
    u16 mOnTime;
    u16 mWaitTime;   // time between activations
    u16 mCurrTime;   // time remaining to activate
    s32 mPagerIdx;


};

extern ChaosSettings gChaosSettings;
extern ChaosManager* gChaosManager;