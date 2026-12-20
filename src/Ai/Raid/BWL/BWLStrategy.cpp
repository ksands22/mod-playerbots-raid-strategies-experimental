/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BWLStrategy.h"
#include "BWLHelpers.h"
#include "BWLMultipliers.h"
#include "Group.h"
#include "Playerbots.h"
#include "RtiTargetValue.h"
#include "ThreatHelpers.h"

void RaidBwlStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("often", {
        NextAction("bwl check onyxia scale cloak", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl suppression device", {
        NextAction("bwl turn off suppression device", ACTION_RAID) }));

    triggers.push_back(new TriggerNode("bwl razorgore fire resistance", {
        NextAction("bwl razorgore fire resistance", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl razorgore not mind controlled", {
        NextAction("bwl razorgore avoid aoe", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl razorgore not mind controlled", {
        NextAction("bwl razorgore mark boss", ACTION_RAID + 1) }));

    triggers.push_back(new TriggerNode("bwl vaelastrasz fire resistance", {
        NextAction("bwl vaelastrasz fire resistance", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl vaelastrasz positioning", {
        NextAction("rear flank", ACTION_MOVE + 4) }));
    triggers.push_back(new TriggerNode("bwl vaelastrasz burning adrenaline", {
        NextAction("bwl vaelastrasz move away", ACTION_RAID + 5) }));

    triggers.push_back(new TriggerNode("bwl broodlord fire resistance", {
        NextAction("bwl broodlord fire resistance", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl broodlord ranged too close", {
        NextAction("bwl broodlord ranged move away", ACTION_RAID) }));

    triggers.push_back(new TriggerNode("bwl firemaw fire resistance", {
        NextAction("bwl firemaw fire resistance", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl firemaw not victim", {
        NextAction("bwl firemaw avoid breath", ACTION_MOVE + 4) }));
    triggers.push_back(new TriggerNode("bwl firemaw flame buffet", {
        NextAction("bwl firemaw hide from flame buffet", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl firemaw healer position", {
        NextAction("bwl firemaw healer position", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl ebonroc not victim", {
        NextAction("bwl ebonroc avoid breath", ACTION_MOVE + 4) }));
    triggers.push_back(new TriggerNode("bwl ebonroc shadow on other tank", {
        NextAction("bwl ebonroc taunt", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl flamegor fire resistance", {
        NextAction("bwl flamegor fire resistance", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl flamegor not victim", {
        NextAction("bwl flamegor avoid breath", ACTION_MOVE + 4) }));

    triggers.push_back(new TriggerNode("bwl affliction bronze", {
        NextAction("bwl use hourglass sand", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl chromaggus fire resistance", {
        NextAction("bwl chromaggus fire resistance", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl chromaggus off tank", {
        NextAction("bwl chromaggus taunt", ACTION_EMERGENCY + 1) }));

    triggers.push_back(new TriggerNode("bwl nefarian positioning", {
        NextAction("bwl nefarian rear flank", ACTION_MOVE + 4) }));
    triggers.push_back(new TriggerNode("bwl nefarian wild magic", {
        NextAction("ice block", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl nefarian corrupted healing", {
        NextAction("bwl nefarian stop corrupted heal", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl nefarian corrupted totem", {
        NextAction("bwl nefarian mark corrupted totem", ACTION_RAID) }));

    triggers.push_back(new TriggerNode("bwl death talon wyrmguard tank", {
        NextAction("bwl death talon wyrmguard tank move away", ACTION_RAID) }));
    triggers.push_back(new TriggerNode("bwl death talon wyrmguard ranged", {
        NextAction("bwl death talon wyrmguard ranged move away", ACTION_RAID) }));
}

void RaidBwlStrategy::InitMultipliers(std::vector<Multiplier*>& multipliers)
{
    multipliers.push_back(new RazorgoreTankMultiplier(botAI));
    multipliers.push_back(new VaelastraszTankMultiplier(botAI));
    multipliers.push_back(new VaelastraszBurningAdrenalineMultiplier(botAI));
    multipliers.push_back(new FiremawFlameBuffetMultiplier(botAI));
    multipliers.push_back(new FiremawHealerPositionMultiplier(botAI));
    multipliers.push_back(new EbonrocShadowTankMultiplier(botAI));
    multipliers.push_back(new NefarianCorruptedHealingMultiplier(botAI));
}

// Corrupted totems drop at the shamans' feet. Ranged follow the skull to them; melee stay on Nefarian
// and take a skulled totem only when it is already in reach.
static void AppendMeleeCorruptedTotemExclusion(PlayerbotAI* botAI, GuidSet& exclusions)
{
    Player* bot = botAI->GetBot();
    Group* group = bot->GetGroup();
    if (!group || !PlayerbotAI::IsMelee(bot))
        return;

    ObjectGuid const skullGuid = group->GetTargetIcon(RtiTargetValue::skullIndex);
    if (skullGuid.IsEmpty() || !BlackwingLairHelpers::IsCorruptedTotemEntry(skullGuid.GetEntry()))
        return;

    Unit* totem = botAI->GetUnit(skullGuid);
    if (totem && !bot->IsWithinMeleeRange(totem))
        exclusions.insert(skullGuid);
}

void RaidBwlStrategy::AppendTargetExclusions(GuidSet& exclusions, TargetValueExclusionType type)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    if (type == TargetValueExclusionType::DpsTarget || type == TargetValueExclusionType::DebuffTarget)
    {
        // Nefarian is not a target while Bone Constructs are in combat, so DPS clear them first. His tank stays on him.
        if (!PlayerbotAI::IsTank(bot) && !PlayerbotAI::IsHeal(bot) &&
            BlackwingLairHelpers::HasBoneConstructAttacker(botAI))
        {
            if (Unit* nefarian = FindThreatTarget(bot, "nefarian"))
                exclusions.insert(nefarian->GetGUID());
        }

        if (type == TargetValueExclusionType::DpsTarget)
            AppendMeleeCorruptedTotemExclusion(botAI, exclusions);
        return;
    }

    if (type != TargetValueExclusionType::TankTarget)
        return;

    if (Unit* broodlord = FindThreatTarget(bot, "broodlord lashlayer"))
    {
        Unit* bossVictim = broodlord->GetVictim();
        Player* bossVictimPlayer = bossVictim ? bossVictim->ToPlayer() : nullptr;

        if (!bossVictimPlayer || !PlayerbotAI::IsTank(bossVictimPlayer) || bossVictim == bot)
        {
            // Only the tank actually holding the boss keeps it as its target at all times.
            // All other tanks may switch to non-whelp targets (other branch).
            // This should not happen, if the elites were killed before the encounter, but just in case...
            // If the boss targets a non-tank, all tanks should ignore the adds and attack the boss only.
            for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
            {
                Unit* unit = botAI->GetUnit(guid);
                if (unit != broodlord)
                    exclusions.insert(guid);
            }
        }
        else
        {
            // Prevents the tanks from changing targets to a whelp during the encounter.
            // Tanks should build threat on the boss. DPS handles whelps on their own.
            // Change target if it isn't a whelp (boss or respawned elite NPCs).
            for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
            {
                Unit* unit = botAI->GetUnit(guid);
                if (BlackwingLairHelpers::IsCorruptedWhelp(unit))
                    exclusions.insert(guid);
            }
        }
    }

    if (Unit* nefarian = FindThreatTarget(bot, "nefarian"))
    {
        // The tank holding Nefarian ignores everything else, e.g. the Bone Constructs he raises at 20%.
        // While no tank holds him (tank died), the main tank, or the first living assist tank, takes him.
        Unit* bossVictim = nefarian->GetVictim();
        Player* bossVictimPlayer = bossVictim ? bossVictim->ToPlayer() : nullptr;
        bool holdsBoss = bossVictim == bot;
        if (!holdsBoss && (!bossVictimPlayer || !PlayerbotAI::IsTank(bossVictimPlayer)))
        {
            Unit* mainTank = botAI->GetUnit(PlayerbotAI::GetMainTankGuid(bot->GetGroup()));
            holdsBoss = mainTank && mainTank->IsAlive() ? PlayerbotAI::IsMainTank(bot)
                                                        : PlayerbotAI::IsAssistTankOfIndex(bot, 0, true);
        }

        if (holdsBoss)
        {
            for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
            {
                if (guid != nefarian->GetGUID())
                    exclusions.insert(guid);
            }
        }
        // While a tank holds him, the other tanks stay on the constructs. Loose on the raid, any tank may take him.
        else if (bossVictimPlayer && PlayerbotAI::IsTank(bossVictimPlayer) &&
                 BlackwingLairHelpers::HasBoneConstructAttacker(botAI))
            exclusions.insert(nefarian->GetGUID());
    }
}
