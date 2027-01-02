#include "ChaosMod.hpp"
#include "ChaosModHelpers.hpp"
#include "Hud.hpp"
#include "rng.hpp"
#include "Game.hpp"
#include "Player.hpp"
#include "Police.hpp"
#include "debug.hpp"
#include "Char_Pool.hpp"
#include "Object_5C.hpp"
#include "Police.hpp"
#include "Car.hpp"
#include "CarPhysics.hpp"
#include "MapRenderer.hpp"
#include "WeaponManager.hpp"
#include "Gang.hpp"
#include "Garage.hpp"
#include "sound_obj.hpp"
#include "Draw.hpp"
#include "file.hpp"
#include "cSampleManager.hpp"
#include "crt_stubs.hpp"
#include "gtx_0x106C.hpp"
#include "TextTable.hpp"
#include "explosion_type.hpp"
#include "char_anim_state_more.hpp"
#include "ped_graphic_type.hpp"
#include "voice_line.hpp"
#include "ChaosModConfigs.hpp"

//#define DISABLE_BORING_EFFECTS 1   // Only for development purposes, as the user must experience them :)

ChaosManager* gChaosManager;
ChaosSettings gChaosSettings;

EXTERN_GLOBAL(Ang16, kAngZero_706610);
EXTERN_GLOBAL(s32, MaxLineWidth_62689C);
EXTERN_GLOBAL(Fix16, gRunOrJumpSpeed_6FD7D0);
EXTERN_GLOBAL(bool, gCheatMiniCars_67D6C8);

extern Fix16 gCamMargin;
extern bool gNoonLightMode;

u8 gCarEngineSoundSamp = 3;
bool gCarEnginePlayerInCar = false;

u8 gCarPhysicsRandomModel = 0;
bool gCarPhysicsPlayerInCar = false;

s8 gOriginalGangIndices[10];
s8 gNewGangIndices[10];
bool gGangIndicesUsed[10];

Fix16_Vec gAirRaidCentralCoords;

bool bWasPlayerOnCarOnActivation = false;

bool bIsLangAvailable[10];
const char gLanguageCodes[] = {'e', 'f', 'i', 'g', 's', 'r', 'j'};

u8 gSolarEclipsePhase = 0;

u8 gCurrDistrict = -1;

ChaosManager::ChaosManager()
{
    mAirRaidSoundObj = NULL;
}

ChaosManager::~ChaosManager()
{
    mAirRaidSoundObj = NULL;
}

// Load the Chaos Mod .ini configuration file. Called when the game loads up the game files
void ChaosManager::LoadConfigFile(const char* pFilePath)
{
    char disabled_mod_out[32];
    char hardcore_out[32];
    char safemode_out[32];
    char time_effects_out[32];
    char draw_timers_out[32];
    char rapid_fire_out[32];

    FILE* hIniFile = crt::fopen(pFilePath, "rt");
    if (!hIniFile)
    {
        bUseDefaultSettings = true; // use default config
        return;
    }
    bUseDefaultSettings = false;

    // Get all configs from the file
    GetIniItem_4B48D0(0, disabled_mod_out, hIniFile);
    GetIniItem_4B48D0(1, hardcore_out, hIniFile);
    GetIniItem_4B48D0(2, safemode_out, hIniFile);
    GetIniItem_4B48D0(3, time_effects_out, hIniFile);
    GetIniItem_4B48D0(4, draw_timers_out, hIniFile);
    GetIniItem_4B48D0(5, rapid_fire_out, hIniFile);

    crt::fclose(hIniFile);

    // Convert string to int, and then config the mod based on the values

    s32 disabled = atoi(disabled_mod_out);
    s32 hardcore_mode = atoi(hardcore_out);
    s32 safe_mode = atoi(safemode_out);
    s32 draw_timers = atoi(draw_timers_out);
    s32 enable_rf = atoi(rapid_fire_out);

    mWaitTime = (u16)atoi(time_effects_out);
    mIsActive = (disabled == 0);
    bHardcoreMode = (hardcore_mode != 0);
    bSafeMode = (safe_mode != 0);
    mDrawEffectTimers = (draw_timers != 0);
    bRapidFireEnabled = (enable_rf != 0);
}

// Check which .gxt language files the user has on "/data/" folder
void ChaosManager::CheckAvailableLanguages()
{
    char lang_path[32];
    const char *lang_codes_str[] = {"e", "f", "i", "g", "s", "r", "j"};

    // Clear array
    u8 i;
    for (i = 0; i < GTA2_COUNTOF_S(lang_codes_str); i++)
    {
        bIsLangAvailable[i] = false;
    }

    // Now detect files
    for (i = 0; i < GTA2_COUNTOF_S(lang_codes_str); i++)
    {
        strcpy(lang_path, "data\\");
        strcat(lang_path, lang_codes_str[i]);
        strcat(lang_path, ".gxt");

        FILE* hIniFile = crt::fopen(lang_path, "rt");
        if (hIniFile)
        {
            bIsLangAvailable[i] = true;
            crt::fclose(hIniFile);
        }
    }
}

// Get the current district (Downtown, Residential, Industrial, or something else)
void ChaosManager::GetCurrDistrict()
{
    char* map_name = gGameSession_67E8E0.GetMapName_4C5940();
    if (strcmp(map_name, "data\\wil.gmp") == 0)
    {
        gCurrDistrict = Downtown_1;
    }
    else if (strcmp(map_name, "data\\ste.gmp") == 0)
    {
        gCurrDistrict = Residential_2;
    }
    else if (strcmp(map_name, "data\\bil.gmp") == 0)
    {
        gCurrDistrict = Industrial_3;
    }
    else
    {
        gCurrDistrict = Other_Map_0;
    }
}

// Get original gang indices (it's a backup)
void ChaosManager::GetAllGangIndices()
{
    u8 i = 0;

    // Clear array
    for (s8 j = 0; j < GTA2_COUNTOF_S(gOriginalGangIndices); j++)
    {
        gOriginalGangIndices[j] = -1;
    }

    for (Gang* pGangIter = gGangPool_CA8_67E274->FirstGang_4BECA0(); pGangIter; pGangIter = gGangPool_CA8_67E274->NextGang_4BECE0())
    {
        gOriginalGangIndices[i++] = pGangIter->field_138_arrow_colour;
    }
}

// After some time (e.g. 15 minutes), trigger many effects very quickly during a very short period of time
void ChaosManager::RapidFireService()
{
    if (!bRapidFireEnabled)
    {
        return;
    }

    s32 curr_tick = gpRng_67AB34->get_cur_rng_41CFE0();
    if (curr_tick % gRapidFireTicksBetweenFires == 0)
    {
        bRapidFireActive = true;
        mRapidFireTimer = gRapidFireDurationSeconds * 30;
        gHud_2B00_706620->field_111C_message.ShowMessage_5D1A00(L"RAPID FIRE", 3);
    }

    if (bRapidFireActive)
    {
        mRapidFireTimer--;
        if (mRapidFireTimer > 0)
        {
            if (curr_tick % gRapidFireTicksBetweenEffects == 0)
            {
                u16 effect_type = GetRandomEffect();
                while (effect_type == ChaosEffectsEnum::to_the_future_17) // Exclude this one from rapid fire
                {
                    effect_type = GetRandomEffect();
                }

                ActivateEffect(effect_type);
            }
        }
        else
        {
            bRapidFireActive = false;
        }
    }
}

// Reset the chaos timer
void ChaosManager::ResetChaosTimer()
{
    gHud_2B00_706620->field_620_pagers.ClearChaosPager();
    gHud_2B00_706620->field_620_pagers.CreateChaosTimer(mWaitTime);
    mCurrTime = mWaitTime * 30;
}

// Text showing the name of the effect on the screen
void ChaosManager::DrawEffectBriefText(const wchar_t* pText)
{
    gHud_2B00_706620->chaos_effect_text.field_0_timer = (char_type)140;
    wcscpy(gHud_2B00_706620->chaos_effect_text.field_2_str, pText);
    gHud_2B00_706620->chaos_effect_text.CalcTextWidth_5D53E0();
}

// Draw the minutes and seconds for each temporary effect
void ChaosManager::DrawEffectTimers()
{
    wchar_t buffer[30];

    if (!mDrawEffectTimers || bSkip_user_67D506)
    {
        return;
    }

    Player* pPlayer = gGame_0x40_67E008->field_38_local_player;
    const s32 text_palette_type = (pPlayer->field_78C_hud_palette_type != palette_types_enum::user_remaps_7) ? palette_types_enum::sprites_2 : palette_types_enum::font_remaps_8;
    
    s16 ypos = 460;

    for (u32 i = 0; i < GTA2_COUNTOF(mEffects); i++)
    {
        if (mEffects[i].bStatus && mEffects[i].mEffectType == EffectType::Temporary_1)
        {
            u16 seconds = (u16)(mEffects[i].mTimer / 30);
            swprintf(buffer, L"%2d:%02d %s", seconds / 60, seconds % 60, GetEffectName(i));

            DrawText_5D7720(buffer, 470, ypos, gStyleTextFont_703BAA, text_palette_type, pPlayer->field_790_hud_palette - 1, 0, 0);
            ypos -= 20;
        }
    }
}

// If an effect was activated, register it on the history array by shifiting it and setting the effect id
void ChaosManager::RegisterEffectInHistory(u16 effect_idx)
{
    // Shift array
    for (s16 i = GTA2_COUNTOF_S(mLastEffectsActivated) - 2; i >= 0; i--)
    {
        mLastEffectsActivated[i+1] = mLastEffectsActivated[i];
    }
    mLastEffectsActivated[0] = effect_idx;
}

// Check if an effect is on the history array
bool ChaosManager::HasRecentlyActivated(s32 effect_id)
{
    for (s16 i = 0; i < GTA2_COUNTOF_S(mLastEffectsActivated); i++)
    {
        if (mLastEffectsActivated[i] == effect_id)
        {
            return true;
        }
    }
    return false;
}

// Scale the effect timers (shorter or longer periods) if needed
u16 ChaosManager::GetScaledTiming(u16 original_time)
{
    return (Fix16(original_time) * mTimeScaler).ToInt();
}

// Pick a random effect. The process obey some rules to prevent redundancy
u16 ChaosManager::GetRandomEffect()
{
    // TODO: add a retries limit to avoid infinite loop in the worst case
    u16 effect_id;
    bool effect_chosen = false;
    while (!effect_chosen)
    {
        effect_id = (u16)gRng_6F6784.get_int_4F7AE0(ChaosEffectsEnum::num_of_effects);

        if (!mEffects[effect_id].bForceDisable          // Not disabled
            && !HasRecentlyActivated(effect_id)         // Do not repeat
            && !IsActive(effect_id))                    // Not enabled yet
        {
            effect_chosen = true;
        }
    }
    return effect_id;
}

// Keep the temporary effects going on, or working
void ChaosManager::MaintainEffect(u16 effect_idx)
{
    switch (effect_idx)
    {
        case ChaosEffectsEnum::claude_is_among_us_3:
        {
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
            
        case ChaosEffectsEnum::air_raid_5:
        {
            s16 curr_timer = mEffects[ChaosEffectsEnum::air_raid_5].mTimer;
            if (curr_timer > gAirRaidExplosionTimeDur)
            {
                // Do nothing
            }
            else
            {
                // Bomb
                if (curr_timer % gAirRaidFramesBetweenShells == 0)
                {
                    // randomize explosion position (Iranian precision bombing :p)
                    s8 offset_x = gRng_6F6784.get_int_4F7AE0(2 * gAirRaidRadius + 1) - gAirRaidRadius;
                    s8 offset_y = gRng_6F6784.get_int_4F7AE0(2 * gAirRaidRadius + 1) - gAirRaidRadius;
                    
                    Camera* pCam = gGame_0x40_67E008->field_38_local_player->get_camera_434900();
                    Fix16 cam_xpos = pCam->field_98_cur_pos.field_0_x;
                    Fix16 cam_ypos = pCam->field_98_cur_pos.field_4_y;

                    Fix16 center_xpos;
                    Fix16 center_ypos;

                    if (bWasPlayerOnCarOnActivation)
                    {
                        center_xpos = GetAveragePosition(gAirRaidCentralCoords.x, cam_xpos, gAirRaidShellingPosWeight_Car);
                        center_ypos = GetAveragePosition(gAirRaidCentralCoords.y, cam_ypos, gAirRaidShellingPosWeight_Car);
                    }
                    else
                    {
                        center_xpos = GetAveragePosition(gAirRaidCentralCoords.x, cam_xpos, gAirRaidShellingPosWeight_Foot);
                        center_ypos = GetAveragePosition(gAirRaidCentralCoords.y, cam_ypos, gAirRaidShellingPosWeight_Foot);
                    }
                    
                    Fix16 explosion_xpos = center_xpos + Fix16(offset_x);
                    Fix16 explosion_ypos = center_ypos + Fix16(offset_y);

                    ClampXYpos(explosion_xpos, explosion_ypos); // avoid out of map bounds positions

                    Fix16 explosion_zpos = gMap_0x370_6F6268->FindGroundZForCoord_4E5B60(explosion_xpos, explosion_ypos);
                    
                    gObject_5C_6F8F84->CreateExplosion_52A3D0(explosion_xpos,
                                                            explosion_ypos,
                                                            explosion_zpos,
                                                            kAngZero_6F804C,
                                                            explosion_type::item_19,
                                                            0);
                }
            }
            // Scare people
            gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150()->AddThreateningPedToList_46FC70();
            break;
        }
        
        case ChaosEffectsEnum::rotate_hud_8:
        {
            s16 curr_timer = mEffects[ChaosEffectsEnum::rotate_hud_8].mTimer;
            if (curr_timer > (gRotateHUDSecondsBase * 30) * 2)
            {
                kAngZero_706610 = Ang16(360);
            }
            else if (curr_timer > (gRotateHUDSecondsBase * 30) * 1)
            {
                kAngZero_706610 = Ang16(720);
            }
            else
            {
                kAngZero_706610 = Ang16(1080);
            }
            break;
        }

        case ChaosEffectsEnum::martial_law_9:
            gPolice_7B8_6FEE40->field_65C_highest_crew_type_in_pursuit = crew_type::army_6;
            break;

        case ChaosEffectsEnum::beyblade_10:
        {
            if (bSafeMode) // Only affecting player car seems to be safe
            {
                Player* pPlayer = gGame_0x40_67E008->field_38_local_player;
                Car* pPlayerCar = pPlayer->GetPlayerCar_5698E0();
                if (pPlayerCar 
                    && !pPlayerCar->IsTrainModel_403BA0() 
                    && gGarage_48_6FD26C->field_0_parking_car != pPlayerCar
                    && gGarage_48_6FD26C->field_4_parked_car != pPlayerCar)
                {
                    // Player is on a car
                    if (!pPlayerCar->field_58_physics)
                    {
                        pPlayerCar->SetupCarPhysicsAndSpriteBinding_43BCA0();
                    }
                    if (pPlayerCar->field_58_physics)
                    {
                        pPlayerCar->field_58_physics->field_74_ang_vel_rad.mValue = 36500;
                    }
                }
                else
                {
                    // Try getting his last car instead (if it's on the player screen)
                    Car* pLastCar = pPlayer->field_54_car_history[2];
                    if (pLastCar 
                        && pLastCar->field_88_despawn_status != car_despawn_status::despawned_6
                        && pLastCar->field_88_despawn_status != car_despawn_status::despawning_5
                        && !pLastCar->IsTrainModel_403BA0()
                        && !pLastCar->IsMaxDamage_40F890()
                        && IsSpriteInPlayerCamOrClose(pLastCar->GetSprite_440840()))
                    {
                        if (!pLastCar->field_58_physics)
                        {
                            pLastCar->SetupCarPhysicsAndSpriteBinding_43BCA0();
                        }
                        if (pLastCar->field_58_physics)
                        {
                            pLastCar->field_58_physics->field_74_ang_vel_rad.mValue = 36500;
                        }
                    }
                }
                break;
            }

            // Affecting all cars isn't safe
            for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
            {
                if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                    && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5
                    && !pCarIter->IsTrainModel_403BA0()
                    && pCarIter != gGarage_48_6FD26C->field_0_parking_car
                    && pCarIter != gGarage_48_6FD26C->field_4_parked_car)
                {
                    Sprite* pSprt = pCarIter->GetSprite_440840();
                    if (gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pSprt, 1)
                        || gGame_0x40_67E008->IsSpriteInBoundsOrFollowedByAnyPlayer_4B9830(pSprt, gCamMargin))
                    {
                        if (!pCarIter->field_58_physics)
                        {
                            pCarIter->SetupCarPhysicsAndSpriteBinding_43BCA0();
                        }
                        if (pCarIter->field_58_physics)
                        {
                            pCarIter->field_58_physics->field_74_ang_vel_rad.mValue = 36500;
                        }
                    }
                }
            }
            break;
        }
        
        case ChaosEffectsEnum::honk_always_12:
        {
            for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
            {
                if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                    && !pCarIter->IsMaxDamage_40F890())
                {
                    Sprite* pSprt = pCarIter->GetSprite_440840();
                    if (gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pSprt, 1)
                        || gGame_0x40_67E008->IsSpriteInBoundsOrFollowedByAnyPlayer_4B9830(pSprt, gCamMargin))
                    {
                        //pCarIter->field_AC_sound_event = 1;  // hummmm....
                        pCarIter->HonkHorn_4417F0();
                    }
                }
            }
            break;
        }

        case ChaosEffectsEnum::high_high_15:
        {
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();
            Car* pCar = pPlayerPed->get_car_416B60();

            s16 curr_timer = mEffects[effect_idx].mTimer;
            if (curr_timer > (gTeleportHighSeconds * 30) * 1)
            {
                if (pCar)
                {
                    pCar->SetPosition_443D00(pPlayerPed->get_cam_x(), pPlayerPed->get_cam_y(), Fix16(7));
                }
                else
                {
                    pPlayerPed->field_168_game_object->Teleport_545530(pPlayerPed->get_cam_x(), pPlayerPed->get_cam_y(), Fix16(7));
                }
            }
            else
            {
                // Let the player fall
                if (!pCar)
                {
                    pPlayerPed->field_208_invulnerability = gTeleportHighInvulTime;
                    gGame_0x40_67E008->field_38_local_player->EnableAllControls_56A000();
                }
                else
                {
                    gGame_0x40_67E008->field_38_local_player->EnableEnterVehicles_56A040();
                }

                mEffects[effect_idx].bStatus = false;
                mEffects[effect_idx].mTimer = 0;
            }
            break;
        }

        case ChaosEffectsEnum::ohko_19:
        {
            Player* pPlayer = gGame_0x40_67E008->field_38_local_player;
            Ped* pPlayerPed = pPlayer->field_2C4_player_ped;
            
            if (!pPlayerPed)
            {
                break;
            }

            if (pPlayerPed->field_216_health > 1)
            {
                pPlayerPed->field_216_health = 1;
            }

            if (pPlayer->HasPowerUp_434920(power_up_indices::Armor_3))
            {
                pPlayer->field_6F4_power_up_timers[power_up_indices::Armor_3] = 0;
            }

            // I don't know if I want to remove invulnerability as well...
            if (bHardcoreMode)
            {
                if (pPlayer->HasPowerUp_434920(power_up_indices::Invulnerability_6))
                {
                    pPlayer->field_6F4_power_up_timers[power_up_indices::Invulnerability_6] = 0;
                    pPlayer->field_2C4_player_ped->ClearInvulnerable_45C050();
                }
            }
            break;
        }

        case ChaosEffectsEnum::angry_drivers_21:
        {
            for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
            {
                if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                    && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5
                    && pCarIter->field_5C_AI
                    && !pCarIter->IsTrainModel_403BA0())
                {
                    if (pCarIter->field_54_driver)
                    {
                        pCarIter->field_54_driver->field_21C_bf.bDriveAggressively = true;
                    }
                    pCarIter->field_5C_AI->field_24_bf.bDriveAggressively = true;
                }
            }
            break;
        }

        case ChaosEffectsEnum::undecided_drivers_22:
        {
            if (gpRng_67AB34->get_cur_rng_41CFE0() % gUndecidedDriversTicksBetween == 0)
            {
                for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
                {
                    if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                        && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5
                        && pCarIter->field_5C_AI
                        && !pCarIter->IsTrainModel_403BA0())
                    {
                        pCarIter->field_5C_AI->field_24_bf.bChangingLane = true;
                    }
                }
            }
            break;
        }

        case ChaosEffectsEnum::superstar_25:
        {
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();
            for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
            {
                if (pPedIter->PedTypeIs_45EDE0(ped_type::dummy_3) && pPedIter->field_168_game_object
                    && !pPedIter->isDead_403B60() && !pPedIter->IsLawEnforcement_45B4E0())
                {
                    pPedIter->ClearPanicking_403960();
                    pPedIter->field_28C_threat_reaction = threat_reaction_enum::no_reaction_0;
                    pPedIter->SetObjective2_463830(objectives_enum::follow_char_9);
                    pPedIter->SetInternalTargetPed_403AE0(pPlayerPed);
                    pPedIter->SetObjective(objectives_enum::no_obj_0);
                    pPedIter->SetStatesForObjective_4633E0(false);
                }
            }
            break;
        }

        case ChaosEffectsEnum::gang_marking_26:
        {
            for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
            {
                if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                    && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5 
                    && !pCarIter->IsMaxDamage_40F890()
                    && !pCarIter->field_0_attachments.GetGangIdxFromSpriteIfAny_5A71A0()
                    && IsSpriteInPlayerCamOrClose(pCarIter->field_50_car_sprite))
                {
                    u8 gang_idx = 1 + gRng_6F6784.get_uint8_4F7B70(8);
                    pCarIter->AttachGangIcon_440660(gang_idx);
                    break;
                }
            }
            break;
        }

        case ChaosEffectsEnum::no_gang_marks_27:
        {
            // This can be unsafe, better prevent new spawned cars from getting gang markers
            /*
            for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
            {
                if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                    && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5 
                    && pCarIter->field_0_attachments.GetGangIdxFromSpriteIfAny_5A71A0()
                    && IsSpriteInPlayerCamOrClose(pCarIter->field_50_car_sprite))
                {
                    pCarIter->field_0_attachments.ClearGangIconSprite_5A7110();
                    break;
                }
            }
            */
            break;
        }

        case ChaosEffectsEnum::solar_eclipse_30:
        {
            if (mEffects[effect_idx].mTimer < (gSolarEclipseTransitionSeconds + gSolarEclipseFullDarkSeconds * 30))
            {
                if (gSolarEclipsePhase == 1)
                {
                    gSolarEclipsePhase = 2;
                }

                if (mEffects[effect_idx].mTimer < (gSolarEclipseTransitionSeconds * 30))
                {
                    if (gSolarEclipsePhase == 2)
                    {
                        gSolarEclipsePhase = 3;
                        s32 light = Fix16(1).mValue- 1; //mEffects[ChaosEffectsEnum::solar_eclipse_30].mBackupValue;
                        u16 cycles = gSolarEclipseTransitionSeconds * 30;
                        gpMapRenderer_6F66E4->SetAmbientLevel_4E9D50(light, cycles);
                    }
                }
            }
            break;
        }

        case ChaosEffectsEnum::pacifist_mode_36:
        {
            for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
            {
                if (!pPedIter->isDead_403B60() && !pPedIter->field_208_invulnerability
                    && IsSpriteInPlayerCamOrClose(pPedIter->GetSprite_46DF50()))
                {
                    pPedIter->field_208_invulnerability = 30 * gPacifistModeSeconds;
                }
            }
            break;
        }

        case ChaosEffectsEnum::rainbow_cars_37:
        {
            if (gpRng_67AB34->get_cur_rng_41CFE0() % gRainbowCarsTicksBetween == 0)
            {
                for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
                {
                    if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                        && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5 
                        && !pCarIter->IsMaxDamage_40F890()
                        && IsSpriteInPlayerCamOrClose(pCarIter->field_50_car_sprite))
                    {
                        pCarIter->AssignRandomRemap_43A7D0();
                    }
                }
            }
            break;
        }

        case ChaosEffectsEnum::shapeshifter_peds_38:
        {
            if (gpRng_67AB34->get_cur_rng_41CFE0() % gShapeshifterPedsTicksBetween == 0)
            {
                for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
                {
                    if (pPedIter->field_168_game_object 
                        && pPedIter->field_168_game_object->field_6C_animation_state != Char_Anim_state::Charred_Corpse_21  // not colorful skeletons :p
                        && IsSpriteInPlayerCamOrClose(pPedIter->GetSprite_46DF50()))
                    {
                        u8 new_remap = gRng_6F6784.get_uint8_4F7B70(53);
                        u8 new_shape = gRng_6F6784.get_uint8_4F7B70(3);
                        
                        pPedIter->field_26C_graphic_type = new_shape;
                        pPedIter->field_244_remap = new_remap;
                        pPedIter->SetRemap_433C10(new_remap);
                    }
                }
            }
            break;
        }

        case ChaosEffectsEnum::oil_spin_43:
        {
            if (gpRng_67AB34->get_cur_rng_41CFE0() % gOilSpinTicksBetween == 0)
            {
                for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
                {
                    if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                        && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5 
                        && !pCarIter->IsMaxDamage_40F890()
                        && !pCarIter->IsTrainModel_403BA0()
                        && pCarIter->field_58_physics
                        && IsSpriteInPlayerCamOrClose(pCarIter->field_50_car_sprite))
                    {
                        pCarIter->field_58_physics->SpinOutOnOil_559BA0();
                    }
                }
            }
            break;
        }

        case ChaosEffectsEnum::everyone_naked_45:
        {
            for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
            {
                if (pPedIter->field_168_game_object 
                    && pPedIter->field_168_game_object->field_6C_animation_state != Char_Anim_state::Charred_Corpse_21  // not naked skeletons :p
                    && pPedIter->field_244_remap != ped_remap_enum::ped_remap_naked_dummy
                    && IsSpriteInPlayerCamOrClose(pPedIter->GetSprite_46DF50()))
                {
                    pPedIter->field_26C_graphic_type = ped_graphic_type::civilian_0;
                    pPedIter->field_244_remap = ped_remap_enum::ped_remap_naked_dummy;
                    pPedIter->SetRemap_433C10(ped_remap_enum::ped_remap_naked_dummy);
                }
            }
            break;
        }

        case ChaosEffectsEnum::open_all_doors_46:
        {
            for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
            {
                if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                    && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5 
                    && !pCarIter->IsMaxDamage_40F890()
                    && !pCarIter->IsTrainModel_403BA0()
                    && IsSpriteInPlayerCamOrClose(pCarIter->field_50_car_sprite))
                {
                    pCarIter->OpenAllDoors_43B380();
                }
            }
            // Sometimes the cops still need to open a door even if it's already open :(
            /*
            for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
            {
                if (pPedIter->field_168_game_object 
                    && !pPedIter->isDead_403B60()
                    && (pPedIter->field_168_game_object->field_6C_animation_state == Char_Anim_state::Entering_Car_6 
                        || pPedIter->field_168_game_object->field_6C_animation_state == Char_Anim_state::Carjacking_9)
                    && IsSpriteInPlayerCamOrClose(pPedIter->GetSprite_46DF50()))
                {
                    if (pPedIter->field_168_game_object->field_68_animation_frame > 1
                        && pPedIter->field_168_game_object->field_68_animation_frame < 6)
                    {
                        pPedIter->field_168_game_object->field_68_animation_frame = 6; // Advance frames
                    }
                }
            }
            */
            break;
        }

        case ChaosEffectsEnum::fast_claude_51:
        {
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();
            if (pPlayerPed->field_168_game_object)
            {
                pPlayerPed->field_168_game_object->field_38_velocity = gFastClaudeSpeed;
            }
            break;
        }

        case ChaosEffectsEnum::slow_claude_53:
        {
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();
            if (pPlayerPed->field_168_game_object)
            {
                pPlayerPed->field_168_game_object->field_38_velocity = gSlowClaudeSpeed;
            }
            break;
        }

        case ChaosEffectsEnum::player_bounty_55:
        {
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();
            for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
            {
                if (pPedIter->PedTypeIs_45EDE0(ped_type::dummy_3) && pPedIter->field_168_game_object
                    && !pPedIter->isDead_403B60() && !pPedIter->IsLawEnforcement_45B4E0()
                    && pPedIter->field_168_game_object->field_6C_animation_state != Char_Anim_state::Carjacking_9) // Let the npcs get the player out of the car
                {
                    pPedIter->ClearPanicking_403960();
                    pPedIter->field_28C_threat_reaction = threat_reaction_enum::react_as_normal_2;
                    pPedIter->SetObjective(objectives_enum::kill_char_on_foot_20);
                    pPedIter->field_148_objective_target_ped = pPlayerPed;
                    pPedIter->SetStatesForObjective_4633E0(false);
                }
            }
            break;
        }

        case ChaosEffectsEnum::no_reload_56:
        {
            Player* pPlayer = gGame_0x40_67E008->field_38_local_player;
            for (u8 i = 0; i < GTA2_COUNTOF(pPlayer->field_718_weapons); i++)
            {
                Weapon* pWeapon = pPlayer->field_718_weapons[i];
                if (pWeapon && pWeapon->HasAmmo_4A4F80())
                {
                    pWeapon->field_2_reload_timer = 0;
                }
            }
            break;
        }

        case ChaosEffectsEnum::random_vocals_57:
        {
            if (gpRng_67AB34->get_cur_rng_41CFE0() % gRandomVocalsTicksBetween == 0)
            {
                u8 vocal_idx = 1 + gRng_6F6784.get_uint8_4F7B70(62);
                gRoot_sound_66B038.PlayVoice_40F090(vocal_idx);
            }
            break;
        }

        case ChaosEffectsEnum::random_car_engines_58:
        {
            Player* pPlayer = gGame_0x40_67E008->field_38_local_player;

            // If the player get in a car, randomize car engine sound
            if (!gCarEnginePlayerInCar && pPlayer->GetPlayerCar_5698E0())
            {
                gCarEngineSoundSamp = 3 + gRng_6F6784.get_uint8_4F7B70(6);
                gCarEnginePlayerInCar = true;
            }
            else if (gCarEnginePlayerInCar && !pPlayer->GetPlayerCar_5698E0())
            {
                gCarEnginePlayerInCar = false;
            }
            break;
        }

        case ChaosEffectsEnum::take_a_break_60:
        {
            Car* pPlayerCar = gGame_0x40_67E008->field_38_local_player->GetPlayerCar_5698E0();
            if (pPlayerCar && !pPlayerCar->IsTrainModel_403BA0()
                && pPlayerCar != gGarage_48_6FD26C->field_0_parking_car
                && pPlayerCar != gGarage_48_6FD26C->field_4_parked_car)
            {
                if (pPlayerCar->GetVelocity_43A4C0() > Fix16(0x333, 0))
                {
                    pPlayerCar->DoBrakeAndHandbrake_43A970();
                }
                else
                {
                    pPlayerCar->DoBrake_43A950();
                }
            }
            break;
        }

        case ChaosEffectsEnum::car_ohko_61:
        {
            for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
            {
                if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                    && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5 
                    //&& !pCarIter->IsMaxDamage_40F890()
                    //&& !pCarIter->IsTrainModel_403BA0()
                    && pCarIter->field_74_damage < 31999
                    && IsSpriteInPlayerCamOrClose(pCarIter->field_50_car_sprite))
                {
                    pCarIter->SetDamage_4A51B0(31999);
                }
            }
            break;
        }

        case ChaosEffectsEnum::ghost_rider_62:
        {
            Car* pPlayerCar = gGame_0x40_67E008->field_38_local_player->GetPlayerCar_5698E0();
            if (pPlayerCar 
                && !pPlayerCar->field_0_attachments.FindFirstFireExplosion_5A6AD0()
                && pPlayerCar != gGarage_48_6FD26C->field_0_parking_car
                && pPlayerCar != gGarage_48_6FD26C->field_4_parked_car)
            {
                for (u8 i = 0; i < 3; i++)
                {
                    // Actually this function is not "EmitExplosion" but rather "EmitExplosionSprite"
                    pPlayerCar->EmitExplosion_43D690(explosion_type::car_fire_level3_14, Fix16(0), Fix16(0));
                }
            }
            break;
        }

        case ChaosEffectsEnum::around_around_65:
        {
            if (gpRng_67AB34->get_cur_rng_41CFE0() % gAroundAroundTicksBetween == 0)
            {
                Car* pPlayerCar = gGame_0x40_67E008->field_38_local_player->GetPlayerCar_5698E0();
                if (pPlayerCar 
                    && pPlayerCar->field_58_physics 
                    && !pPlayerCar->IsTrainModel_403BA0()
                    && pPlayerCar != gGarage_48_6FD26C->field_0_parking_car
                    && pPlayerCar != gGarage_48_6FD26C->field_4_parked_car)
                {
                    pPlayerCar->field_58_physics->field_58_theta += Ang16(720);
                }
            }
            break;
        }

        case ChaosEffectsEnum::jump_kills_66:
        {
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped;
            if (!pPlayerPed->isDead_403B60() 
                && pPlayerPed->field_168_game_object
                && pPlayerPed->field_168_game_object->field_10_char_state == Char_B4_state::Jumping_15)
            {
                if (bHardcoreMode)
                {
                    pPlayerPed->Kill_46F9D0();
                }
                else
                {
                    //if (!pPlayerPed->field_208_invulnerability) // not sure if I would let invul cancel the effect
                    {
                        pPlayerPed->Kill_46F9D0();
                    }
                }
            }
            break;
        }

        case ChaosEffectsEnum::lock_all_cars_player_68:
        {
            gGame_0x40_67E008->field_38_local_player->DisableEnterVehicles_56A030();
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped;
            if (pPlayerPed->get_objective_403A80() == objectives_enum::enter_car_as_driver_35)
            {
                pPlayerPed->SetObjective(objectives_enum::no_obj_0);
            }
            if (pPlayerPed->GetInternalObjective_403A90() == objectives_enum::enter_car_as_driver_35)
            {
                pPlayerPed->SetObjective2_463830(objectives_enum::no_obj_0);
            }
            break;
        }

        case ChaosEffectsEnum::random_car_model_physics_70:
        {
            Player* pPlayer = gGame_0x40_67E008->field_38_local_player;

            // If the player get in a car, randomize car physics
            if (!gCarPhysicsPlayerInCar && pPlayer->GetPlayerCar_5698E0())
            {
                gCarPhysicsRandomModel = ChooseValidRandomCarModel();
                gCarPhysicsPlayerInCar = true;
            }
            else if (gCarPhysicsPlayerInCar && !pPlayer->GetPlayerCar_5698E0())
            {
                gCarPhysicsPlayerInCar = false;
            }
            break;
        }

        case ChaosEffectsEnum::electroman_80:
        {
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped;
            if (pPlayerPed && !pPlayerPed->field_21C_bf.bElectroFingers)
            {
                pPlayerPed->SetElectrofingers_4A5060();
            }

            // If it's on something electrified, double its range
            if (pPlayerPed && pPlayerPed->field_168_game_object)
            {
                if (pPlayerPed->field_210_shock_counter > 10) // use the electrified floor to increase effect range and not getting electrified
                {
                    pPlayerPed->field_210_shock_counter = 11; 
                    gChaosManager->mEffects[effect_idx].mBackupValue = 2 * gElectromanRange.mValue; // duplicate range
                }
                else
                {
                    gChaosManager->mEffects[effect_idx].mBackupValue = gElectromanRange.mValue;
                }
            }
            break;
        }

        case ChaosEffectsEnum::fake_pause_81:
        {
            if (!gGame_0x40_67E008->IsPaused_416BC0())
            {
                gHud_2B00_706620->UpdatePauseSection_5D69C0();
            }
            break;
        }

    }
}

// Ending a temporary effect
void ChaosManager::DeactivateEffect(u16 effect_idx)
{
    switch (effect_idx)
    {
        case ChaosEffectsEnum::claude_is_among_us_3:
        {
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

        case ChaosEffectsEnum::air_raid_5:
            if (mAirRaidSoundObj)
            {
                mAirRaidSoundObj->Dealloc_5291B0();
                mAirRaidSoundObj = NULL;
            }
            break;

        case ChaosEffectsEnum::rotate_hud_8:
            kAngZero_706610 = Ang16(0);
            break;

        case ChaosEffectsEnum::martial_law_9:
        {
            gPolice_7B8_6FEE40->field_65C_highest_crew_type_in_pursuit = crew_type::police_3; //mEffects[effect_idx].mBackupValue;
            for (u8 i = 0; i < 4; i++)
            {
                PolicePursuitTarget* pPursuitTarget = &gPolice_7B8_6FEE40->field_464_pursuit_targets[i];
                if (pPursuitTarget->field_0_criminal_ped == gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped)
                {
                    pPursuitTarget->field_4_wanted_level = pPursuitTarget->field_0_criminal_ped->get_wanted_star_count_46EF00();
                }
            }
            break;
        }

        case ChaosEffectsEnum::to_the_future_17:
            DrawEffectBriefText(L"Travel to the Future!");
            break;

        case ChaosEffectsEnum::all_powerups_20:
            gGame_0x40_67E008->field_38_local_player->ClearPowerUpsExceptJailCard_564CF0();
            break;

        case ChaosEffectsEnum::angry_drivers_21:
        {
            for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
            {
                if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                    && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5
                    && pCarIter->field_5C_AI
                    && !pCarIter->IsTrainModel_403BA0())
                {
                    if (pCarIter->field_54_driver)
                    {
                        pCarIter->field_54_driver->field_21C_bf.bDriveAggressively = false;
                    }
                    pCarIter->field_5C_AI->field_24_bf.bDriveAggressively = false;
                }
            }
            break;
        }

        case ChaosEffectsEnum::superstar_25:
        {
            for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
            {
                if (pPedIter->PedTypeIs_45EDE0(ped_type::dummy_3)
                    && pPedIter->GetInternalObjective_403A90() == objectives_enum::follow_car_on_foot_with_offset_56
                    || pPedIter->GetInternalObjective_403A90() == objectives_enum::follow_char_9)
                {
                    pPedIter->field_28C_threat_reaction = threat_reaction_enum::run_away_3;
                    pPedIter->SetObjective2_463830(objectives_enum::no_obj_0);
                    pPedIter->SetObjective(objectives_enum::no_obj_0);
                    pPedIter->SetStatesForObjective_4633E0(false);
                }
            }
            break;
        }

        case ChaosEffectsEnum::disable_hud_28:
        {
            if (mEffects[ChaosEffectsEnum::disable_hud_28].mBackupValue)
            {
                bSkip_user_67D506 = true;
            }
            else
            {
                bSkip_user_67D506 = false;
            }
            break;
        }

        case ChaosEffectsEnum::show_all_arrows_29:
        {
            if (mEffects[ChaosEffectsEnum::show_all_arrows_29].mBackupValue)
            {
                bShow_all_arrows_67D6E7 = true;
            }
            else
            {
                bShow_all_arrows_67D6E7 = false;
            }
            break;
        }

        case ChaosEffectsEnum::all_peds_muggers_33:
        {
            gPedManager_6787BC->field_7_make_all_muggers = false;
            break;
        }

        case ChaosEffectsEnum::pacifist_mode_36:
        {
            for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
            {
                if (pPedIter->field_208_invulnerability)
                {
                    // If it is a player and have the invul powerup, do nothing. Or else remove invul.
                    if (!pPedIter->is_player_41B0A0() || !pPedIter->field_15C_player->HasPowerUp_434920(power_up_indices::Invulnerability_6))
                    {
                        pPedIter->field_208_invulnerability = 0;
                    }
                }
            }
            break;
        }

        case ChaosEffectsEnum::hell_lighting_40:
        {
            gpMapRenderer_6F66E4->field_0_ambient.mValue = mEffects[effect_idx].mBackupValue;
            break;
        }

        case ChaosEffectsEnum::fast_claude_51:
        case ChaosEffectsEnum::slow_claude_53:
        {
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();
            if (pPlayerPed->field_168_game_object)
            {
                pPlayerPed->field_168_game_object->field_38_velocity.mValue = mEffects[effect_idx].mBackupValue;
            }
            break;
        }

        case ChaosEffectsEnum::player_bounty_55:
        {
            Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();
            for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
            {
                if (pPedIter->PedTypeIs_45EDE0(ped_type::dummy_3)
                    && pPedIter->GetInternalObjective_403A90() == objectives_enum::kill_char_on_foot_20)
                {
                    pPedIter->field_28C_threat_reaction = threat_reaction_enum::run_away_3;
                    pPedIter->SetObjective2_463830(objectives_enum::no_obj_0);
                    pPedIter->SetObjective(objectives_enum::no_obj_0);
                    pPedIter->SetStatesForObjective_4633E0(false);
                }
            }
            break;
        }

        case ChaosEffectsEnum::randomize_gangs_59:
        {
            // Fix gang locations to the original ones
            s8 i = 0;
            for (Gang* pGangIter = gGangPool_CA8_67E274->FirstGang_4BECA0(); pGangIter; pGangIter = gGangPool_CA8_67E274->NextGang_4BECE0())
            {
                u8 original_gang_idx = gOriginalGangIndices[i++];

                pGangIter->SetRemap_4758A0(GetGangRemapFromIdx(original_gang_idx));
                pGangIter->SetArrowColour_475940(original_gang_idx);
                pGangIter->SetGangCarModel_4758E0(GetGangCarModelFromIdx(original_gang_idx));
                pGangIter->SetGangCarRemap_4758F0(GetGangCarRemapFromIdx(original_gang_idx));
                pGangIter->SetAngryWeapon_4758C0(GetGangAngryWeaponFromIdx(original_gang_idx));
                pGangIter->SetHateWeapon_4758D0(GetGangHateWeaponFromIdx(original_gang_idx));
                
                // Now remap the arrow color
                for (u32 arrow_idx = 0; arrow_idx < GTA2_COUNTOF(gHud_2B00_706620->field_1F18_arrows.field_0_array); arrow_idx++)
                {
                    Gang* pArrowGang = gHud_2B00_706620->field_1F18_arrows.field_0_array[arrow_idx].field_18_targets.field_10_gang_info.field_30_gang;
                    if (pArrowGang && pArrowGang == pGangIter)
                    {
                        gHud_2B00_706620->field_1F18_arrows.field_0_array[arrow_idx].field_18_targets.field_2C_arrow_sprt_idx = original_gang_idx;
                        // don't break the iteration, there are other arrows (like mission phone arrows) to be remaped
                    }
                }
            }
            break;
        }

        case ChaosEffectsEnum::take_a_break_60:
        {
            gGame_0x40_67E008->field_38_local_player->EnableAllControls_56A000();
            if (IsActive(ChaosEffectsEnum::lock_all_cars_player_68))
            {
                gGame_0x40_67E008->field_38_local_player->DisableEnterVehicles_56A030();
            }
            break;
        }

        case ChaosEffectsEnum::car_ohko_61:
        {
            for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
            {
                if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                    && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5 
                    && pCarIter->field_74_damage == 31999)
                {
                    pCarIter->SetDamage_4A51B0(0);
                }
            }
            break;
        }

        case ChaosEffectsEnum::mini_cars_63:
        {
            gCheatMiniCars_67D6C8 = false;
            break;
        }

        case ChaosEffectsEnum::lock_all_cars_player_68:
        {
            if (!IsActive(ChaosEffectsEnum::take_a_break_60))
            {
                gGame_0x40_67E008->field_38_local_player->EnableEnterVehicles_56A040();
            }
            break;
        }

        case ChaosEffectsEnum::free_shopping_72:
        {
            if (mEffects[ChaosEffectsEnum::free_shopping_72].mBackupValue)
            {
                gCarManager_6C_677930->field_69_do_free_shopping = true;
            }
            else
            {
                gCarManager_6C_677930->field_69_do_free_shopping = false;
            }
            break;
        }

        case ChaosEffectsEnum::no_cops_74:
        {
            bSkip_police_67D4F9 = false;
            break;
        }

        case ChaosEffectsEnum::fast_forward_77:
        {
            gGame_0x40_67E008->field_30_fast_forward = false;
            break;
        }

        case ChaosEffectsEnum::electroman_80:
        {
            Player* pPlayer = gGame_0x40_67E008->field_38_local_player;
            if (!pPlayer->HasPowerUp_434920(power_up_indices::Electrofingers_9))
            {
                if (pPlayer->field_2C4_player_ped)
                {
                    pPlayer->field_2C4_player_ped->ClearElectrofingers_482080();
                }
            }
            break;
        }
    }
}

// Used when exiting a district/area/map
void ChaosManager::DeactivateAllEffects()
{
    for (u32 i = 0; i < GTA2_COUNTOF(mEffects); i++)
    {
        if (mEffects[i].bStatus && mEffects[i].mEffectType == EffectType::Temporary_1)
        {
            DeactivateEffect(i);
            mEffects[i].bStatus = false;
        }
    }
}

// Change settings according to hardcore mode
void ChaosManager::ManageHardcoreMode()
{
    if (bHardcoreMode)
    {
        gHellLightAmbient = Fix16(0.1f); // darker hell lighting
        gAirRaidShellingPosWeight_Car = Fix16(0.2f); // more biased towards the player
        gAirRaidShellingPosWeight_Foot = Fix16(0.5f); // idem
    }
    else
    {
        // Very OP or not fun effects
        mEffects[ChaosEffectsEnum::explode_all_cars_onscreen_1].bForceDisable = true;
        mEffects[ChaosEffectsEnum::simply_wasted_78].bForceDisable = true;
    }
}

// Disable effects based on user configurations
void ChaosManager::ManageDisabledEffects()
{
    // Exclusive effects
    if (!gNoonLightMode)
    {
        mEffects[ChaosEffectsEnum::solar_eclipse_30].bForceDisable = true;
    }
    else
    {
        mEffects[ChaosEffectsEnum::all_lights_purple_4].bForceDisable = true;
        mEffects[ChaosEffectsEnum::hell_lighting_40].bForceDisable = true;
    }

    // Not safe effects, let the player decide
    if (bSafeMode)
    {
        ;
    }

    // Completely unstable, crash very often
    mEffects[ChaosEffectsEnum::gang_marking_26].bForceDisable = true;

    // Buggy
    mEffects[ChaosEffectsEnum::disable_steer_assist_44].bForceDisable = true;
    mEffects[ChaosEffectsEnum::simply_busted_79].bForceDisable = true;

    // Avoid during debug/development, because is boring
    #ifdef DISABLE_BORING_EFFECTS
        mEffects[ChaosEffectsEnum::multiplayer_lag_7].bForceDisable = true;
        mEffects[ChaosEffectsEnum::remove_all_weapons_34].bForceDisable = true;
    #endif

    // Very specific conditions
    u8 num_available_langs = 0;
    for (u8 i = 0; i < sizeof(gLanguageCodes); i++)
    {
        if (bIsLangAvailable[i])
        {
            num_available_langs++;
        }
    }

    if (num_available_langs < 2)  // No enough languages
    {
        mEffects[ChaosEffectsEnum::randomize_language_42].bForceDisable = true;
    }

    // Also, if the current map isnt a main district, disable "teleport to church" effect
    if (gCurrDistrict == Other_Map_0)
    {
        mEffects[ChaosEffectsEnum::teleport_to_church_69].bForceDisable = true;
    }
}

// Set-up all essential attributes. Called when game is booting a map
void ChaosManager::SetupChaosManager()
{
    if (bUseDefaultSettings)
    {
        mIsActive = true;
        mDrawEffectTimers = false;
        bRapidFireEnabled = false;
        mWaitTime = 30;
    }

    bRapidFireActive = false;
    mRapidFireTimer = 0;

    if (!mDrawEffectTimers)
    {
        MaxLineWidth_62689C = 576;
    }
    else
    {
        MaxLineWidth_62689C = 400;
    }

    if (mIsActive)
    {
        mCurrTime = mWaitTime * 30;

        for (s16 i = 0; i < GTA2_COUNTOF_S(mLastEffectsActivated); i++)
        {
            mLastEffectsActivated[i] = -1;
        }

        mTimeScaler = Fix16(1);  // Default: 1

        // Effect timer
        gHud_2B00_706620->field_620_pagers.CreateChaosTimer(mWaitTime);
    }

    if (gNoonLightMode)
    {
        gpMapRenderer_6F66E4->field_0_ambient = Fix16(1);
    }

    // Clear effects data
    for (u32 i = 0; i < GTA2_COUNTOF(mEffects); i++)
    {
        mEffects[i].bStatus = false;
        mEffects[i].mEffectType = EffectType::Poke_0;
        mEffects[i].mTimer = 0;
        mEffects[i].mBackupValue = 0;
        mEffects[i].bForceDisable = false;
    }

    GetCurrDistrict();

    ManageHardcoreMode();
    ManageDisabledEffects();

    GetAllGangIndices();
}

/*
    Initialization of all effects
*/

void ChaosManager::IncreaseWantedLevel()
{
    u8 curr_wanted_level = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->get_wanted_star_count_46EF00();
    if (curr_wanted_level < gPolice_7B8_6FEE40->field_660_max_wanted_stars)
    {
        if (curr_wanted_level == 0 && gPolice_7B8_6FEE40->field_660_max_wanted_stars > 1) // increase twice if there is no wanted level
        {
            gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->set_wanted_star_count_46F070(2);
        }
        else
        {
            gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->set_wanted_star_count_46F070(curr_wanted_level + 1); // increase once
        }
    }
    DrawEffectBriefText(L"Increase Wanted Level");
}

void ChaosManager::ExplodeAllCarsOnScreen()
{
    for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
    {
        if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
            && gGarage_48_6FD26C->field_0_parking_car != pCarIter
            && gGarage_48_6FD26C->field_4_parked_car != pCarIter)
        {
            Sprite* pSprt = pCarIter->GetSprite_440840();
            if (gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pSprt, 1)
                || gGame_0x40_67E008->IsSpriteInBoundsOrFollowedByAnyPlayer_4B9830(pSprt, gCamMargin))
            {
                pCarIter->HandleCarExplosion_43D840(explosion_type::item_19);
            }
        }
    }

    DrawEffectBriefText(L"Big Bang");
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
    DeactivateSafe(ChaosEffectsEnum::hell_lighting_40);

    u32 i = ChaosEffectsEnum::all_lights_purple_4;
    mEffects[i].bStatus = true;
    mEffects[i].mEffectType = EffectType::Temporary_1;
    mEffects[i].mTimer = GetScaledTiming(gAllLightsPurpleSeconds) * 30;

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
    mEffects[ChaosEffectsEnum::claude_is_among_us_3].mTimer = GetScaledTiming(gZoomPlayerSpriteSeconds) * 30;

    DrawEffectBriefText(L"Claude is Among Us");
}

void ChaosManager::StartAirRaid()
{
    if (!mEffects[ChaosEffectsEnum::air_raid_5].bStatus)
    {
        mEffects[ChaosEffectsEnum::air_raid_5].bStatus = true;
        mEffects[ChaosEffectsEnum::air_raid_5].mEffectType = EffectType::Temporary_1;
        mEffects[ChaosEffectsEnum::air_raid_5].mTimer = gAirRaidAlarmTime + gAirRaidExplosionTimeDur;  // 2.5 + 2 seconds

        Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();

        gAirRaidCentralCoords.x = pPlayerPed->get_cam_x();
        gAirRaidCentralCoords.y = pPlayerPed->get_cam_y();
        gAirRaidCentralCoords.z = pPlayerPed->get_cam_z();

        mAirRaidSoundObj = gObject_5C_6F8F84->NewWithPedRefIdx_5299F0(objects::sound_object_type_1_278, // Play "forever"
                                                                        0x13,  // Prison alarm
                                                                        gAirRaidCentralCoords.x,
                                                                        gAirRaidCentralCoords.y,
                                                                        gAirRaidCentralCoords.z);
        
        ScareAllNPCs(gAirRaidCentralCoords.x, gAirRaidCentralCoords.y, gAirRaidCentralCoords.z);
    }
    
    DrawEffectBriefText(L"Air Raid");
}

void ChaosManager::FireAndWater()
{
    mEffects[ChaosEffectsEnum::fire_and_water_6].bStatus = true;
    mEffects[ChaosEffectsEnum::fire_and_water_6].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::fire_and_water_6].mTimer = GetScaledTiming(gFireAndWaterSeconds) * 30;

    DrawEffectBriefText(L"Fart and Burp Special");
}

void ChaosManager::SetLowFPS()
{
    mEffects[ChaosEffectsEnum::multiplayer_lag_7].bStatus = true;
    mEffects[ChaosEffectsEnum::multiplayer_lag_7].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::multiplayer_lag_7].mTimer = GetScaledTiming(gLowFPSSeconds) * 30;

    DrawEffectBriefText(L"Original Multiplayer Lag");
}

void ChaosManager::StartRotatingHUD()
{
    mEffects[ChaosEffectsEnum::rotate_hud_8].bStatus = true;
    mEffects[ChaosEffectsEnum::rotate_hud_8].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::rotate_hud_8].mTimer = GetScaledTiming(gRotateHUDSecondsBase * 3) * 30;

    DrawEffectBriefText(L"Rotate HUD");
}

void ChaosManager::DoMartialLaw()
{
    if (!mEffects[ChaosEffectsEnum::martial_law_9].bStatus)
    {
        mEffects[ChaosEffectsEnum::martial_law_9].mBackupValue = gPolice_7B8_6FEE40->field_65C_highest_crew_type_in_pursuit;
    }

    mEffects[ChaosEffectsEnum::martial_law_9].bStatus = true;
    mEffects[ChaosEffectsEnum::martial_law_9].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::martial_law_9].mTimer = GetScaledTiming(gMartialLawSeconds) * 30;

    gPolice_7B8_6FEE40->field_65C_highest_crew_type_in_pursuit = crew_type::army_6;

    DrawEffectBriefText(L"Martial Law");
}

void ChaosManager::StartBeyblade()
{
    mEffects[ChaosEffectsEnum::beyblade_10].bStatus = true;
    mEffects[ChaosEffectsEnum::beyblade_10].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::beyblade_10].mTimer = GetScaledTiming(gBeybladeSeconds) * 30;

    Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped;

    if (pPlayerPed && pPlayerPed->has_car_403B80())
    {
        gObject_5C_6F8F84->NewWithPedRefIdx_5299F0(objects::sound_object_type_2_279, // Play "Once"
                                                    0x1B,  // YEEHA
                                                    pPlayerPed->get_cam_x(),
                                                    pPlayerPed->get_cam_y(),
                                                    pPlayerPed->get_cam_z());
    }

    DrawEffectBriefText(L"Beyblade");
}

void ChaosManager::TowTrucksEverywhere()
{
    DeactivateSafe(ChaosEffectsEnum::cop_cars_everywhere_23);

    mEffects[ChaosEffectsEnum::tow_trucks_everywhere_11].bStatus = true;
    mEffects[ChaosEffectsEnum::tow_trucks_everywhere_11].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::tow_trucks_everywhere_11].mTimer = GetScaledTiming(gTowTrucksEverySeconds) * 30;

    DrawEffectBriefText(L"Tow Two Tow Twocks!");
}

void ChaosManager::HonkAlways()
{
    mEffects[ChaosEffectsEnum::honk_always_12].bStatus = true;
    mEffects[ChaosEffectsEnum::honk_always_12].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::honk_always_12].mTimer = GetScaledTiming(gHonkAlwaysSeconds) * 30;

    DrawEffectBriefText(L"HONK!");
}

void ChaosManager::BusyTraffic()
{
    DeactivateSafe(ChaosEffectsEnum::no_traffic_14);
    DeactivateSafe(ChaosEffectsEnum::ghost_town_35);

    mEffects[ChaosEffectsEnum::busy_traffic_13].bStatus = true;
    mEffects[ChaosEffectsEnum::busy_traffic_13].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::busy_traffic_13].mTimer = GetScaledTiming(gBusyTrafficSeconds) * 30;

    DrawEffectBriefText(L"Heavy Traffic");
}

void ChaosManager::DisableTraffic()
{
    mEffects[ChaosEffectsEnum::no_traffic_14].bStatus = true;
    mEffects[ChaosEffectsEnum::no_traffic_14].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::no_traffic_14].mTimer = GetScaledTiming(gNoTrafficSeconds) * 30;

    DrawEffectBriefText(L"No traffic");
}

void ChaosManager::TeleportHigh()
{
    // TODO: unsafe effect, it may crash the game at very specific circumstances
    // but I restricted it a lot, so maybe it's fine
    Player* pPlayer = gGame_0x40_67E008->field_38_local_player;
    Ped* pPlayerPed = pPlayer->GetActivePed_4A5150();
    Car* pCar = pPlayerPed->get_car_416B60();
    if (!pPlayer->field_2D0_aux_cam_active && !pPlayer->field_2C8_aux_ped && !pPlayer->field_28_wasted_or_busted && !pPlayer->field_640_busted
        && (pPlayerPed->GetPedState_403990() == ped_state_1::flee_or_running_1
        || pPlayerPed->GetPedState_403990() == ped_state_1::walking_0
        || pPlayerPed->GetPedState_403990() == ped_state_1::standing_still_7
        || pPlayerPed->GetPedState_403990() == ped_state_1::in_car_10)
        && (!pCar || (!pCar->IsTrainModel_403BA0() 
                        && gGarage_48_6FD26C->field_0_parking_car != pCar
                        && gGarage_48_6FD26C->field_4_parked_car != pCar))
        && !pPlayerPed->field_21C_bf.bOnFire)
    {
        if (pCar)
        {
            pCar->SetPosition_443D00(pPlayerPed->get_cam_x(), pPlayerPed->get_cam_y(), Fix16(7));
            pPlayer->DisableEnterVehicles_56A030();
        }
        else
        {
            pPlayerPed->field_168_game_object->Teleport_545530(pPlayerPed->get_cam_x(), pPlayerPed->get_cam_y(), Fix16(7));
            pPlayer->DisableAllControls_569FF0();
        }

        mEffects[ChaosEffectsEnum::high_high_15].bStatus = true;
        mEffects[ChaosEffectsEnum::high_high_15].mEffectType = EffectType::Temporary_1;
        mEffects[ChaosEffectsEnum::high_high_15].mTimer = GetScaledTiming(gTeleportHighSeconds * 2) * 30;
    }

    DrawEffectBriefText(L"I can show you the world!");
}

void ChaosManager::DoKillOnPunch()
{
    mEffects[ChaosEffectsEnum::kill_on_punch_16].bStatus = true;
    mEffects[ChaosEffectsEnum::kill_on_punch_16].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::kill_on_punch_16].mTimer = GetScaledTiming(gKillOnPunchSeconds) * 30;
    
    DrawEffectBriefText(L"Punch Killer");
}

void ChaosManager::TravelToFuture()
{
    mEffects[ChaosEffectsEnum::to_the_future_17].bStatus = true;
    mEffects[ChaosEffectsEnum::to_the_future_17].mEffectType = EffectType::Temporary_1;
    mEffects[ChaosEffectsEnum::to_the_future_17].mTimer = GetScaledTiming(gTravelToTheFutureSeconds) * 30;
}

void ChaosManager::TriggerCarBomb()
{
    Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();
    Car* pPlayerCar = pPlayerPed->get_car_416B60();

    if (pPlayerCar != NULL)
    {
        // Player is in a car, so choose his one
        TriggerCarBombInCar(pPlayerCar, gDoBleepSoundOnCarBombTrigger);
    }
    else
    {
        // Player not in a car, so choose the closest one instead
        Car* pClosest = NULL;
        Fix16 max_dist = Fix16(9999);
        Fix16 curr_dist;
        for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
        {
            if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
                && pCarIter->field_88_despawn_status != car_despawn_status::despawning_5
                && !pCarIter->IsMaxDamage_40F890())
            {
                Sprite* pSprt = pCarIter->GetSprite_440840();
                if (gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pSprt, 1)
                    || gGame_0x40_67E008->IsSpriteInBoundsOrFollowedByAnyPlayer_4B9830(pSprt, gCamMargin))
                {
                    curr_dist = Fix16::MaxAbsDistance_42A6B0(pPlayerPed->get_cam_x(), pPlayerPed->get_cam_y(), pCarIter->GetX_41E430(), pCarIter->GetY_41E440());

                    if (curr_dist < max_dist)
                    {
                        max_dist = curr_dist;
                        pClosest = pCarIter;
                    }
                }
            }
        }
        if (pClosest)
        {
            TriggerCarBombInCar(pClosest, gDoBleepSoundOnCarBombTrigger);
        }
    }

    DrawEffectBriefText(L"Tic-Tac BOOM");
}

void ChaosManager::StartOneHitKO()
{
    Player* pPlayer = gGame_0x40_67E008->field_38_local_player;
    Ped* pPlayerPed = pPlayer->field_2C4_player_ped;

    if (!pPlayerPed)
    {
        return;
    }

    if (pPlayerPed->field_216_health > 1)
    {
        pPlayerPed->field_216_health = 1;
    }

    if (pPlayer->HasPowerUp_434920(power_up_indices::Armor_3))
    {
        pPlayer->field_6F4_power_up_timers[power_up_indices::Armor_3] = 0;
    }

    // I don't know if I want to remove invulnerability as well...
    if (bHardcoreMode)
    {
        if (pPlayer->HasPowerUp_434920(power_up_indices::Invulnerability_6))
        {
            pPlayer->field_6F4_power_up_timers[power_up_indices::Invulnerability_6] = 0;
            pPlayer->field_2C4_player_ped->ClearInvulnerable_45C050();
        }
    }

    mEffects[ChaosEffectsEnum::ohko_19].SetTemporaryEffect(GetScaledTiming(gOHKOSeconds));

    DrawEffectBriefText(L"One Hit, KO");
}

void ChaosManager::GetAllPowerups()
{
    Player* pPlayer = gGame_0x40_67E008->field_38_local_player;

    for (s32 i = 0; i < GTA2_COUNTOF_S(pPlayer->field_6F4_power_up_timers); i++)
    {
        if (i != power_up_indices::Armor_3)
        {
            pPlayer->CollectPowerUp_564D60(i);
            pPlayer->field_6F4_power_up_timers[i] = 2100;
        }
        else
        {
            pPlayer->field_6F4_power_up_timers[i] = 11;
        }
    }

    mEffects[ChaosEffectsEnum::all_powerups_20].SetTemporaryEffect(GetScaledTiming(gAllPowerupsSeconds));

    DrawEffectBriefText(L"All Powerups*");
}

void ChaosManager::DoAngryDrivers()
{
    mEffects[ChaosEffectsEnum::angry_drivers_21].SetTemporaryEffect(GetScaledTiming(gAngryDrivers));

    DrawEffectBriefText(L"Agressive Drivers");
}

void ChaosManager::DoUndecidedDrivers()
{
    mEffects[ChaosEffectsEnum::undecided_drivers_22].SetTemporaryEffect(GetScaledTiming(gUndecidedDriversSeconds));

    DrawEffectBriefText(L"Everyone likes the Left");
}

void ChaosManager::CopCarsEverywhere()
{
    DeactivateSafe(ChaosEffectsEnum::tow_trucks_everywhere_11);

    mEffects[ChaosEffectsEnum::cop_cars_everywhere_23].SetTemporaryEffect(GetScaledTiming(gCopCarsEverySeconds));

    DrawEffectBriefText(L"Cop Car Show");
}

void ChaosManager::SetLargeExplosions()
{
    mEffects[ChaosEffectsEnum::large_explosions_24].SetTemporaryEffect(GetScaledTiming(gAllExplosionsLargeSeconds));

    DrawEffectBriefText(L"All explosions large");
}

void ChaosManager::Superstar()
{
    DeactivateSafe(ChaosEffectsEnum::player_bounty_55);

    mEffects[ChaosEffectsEnum::superstar_25].SetTemporaryEffect(GetScaledTiming(gSuperstarSeconds));

    DrawEffectBriefText(L"Superstar!");
}

void ChaosManager::CarsWithGangMarkers()
{
    mEffects[ChaosEffectsEnum::gang_marking_26].SetTemporaryEffect(GetScaledTiming(gGangCarMarkingSeconds));

    DrawEffectBriefText(L"Mark all cars!");
}

void ChaosManager::RemoveGangCarMarks()
{
    mEffects[ChaosEffectsEnum::no_gang_marks_27].SetTemporaryEffect(GetScaledTiming(gNoGangCarMarksSeconds));

    DrawEffectBriefText(L"No gang car marks*");
}

void ChaosManager::DisableHUD()
{
    if (!mEffects[ChaosEffectsEnum::disable_hud_28].bStatus)
    {
        mEffects[ChaosEffectsEnum::disable_hud_28].mBackupValue = (s32)bSkip_user_67D506;
    }

    mEffects[ChaosEffectsEnum::disable_hud_28].SetTemporaryEffect(GetScaledTiming(gDisableHUDSeconds));

    bSkip_user_67D506 = true;

    DrawEffectBriefText(L"No HUD"); // This won't show on screen :p
}

void ChaosManager::ShowAllArrows()
{
    DeactivateSafe(ChaosEffectsEnum::hide_all_arrows_31);

    if (!mEffects[ChaosEffectsEnum::show_all_arrows_29].bStatus)
    {
        mEffects[ChaosEffectsEnum::show_all_arrows_29].mBackupValue = (s32)bShow_all_arrows_67D6E7;
    }

    mEffects[ChaosEffectsEnum::show_all_arrows_29].SetTemporaryEffect(GetScaledTiming(gShowAllArrowsSeconds));

    bShow_all_arrows_67D6E7 = true;

    DrawEffectBriefText(L"All Arrows");
}

void ChaosManager::StartSolarEclipse()  // Noon light mode only
{
    u16 full_time = 2 * gSolarEclipseTransitionSeconds + gSolarEclipseFullDarkSeconds;

    if (!mEffects[ChaosEffectsEnum::solar_eclipse_30].bStatus)
    {
        mEffects[ChaosEffectsEnum::solar_eclipse_30].mBackupValue = gpMapRenderer_6F66E4->field_0_ambient.mValue;

        mEffects[ChaosEffectsEnum::solar_eclipse_30].SetTemporaryEffect(GetScaledTiming(full_time));

        // full day   (maybe not necessary)
        s32 light = Fix16(1).mValue - 1;  
        u16 cycles = 0;
        gpMapRenderer_6F66E4->SetAmbientLevel_4E9D50(light, cycles);

        // Start to get dark
        light = 0;
        cycles = gSolarEclipseTransitionSeconds * 30;
        gpMapRenderer_6F66E4->SetAmbientLevel_4E9D50(light, cycles);

        gSolarEclipsePhase = 1;
    }

    DrawEffectBriefText(L"Solar Eclipse");
}

void ChaosManager::HideAllArrows()
{
    DeactivateSafe(ChaosEffectsEnum::show_all_arrows_29);

    mEffects[ChaosEffectsEnum::hide_all_arrows_31].SetTemporaryEffect(GetScaledTiming(gHideAllArrowsSeconds));

    DrawEffectBriefText(L"No Arrows");
}

void ChaosManager::LockToCurrentWeapon()
{
    mEffects[ChaosEffectsEnum::lock_to_curr_weapon_32].SetTemporaryEffect(GetScaledTiming(gLockToCurrWeaponSeconds));

    DrawEffectBriefText(L"Current weapon only");
}

void ChaosManager::AllPedsMuggers()
{
    mEffects[ChaosEffectsEnum::all_peds_muggers_33].BackupValue(gPedManager_6787BC->field_7_make_all_muggers);

    mEffects[ChaosEffectsEnum::all_peds_muggers_33].SetTemporaryEffect(GetScaledTiming(gAllPedsMuggersSeconds));

    gPedManager_6787BC->field_7_make_all_muggers = true;

    DrawEffectBriefText(L"All peds muggers");
}

void ChaosManager::RemoveAllWeapons()
{
    for (Player* pPlayer = gGame_0x40_67E008->IterateFirstPlayer_4B9CD0(); pPlayer; pPlayer = gGame_0x40_67E008->IterateNextPlayer_4B9D10())
    {
        pPlayer->RemovePlayerWeapons_564C50();
    }

    DrawEffectBriefText(L"Weapons removed");
}

void ChaosManager::DoGhostTown()
{
    mEffects[ChaosEffectsEnum::ghost_town_35].SetTemporaryEffect(GetScaledTiming(gGhostTownSeconds));

    DrawEffectBriefText(L"Ghost Town");
}

void ChaosManager::DoPacifistMode()
{
    mEffects[ChaosEffectsEnum::pacifist_mode_36].SetTemporaryEffect(GetScaledTiming(gPacifistModeSeconds));

    DrawEffectBriefText(L"Everyone invincible*");
}

void ChaosManager::DoRainbowCars()
{
    mEffects[ChaosEffectsEnum::rainbow_cars_37].SetTemporaryEffect(GetScaledTiming(gRainbowCarsSeconds));

    DrawEffectBriefText(L"Rainbow cars");
}

void ChaosManager::DoShapeshifterPeds()
{
    mEffects[ChaosEffectsEnum::shapeshifter_peds_38].SetTemporaryEffect(GetScaledTiming(gShapeshifterPedsSeconds));

    DrawEffectBriefText(L"Shapeshifter peds");
}

void ChaosManager::DoShootBackwards()
{
    mEffects[ChaosEffectsEnum::shoot_backwards_39].SetTemporaryEffect(GetScaledTiming(gBackwardShootingSeconds));

    if (bHardcoreMode)
    {
        DrawEffectBriefText(L"Player backward bullets");
    }
    else
    {
        DrawEffectBriefText(L"Backward bullets");
    }
}

void ChaosManager::DoHellLighting()
{
    DeactivateSafe(ChaosEffectsEnum::all_lights_purple_4);

    mEffects[ChaosEffectsEnum::hell_lighting_40].BackupValue(gpMapRenderer_6F66E4->field_0_ambient.mValue);
    mEffects[ChaosEffectsEnum::hell_lighting_40].SetTemporaryEffect(GetScaledTiming(gHellLightingSeconds));

    gpMapRenderer_6F66E4->field_0_ambient = gHellLightAmbient;

    DrawEffectBriefText(L"Hell lighting");
}

void ChaosManager::DoRandomizePickups()
{
    mEffects[ChaosEffectsEnum::randomize_pickups_41].SetTemporaryEffect(GetScaledTiming(gRandomizePickupsSeconds));

    DrawEffectBriefText(L"Randomize pickups*");
}

void ChaosManager::DoRandomizeLanguage()
{
    u8 max_retries = 25;
    
    for (u8 retries = 0; retries < max_retries; retries++)
    {
        u8 i = gRng_6F6784.get_uint8_4F7B70(sizeof(gLanguageCodes));
        if (gLanguageCodes[i] != gText_0x14_704DFC->field_10_lang_code  // do not repeat
            && bIsLangAvailable[i])
        {
            gText_0x14_704DFC->field_10_lang_code = gLanguageCodes[i];
            gText_0x14_704DFC->Load_5B5E90();

            // Update current brief
            if (gHud_2B00_706620->field_DC_brief.field_6F8_curr_briefs)
            {
                gHud_2B00_706620->field_DC_brief.FormatCurrentBrief_5D3470();
            }
            break;
        }
    }

    DrawEffectBriefText(L"Randomize language");
}

void ChaosManager::StartOilSpin()
{
    mEffects[ChaosEffectsEnum::oil_spin_43].SetTemporaryEffect(GetScaledTiming(gOilSpinSeconds));

    Ped* pPlayerPed = gGame_0x40_67E008->field_38_local_player->GetActivePed_4A5150();

    if (pPlayerPed)
    {
        gObject_5C_6F8F84->NewWithPedRefIdx_5299F0(objects::sound_object_type_2_279, // Play "Once"
                                                    100,  // Oil stain released sound
                                                    pPlayerPed->get_cam_x(),
                                                    pPlayerPed->get_cam_y(),
                                                    pPlayerPed->get_cam_z());
    }
    

    DrawEffectBriefText(L"Oily streets");
}

void ChaosManager::DisableSteerAssist()
{
    mEffects[ChaosEffectsEnum::disable_steer_assist_44].SetTemporaryEffect(GetScaledTiming(gDisableSteerAssistSeconds));

    DrawEffectBriefText(L"No steer assistance");
}

void ChaosManager::DoEveryoneNaked()
{
    mEffects[ChaosEffectsEnum::everyone_naked_45].SetTemporaryEffect(GetScaledTiming(gEveryoneNakedSeconds));

    DrawEffectBriefText(L"Everyone naked");
}

void ChaosManager::OpenAllDoors()
{
    mEffects[ChaosEffectsEnum::open_all_doors_46].SetTemporaryEffect(GetScaledTiming(gOpenAllDoors));

    DrawEffectBriefText(L"All car doors open");
}

void ChaosManager::MakeElectrogunOP()
{
    mEffects[ChaosEffectsEnum::overpowered_electro_47].SetTemporaryEffect(GetScaledTiming(gOverpoweredElectroSeconds));

    // Give electrogun to the player if not hardcore mode
    if (!bHardcoreMode)
    {
        for (Player* pPlayer = gGame_0x40_67E008->IterateFirstPlayer_4B9CD0(); pPlayer; pPlayer = gGame_0x40_67E008->IterateNextPlayer_4B9D10())
        {
            u8 ammo = gWeapon_8_707018->get_max_ammo_capacity_5E3E70(weapon_type::shocker);

            if (pPlayer->field_718_weapons[weapon_type::shocker])
            {
                pPlayer->field_718_weapons[weapon_type::shocker]->set_ammo_clips_5DCE20(99);
            }
            else
            {
                pPlayer->field_718_weapons[weapon_type::shocker] = gWeapon_8_707018->allocate_5E3C10(weapon_type::shocker, pPlayer->field_2C4_player_ped, ammo);
            }
        }
        DrawEffectBriefText(L"Zeus Electrogun");
    }
    else
    {
        DrawEffectBriefText(L"Overpowered Electrogun");
    }
}

void ChaosManager::RandomizeGangRespects()
{
    for (Player* pPlayer = gGame_0x40_67E008->IterateFirstPlayer_4B9CD0(); pPlayer; pPlayer = gGame_0x40_67E008->IterateNextPlayer_4B9D10())
    {
        u8 player_idx = pPlayer->get_idx_4219D0();
        for (Gang* pGangIter = gGangPool_CA8_67E274->FirstGang_4BECA0(); pGangIter; pGangIter = gGangPool_CA8_67E274->NextGang_4BECE0())
        {
            s8 new_gang_respect = -5 + gRng_6F6784.get_uint8_4F7B70(11);
            pGangIter->SetRespect_4BEE30(player_idx, 20 * new_gang_respect);
        }
    }

    DrawEffectBriefText(L"Randomize gang respects");
}

void ChaosManager::ReverseGangRespects()
{
    for (Player* pPlayer = gGame_0x40_67E008->IterateFirstPlayer_4B9CD0(); pPlayer; pPlayer = gGame_0x40_67E008->IterateNextPlayer_4B9D10())
    {
        u8 player_idx = pPlayer->get_idx_4219D0();
        for (Gang* pGangIter = gGangPool_CA8_67E274->FirstGang_4BECA0(); pGangIter; pGangIter = gGangPool_CA8_67E274->NextGang_4BECE0())
        {
            s8 new_gang_respect = - pGangIter->GetRespectForPlayer_4BEEF0(player_idx);
            pGangIter->SetRespect_4BEE30(player_idx, new_gang_respect);
        }
    }

    DrawEffectBriefText(L"Reverse gang respects");
}

void ChaosManager::ReverseWantedLevel()
{
    for (Player* pPlayer = gGame_0x40_67E008->IterateFirstPlayer_4B9CD0(); pPlayer; pPlayer = gGame_0x40_67E008->IterateNextPlayer_4B9D10())
    {
        Ped* pPlayerPed = pPlayer->field_2C4_player_ped;
        s8 new_wanted_level = gPolice_7B8_6FEE40->field_660_max_wanted_stars - pPlayerPed->get_wanted_star_count_46EF00();
        pPlayerPed->set_wanted_star_count_46F070(new_wanted_level);
    }

    DrawEffectBriefText(L"Reverse wanted level");
}

void ChaosManager::DoFastClaude()
{
    DeactivateSafe(ChaosEffectsEnum::slow_claude_53);

    mEffects[ChaosEffectsEnum::fast_claude_51].BackupValue(gRunOrJumpSpeed_6FD7D0.mValue);

    mEffects[ChaosEffectsEnum::fast_claude_51].SetTemporaryEffect(GetScaledTiming(gFastClaudeSeconds));

    DrawEffectBriefText(L"Fast Claude");
}

void ChaosManager::DoExitCar()
{
    for (Player* pPlayer = gGame_0x40_67E008->IterateFirstPlayer_4B9CD0(); pPlayer; pPlayer = gGame_0x40_67E008->IterateNextPlayer_4B9D10())
    {
        Car* pPlayerCar = pPlayer->field_2C4_player_ped->field_16C_car;
        if (pPlayerCar 
            && !pPlayerCar->IsTrainModel_403BA0()
            && pPlayerCar != gGarage_48_6FD26C->field_0_parking_car
            && pPlayerCar != gGarage_48_6FD26C->field_4_parked_car)
        {
            Ped* pPed = pPlayer->field_2C4_player_ped;
            pPed->SetObjective2_463830(objectives_enum::no_obj_0);
            pPed->SetObjective(objectives_enum::leave_car_36);
            pPed->SetTargetObjectiveCar(pPed->get_car_416B60());
        }
    }

    DrawEffectBriefText(L"Exit car");
}

void ChaosManager::DoSlowClaude()
{
    DeactivateSafe(ChaosEffectsEnum::fast_claude_51);

    mEffects[ChaosEffectsEnum::slow_claude_53].BackupValue(gRunOrJumpSpeed_6FD7D0.mValue);

    mEffects[ChaosEffectsEnum::slow_claude_53].SetTemporaryEffect(GetScaledTiming(gSlowClaudeSeconds));

    DrawEffectBriefText(L"Slow Claude*");
}

void ChaosManager::SetMaxWantedLevel()
{
    for (Player* pPlayer = gGame_0x40_67E008->IterateFirstPlayer_4B9CD0(); pPlayer; pPlayer = gGame_0x40_67E008->IterateNextPlayer_4B9D10())
    {
        pPlayer->field_2C4_player_ped->set_wanted_star_count_46F070(gPolice_7B8_6FEE40->field_660_max_wanted_stars);
    }

    DrawEffectBriefText(L"Max Wanted Level");
}

void ChaosManager::DoPlayerBounty()
{
    DeactivateSafe(ChaosEffectsEnum::superstar_25);

    mEffects[ChaosEffectsEnum::player_bounty_55].SetTemporaryEffect(GetScaledTiming(gBountyPlayerSeconds));

    DrawEffectBriefText(L"WANTED: Claude");
}

void ChaosManager::NoReloadTime()
{
    mEffects[ChaosEffectsEnum::no_reload_56].SetTemporaryEffect(GetScaledTiming(gNoReloadTimeSeconds));

    DrawEffectBriefText(L"No weapon reload time");
}

void ChaosManager::DoRandomVocals()
{
    mEffects[ChaosEffectsEnum::random_vocals_57].SetTemporaryEffect(GetScaledTiming(gRandomVocalsSeconds));

    DrawEffectBriefText(L"Random vocals");
}

void ChaosManager::DoRandomCarEngines()
{
    mEffects[ChaosEffectsEnum::random_car_engines_58].SetTemporaryEffect(GetScaledTiming(gRandomCarEnginesSeconds));

    gCarEnginePlayerInCar = bWasPlayerOnCarOnActivation;

    gCarEngineSoundSamp = 3 + gRng_6F6784.get_uint8_4F7B70(6);

    DrawEffectBriefText(L"Random car engine sound");
}

void ChaosManager::RandomizeGangs()
{
    mEffects[ChaosEffectsEnum::randomize_gangs_59].SetTemporaryEffect(GetScaledTiming(gRandomGangsSeconds));

    // Need to shuffle only local gangs. Do not mix with other district gangs to avoid breaking some missions
    for (u8 p = 0; p < GTA2_COUNTOF(gGangIndicesUsed); p++)
    {
        gGangIndicesUsed[p] = false;
        gNewGangIndices[p] = -1;
    }

    u8 j = 0;

    for (Gang* pGangIter = gGangPool_CA8_67E274->FirstGang_4BECA0(); pGangIter; pGangIter = gGangPool_CA8_67E274->NextGang_4BECE0())
    {
        u8 new_gang_idx;
        bool success = false;
        
        if (gPreserveOriginalGangs)
        {
            while (!success)
            {
                new_gang_idx = 1 + gRng_6F6784.get_uint8_4F7B70(7);

                // Check if this new gang index was not used before, and it's one of the original gang indices
                for (s8 k = 0; k < GTA2_COUNTOF_S(gOriginalGangIndices); k++)
                {
                    if (gOriginalGangIndices[k] == -1)  // gang slot not used
                    {
                        continue;
                    }
                    // Got one of the original indices and it was not used during randomization
                    if (new_gang_idx == gOriginalGangIndices[k] && !gGangIndicesUsed[k])
                    {
                        gGangIndicesUsed[k] = true;
                        success = true;
                        break;
                    }
                }
            }
        }
        else
        {
            // just do not repeat the gangs
            while (!success)
            {
                bool found = false;
                new_gang_idx = 1 + gRng_6F6784.get_uint8_4F7B70(7);

                // Check if this new gang index was not used before
                for (s8 k = 0; k < GTA2_COUNTOF_S(gNewGangIndices); k++)
                {
                    if (new_gang_idx == gNewGangIndices[k])
                    {
                        found = true;
                        break;
                    }
                }
                if (!found)
                {
                    success = true;
                }
            }
        }

        gNewGangIndices[j++] = new_gang_idx;
        
        pGangIter->SetRemap_4758A0(GetGangRemapFromIdx(new_gang_idx));
        pGangIter->SetArrowColour_475940(new_gang_idx);
        pGangIter->SetGangCarModel_4758E0(GetGangCarModelFromIdx(new_gang_idx));
        pGangIter->SetGangCarRemap_4758F0(GetGangCarRemapFromIdx(new_gang_idx));
        pGangIter->SetAngryWeapon_4758C0(GetGangAngryWeaponFromIdx(new_gang_idx));
        pGangIter->SetHateWeapon_4758D0(GetGangHateWeaponFromIdx(new_gang_idx));
        
        // Now remap the arrow color
        for (u32 arrow_idx = 0; arrow_idx < GTA2_COUNTOF(gHud_2B00_706620->field_1F18_arrows.field_0_array); arrow_idx++)
        {
            Gang* pArrowGang = gHud_2B00_706620->field_1F18_arrows.field_0_array[arrow_idx].field_18_targets.field_10_gang_info.field_30_gang;
            if (pArrowGang && pArrowGang == pGangIter)
            {
                gHud_2B00_706620->field_1F18_arrows.field_0_array[arrow_idx].field_18_targets.field_2C_arrow_sprt_idx = new_gang_idx;
                // don't break the iteration, there are other arrows (like mission phone arrows) to be remaped
            }
        }
    }

    DrawEffectBriefText(L"Randomize gangs");
}

void ChaosManager::TakeABreak()
{
    mEffects[ChaosEffectsEnum::take_a_break_60].SetTemporaryEffect(GetScaledTiming(gTakeABreakSeconds));

    gGame_0x40_67E008->field_38_local_player->DisableAllControls_569FF0();

    DrawEffectBriefText(L"Take a break");
}

void ChaosManager::DoCarOHKO()
{
    mEffects[ChaosEffectsEnum::car_ohko_61].SetTemporaryEffect(GetScaledTiming(gCarOHKOSeconds));

    DrawEffectBriefText(L"Car OHKO");
}

void ChaosManager::DoGhostRider()
{
    mEffects[ChaosEffectsEnum::ghost_rider_62].SetTemporaryEffect(GetScaledTiming(gGhostRiderSeconds));

    DrawEffectBriefText(L"Ghost Rider");
}

void ChaosManager::DoMiniCars()
{
    mEffects[ChaosEffectsEnum::mini_cars_63].SetTemporaryEffect(GetScaledTiming(gMiniCarsSeconds));

    gCheatMiniCars_67D6C8 = true;

    DrawEffectBriefText(L"Mini Cars");
}

void ChaosManager::RemoveMoney()
{
    s32 previous_score = gGame_0x40_67E008->field_38_local_player->GetScore_421980();
    gGame_0x40_67E008->field_38_local_player->AddScore_41DC40(-previous_score);

    DrawEffectBriefText(L"Gimme your money");
}

void ChaosManager::AroundAround()
{
    mEffects[ChaosEffectsEnum::around_around_65].SetTemporaryEffect(GetScaledTiming(gAroundAroundSeconds));

    DrawEffectBriefText(L"Around and Around");
}

void ChaosManager::DoJumpKills()
{
    mEffects[ChaosEffectsEnum::jump_kills_66].SetTemporaryEffect(GetScaledTiming(gJumpKillsSeconds));

    DrawEffectBriefText(L"Jump Kills");
}

void ChaosManager::NoSpriteRender()
{
    mEffects[ChaosEffectsEnum::no_sprite_rendering_67].SetTemporaryEffect(GetScaledTiming(gNoSpriteRenderSeconds));

    DrawEffectBriefText(L"No sprite rendering");
}

void ChaosManager::LockAllCarsToPlayer()
{
    mEffects[ChaosEffectsEnum::lock_all_cars_player_68].SetTemporaryEffect(GetScaledTiming(gLockAllCarsSeconds));

    gGame_0x40_67E008->field_38_local_player->DisableEnterVehicles_56A030();

    DrawEffectBriefText(L"Lock all cars to player");
}

void ChaosManager::TeleportToChurch()
{
    Fix16_Point_POD teleport_pos; // avoid Fix16_Point because it has dtors. Makes the asm shorter, neither has SEH
    Ang16 teleport_angle;

    switch (gCurrDistrict)
    {
        case Downtown_1:
            teleport_pos = Fix16_Point_POD(Fix16(159.5f), Fix16(139.5f));
            teleport_angle = Ang16(720);
            break;
        case Residential_2:
            teleport_pos = Fix16_Point_POD(Fix16(113.5f), Fix16(124.7f));
            teleport_angle = Ang16(4);
            break;
        case Industrial_3:
            teleport_pos = Fix16_Point_POD(Fix16(44.5f), Fix16(102.0f));
            teleport_angle = Ang16(0);
            break;
        default:
            // TODO: error handling
            return;
    }

    Player* pPlayer = gGame_0x40_67E008->field_38_local_player;
    Ped* pPlayerPed = pPlayer->GetActivePed_4A5150();
    Car* pCar = pPlayerPed->get_car_416B60();

    if (pPlayerPed != NULL
        && (pPlayerPed->GetPedState_403990() == ped_state_1::flee_or_running_1
        || pPlayerPed->GetPedState_403990() == ped_state_1::walking_0
        || pPlayerPed->GetPedState_403990() == ped_state_1::standing_still_7
        || pPlayerPed->GetPedState_403990() == ped_state_1::in_car_10)
        && (!pCar || (!pCar->IsTrainModel_403BA0() 
                    && pCar != gGarage_48_6FD26C->field_0_parking_car
                    && pCar != gGarage_48_6FD26C->field_4_parked_car)))
    {
        pPlayerPed->TeleportToCoord_45BC10(teleport_pos.x, teleport_pos.y);

        if (!pPlayerPed->get_car_416B60())
        {
            pPlayerPed->SetRotation_433C00(teleport_angle);
        }

        pPlayer->DisableInputs_569F40();

        Camera* pCam = pPlayer->get_camera_434900();
        pCam->field_98_cur_pos.field_0_x = teleport_pos.x;
        pCam->field_98_cur_pos.field_4_y = teleport_pos.y;
        pCam->field_98_cur_pos.field_8_z = pPlayerPed->get_cam_z();

        gRoot_sound_66B038.PlayVoice_40F090(voice_line::hallelujah_61);
    }

    DrawEffectBriefText(L"Teleport to Church");
}

void ChaosManager::RandomizeCarModelPhysics()
{
    mEffects[ChaosEffectsEnum::random_car_model_physics_70].SetTemporaryEffect(GetScaledTiming(gRandomizeCarModelPhysicsSeconds));

    gCarPhysicsPlayerInCar = bWasPlayerOnCarOnActivation;

    gCarPhysicsRandomModel = ChooseValidRandomCarModel();

    DrawEffectBriefText(L"Random car physics");
}

void ChaosManager::ClearWantedLevel()
{
    gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->ClearWantedPoints_420B80();

    DrawEffectBriefText(L"Clear wanted level");
}

void ChaosManager::DoFreeShopping()
{
    mEffects[ChaosEffectsEnum::free_shopping_72].BackupValue(gCarManager_6C_677930->field_69_do_free_shopping);

    mEffects[ChaosEffectsEnum::free_shopping_72].SetTemporaryEffect(GetScaledTiming(gFreeShoppingSeconds));

    gCarManager_6C_677930->field_69_do_free_shopping = true;

    DrawEffectBriefText(L"Free Shopping");
}

void ChaosManager::DoRandomPowerup()
{
    u8 powerup_idx = gRng_6F6784.get_uint8_4F7B70(13);
    gGame_0x40_67E008->field_38_local_player->CollectPowerUp_564D60(powerup_idx);

    DrawEffectBriefText(L"Random powerup");
}

void ChaosManager::DoNoCops()
{
    mEffects[ChaosEffectsEnum::no_cops_74].SetTemporaryEffect(GetScaledTiming(gNoCopsSeconds));

    bSkip_police_67D4F9 = true;

    DrawEffectBriefText(L"No cops");
}

void ChaosManager::DoHESOYAM()
{
    Player* pPlayer = gGame_0x40_67E008->field_38_local_player;

    if (pPlayer->field_2C4_player_ped->field_278_ped_state_1 != ped_state1_enum::ped_wasted)
    {
        pPlayer->field_2C4_player_ped->SetFullHealth_4A5050();
        pPlayer->field_6F4_power_up_timers[power_up_indices::Armor_3] = 10;
    }

    pPlayer->AddScore_41DC40(25000); // 250.000 would be too cheaty I guess, and this value is multiplied by multiplier

    Car* pPlayerCar = pPlayer->GetPlayerCar_5698E0();

    if (pPlayerCar && !pPlayerCar->IsTrainModel_403BA0())
    {
        pPlayerCar->RemoveAllDamage();
    }

    DrawEffectBriefText(L"HESOYAM");
}

void ChaosManager::GiveAllWeapons()
{
    Player* pPlayer = gGame_0x40_67E008->field_38_local_player;

    u8 ammo;

    for (s32 weapon_idx = weapon_type::pistol; weapon_idx < weapon_type::car_bomb; ++weapon_idx)
    {
        if (weapon_idx >= weapon_type::weapon_11)
        {
            ammo = 0;
        }
        else
        {
            ammo = gWeapon_8_707018->get_max_ammo_capacity_5E3E70(weapon_idx);
        }

        if (ammo)
        {
            if (pPlayer->field_718_weapons[weapon_idx])
            {
                pPlayer->field_718_weapons[weapon_idx]->set_ammo_clips_5DCE20(99);
            }
            else
            {
                pPlayer->field_718_weapons[weapon_idx] = gWeapon_8_707018->allocate_5E3C10(weapon_idx, pPlayer->field_2C4_player_ped, ammo);
            }
        }
    }

    DrawEffectBriefText(L"All weapons");
}

void ChaosManager::DoFastForward()
{
    mEffects[ChaosEffectsEnum::fast_forward_77].SetTemporaryEffect(GetScaledTiming(gFastForwardSeconds));

    gGame_0x40_67E008->field_30_fast_forward = true;

    DrawEffectBriefText(L"Fast Forward");
}

void ChaosManager::DoWasted()
{
    gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->Kill_46F9D0();

    DrawEffectBriefText(L"Wasted");
}

void ChaosManager::DoBusted()
{
    gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->field_21C_bf.bBusted = true;

    DrawEffectBriefText(L"Busted");
}

void ChaosManager::DoElectroman()
{
    mEffects[ChaosEffectsEnum::electroman_80].BackupValue(gElectromanRange.mValue);
    mEffects[ChaosEffectsEnum::electroman_80].SetTemporaryEffect(GetScaledTiming(gElectromanSeconds));

    gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped->SetElectrofingers_4A5060();

    DrawEffectBriefText(L"Electroman");
}

void ChaosManager::DoFakePause()
{
    mEffects[ChaosEffectsEnum::fake_pause_81].SetTemporaryEffect(GetScaledTiming(gFakePauseSeconds));

    gSampManager_6FFF00.PlayVocal_58E510(1, 7, true);

    DrawEffectBriefText(L"Fake Pause");
}


// Core function that handles all effects. It's called every game tick
void ChaosManager::Service()
{
    if (!mIsActive)
    {
        return;
    }

    mCurrTime--;
    if (!mCurrTime)
    {
        // Activate a random effect
        u16 effect_type = GetRandomEffect();

        ActivateEffect(effect_type);
    }

    // Rapid fire event
    RapidFireService();

    // handle temporary effects
    for (u32 i = 0; i < GTA2_COUNTOF(mEffects); i++)
    {
        if (mEffects[i].bStatus && mEffects[i].mEffectType == EffectType::Temporary_1)
        {
            if (mEffects[i].mTimer > 0)
            {
                MaintainEffect(i);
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

// Start an effect
void ChaosManager::ActivateEffect(u16 effect_idx)
{
    switch (effect_idx)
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
        case ChaosEffectsEnum::air_raid_5:
            StartAirRaid();
            break;
        case ChaosEffectsEnum::fire_and_water_6:
            FireAndWater();
            break;
        case ChaosEffectsEnum::multiplayer_lag_7:
            SetLowFPS();
            break;
        case ChaosEffectsEnum::rotate_hud_8:
            StartRotatingHUD();
            break;
        case ChaosEffectsEnum::martial_law_9:
            DoMartialLaw();
            break;
        case ChaosEffectsEnum::beyblade_10:
            StartBeyblade();
            break;
        case ChaosEffectsEnum::tow_trucks_everywhere_11:
            TowTrucksEverywhere();
            break;
        case ChaosEffectsEnum::honk_always_12:
            HonkAlways();
            break;
        case ChaosEffectsEnum::busy_traffic_13:
            BusyTraffic();
            break;
        case ChaosEffectsEnum::no_traffic_14:
            DisableTraffic();
            break;
        case ChaosEffectsEnum::high_high_15:
            TeleportHigh();
            break;
        case ChaosEffectsEnum::kill_on_punch_16:
            DoKillOnPunch();
            break;
        case ChaosEffectsEnum::to_the_future_17:
            TravelToFuture();
            break;
        case ChaosEffectsEnum::trigger_car_bomb_18:
            TriggerCarBomb();
            break;
        case ChaosEffectsEnum::ohko_19:
            StartOneHitKO();
            break;
        case ChaosEffectsEnum::all_powerups_20:
            GetAllPowerups();
            break;
        case ChaosEffectsEnum::angry_drivers_21:
            DoAngryDrivers();
            break;
        case ChaosEffectsEnum::undecided_drivers_22:
            DoUndecidedDrivers();
            break;
        case ChaosEffectsEnum::cop_cars_everywhere_23:
            CopCarsEverywhere();
            break;
        case ChaosEffectsEnum::large_explosions_24:
            SetLargeExplosions();
            break;
        case ChaosEffectsEnum::superstar_25:
            Superstar();
            break;
        case ChaosEffectsEnum::gang_marking_26:
            CarsWithGangMarkers();
            break;
        case ChaosEffectsEnum::no_gang_marks_27:
            RemoveGangCarMarks();
            break;
        case ChaosEffectsEnum::disable_hud_28:
            DisableHUD();
            break;
        case ChaosEffectsEnum::show_all_arrows_29:
            ShowAllArrows();
            break;
        case ChaosEffectsEnum::solar_eclipse_30:
            StartSolarEclipse();
            break;
        case ChaosEffectsEnum::hide_all_arrows_31:
            HideAllArrows();
            break;
        case ChaosEffectsEnum::lock_to_curr_weapon_32:
            LockToCurrentWeapon();
            break;
        case ChaosEffectsEnum::all_peds_muggers_33:
            AllPedsMuggers();
            break;
        case ChaosEffectsEnum::remove_all_weapons_34:
            RemoveAllWeapons();
            break;
        case ChaosEffectsEnum::ghost_town_35:
            DoGhostTown();
            break;
        case ChaosEffectsEnum::pacifist_mode_36:
            DoPacifistMode();
            break;
        case ChaosEffectsEnum::rainbow_cars_37:
            DoRainbowCars();
            break;
        case ChaosEffectsEnum::shapeshifter_peds_38:
            DoShapeshifterPeds();
            break;
        case ChaosEffectsEnum::shoot_backwards_39:
            DoShootBackwards();
            break;
        case ChaosEffectsEnum::hell_lighting_40:
            DoHellLighting();
            break;
        case ChaosEffectsEnum::randomize_pickups_41:
            DoRandomizePickups();
            break;
        case ChaosEffectsEnum::randomize_language_42:
            DoRandomizeLanguage();
            break;
        case ChaosEffectsEnum::oil_spin_43:
            StartOilSpin();
            break;
        case ChaosEffectsEnum::disable_steer_assist_44:
            DisableSteerAssist();
            break;
        case ChaosEffectsEnum::everyone_naked_45:
            DoEveryoneNaked();
            break;
        case ChaosEffectsEnum::open_all_doors_46:
            OpenAllDoors();
            break;
        case ChaosEffectsEnum::overpowered_electro_47:
            MakeElectrogunOP();
            break;
        case ChaosEffectsEnum::randomize_gang_respects_48:
            RandomizeGangRespects();
            break;
        case ChaosEffectsEnum::reverse_gang_respects_49:
            ReverseGangRespects();
            break;
        case ChaosEffectsEnum::reverse_wanted_level_50:
            ReverseWantedLevel();
            break;
        case ChaosEffectsEnum::fast_claude_51:
            DoFastClaude();
            break;
        case ChaosEffectsEnum::exit_car_52:
            DoExitCar();
            break;
        case ChaosEffectsEnum::slow_claude_53:
            DoSlowClaude();
            break;
        case ChaosEffectsEnum::max_wanted_level_54:
            SetMaxWantedLevel();
            break;
        case ChaosEffectsEnum::player_bounty_55:
            DoPlayerBounty();
            break;
        case ChaosEffectsEnum::no_reload_56:
            NoReloadTime();
            break;
        case ChaosEffectsEnum::random_vocals_57:
            DoRandomVocals();
            break;
        case ChaosEffectsEnum::random_car_engines_58:
            DoRandomCarEngines();
            break;
        case ChaosEffectsEnum::randomize_gangs_59:
            RandomizeGangs();
            break;
        case ChaosEffectsEnum::take_a_break_60:
            TakeABreak();
            break;
        case ChaosEffectsEnum::car_ohko_61:
            DoCarOHKO();
            break;
        case ChaosEffectsEnum::ghost_rider_62:
            DoGhostRider();
            break;
        case ChaosEffectsEnum::mini_cars_63:
            DoMiniCars();
            break;
        case ChaosEffectsEnum::remove_money_64:
            RemoveMoney();
            break;
        case ChaosEffectsEnum::around_around_65:
            AroundAround();
            break;
        case ChaosEffectsEnum::jump_kills_66:
            DoJumpKills();
            break;
        case ChaosEffectsEnum::no_sprite_rendering_67:
            NoSpriteRender();
            break;
        case ChaosEffectsEnum::lock_all_cars_player_68:
            LockAllCarsToPlayer();
            break;
        case ChaosEffectsEnum::teleport_to_church_69:
            TeleportToChurch();
            break;
        case ChaosEffectsEnum::random_car_model_physics_70:
            RandomizeCarModelPhysics();
            break;
        case ChaosEffectsEnum::clear_wanted_level_71:
            ClearWantedLevel();
            break;
        case ChaosEffectsEnum::free_shopping_72:
            DoFreeShopping();
            break;
        case ChaosEffectsEnum::random_powerup_73:
            DoRandomPowerup();
            break;
        case ChaosEffectsEnum::no_cops_74:
            DoNoCops();
            break;
        case ChaosEffectsEnum::hesoyam_75:
            DoHESOYAM();
            break;
        case ChaosEffectsEnum::give_all_weapons_76:
            GiveAllWeapons();
            break;
        case ChaosEffectsEnum::fast_forward_77:
            DoFastForward();
            break;
        case ChaosEffectsEnum::simply_wasted_78:
            DoWasted();
            break;
        case ChaosEffectsEnum::simply_busted_79:
            DoBusted();
            break;
        case ChaosEffectsEnum::electroman_80:
            DoElectroman();
            break;
        case ChaosEffectsEnum::fake_pause_81:
            DoFakePause();
            break;
    }
    
    RegisterEffectInHistory(effect_idx);

    bWasPlayerOnCarOnActivation = gGame_0x40_67E008->field_38_local_player->GetPlayerCar_5698E0() != NULL;

    ResetChaosTimer();
}