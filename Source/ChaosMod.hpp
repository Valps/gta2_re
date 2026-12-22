#pragma once

#include "Function.hpp"

struct ChaosSettings
{
    ChaosSettings()
    {
        mActived = true;
        //mOnTimeSeconds = 60;
        mWaitTimeSeconds = 60;
    }

    bool mActived;
    //u16 mOnTimeSeconds;
    u16 mWaitTimeSeconds;
};

class ChaosManager
{
    public:
    ChaosManager();
    ~ChaosManager();
    void SetupChaosManager();
    void Service();

    bool mIsActive;
    u16 mOnTime;
    u16 mWaitTime;
    s32 mPagerIdx;
};

extern ChaosSettings gChaosSettings;
extern ChaosManager* gChaosManager;