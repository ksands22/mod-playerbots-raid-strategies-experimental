/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MaraTriggers.h"
#include "EncounterHelpers.h"
#include "MaraShared.h"
#include "Playerbots.h"
#include "ThreatHelpers.h"
#include "Timer.h"

using namespace Maraudon;

bool MaraudonPoisonShockTrigger::IsActive()
{
    auto const& attackers = AI_VALUE_REF(GuidVector, "attackers");
    if (!GetNearestPoisonShockMob(bot, attackers, PoisonShockRadius() + POISON_SHOCK_MARGIN))
        return false;

    return ShouldLeavePoisonShock(bot, AI_VALUE(bool, "maraudon ranged dps near"), AI_VALUE(Unit*, "current target"));
}

bool MaraudonPetHazardTrigger::IsActive()
{
    if (!EncounterHelpers::HasControllableMinion(bot))
        return false;

    Unit* target = AI_VALUE(Unit*, "current target");
    if (ShouldHoldPets(bot, target, AI_VALUE_REF(std::vector<Position>, "maraudon noxious clouds")))
        return EncounterHelpers::IsMinionStanceWrongForHold(bot, true);

    uint32 const heldSince = AI_VALUE(uint32, "maraudon pet hold since");
    return heldSince && GetMSTimeDiffToNow(heldSince) >= PET_HOLD_MIN_TIME;
}

// Tinkerer Gizlock

bool GizlockDragonGunTrigger::IsActive()
{
    if (PlayerbotAI::IsTank(bot))
        return false;

    Unit* gizlock = FindThreatTarget(bot, "tinkerer gizlock");
    // A channel can put its aura on the targets and not on the caster, so also check the channel.
    if (!gizlock ||
        (!gizlock->HasAura(SPELL_GOBLIN_DRAGON_GUN) && !gizlock->FindCurrentSpellBySpellId(SPELL_GOBLIN_DRAGON_GUN)))
        return false;

    return bot->GetExactDist2d(gizlock) < GOBLIN_DRAGON_GUN_SAFE_DISTANCE &&
           gizlock->HasInArc(GOBLIN_DRAGON_GUN_ARC, bot);
}

// Princess Theradras

bool TheradrasDustFieldTrigger::IsActive()
{
    Unit* theradras = FindThreatTarget(bot, "princess theradras");
    if (!theradras || !theradras->HasAura(SPELL_DUST_FIELD))
        return false;

    return bot->GetExactDist2d(theradras) < DUST_FIELD_SAFE_DISTANCE;
}
