/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CombatOrderValue.h"

#include <algorithm>

#include "AttackersValue.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Playerbots.h"
#include "ThreatManager.h"

Unit* CombatOrderValue::FindTarget(PlayerbotAI* botAI, bool isTank)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    CombatOrder const order = AI_VALUE(CombatOrder, "combat order");
    Group const* group = order.member ? bot->GetGroup() : nullptr;
    Player* member = group && group->IsMember(order.member) ? ObjectAccessor::GetPlayer(*bot, order.member) : nullptr;
    if (!member || member == bot || !member->IsAlive() || !member->IsInCombat())
    {
        return nullptr;
    }

    if (!order.isToProtect)
    {
        Unit* target = member->GetVictim() ? member->GetVictim() : member->GetSelectedUnit();
        GuidVector const enemies = AI_VALUE(GuidVector, "possible targets no los");
        bool const isEnemy = target && std::ranges::find(enemies, target->GetGUID()) != enemies.end();
        return isEnemy && target->IsAlive() && bot->IsWithinDistInMap(target, sPlayerbotAIConfig.SightDistance)
                   ? target
                   : nullptr;
    }

    Unit* best = nullptr;
    float bestScore = 0.0f;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "attackers"))
    {
        Unit* attacker = botAI->GetUnit(guid);
        if (!attacker || !attacker->IsAlive() || attacker->GetVictim() != member ||
            AttackersValue::IsCrowdControlled(attacker))
        {
            continue;
        }

        float const score = isTank ? attacker->GetThreatMgr().GetThreat(bot) : float(attacker->GetHealth());
        if (!best || score < bestScore)
        {
            best = attacker;
            bestScore = score;
        }
    }

    return best;
}
