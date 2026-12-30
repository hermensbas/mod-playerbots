/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CombatStrategy.h"
#include "AoeValues.h"
#include "GenericSpellActions.h"
#include "MovementActions.h"
#include "Multiplier.h"
#include "Playerbots.h"
#include "ReachTargetActions.h"
#include "SpellMgr.h"
#include "Strategy.h"

void CombatStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "enemy out of spell",
            {
                NextAction("reach spell", ACTION_HIGH)
            }
        )
    );
    // The fight begins before the portal is ready: a bot that channels can do nothing else.
    triggers.push_back(new TriggerNode("in group ritual", { NextAction("cancel channel", ACTION_EMERGENCY) }));
    // drop target relevance 99 (lower than Worldpacket triggers)
    triggers.push_back(
        new TriggerNode(
            "invalid target",
            {
                NextAction("drop target", 99)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "mounted",
            {
                NextAction("check mount state", 54)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            // Before all other actions. In cmangos it is the last one (0.7 and 0.9), but a bot in a fight that
            // does not end has an action that succeeds in each tick, for example to reach its target.
            "combat stuck",
            {
                NextAction("unstuck", ACTION_EMERGENCY)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "combat long stuck",
            {
                NextAction("unstuck", ACTION_EMERGENCY + 1.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "combat standoff",
            {
                NextAction("drop standoff", ACTION_EMERGENCY + 1.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "movement loop stuck",
            {
                NextAction("release stuck movement", ACTION_EMERGENCY + 1.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "medium health",
            {
                NextAction("use lightwell", ACTION_LIGHT_HEAL)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "not facing target",
            {
                NextAction("set facing", ACTION_MOVE + 7)
            }
        )
    );
    // The pet-attack trigger is commented out because it was forcing the bot's pet to attack, overriding stay and follow commands.
    // Pets will automatically attack the bot's enemy if they are in "defensive" or "aggressive"
    // stance, or if the master issues an attack command.
}

AvoidAoeStrategy::AvoidAoeStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

std::vector<NextAction> AvoidAoeStrategy::getDefaultActions()
{
    return {
        NextAction("avoid aoe", ACTION_EMERGENCY)
    };
}

void AvoidAoeStrategy::InitTriggers(std::vector<TriggerNode*>& /*triggers*/)
{
}

// cmangos AvoidAoeStrategyMultiplier: in a fire the bot starts no spell that takes time. Not in raids, which have their
// own scripts for this.
class AvoidAoeMultiplier : public Multiplier
{
public:
    explicit AvoidAoeMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "avoid aoe") {}

    float GetValue(Action* action) override
    {
        if (!botAI->CanMove())
            return 1.0f;

        // It does not walk into the ring again before the cast ends.
        if (dynamic_cast<ReachTargetAction*>(action) && AI_VALUE(RingCast, "ring cast").caster)
            return 0.0f;

        bool const isInArea =
            !bot->GetMap()->IsRaid() && AvoidAoeAction::IsAvoidable(bot, AI_VALUE(Aura*, "area debuff"));
        // On its way out of a ring no spell stops it. One that finds no way out goes on with its work.
        if (!isInArea && !(bot->isMoving() && AvoidAoeAction::IsInRing(botAI)))
            return 1.0f;

        CastSpellAction* cast = dynamic_cast<CastSpellAction*>(action);
        SpellInfo const* spell =
            cast ? sSpellMgr->GetSpellInfo(AI_VALUE2(uint32, "spell id", cast->getSpell())) : nullptr;
        return spell && (spell->IsChanneled() || spell->CalcCastTime(bot)) ? 0.0f : 1.0f;
    }
};

void AvoidAoeStrategy::InitMultipliers(std::vector<Multiplier*>& multipliers)
{
    multipliers.push_back(new AvoidAoeMultiplier(botAI));
}

TankFaceStrategy::TankFaceStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

std::vector<NextAction> TankFaceStrategy::getDefaultActions()
{
    return {
        NextAction("tank face", ACTION_MOVE)
    };
}

void TankFaceStrategy::InitTriggers(std::vector<TriggerNode*>& /*triggers*/)
{
}

std::vector<NextAction> CombatFormationStrategy::getDefaultActions()
{
    return {
        NextAction("combat formation move", ACTION_NORMAL)
    };
}
