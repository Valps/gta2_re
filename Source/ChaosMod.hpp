#pragma once

#include "Function.hpp"
#include "Object_5C.hpp"

#define EFFECTS_HISTORY_SIZE 5

class Ang16;

namespace ChaosEffectsEnum
{
enum
{
    increase_wanted_level_0 = 0,
    explode_all_cars_onscreen_1 = 1,
    electrocute_all_npcs_2 = 2,
    claude_is_among_us_3 = 3,
    all_lights_purple_4 = 4,
    air_raid_5 = 5,
    fire_and_water_6 = 6,
    multiplayer_lag_7 = 7,
    rotate_hud_8 = 8,
    martial_law_9 = 9,
    beyblade_10 = 10,
    tow_trucks_everywhere_11 = 11,
    honk_always_12 = 12,
    busy_traffic_13 = 13,
    no_traffic_14 = 14,
    high_high_15 = 15,
    kill_on_punch_16 = 16,
    to_the_future_17 = 17,
    trigger_car_bomb_18 = 18,
    ohko_19 = 19,
    all_powerups_20 = 20,
    angry_drivers_21 = 21,
    undecided_drivers_22 = 22,
    cop_cars_everywhere_23 = 23,
    large_explosions_24 = 24,
    superstar_25 = 25,
    gang_marking_26 = 26,
    no_gang_marks_27 = 27,
    disable_hud_28 = 28,
    show_all_arrows_29 = 29,
    solar_eclipse_30 = 30,
    hide_all_arrows_31 = 31,
    lock_to_curr_weapon_32 = 32,
    all_peds_muggers_33 = 33,
    remove_all_weapons_34 = 34,
    ghost_town_35 = 35,
    pacifist_mode_36 = 36,
    rainbow_cars_37 = 37,
    shapeshifter_peds_38 = 38,
    shoot_backwards_39 = 39,
    hell_lighting_40 = 40,
    randomize_pickups_41 = 41,
    randomize_language_42 = 42,
    oil_spin_43 = 43,
    disable_steer_assist_44 = 44,
    everyone_naked_45 = 45,
    open_all_doors_46 = 46,
    overpowered_electro_47 = 47,
    randomize_gang_respects_48 = 48,
    reverse_gang_respects_49 = 49,
    reverse_wanted_level_50 = 50,
    fast_claude_51 = 51,
    exit_car_52 = 52,
    slow_claude_53 = 53,
    max_wanted_level_54 = 54,
    player_bounty_55 = 55,
    no_reload_56 = 56,
    random_vocals_57 = 57,
    random_car_engines_58 = 58,
    randomize_gangs_59 = 59,
    take_a_break_60 = 60,
    car_ohko_61 = 61,
    ghost_rider_62 = 62,
    mini_cars_63 = 63,
    remove_money_64 = 64,
    around_around_65 = 65,
    jump_kills_66 = 66,
    no_sprite_rendering_67 = 67,
    lock_all_cars_player_68 = 68,
    teleport_to_church_69 = 69,
    random_car_model_physics_70 = 70,
    clear_wanted_level_71 = 71,
    free_shopping_72 = 72,
    random_powerup_73 = 73,
    no_cops_74 = 74,
    hesoyam_75 = 75,
    give_all_weapons_76 = 76,
    fast_forward_77 = 77,
    simply_wasted_78 = 78,
    simply_busted_79 = 79,
    electroman_80 = 80,
    fake_pause_81 = 81,

    num_of_effects,
};
}

namespace EffectType
{
enum
{
    Poke_0 = 0,
    Temporary_1 = 1,
    Permanent_2 = 2,
};
}

enum MapDistrict
{
    Other_Map_0 = 0,
    Downtown_1 = 1,
    Residential_2 = 2,
    Industrial_3 = 3,
};

struct ChaosSettings
{
    ChaosSettings()
    {
        mActived = true;
        mWaitTimeSeconds = 30;
    }

    bool mActived;
    u16 mWaitTimeSeconds;
};

struct ChaosEffect
{
    bool bStatus;
    u16 mEffectType;      // EffectType
    s16 mTimer;
    s32 mBackupValue;     // used to restore a previous value of something

    bool bForceDisable;   // Disable this effect

    inline void SetTemporaryEffect(u16 seconds)
    {
        bStatus = true;
        mEffectType = EffectType::Temporary_1;
        mTimer = seconds * 30;
    }

    inline void BackupValue(s32 value)
    {
        if (!bStatus)
        {
            mBackupValue = value;
        }
    }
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
    void LoadConfigFile(const char* pFilePath);
    void CheckAvailableLanguages();
    void Service();

    void ActivateEffect(u16 effect_idx);
    void MaintainEffect(u16 effect_idx);
    void DeactivateEffect(u16 effect_idx);
    void DeactivateAllEffects();

    void RapidFireService();

    u16 GetScaledTiming(u16 original_time);
    u16 GetRandomEffect();
    void ManageDisabledEffects();
    void ManageHardcoreMode();

    void RegisterEffectInHistory(u16 effect_idx);
    bool HasRecentlyActivated(s32 effect_id);

    void ResetChaosTimer();

    void GetAllGangIndices();
    void GetCurrDistrict();

    void DrawEffectBriefText(const wchar_t* pText);
    void DrawEffectTimers();

    void IncreaseWantedLevel();
    void ExplodeAllCarsOnScreen();
    void ElectrocuteAllNpcs();
    void ZoomPlayerSprite();
    void AllLightsPurple();
    void StartAirRaid();
    void FireAndWater();
    void SetLowFPS();
    void StartRotatingHUD();
    void DoMartialLaw();
    void StartBeyblade();
    void TowTrucksEverywhere();
    void HonkAlways();
    void BusyTraffic();
    void DisableTraffic();
    void TeleportHigh();
    void DoKillOnPunch();
    void TravelToFuture();
    void TriggerCarBomb();
    void StartOneHitKO();
    void GetAllPowerups();
    void DoAngryDrivers();
    void DoUndecidedDrivers();
    void CopCarsEverywhere();
    void SetLargeExplosions();
    void Superstar();
    void CarsWithGangMarkers();
    void RemoveGangCarMarks();
    void DisableHUD();
    void ShowAllArrows();
    void StartSolarEclipse();
    void HideAllArrows();
    void LockToCurrentWeapon();
    void AllPedsMuggers();
    void RemoveAllWeapons();
    void DoGhostTown();
    void DoPacifistMode();
    void DoRainbowCars();
    void DoShapeshifterPeds();
    void DoShootBackwards();
    void DoHellLighting();
    void DoRandomizePickups();
    void DoRandomizeLanguage();
    void StartOilSpin();
    void DisableSteerAssist();
    void DoEveryoneNaked();
    void OpenAllDoors();
    void MakeElectrogunOP();
    void RandomizeGangRespects();
    void ReverseGangRespects();
    void ReverseWantedLevel();
    void DoFastClaude();
    void DoExitCar();
    void DoSlowClaude();
    void SetMaxWantedLevel();
    void DoPlayerBounty();
    void NoReloadTime();
    void DoRandomVocals();
    void DoRandomCarEngines();
    void RandomizeGangs();
    void TakeABreak();
    void DoCarOHKO();
    void DoGhostRider();
    void DoMiniCars();
    void RemoveMoney();
    void AroundAround();
    void DoJumpKills();
    void NoSpriteRender();
    void LockAllCarsToPlayer();
    void TeleportToChurch();
    void RandomizeCarModelPhysics();
    void ClearWantedLevel();
    void DoFreeShopping();
    void DoRandomPowerup();
    void DoNoCops();
    void DoHESOYAM();
    void GiveAllWeapons();
    void DoFastForward();
    void DoWasted();
    void DoBusted();
    void DoElectroman();
    void DoFakePause();

    inline bool IsActive(s32 effect_id)
    {
        return mEffects[effect_id].bStatus;
    }

    inline void DeactivateSafe(s32 effect_id)
    {
        if (mEffects[effect_id].bStatus)
        {
            DeactivateEffect(effect_id);
            mEffects[effect_id].bStatus = false;
        }
    }

    bool mIsActive;
    u16 mOnTime;
    u16 mWaitTime;   // time between activations
    s16 mCurrTime;   // time remaining to activate
    bool bUseDefaultSettings;
    bool bHardcoreMode;
    bool bSafeMode;
    bool mDrawEffectTimers;
    Fix16 mTimeScaler;      // Scale the temporary effects times

    bool bRapidFireEnabled;
    bool bRapidFireActive;
    s16 mRapidFireTimer;

    s16 mLastEffectsActivated[EFFECTS_HISTORY_SIZE];

    Object* mAirRaidSoundObj;
    s8 mOriginalGangIndices[10];

    ChaosEffect mEffects[ChaosEffectsEnum::num_of_effects];
};

extern ChaosSettings gChaosSettings;
extern ChaosManager* gChaosManager;