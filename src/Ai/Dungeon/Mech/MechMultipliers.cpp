/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MechMultipliers.h"
#include "ChooseTargetActions.h"
#include "FollowActions.h"
#include "GenericSpellActions.h"
#include "MechActions.h"
#include "MechShared.h"
#include "MovementActions.h"
#include "Playerbots.h"
#include "ReachTargetActions.h"
#include "ThreatHelpers.h"

float SepethreaKiteFlameMultiplier::GetValue(Action* action)
{
    if (dynamic_cast<SepethreaKiteFlameAction*>(action) ||
        dynamic_cast<SepethreaAvoidTrailAction*>(action) ||
        dynamic_cast<SepethreaAvoidFlameAction*>(action) ||
        dynamic_cast<SepethreaFocusBossAction*>(action))
        return 1.0f;

    bool const isMover =
        dynamic_cast<MovementAction*>(action) || dynamic_cast<CastReachTargetSpellAction*>(action);
    if (!isMover)
        return 1.0f;

    if (MechanarFlames::GetFixatingFlame(bot) && !MechanarFlames::TankMustGrabBoss(bot))
        return 0.0f;

    if (!MechanarFlames::HealerHoldsFire(bot) &&
        (MechanarFlames::InTrailDangerCached(bot) || MechanarFlames::IsFlameNearCached(bot)))
        return 0.0f;

    return 1.0f;
}

float SepethreaFocusBossMultiplier::GetValue(Action* action)
{
    bool const suppressed =
        dynamic_cast<DpsAssistAction*>(action) ||
        dynamic_cast<TankAssistAction*>(action) ||
        dynamic_cast<CastDebuffSpellOnAttackerAction*>(action) ||
        (action->getThreatType() == Action::ActionThreatType::Aoe && PlayerbotAI::IsDps(bot) &&
         !dynamic_cast<CastHealingSpellAction*>(action));
    if (!suppressed)
        return 1.0f;

    if (!MechanarFlames::GetSepethrea(bot))
        return 1.0f;

    return 0.0f;
}

// He is rooted during Jackhammer, so keep chasing from walking bots back into it
float IronhandJackhammerMultiplier::GetValue(Action* action)
{
    if (!dynamic_cast<MovementAction*>(action) || dynamic_cast<IronhandAvoidJackhammerAction*>(action))
        return 1.0f;

    Unit* ironhand = FindThreatTarget(bot, "gatewatcher iron-hand");
    // A channel may carry its aura on the targets rather than the caster, so check the channel too
    if (!ironhand || (!ironhand->HasAura(MechanarIronhand::SPELL_JACKHAMMER) &&
                      !ironhand->FindCurrentSpellBySpellId(MechanarIronhand::SPELL_JACKHAMMER)))
        return 1.0f;

    return 0.0f;
}
