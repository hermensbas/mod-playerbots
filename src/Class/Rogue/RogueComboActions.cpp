/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "RogueComboActions.h"
#include "Playerbots.h"
#include "RogueFinishingActions.h"

bool CastComboAction::isUseful()
{
    return CastMeleeSpellAction::isUseful() && AI_VALUE2(uint8, "combo", "current target") < 5;
}

Unit* CastGougeOnAttackerAction::FindTarget(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    Unit* current = AI_VALUE(Unit*, "current target");
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "attackers"))
    {
        Unit* unit = botAI->GetUnit(guid);
        // The enemy must look at the bot, and any damage, also of a poison, wakes it at once.
        if (unit && unit != current && unit->GetVictim() == bot && bot->IsWithinMeleeRange(unit) &&
            unit->HasInArc(static_cast<float>(M_PI), bot) && !unit->HasAuraType(SPELL_AURA_PERIODIC_DAMAGE) &&
            !unit->HasUnitState(UNIT_STATE_CONTROLLED) && !PlayerbotAI::IsBoss(unit))
        {
            return unit;
        }
    }

    return nullptr;
}

bool CastShivAction::Execute(Event event)
{
    Unit* target = GetTarget();
    if (!target || !CastMeleeSpellAction::Execute(event))
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) uses shiv on {}", bot->GetName(), bot->GetLevel(),
              target->GetName());
    return true;
}

bool CastDeadlyThrowAction::Execute(Event event)
{
    Unit* target = GetTarget();
    if (!target || !CastSpellAction::Execute(event))
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) uses deadly throw on {}", bot->GetName(), bot->GetLevel(),
              target->GetName());
    return true;
}

bool CastGougeOnAttackerAction::Execute(Event event)
{
    Unit* target = GetTarget();
    if (!target || !CastSpellAction::Execute(event))
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) gouges {}", bot->GetName(), bot->GetLevel(), target->GetName());
    return true;
}
