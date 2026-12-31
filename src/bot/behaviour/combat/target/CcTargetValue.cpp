/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CcTargetValue.h"
#include "Action.h"
#include "AiObjectContext.h"
#include "Group.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include <algorithm>
#include <limits>

/// Finds the best enemy to take out of the fight with this spell.
class FindTargetForCcStrategy : public FindTargetStrategy
{
public:
    /// For the spell with this name.
    FindTargetForCcStrategy(PlayerbotAI* botAI, std::string const spell)
        : FindTargetStrategy(botAI), spell(spell), maxDistance(0.f)
    {
    }

public:
    /// Looks at one attacker. The one with the icon comes first, never the one that the group fights.
    void CheckAttacker(Unit* creature, ThreatManager* /*threatMgr*/) override
    {
        AiObjectContext* context = botAI->GetAiObjectContext();
        if (*context->GetValue<Unit*>("rti cc target") == creature)
        {
            if (botAI->CanCastSpell(spell, creature))
            {
                result = creature;
                maxDistance = std::numeric_limits<float>::max();
            }

            return;
        }

        if (*context->GetValue<Unit*>("current target") == creature ||
            *context->GetValue<Unit*>("rti target") == creature ||
            creature->GetHealthPct() < sPlayerbotAIConfig.MediumHealth)
        {
            return;
        }

        // The next damage would break the spell.
        if (creature->HasAuraType(SPELL_AURA_PERIODIC_DAMAGE) && spell != "fear" && spell != "banish")
        {
            return;
        }

        if (!botAI->CanCastSpell(spell, creature))
        {
            return;
        }

        if (botAI->GetBot()->GetGroup())
        {
            CheckAttackerOfGroup(creature);
        }
        else
        {
            CheckAttackerAlone(creature);
        }
    }

private:
    /// Nobody's target, and the one that is the farthest from the tanks. In cmangos a player only with a raid icon;
    /// here also without one, or bots would control nobody in a battleground.
    void CheckAttackerOfGroup(Unit* creature)
    {
        // Nobody can hurt the target of Cyclone: only for a player.
        if (spell == "cyclone" && !creature->IsPlayer())
        {
            return;
        }

        AiObjectContext* context = botAI->GetAiObjectContext();
        if (*context->GetValue<uint8>("aoe count") > 2)
        {
            WorldLocation aoe = *context->GetValue<WorldLocation>("aoe position");
            if (creature->GetDistance2d(aoe.GetPositionX(), aoe.GetPositionY()) <= sPlayerbotAIConfig.AoeRadius)
            {
                return;
            }
        }

        Player* bot = botAI->GetBot();
        float distance = botAI->GetRange("spell");
        for (GroupReference* ref = bot->GetGroup()->GetFirstMember(); ref; ref = ref->next())
        {
            Player* member = ref->GetSource();
            if (member == bot || !botAI->IsSafe(member) || !member->IsAlive())
            {
                continue;
            }

            if (member->GetTarget() == creature->GetGUID())
            {
                return;
            }

            if (PlayerbotAI::IsTank(member))
            {
                distance = std::min(distance, member->GetDistance2d(creature));
            }
        }

        if (!result || distance > maxDistance)
        {
            result = creature;
            maxDistance = distance;
        }
    }

    /// A bot without a group takes the strongest of the other attackers out of the fight. Not with Fear: a creature
    /// that runs away brings others back.
    void CheckAttackerAlone(Unit* creature)
    {
        if (spell != "polymorph" && spell != "shackle undead" && spell != "hibernate" && spell != "banish" &&
            spell != "wyvern sting" && spell != "hex")
        {
            return;
        }

        if (!*botAI->GetAiObjectContext()->GetValue<Unit*>("current target"))
        {
            return;
        }

        if (!result || creature->GetHealth() > result->GetHealth())
        {
            result = creature;
        }
    }

    std::string const spell;
    float maxDistance;
};

Unit* CcTargetValue::Calculate()
{
    // Most of these spells work on one enemy at a time: a second cast would free the first one.
    for (ObjectGuid const guid : AI_VALUE(GuidVector, "possible targets no los"))
    {
        if (botAI->HasAura(qualifier, botAI->GetUnit(guid), false, true))
        {
            return nullptr;
        }
    }

    FindTargetForCcStrategy strategy(botAI, qualifier);
    return FindTarget(&strategy);
}
