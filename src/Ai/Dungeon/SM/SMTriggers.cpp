/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SMTriggers.h"
#include "EncounterHelpers.h"
#include "Playerbots.h"
#include "SMHelpers.h"
#include "ThreatHelpers.h"

using namespace EncounterHelpers;
using namespace SMShared;

// Arcanist Doan

bool DoanDetonationTrigger::IsActive()
{
    Unit* doan = FindThreatTarget(bot, "arcanist doan");
    if (!IsDoanDetonating(doan))
        return false;

    return bot->GetExactDist2d(doan) < DETONATION_SAFE_DISTANCE;
}

// Herod

bool HerodWhirlwindTrigger::IsActive()
{
    if (PlayerbotAI::IsTank(bot))
        return false;

    Unit* herod = FindThreatTarget(bot, "herod");
    if (!IsHerodWhirlwinding(herod))
        return false;

    return bot->GetExactDist2d(herod) < HEROD_WHIRLWIND_SAFE_DISTANCE;
}

// High Inquisitor Whitemane

bool WhitemaneIsActiveTrigger::IsActive()
{
    return  IsMechanicTrackerBot(bot, SM_MAP_ID) &&
            FindThreatTarget(bot, "high inquisitor whitemane");
}
