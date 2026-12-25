#include "ChaosModHelpers.hpp"
#include "ChaosMod.hpp"
#include "Game.hpp"
#include "Car.hpp"
#include "Player.hpp"

Fix16 gCamMargin = Fix16(3);
Fix16 gNPCRadiusScare = Fix16(5);

// Average the position using a weight
Fix16 GetAveragePosition(Fix16 x1, Fix16 x2, Fix16 weight)
{
    Fix16 compl_weight = Fix16(1) - weight;
    return (x1 * weight) + (x2 * compl_weight);
}

bool IsSpriteInPlayerCamOrClose(Sprite* pSprt)
{
    return gGame_0x40_67E008->IsSpriteInAnyPlayerView_4B9890(pSprt, 1)
        || gGame_0x40_67E008->IsSpriteInBoundsOrFollowedByAnyPlayer_4B9830(pSprt, gCamMargin);
}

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
            return L"Punch";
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

        default:
            return L"???";
    }
}