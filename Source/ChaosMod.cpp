#include "ChaosMod.hpp"
#include "Hud.hpp"

ChaosManager* gChaosManager;
ChaosSettings gChaosSettings;

ChaosManager::ChaosManager()
{
    
}

ChaosManager::~ChaosManager()
{

}

void ChaosManager::SetupChaosManager()
{
    mIsActive = gChaosSettings.mActived;
    //mOnTime = gChaosSettings.mOnTimeSeconds;  // * 30?
    mWaitTime = gChaosSettings.mWaitTimeSeconds;

    //gHud_2B00_706620->field_620_pagers.mChaosModTimer.SetTimer_4C7120(30 * mWaitTime);  ///.AddTime_5D32F0(4, mWaitTime);
    mPagerIdx = gHud_2B00_706620->field_620_pagers.CreateTimer_5D31F0(mWaitTime);
}

void ChaosManager::Service()
{
    
}