/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MCHelpers.h"
#include "AiObjectContext.h"
#include "Group.h"
#include "Map.h"
#include "Playerbots.h"
#include "RtiTargetValue.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace MoltenCoreHelpers
{
// Adds before bosses. Majordomo's Healers die before his Elites: they heal the Elites and each other.
static uint8 GetKillPriority(uint32 entry)
{
    switch (entry)
    {
        case NPC_FLAMEWAKER_HEALER:
            return 3;
        case NPC_FLAMEWAKER_ELITE:
        case NPC_FLAMEWAKER_PROTECTOR:
        case NPC_FLAMEWAKER:
        case NPC_FLAMEWAKER_PRIEST:
        case NPC_SON_OF_FLAME:
            return 2;
        case NPC_LUCIFRON:
        case NPC_GEHENNAS:
        case NPC_SULFURON_HARBINGER:
        case NPC_RAGNAROS:
            return 1;
        default:
            return 0;
    }
}

Unit* GetKillOrderMarkTarget(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    Group* group = bot->GetGroup();
    if (!group)
        return nullptr;

    // The moon mark is crowd control: the raid leaves that add alone.
    ObjectGuid const moonGuid = group->GetTargetIcon(RtiTargetValue::moonIndex);

    Unit* best = nullptr;
    uint8 bestPriority = 0;
    for (ObjectGuid const guid : botAI->GetAiObjectContext()->GetValue<GuidVector>("attackers")->Get())
    {
        Unit* unit = botAI->GetUnit(guid);
        if (!unit || !unit->IsAlive() || guid == moonGuid || !bot->IsValidAttackTarget(unit))
            continue;

        uint8 const priority = GetKillPriority(unit->GetEntry());
        if (!priority)
            continue;

        if (priority > bestPriority || (priority == bestPriority && unit->GetHealthPct() < best->GetHealthPct()))
        {
            best = unit;
            bestPriority = priority;
        }
    }

    if (!best)
        return nullptr;

    // Keep a skull that is still in the top tier, so the raid doesn't split as add health values cross.
    Unit* skull = botAI->GetUnit(group->GetTargetIcon(RtiTargetValue::skullIndex));
    if (skull && skull->IsAlive() && GetKillPriority(skull->GetEntry()) >= bestPriority)
        return nullptr;

    return best;
}

Unit* GetDarkMendingCaster(PlayerbotAI* botAI)
{
    for (ObjectGuid const guid : botAI->GetAiObjectContext()->GetValue<GuidVector>("attackers")->Get())
    {
        Unit* unit = botAI->GetUnit(guid);
        if (!unit || unit->GetEntry() != NPC_FLAMEWAKER_PRIEST)
            continue;

        Spell* spell = unit->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (spell && spell->m_spellInfo->Id == SPELL_DARK_MENDING)
            return unit;
    }
    return nullptr;
}

static bool CanMagicReflectionReflect(SpellInfo const* spellInfo)
{
    return spellInfo && spellInfo->DmgClass == SPELL_DAMAGE_CLASS_MAGIC &&
           !spellInfo->HasAttribute(SPELL_ATTR0_IS_ABILITY) && !spellInfo->HasAttribute(SPELL_ATTR1_NO_REFLECTION) &&
           !spellInfo->HasAttribute(SPELL_ATTR0_NO_IMMUNITIES) && !spellInfo->IsPassive() &&
           (!spellInfo->IsPositive() || spellInfo->HasEffect(SPELL_EFFECT_DISPEL));
}

bool IsReflectableSpell(SpellInfo const* spellInfo)
{
    if (!spellInfo)
        return false;

    if (CanMagicReflectionReflect(spellInfo))
        return true;

    // A channel like Arcane Missiles is not reflected itself, but the spells it triggers are.
    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
    {
        if (effect.TriggerSpell && CanMagicReflectionReflect(sSpellMgr->GetSpellInfo(effect.TriggerSpell)))
            return true;
    }
    return false;
}

bool IsDamageShieldHit(SpellInfo const* spellInfo)
{
    return spellInfo && spellInfo->DmgClass == SPELL_DAMAGE_CLASS_MELEE &&
           !(spellInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_HOLY);
}

bool IsSpellPunishedByShield(SpellInfo const* spellInfo, Unit const* target)
{
    if (!target)
        return false;

    return (target->HasAura(SPELL_MAGIC_REFLECTION) && IsReflectableSpell(spellInfo)) ||
           (target->HasAura(SPELL_DAMAGE_SHIELD) && IsDamageShieldHit(spellInfo));
}

int32 GetShieldedCastSlot(Player* bot)
{
    for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL, CURRENT_AUTOREPEAT_SPELL })
    {
        Spell* spell = bot->GetCurrentSpell(type);
        if (!spell)
            continue;

        Unit* target = spell->m_targets.GetUnitTarget();
        if (target && target != bot && IsSpellPunishedByShield(spell->m_spellInfo, target))
            return type;
    }
    return -1;
}

bool IsSwingingIntoDamageShield(Player* bot)
{
    Unit* victim = bot->GetVictim();
    return victim && bot->HasUnitState(UNIT_STATE_MELEE_ATTACKING) && victim->HasAura(SPELL_DAMAGE_SHIELD);
}

bool IsRagnarosEmerged(Unit* ragnaros)
{
    return ragnaros && ragnaros->IsAlive() && !ragnaros->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
}

bool IsMagmaAt(Player* bot, float x, float y, float z)
{
    LiquidData const liquid =
        bot->GetMap()->GetLiquidData(bot->GetPhaseMask(), x, y, z, bot->GetCollisionHeight(), MAP_ALL_LIQUIDS);
    return (liquid.Flags & MAP_LIQUID_TYPE_MAGMA) &&
           (liquid.Status & (LIQUID_MAP_WATER_WALK | LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER));
}
}
