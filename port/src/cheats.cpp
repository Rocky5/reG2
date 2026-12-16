#include "cheats.hpp"
#include "Car.hpp"
#include "Char_Pool.hpp"
#include "Frontend.hpp"
#include "Game.hpp"
#include "GameSession.hpp"
#include "Gang.hpp"
#include "Globals.hpp"
#include "Ped.hpp"
#include "Player.hpp"
#include "PlyDat.hpp"
#include "Weapon.hpp"
#include "WeaponManager.hpp"
#include "debug.hpp"
#include "enums.hpp"

bool port_GameRunning();

namespace PortCheats
{
namespace
{
struct Cheat
{
    const wchar_t* mName;
    const wchar_t* mHelp;
    bool* mFlag; // NULL: not a flag
};
// In the order of Id.
const Cheat kCheats[kCount] = {
    {L"INVINCIBLE", L"NOTHING CAN HURT YOU", &bDo_invulnerable},
    {L"INVISIBLE", L"NOBODY CAN SEE YOU", &gCheatInvisibility},
    {L"ALL WEAPONS", L"EVERY WEAPON, FULLY LOADED", &bGet_all_weapons},
    {L"ENDLESS FLAMETHROWER", L"A FLAMETHROWER THAT NEVER RUNS OUT", &gCheatUnlimitedFlameThrower},
    {L"ENDLESS ELECTRO GUN", L"AN ELECTRO GUN THAT NEVER RUNS OUT", &gCheatUnlimitedElectroGun},
    {L"DOUBLE DAMAGE", L"YOUR SHOTS HURT TWICE AS MUCH", &gCheatUnlimitedDoubleDamage},
    {L"KEEP WEAPONS", L"NO WEAPONS LOST WHEN YOU ARE WASTED OR BUSTED", &bKeep_weapons_after_death},
    {L"JAIL CARD", L"A GET OUT OF JAIL FREE CARD THAT IS NEVER USED UP", &gCheatUnlimitedJailCard},
    {L"99 LIVES", L"SETS YOUR LIVES TO 99", &gCheatGet99Lives},
    {L"MAX MONEY", L"SETS YOUR MONEY TO $9999999", &gCheatGet10MillionMoney},
    {L"10X MULTIPLIER", L"RAISES YOUR MULTIPLIER TO 10", &gCheat10xMultiplier},
    {L"FREE SHOPPING", L"CAR SHOPS COST NOTHING", &bDo_free_shopping},
    {L"MAX RESPECT", L"SETS EVERY GANG'S RESPECT FOR YOU TO FULL", &gCheatAllGangMaxRespect},
    {L"NAKED PEOPLE", L"NEW PEOPLE ON THE STREETS WEAR NOTHING", &gCheatNakedPeds},
    {L"ELVIS PEOPLE", L"NEW PEOPLE ON THE STREETS ARE ELVIS", &gCheatOnlyElvisPeds},
    {L"MUGGERS", L"NEW PEOPLE ON THE STREETS ARE MUGGERS", &gCheatOnlyMuggerPeds},
    {L"MINI CARS", L"NEW CARS ON THE STREETS ARE TINY", &gCheatMiniCars},
    {L"UNLOCK ALL LEVELS", L"FOR THE CURRENT PLAYER. THEY STAY UNLOCKED", NULL},
};

bool sSaved[kCount];
bool sDemo;

void SetAmmo(Player* pPlayer, s32 weapon, bool endless)
{
    if (Weapon* pWeapon = pPlayer->mWeapons[weapon])
    {
        endless ? pWeapon->set_infinite_ammo() : pWeapon->set_ammo_clips(gWeapon_8->get_max_ammo_capacity(weapon));
    }
}

// What Player::ApplyCheats and InitPlayerPed do as a level starts, in the middle of one; and the end of what lasts.
void Apply(Id id, bool on)
{
    Player* pPlayer = gGame_0x40 ? gGame_0x40->mLocalPlayer : NULL;
    if (!pPlayer)
    {
        return;
    }
    Ped* pPed = pPlayer->mPlayerPed;
    u16* pTimers = pPlayer->mPowerUpTimers;
    switch (id)
    {
        case kInvincible:
            // The flag sets a long timer at each step.
            if (!on && pPed && !pTimers[power_up_indices::Invulnerability_6])
            {
                pPed->ClearInvulnerable();
            }
            break;
        case kInvisible:
            if (on && pPed)
            {
                pPlayer->CollectPowerUp(power_up_indices::Invisibility_11);
            }
            else if (!on)
            {
                pTimers[power_up_indices::Invisibility_11] = 0;
                if (pPed)
                {
                    pPed->SetVisible();
                }
            }
            break;
        case kAllWeapons:
            for (s32 i = weapon_type::pistol; on && i < weapon_type::weapon_11; i++)
            {
                if (i != weapon_type::electro_batton && pPlayer->mWeapons[i] && !pPlayer->mWeapons[i]->is_infinite_ammo())
                {
                    SetAmmo(pPlayer, i, false);
                }
            }
            break;
        case kFlamethrower:
            SetAmmo(pPlayer, weapon_type::flamethrower, on);
            break;
        case kElectroGun:
            SetAmmo(pPlayer, weapon_type::shocker, on);
            break;
        case kDoubleDamage:
            if (on)
            {
                pPlayer->CollectPowerUp(power_up_indices::DoubleDamage_7);
            }
            else
            {
                pTimers[power_up_indices::DoubleDamage_7] = 0;
            }
            break;
        case kJailCard:
            if (on)
            {
                pPlayer->CollectPowerUp(power_up_indices::JailCard_4);
            }
            break;
        case kLives:
            if (on)
            {
                pPlayer->mLives.SetValueClamped(99);
            }
            break;
        case kMoney:
            if (on)
            {
                pPlayer->mScores.SetMoney(9999999);
            }
            break;
        case kMultiplier:
            if (on && pPlayer->mMultipliers.get_value() < 10)
            {
                pPlayer->mMultipliers.SetValueClamped(10);
            }
            break;
        case kFreeShopping:
            if (gCarManager_6C)
            {
                gCarManager_6C->mDoFreeShopping = on;
            }
            break;
        case kRespect:
            for (Gang* pGang = on ? gGangPool_CA8->FirstGang() : NULL; pGang; pGang = gGangPool_CA8->NextGang())
            {
                pGang->SetRespect(pPlayer->mPlayerIdx, 100);
            }
            break;
        case kMuggerPeds:
            gPedManager->mMakeAllMuggers = on;
            break;
        default: // read as each person or car is made
            break;
    }
}
} // namespace

const wchar_t* Name(Id id)
{
    return kCheats[id].mName;
}

const wchar_t* Help(Id id)
{
    return kCheats[id].mHelp;
}

bool On(Id id)
{
    if (kCheats[id].mFlag)
    {
        return *kCheats[id].mFlag;
    }
    const PlySlot& player = gPlyDat->mPlyrStats[gGameSession.GetPlySlotIdx()];
    for (s32 i = 0; i < 12; i++)
    {
        if (!player.mPlyrStageStats[i / 4][i % 4].mIsStageUnlocked)
        {
            return false;
        }
    }
    return true;
}

bool Enabled(Id id)
{
    return kCheats[id].mFlag || !On(id);
}

void Toggle(Id id)
{
    if (!kCheats[id].mFlag)
    {
        gPlyDat->UnlockAllStages();
        return;
    }
    const bool on = !*kCheats[id].mFlag;
    *kCheats[id].mFlag = on;
    if (port_GameRunning())
    {
        Apply(id, on);
    }
}

void Start(bool demo)
{
    AfterDemo();
    for (s32 i = 0; demo && i < kCount; i++)
    {
        if (kCheats[i].mFlag)
        {
            sSaved[i] = *kCheats[i].mFlag;
            *kCheats[i].mFlag = false;
        }
    }
    sDemo = demo;
}

void AfterDemo()
{
    for (s32 i = 0; sDemo && i < kCount; i++)
    {
        if (kCheats[i].mFlag)
        {
            *kCheats[i].mFlag = sSaved[i];
        }
    }
    sDemo = false;
}
} // namespace PortCheats
