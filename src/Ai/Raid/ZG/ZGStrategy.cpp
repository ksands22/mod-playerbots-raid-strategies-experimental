/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ZGStrategy.h"
#include "Playerbots.h"
#include "ZGHelpers.h"
#include "ZGMultipliers.h"

using namespace ZulGurubHelpers;

void RaidZulGurubStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    // Venoxis, Mar'li, Thekal's council, Jin'do: adds and totems die in the guides' order
    triggers.push_back(
        new TriggerNode("zg kill order mark",
                        { NextAction("zg kill order mark", ACTION_RAID) }));
    // Venoxis' cobras and Thekal's tigers: moon on the one the skull reaches last, for the bots' cc
    triggers.push_back(
        new TriggerNode("zg cc mark",
                        { NextAction("zg cc mark", ACTION_RAID) }));

    // Jeklik's and Lor'Khan's Great Heal, Mar'li's Drain Life, Jeklik's Mind Flay
    triggers.push_back(
        new TriggerNode("zg interrupt",
                        { NextAction("zg interrupt", ACTION_RAID) }));

    // High Priestess Jeklik
    triggers.push_back(
        new TriggerNode("zg jeklik spread",
                        { NextAction("zg jeklik spread", ACTION_RAID) }));

    // High Priest Venoxis
    triggers.push_back(
        new TriggerNode("zg venoxis snake form too close",
                        { NextAction("zg venoxis move away", ACTION_RAID) }));

    // High Priest Thekal
    triggers.push_back(
        new TriggerNode("zg thekal tiger",
                        { NextAction("zg thekal attack tiger", ACTION_RAID) }));

    // Bloodlord Mandokir
    triggers.push_back(
        new TriggerNode("zg mandokir gaze",
                        { NextAction("zg mandokir stop attacking", ACTION_RAID + 1) }));
    triggers.push_back(
        new TriggerNode("zg ohgan not tanked",
                        { NextAction("zg ohgan tank", ACTION_RAID) }));

    // Jin'do the Hexxer
    triggers.push_back(
        new TriggerNode("zg jindo shade",
                        { NextAction("zg jindo attack shade", ACTION_RAID) }));

    // Hakkar
    triggers.push_back(
        new TriggerNode("zg hakkar poisonous cloud",
                        { NextAction("zg hakkar stand in cloud", ACTION_RAID) }));
    triggers.push_back(
        new TriggerNode("zg hakkar son pull",
                        { NextAction("zg hakkar pull son", ACTION_RAID) }));

    // Gahz'ranka
    triggers.push_back(
        new TriggerNode("zg gahzranka not tanked",
                        { NextAction("zg gahzranka tank", ACTION_RAID) }));
    triggers.push_back(
        new TriggerNode("zg gahzranka not victim",
                        { NextAction("zg gahzranka avoid breath", ACTION_MOVE + 4) }));

    // Edge of Madness: Gri'lek, Wushoolay, Hazza'rah
    triggers.push_back(
        new TriggerNode("zg grilek pursued",
                        { NextAction("zg grilek kite", ACTION_RAID + 1) }));
    triggers.push_back(
        new TriggerNode("zg caster spread",
                        { NextAction("zg caster spread", ACTION_RAID) }));
    triggers.push_back(
        new TriggerNode("zg hazzarah illusion",
                        { NextAction("zg hazzarah attack illusion", ACTION_RAID) }));
}

void RaidZulGurubStrategy::InitMultipliers(std::vector<Multiplier*>& multipliers)
{
    multipliers.push_back(new VenoxisSnakeFormMultiplier(botAI));
    multipliers.push_back(new MandokirGazeMultiplier(botAI));
    multipliers.push_back(new JindoMultiplier(botAI));
    multipliers.push_back(new HakkarPoisonousBloodMultiplier(botAI));
    multipliers.push_back(new GrilekPursuitMultiplier(botAI));
}

void RaidZulGurubStrategy::AppendTargetExclusions(GuidSet& exclusions, TargetValueExclusionType type)
{
    if (type == TargetValueExclusionType::TankTarget ||
        (type == TargetValueExclusionType::Aoe && PlayerbotAI::IsTank(botAI->GetBot())))
        return;

    // Arlokk's panthers respawn endlessly and Ohgan's death enrages Mandokir: tanks hold them,
    // the rest of the raid leaves them alone.
    // Thekal's council revives a member 10s after it goes down unless all three are down: a member at
    // its hold point is left alone while another is still above its own, so DoTs and bots off the
    // skull don't push it under early.
    bool const holdCouncil =
        type == TargetValueExclusionType::DpsTarget || type == TargetValueExclusionType::DebuffTarget;
    std::vector<Unit*> councilHeld;
    uint8 councilCount = 0;
    bool councilAboveHold = false;

    AiObjectContext* context = botAI->GetAiObjectContext();
    for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
    {
        Unit* unit = botAI->GetUnit(guid);
        if (!unit)
            continue;

        if (unit->GetEntry() == NPC_ZULIAN_PROWLER || unit->GetEntry() == NPC_OHGAN)
        {
            exclusions.insert(guid);
            continue;
        }

        float const holdPct = GetCouncilHoldPct(unit->GetEntry());
        if (!holdCouncil || holdPct < 0.0f || !unit->IsAlive())
            continue;

        ++councilCount;
        if (unit->GetHealthPct() > holdPct)
            councilAboveHold = true;
        else
            councilHeld.push_back(unit);
    }

    if (councilCount < 2 || !councilAboveHold)
        return;

    for (Unit* member : councilHeld)
        exclusions.insert(member->GetGUID());
}
