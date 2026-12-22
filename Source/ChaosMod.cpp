#include "ChaosMod.hpp"
#include "Hud.hpp"
#include "rng.hpp"
#include "Game.hpp"
#include "Player.hpp"
#include "Police.hpp"
#include "Char_Pool.hpp"
#include "explosion_type.hpp"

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
    mWaitTime = gChaosSettings.mWaitTimeSeconds;
    mCurrTime = mWaitTime * 30;

    mPagerIdx = gHud_2B00_706620->field_620_pagers.CreateTimer_5D31F0(mWaitTime);
}

void ChaosManager::IncreaseWantedLevel()
{
    u8 curr_wanted_level = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->get_wanted_star_count_46EF00();
    if (curr_wanted_level < gPolice_7B8_6FEE40->field_660_max_wanted_stars)
    {
        gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->set_wanted_star_count_46F070(curr_wanted_level + 1);
    }
}

void ChaosManager::ExplodeAllCarsOnScreen()
{
    for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
    {
        if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6 
            && gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pCarIter->GetSprite_440840(), 1))
        {
            pCarIter->HandleCarExplosion_43D840(explosion_type::item_19);
        }
    }
}

void ChaosManager::ElectrocuteAllNpcs()
{
    for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
    {
        if (pPedIter->field_168_game_object && gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pPedIter->GetSprite_46DF50(), 1))
        {
            if (!pPedIter->is_player_41B0A0())  // && !pPedIter->isDead_403B60()
            {
                pPedIter->field_210_shock_counter = pPedIter->field_212_electrocution_threshold;
            }
        }
    }
}

void ChaosManager::Service()
{
    mCurrTime--;
    if (!mCurrTime)
    {
        // Activate a random effect
        s16 random = gRng_6F6784.get_int_4F7AE0(3); // TODO: automatize the size
        switch (random)
        {
            case ChaosEffects::increase_wanted_level_0:
                IncreaseWantedLevel();
                break;
            case ChaosEffects::explode_all_cars_onscreen_1:
                ExplodeAllCarsOnScreen();
                break;
            case ChaosEffects::electrocute_all_npcs_2:
                ElectrocuteAllNpcs();
                break;
        }
        
        gHud_2B00_706620->field_620_pagers.ClearPager_5D3280(mPagerIdx);
        mPagerIdx = gHud_2B00_706620->field_620_pagers.CreateTimer_5D31F0(mWaitTime);
        mCurrTime = mWaitTime * 30;
    }

    // TODO: handle temporary effects
}