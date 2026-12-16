// The options menu's CHEATS page: the original's cheats, typed as a player name there, as switches. Both set the same
// flags, so a code typed shows here. In a game a switch acts at once. Not kept after the game is closed, and a network
// game turns them all off (ClearDebugFlags).
#pragma once

#include "types.hpp"

namespace PortCheats
{
enum Id
{
    kInvincible,
    kInvisible,
    kAllWeapons,
    kFlamethrower,
    kElectroGun,
    kDoubleDamage,
    kKeepWeapons,
    kJailCard,
    kLives,
    kMoney,
    kMultiplier,
    kFreeShopping,
    kRespect,
    kNakedPeds,
    kElvisPeds,
    kMuggerPeds,
    kMiniCars,
    kUnlockLevels, // the frontend's only, and not undone: it is saved with the player
    kCount,
};

// In English.
const wchar_t* Name(Id id);
const wchar_t* Help(Id id);
bool On(Id id);
// False for levels already unlocked.
bool Enabled(Id id);
void Toggle(Id id);

// A game starts: an attract demo plays without them, its header setting some of the flags.
void Start(bool demo);
// As they were before the demo.
void AfterDemo();
} // namespace PortCheats
