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

Fix16 gCamMargin = Fix16(3);

ChaosManager::ChaosManager()
{
    
}

ChaosManager::~ChaosManager()
{

}

void ChaosManager::DrawEffectBriefText(const wchar_t* pText)
{
    // TODO: temporary. Probably needs to implement its own HUD text
    gHud_2B00_706620->field_1080_pickup_text.field_0_timer = 90;
    wcscpy(gHud_2B00_706620->field_1080_pickup_text.field_2_str, pText);
    gHud_2B00_706620->field_1080_pickup_text.CalcTextWidth_5D53E0();
}

void ChaosManager::KeepEffect(u16 effect_idx)
{
    switch (effect_idx)
    {
        case ChaosEffectsEnum::claude_is_among_us_3:
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped;
            if (pPlayerPed && pPlayerPed->field_168_game_object)
            {
                Sprite* pSprt = pPlayerPed->field_168_game_object->field_80_sprite_ptr;
                if (pSprt)
                {
                    pSprt->field_38_zoom = 4;
                }
            }
            break;
    }
}

void ChaosManager::DeactivateEffect(u16 effect_idx)
{
    switch (effect_idx)
    {
        case ChaosEffectsEnum::claude_is_among_us_3:
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped;
            if (pPlayerPed && pPlayerPed->field_168_game_object)
            {
                Sprite* pSprt = pPlayerPed->field_168_game_object->field_80_sprite_ptr;
                if (pSprt)
                {
                    pSprt->field_38_zoom = mEffects[effect_idx].mBackupValue;
                }
            }
            break;
    }
}

void ChaosManager::SetupChaosManager()
{
    mIsActive = gChaosSettings.mActived;
    mWaitTime = gChaosSettings.mWaitTimeSeconds;
    mCurrTime = mWaitTime * 30;

    mPagerIdx = gHud_2B00_706620->field_620_pagers.CreateTimer_5D31F0(mWaitTime);

    // Clear effects
    for (u32 i = 0; i < GTA2_COUNTOF(mEffects); i++)
    {
        mEffects[i].bStatus = false;
        mEffects[i].mEffectType = EffectType::Poke_0;
        mEffects[i].mTimer = 0;
        mEffects[i].mBackupValue = 0;
    }
}

void ChaosManager::IncreaseWantedLevel()
{
    u8 curr_wanted_level = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->get_wanted_star_count_46EF00();
    if (curr_wanted_level < gPolice_7B8_6FEE40->field_660_max_wanted_stars)
    {
        gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->set_wanted_star_count_46F070(curr_wanted_level + 1);
    }
    DrawEffectBriefText(L"Increase Wanted Level");
}

void ChaosManager::ExplodeAllCarsOnScreen()
{
    for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
    {
        if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6)
        {
            Sprite* pSprt = pCarIter->GetSprite_440840();
            if (gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pSprt, 1)
                || gGame_0x40_67E008->IsSpriteInBoundsOrFollowedByAnyPlayer_4B9830(pSprt, gCamMargin))
            {
                pCarIter->HandleCarExplosion_43D840(explosion_type::item_19);
            }
        }
    }

    DrawEffectBriefText(L"Explode all cars");
}

void ChaosManager::ElectrocuteAllNpcs()
{
    for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
    {
        if (pPedIter->field_168_game_object)
        {
            Sprite* pSprt = pPedIter->GetSprite_46DF50();
            if (gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pSprt, 1)
                || gGame_0x40_67E008->IsSpriteInBoundsOrFollowedByAnyPlayer_4B9830(pSprt, gCamMargin))
            {
                if (!pPedIter->is_player_41B0A0())  // && !pPedIter->isDead_403B60()
                {
                    pPedIter->field_210_shock_counter = pPedIter->field_212_electrocution_threshold;
                }
            }
        }
    }

    DrawEffectBriefText(L"Shock all NPCs");
}

void ChaosManager::AllLightsPurple()
{
    u32 i = ChaosEffectsEnum::all_lights_purple_4;
    mEffects[i].bStatus = true;
    mEffects[i].mEffectType = EffectType::Temporary_1;
    mEffects[i].mTimer = 30 * 30;

    DrawEffectBriefText(L"Welcome to Twisted Treeline");
}

void ChaosManager::ZoomPlayerSprite()
{
    Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped;
    if (pPlayerPed && pPlayerPed->field_168_game_object 
        && pPlayerPed->field_168_game_object->field_80_sprite_ptr)
    {
        if (!mEffects[ChaosEffectsEnum::claude_is_among_us_3].bStatus)
        {
            mEffects[ChaosEffectsEnum::claude_is_among_us_3].mBackupValue = pPlayerPed->field_168_game_object->field_80_sprite_ptr->field_38_zoom;
        }
        pPlayerPed->field_168_game_object->field_80_sprite_ptr->field_38_zoom = 4;
    }

    mEffects[ChaosEffectsEnum::claude_is_among_us_3].bStatus = true;
    mEffects[ChaosEffectsEnum::claude_is_among_us_3].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::claude_is_among_us_3].mTimer = 15 * 30;

    DrawEffectBriefText(L"Claude is Among Us");
}

void ChaosManager::Service()
{
    mCurrTime--;
    if (!mCurrTime)
    {
        // Activate a random effect
        s16 effect_type = gRng_6F6784.get_int_4F7AE0(ChaosEffectsEnum::num_of_effects);
        switch (effect_type)
        {
            case ChaosEffectsEnum::increase_wanted_level_0:
                IncreaseWantedLevel();
                break;
            case ChaosEffectsEnum::explode_all_cars_onscreen_1:
                ExplodeAllCarsOnScreen();
                break;
            case ChaosEffectsEnum::electrocute_all_npcs_2:
                ElectrocuteAllNpcs();
                break;
            case ChaosEffectsEnum::claude_is_among_us_3:
                ZoomPlayerSprite();
                break;
            case ChaosEffectsEnum::all_lights_purple_4:
                AllLightsPurple();
                break;
        }
        
        gHud_2B00_706620->field_620_pagers.ClearPager_5D3280(mPagerIdx);
        mPagerIdx = gHud_2B00_706620->field_620_pagers.CreateTimer_5D31F0(mWaitTime);
        mCurrTime = mWaitTime * 30;
    }

    // handle temporary effects
    for (u32 i = 0; i < GTA2_COUNTOF(mEffects); i++)
    {
        if (mEffects[i].bStatus && mEffects[i].mEffectType == EffectType::Temporary_1)
        {
            if (mEffects[i].mTimer > 0)
            {
                KeepEffect(i);
                mEffects[i].mTimer--;
            }
            else
            {
                DeactivateEffect(i);
                mEffects[i].bStatus = false;
            }
        }
    }
}