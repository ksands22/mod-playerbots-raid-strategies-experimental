/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SMActions.h"
#include "EncounterHelpers.h"
#include "Playerbots.h"
#include "SMShared.h"
#include "ThreatHelpers.h"

using namespace EncounterHelpers;
using namespace SMShared;

// Arcanist Doan

bool DoanAvoidDetonationAction::Execute(Event /*event*/)
{
    Unit* doan = FindThreatTarget(bot, "arcanist doan");
    if (!doan)
        return false;

    float const distance = bot->GetExactDist2d(doan);
    if (distance >= DETONATION_SAFE_DISTANCE)
        return false;

    bot->CastStop();

    return MoveAway(doan, DETONATION_SAFE_DISTANCE - distance);
}

// Herod

bool HerodAvoidWhirlwindAction::Execute(Event /*event*/)
{
    Unit* herod = FindThreatTarget(bot, "herod");
    if (!herod)
        return false;

    float const distance = bot->GetExactDist2d(herod);
    if (distance >= HEROD_WHIRLWIND_SAFE_DISTANCE)
        return false;

    return MoveAway(herod, HEROD_WHIRLWIND_SAFE_DISTANCE - distance);
}

// High Inquisitor Whitemane

// After she resurrects Mograine, Whitemane heals him and mind controls, so DPS kills her first
bool WhitemaneMarkBossAction::Execute(Event /*event*/)
{
    return MarkTargetWithSkull(bot, FindThreatTarget(bot, "high inquisitor whitemane"));
}
