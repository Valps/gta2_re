#include "ChaosModHelpers.hpp"
#include "ChaosMod.hpp"
#include "Game.hpp"
#include "Car.hpp"
#include "Player.hpp"
#include "WeaponManager.hpp"
#include "file.hpp"
#include "error.hpp"

Fix16 gCamMargin = Fix16(3);
Fix16 gNPCRadiusScare = Fix16(5);

// Average the position using a weight
Fix16 GetAveragePosition(Fix16 x1, Fix16 x2, Fix16 weight)
{
    Fix16 compl_weight = Fix16(1) - weight;
    return (x1 * weight) + (x2 * compl_weight);
}

// Keep X and Y between "2" and "254", so it will be in map bounds
void ClampXYpos(Fix16& xpos, Fix16& ypos)
{
    if (xpos.ToUInt8() > 254)
    {
        xpos = Fix16(254);
    }
    if (xpos.ToUInt8() < 2)
    {
        xpos = Fix16(2);
    }

    if (ypos.ToUInt8() > 254)
    {
        ypos = Fix16(254);
    }
    if (ypos.ToUInt8() < 2)
    {
        ypos = Fix16(2);
    }
}

// If a sprite is next to the player: on-screen + a bit of off-screen area
bool IsSpriteInPlayerCamOrClose(Sprite* pSprt)
{
    return gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pSprt, 1)
        || gGame_0x40_67E008->IsSpriteInBoundsOrFollowedByAnyPlayer_4B9830(pSprt, gCamMargin);
}

// Make all drivers get out and run from the player at XYZ pos
void ScareAllDrivers(Fix16 x, Fix16 y, Fix16 z)
{
    for (Car* pCarIter = gCar_BC_Pool_67792C->GetFirstCar_420E50(); pCarIter; pCarIter = pCarIter->mpNext)
    {
        if (pCarIter->field_88_despawn_status != car_despawn_status::despawned_6
            && pCarIter->field_5C_AI)
        {
            Fix16 distance = Fix16::MaxAbsDistance_42A6B0(pCarIter->GetX_41E430(), pCarIter->GetY_41E440(), x, y);
            if (distance < gNPCRadiusScare)
            {
                //HandleShootingAtCar_46FC90();
                Ped* pDriver = pCarIter->field_54_driver;
                if (pDriver)
                {
                    if (pDriver->PedTypeIs_45EDE0(ped_type::dummy_3))
                    {
                        Ped* pDriver2 = pCarIter->field_54_driver;
                        if (pDriver2->get_objective_403A80() != objectives_enum::leave_car_36)
                        {
                            pDriver2->SpawnDriverRunAway_45C650(pCarIter, gGame_0x40_67E008->field_38_local_player->field_2C4_player_ped);
                        }
                    }
                }
            }
        }
    }
}

void ScareAllNPCs(Fix16 x, Fix16 y, Fix16 z)
{
    // Seems to crash sometimes, not safe for use
    /*
    for (Ped* pPedIter = gPedPool_6787B8->GetFirstPed_435530(); pPedIter; pPedIter = pPedIter->mpNext)
    {
        if (!pPedIter->is_player_41B0A0() && pPedIter->field_28C_threat_reaction == threat_reaction_enum::run_away_3)
        {
            Fix16 distance = Fix16::MaxAbsDistance_42A6B0(pPedIter->get_cam_x(), pPedIter->get_cam_y(), x, y);
            if (distance < gNPCRadiusScare)
            {
                if (pPedIter->field_16C_car)
                {
                    pPedIter->SetObjective(objectives_enum::leave_car_and_flee_34);
                    pPedIter->SetTargetObjectiveCar(pPedIter->field_16C_car);
                }
                else
                {
                    pPedIter->SetObjective(objectives_enum::flee_on_foot_till_safe_1);
                }
                pPedIter->field_1B8_target_x = x;
                pPedIter->field_1BC_target_y = y;
                pPedIter->field_1C0_target_z = z;
            }
        }
    }
    */
    ScareAllDrivers(x, y, z);
}

// Get an ChaosMod.ini item. It outputs at "ppRet".
void GetIniItem_4B48D0(u8 type, char_type* ppRet, FILE* hIniFile)
{
    char_type type_buf[52];
    char_type output_buf[32];

    u16 pos = 0;
    char_type letter = File::SkipWhitespace_4A7340(hIniFile);
    while (!letter)
    {
        if (feof(hIniFile))
        {
            strcpy(ppRet, "");
            return;
        }
        letter = File::SkipWhitespace_4A7340(hIniFile);
    }

    if (letter)
    {
        if ((letter < 'a' || letter > 'z') && (letter < 'A' || letter > 'Z'))
        {
            FatalError_4A38C0(Gta2Error::InvalidFirstLineCharacter, "C:\\Splitting\\GTA2\\Source\\frontend2.cpp", 5014);
        }

        while (letter != '=')
        {
            output_buf[pos++] = letter;
            letter = File::SkipWhitespace_4A7340(hIniFile);
            if (!letter)
            {
                FatalError_4A38C0(Gta2Error::LineInterruptedByNewline, "C:\\Splitting\\GTA2\\Source\\frontend2.cpp", 5026);
            }
            if (pos > 0xFFu)
            {
                FatalError_4A38C0(Gta2Error::LabelTooLong, "C:\\Splitting\\GTA2\\Source\\frontend2.cpp", 5031);
            }
        }
        output_buf[pos] = 0;

        switch (type)
        {
            case 0:
                strcpy(type_buf, "DisableMod");
                break;
            case 1:
                strcpy(type_buf, "HardcoreMode");
                break;
            case 2:
                strcpy(type_buf, "SafeMode");
                break;
            case 3:
                strcpy(type_buf, "TimeBetweenEffects");
                break;
            case 4:
                strcpy(type_buf, "DrawEffectTimers");
                break;
            case 5:
                strcpy(type_buf, "EnableRapidFire");
                break;
            default:
                FatalError_4A38C0(Gta2Error::UndefinedLabel, "C:\\Splitting\\GTA2\\Source\\frontend2.cpp", 5056);
                break;
        }

        if (strcmp(type_buf, output_buf) == 0)
        {
            pos = 0;
            letter = File::SkipWhitespace_4A7340(hIniFile);
            if (letter)
            {
                do
                {
                    output_buf[pos++] = letter;
                    letter = File::SkipWhitespace_4A7340(hIniFile);
                    if (pos > 31u)
                    {
                        FatalError_4A38C0(Gta2Error::LineDataTooLong, "C:\\Splitting\\GTA2\\Source\\frontend2.cpp", 5074);
                    }
                } while (letter);
            }
            output_buf[pos] = 0;
            strcpy(ppRet, output_buf);
        }
        else
        {
            FatalError_4A38C0(Gta2Error::UnexpectedLabel, "C:\\Splitting\\GTA2\\Source\\frontend2.cpp", 5086);
        }
    }
}

void TriggerCarBombInCar(Car* pCar, bool doBleepSound)
{
    if (pCar)
    {
        if (doBleepSound)
        {
            Weapon* pWeapon = gWeapon_8_707018->find_5E3D20(pCar, weapon_type::car_bomb);
            if (pWeapon)
            {
                pWeapon->pull_trigger_5E3670();
            }
            else
            {
                pWeapon = gWeapon_8_707018->allocate_5E3CE0(weapon_type::car_bomb, pCar, 1);
                if (pWeapon)
                {
                    pWeapon->pull_trigger_5E3670();
                }
                else
                {
                    // in the worst case, just trigger without bleeping
                    pCar->FireCarBomb_440F90(false);
                }
            }
        }
        else
        {
            // don't do bleep sound
            pCar->FireCarBomb_440F90(false);
        }
    }
}

u8 ChooseValidRandomCarModel()
{
    u8 new_model_idx;
    while (1)
    {
        new_model_idx = gRng_6F6784.get_uint8_4F7B70(87);

        if (new_model_idx != car_model_enum::CAR9
            && new_model_idx != car_model_enum::CAR15
            && new_model_idx != car_model_enum::CAR20
            && new_model_idx != car_model_enum::CAR43
            && new_model_idx != car_model_enum::TRAIN
            && new_model_idx != car_model_enum::TRAINCAB
            && new_model_idx != car_model_enum::TRAINFB
            && new_model_idx != car_model_enum::TRUKCONT
            && new_model_idx != car_model_enum::TRUKTRNS
            && !(new_model_idx >= 72 && new_model_idx <= 81)) // Wreck models
        {
            return new_model_idx;
        }
    }
}

char_type GetGangRemapFromIdx(u8 gang_idx)
{
    switch (gang_idx)
    {
        case 1: // loonies
            return 11;
        case 2: // yakuza
            return 13;
        case 3: // zaibatsu
            return 8;
        case 4: // redneck
            return 5;
        case 5: // scientists
            return 7;
        case 6: // krisnha
            return 9;
        case 7: // russian mafia
            return 10;
        default:
            return 37;
    }
}

u16 GetGangCarModelFromIdx(u8 gang_idx)
{
    switch (gang_idx)
    {
        case 1: // loonies
            return car_model_enum::ISETTA;
        case 2: // yakuza
            return car_model_enum::MIURA;
        case 3: // zaibatsu
            return car_model_enum::VTYPE;
        case 4: // redneck
            return car_model_enum::PICKUP;
        case 5: // scientists
            return car_model_enum::STRATOSB;
        case 6: // krisnha
            return car_model_enum::KRSNABUS;
        case 7: // russian mafia
            return car_model_enum::BUICK;
        default:
            return car_model_enum::HOTDOG;
    }
}

char_type GetGangCarRemapFromIdx(u8 gang_idx)
{
    switch (gang_idx)
    {
        case 1: // loonies
            return 16;
        case 2: // yakuza
            return 15;
        case 3: // zaibatsu
            return 2;
        case 4: // redneck
            return 3;
        case 5: // scientists
            return 10;
        case 6: // krisnha
            return -1;
        case 7: // russian mafia
            return 28;
        default:
            return -1;
    }
}

u32 GetGangAngryWeaponFromIdx(u8 gang_idx)
{
    switch (gang_idx)
    {
        case 1: // loonies
            return weapon_type::pistol;
        case 2: // yakuza
            return weapon_type::pistol;
        case 3: // zaibatsu
        {
            switch (gRng_6F6784.get_uint8_4F7B70(3))
            {
                case 0:
                    return weapon_type::pistol;
                case 1:
                    return weapon_type::dual_pistol;
                case 2:
                    return weapon_type::silence_smg;
            }
        }
            
        case 4: // redneck
            return weapon_type::smg;
        case 5: // scientists
            return weapon_type::smg;
        case 6: // krisnha
            return weapon_type::molotov;
        case 7: // russian mafia
            return weapon_type::shotgun;
        default:
            return weapon_type::pistol;
    }
}

u32 GetGangHateWeaponFromIdx(u8 gang_idx)
{
    switch (gang_idx)
    {
        case 1: // loonies
            return weapon_type::pistol;
        case 2: // yakuza
            return weapon_type::pistol;
        case 3: // zaibatsu
        {
            switch (gRng_6F6784.get_uint8_4F7B70(3))
            {
                case 0:
                    return weapon_type::pistol;
                case 1:
                    return weapon_type::smg;
                case 2:
                    return weapon_type::rocket;
            }
        }
            
        case 4: // redneck
            return weapon_type::molotov;
        case 5: // scientists
            return weapon_type::flamethrower;
        case 6: // krisnha
            return weapon_type::flamethrower;
        case 7: // russian mafia
            return weapon_type::smg;
        default:
            return weapon_type::pistol;
    }
}

// Get a short nick of a given effect 
const wchar_t* GetEffectName(u16 effect_idx)
{
    switch (effect_idx)
    {
        case ChaosEffectsEnum::increase_wanted_level_0:
            return L"+ Cops";
        case ChaosEffectsEnum::explode_all_cars_onscreen_1:
            return L"Expl all";
        case ChaosEffectsEnum::electrocute_all_npcs_2:
            return L"Kill ALL";
        case ChaosEffectsEnum::claude_is_among_us_3:
            return L"Among Us";
        case ChaosEffectsEnum::all_lights_purple_4:
            return L"Purple";
        case ChaosEffectsEnum::air_raid_5:
            return L"Air Raid";
        case ChaosEffectsEnum::fire_and_water_6:
            return L"Fart";
        case ChaosEffectsEnum::multiplayer_lag_7:
            return L"Lag";
        case ChaosEffectsEnum::rotate_hud_8:
            return L"Rot HUD";
        case ChaosEffectsEnum::martial_law_9:
            return L"Army law";
        case ChaosEffectsEnum::beyblade_10:
            return L"Beyblade";
        case ChaosEffectsEnum::tow_trucks_everywhere_11:
            return L"Tow Trck";
        case ChaosEffectsEnum::honk_always_12:
            return L"Honk";
        case ChaosEffectsEnum::busy_traffic_13:
            return L"Busy";
        case ChaosEffectsEnum::no_traffic_14:
            return L"No Cars";
        case ChaosEffectsEnum::high_high_15:
            return L"High";
        case ChaosEffectsEnum::kill_on_punch_16:
            return L"PunchKill";
        case ChaosEffectsEnum::to_the_future_17:
            return L"Future";
        case ChaosEffectsEnum::trigger_car_bomb_18:
            return L"CarBomb";
        case ChaosEffectsEnum::ohko_19:
            return L"OHKO";
        case ChaosEffectsEnum::all_powerups_20:
            return L"Powerups";
        case ChaosEffectsEnum::angry_drivers_21:
            return L"Agressiv";
        case ChaosEffectsEnum::undecided_drivers_22:
            return L"Lefters";
        case ChaosEffectsEnum::cop_cars_everywhere_23:
            return L"CopCars";
        case ChaosEffectsEnum::large_explosions_24:
            return L"LargeExp";
        case ChaosEffectsEnum::superstar_25:
            return L"Super *";
        case ChaosEffectsEnum::gang_marking_26:
            return L"GangMark";
        case ChaosEffectsEnum::no_gang_marks_27:
            return L"NoMarks";
        case ChaosEffectsEnum::disable_hud_28:
            return L"No HUD";
        case ChaosEffectsEnum::show_all_arrows_29:
            return L"All Arrw";
        case ChaosEffectsEnum::solar_eclipse_30:
            return L"Sol Ecli";
        case ChaosEffectsEnum::hide_all_arrows_31:
            return L"No Arrow";
        case ChaosEffectsEnum::lock_to_curr_weapon_32:
            return L"CurrWeap";
        case ChaosEffectsEnum::all_peds_muggers_33:
            return L"Muggers";
        case ChaosEffectsEnum::remove_all_weapons_34:
            return L"NoWeapon";
        case ChaosEffectsEnum::ghost_town_35:
            return L"GhosTown";
        case ChaosEffectsEnum::pacifist_mode_36:
            return L"AllInvul";
        case ChaosEffectsEnum::rainbow_cars_37:
            return L"Rainbow";
        case ChaosEffectsEnum::shapeshifter_peds_38:
            return L"ShapePed";
        case ChaosEffectsEnum::shoot_backwards_39:
            return L"BackShot";
        case ChaosEffectsEnum::hell_lighting_40:
            return L"Hell";
        case ChaosEffectsEnum::randomize_pickups_41:
            return L"RndPicks";
        case ChaosEffectsEnum::randomize_language_42:
            return L"RndLang";
        case ChaosEffectsEnum::oil_spin_43:
            return L"Oil Spin";
        case ChaosEffectsEnum::disable_steer_assist_44:
            return L"NoSteerA";
        case ChaosEffectsEnum::everyone_naked_45:
            return L"AllNaked";
        case ChaosEffectsEnum::open_all_doors_46:
            return L"DoorOpen";
        case ChaosEffectsEnum::overpowered_electro_47:
            return L"OP Elect";
        case ChaosEffectsEnum::randomize_gang_respects_48:
            return L"Rnd Resp";
        case ChaosEffectsEnum::reverse_gang_respects_49:
            return L"Rev Resp";
        case ChaosEffectsEnum::reverse_wanted_level_50:
            return L"Rev Want";
        case ChaosEffectsEnum::fast_claude_51:
            return L"FastPlyr";
        case ChaosEffectsEnum::exit_car_52:
            return L"Exit Car";
        case ChaosEffectsEnum::slow_claude_53:
            return L"SlowPlyr";
        case ChaosEffectsEnum::max_wanted_level_54:
            return L"MaxWanted";
        case ChaosEffectsEnum::player_bounty_55:
            return L"PlyrBount";
        case ChaosEffectsEnum::no_reload_56:
            return L"NoReload";
        case ChaosEffectsEnum::random_vocals_57:
            return L"RndVocal";
        case ChaosEffectsEnum::random_car_engines_58:
            return L"RndEngin";
        case ChaosEffectsEnum::randomize_gangs_59:
            return L"RndGangs";
        case ChaosEffectsEnum::take_a_break_60:
            return L"Break";
        case ChaosEffectsEnum::car_ohko_61:
            return L"Car OHKO";
        case ChaosEffectsEnum::ghost_rider_62:
            return L"GhostRid";
        case ChaosEffectsEnum::mini_cars_63:
            return L"MiniCars";
        case ChaosEffectsEnum::remove_money_64:
            return L"GimmMoney";
        case ChaosEffectsEnum::around_around_65:
            return L"Around";
        case ChaosEffectsEnum::jump_kills_66:
            return L"JumpKill";
        case ChaosEffectsEnum::no_sprite_rendering_67:
            return L"NoSprite";
        case ChaosEffectsEnum::lock_all_cars_player_68:
            return L"LockCars";
        case ChaosEffectsEnum::teleport_to_church_69:
            return L"TelepChurch";
        case ChaosEffectsEnum::random_car_model_physics_70:
            return L"RndPhysic";
        case ChaosEffectsEnum::clear_wanted_level_71:
            return L"ClearWant";
        case ChaosEffectsEnum::free_shopping_72:
            return L"FreeShop";
        case ChaosEffectsEnum::random_powerup_73:
            return L"RndPowerup";
        case ChaosEffectsEnum::no_cops_74:
            return L"No Cops";
        case ChaosEffectsEnum::hesoyam_75:
            return L"Hesoyam";
        case ChaosEffectsEnum::give_all_weapons_76:
            return L"AllWeapons";
        case ChaosEffectsEnum::fast_forward_77:
            return L"FastForw";
        case ChaosEffectsEnum::simply_wasted_78:
            return L"Wasted";
        case ChaosEffectsEnum::simply_busted_79:
            return L"Busted";
        case ChaosEffectsEnum::electroman_80:
            return L"Eletrman";
        case ChaosEffectsEnum::fake_pause_81:
            return L"FakPause";

        default:
            return L"???";
    }
}