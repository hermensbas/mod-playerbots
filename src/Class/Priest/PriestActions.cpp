/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PriestActions.h"
#include "Event.h"
#include "Playerbots.h"
#include "TargetValue.h"
#include <algorithm>
#include <cmath>
#include <vector>

bool CastRemoveShadowformAction::Execute(Event /*event*/)
{
    botAI->RemoveAura("shadowform");
    return true;
}

Unit* CastMassDispelAction::FindTarget(PlayerbotAI* botAI)
{
    constexpr float RANGE = 30.0f;
    constexpr float RADIUS = 15.0f;
    // For one or two of them Dispel Magic costs less.
    constexpr uint32 MIN_MEMBERS = 3;

    Player* bot = botAI->GetBot();
    Group* group = bot->GetGroup();
    if (!group)
    {
        return nullptr;
    }

    std::vector<Player*> members;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (botAI->IsSafe(member) && bot->IsWithinDistInMap(member, RANGE + RADIUS) && bot->IsFriendlyTo(member) &&
            botAI->HasAuraToDispel(member, DISPEL_MAGIC))
        {
            members.push_back(member);
        }
    }

    if (members.size() < MIN_MEMBERS)
    {
        return nullptr;
    }

    Unit* target = nullptr;
    uint32 mostMembers = MIN_MEMBERS - 1;
    for (Player* center : members)
    {
        uint32 const count = std::ranges::count_if(
            members, [center](Player* member) { return center->IsWithinDistInMap(member, RADIUS); });
        if (count > mostMembers && bot->IsWithinDistInMap(center, RANGE) && bot->IsWithinLOSInMap(center))
        {
            target = center;
            mostMembers = count;
        }
    }

    if (!target || bot->InBattleground())
    {
        return target;
    }

    // It also hits the enemies there. That must not begin a fight, or take part in the fight of somebody else.
    AiObjectContext* context = botAI->GetAiObjectContext();
    GuidVector const attackers = AI_VALUE(GuidVector, "attackers");
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "possible targets"))
    {
        Unit* enemy = botAI->GetUnit(guid);
        if (enemy && target->IsWithinDistInMap(enemy, RADIUS) && std::ranges::find(attackers, guid) == attackers.end())
        {
            return nullptr;
        }
    }

    return target;
}

bool CastMassDispelAction::Execute(Event /*event*/)
{
    Unit* target = GetTarget();
    if (!target || !botAI->CastSpell(AI_VALUE2(uint32, "spell id", spell), target->GetPositionX(),
                                     target->GetPositionY(), target->GetPositionZ()))
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) casts mass dispel at {}", bot->GetName(), bot->GetLevel(),
              target->GetName());
    return true;
}

bool CastLightwellAction::Execute(Event /*event*/)
{
    // Not in the middle of the melee, and not farther than a short walk for the others.
    constexpr float ENEMY_DISTANCE = 12.0f;
    WorldPosition const own(bot);
    WorldPosition place = own;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "attackers"))
    {
        Unit* boss = botAI->GetUnit(guid);
        if (!PlayerbotAI::IsBoss(boss))
        {
            continue;
        }

        float const distance = boss->GetCombatReach() + ENEMY_DISTANCE;
        if (bot->GetExactDist2d(boss) <= distance)
        {
            break;
        }

        float const angle = boss->GetAngle(bot);
        float const x = boss->GetPositionX() + distance * std::cos(angle);
        float const y = boss->GetPositionY() + distance * std::sin(angle);
        float z = bot->GetPositionZ();
        bot->UpdateAllowedPositionZ(x, y, z);
        if (bot->IsWithinLOS(x, y, z + bot->GetCollisionHeight()))
        {
            place = WorldPosition(bot->GetMapId(), x, y, z);
        }

        break;
    }

    uint32 const spellId = AI_VALUE2(uint32, "spell id", "lightwell");
    bool const isCast = botAI->CastSpell(spellId, place.GetPositionX(), place.GetPositionY(), place.GetPositionZ());
    LOG_DEBUG("playerbots", "[Lightwell] {} (level {}) places it {:.0f} yards away: {}", bot->GetName(),
              bot->GetLevel(), own.GetExactDist2d(&place), isCast);
    return isCast;
}

bool CastHolyNovaAction::isUseful()
{
    constexpr float RANGE = 10.0f;
    constexpr uint32 MIN_ENEMIES = 3;
    return HasEnoughAoeTargets(botAI, bot->GetPosition(), RANGE, MIN_ENEMIES);
}

bool CastFadeAction::isUseful()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return bot->GetGroup() && !(target && target->IsPlayer());  // players have no threat
}

bool CastRemoveShadowformAction::isUseful()
{
    return botAI->HasAura("shadowform", AI_VALUE(Unit*, "self target"));
}

Unit* CastPowerWordShieldOnNotFullAction::GetTarget()
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        return nullptr;
    }

    MinValueCalculator calc(100);
    for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
    {
        Player* player = gref->GetSource();
        if (!botAI->IsSafe(player) || player->isDead() || player->IsFullHealth())
        {
            continue;
        }

        if (player->GetDistance2d(bot) > sPlayerbotAIConfig.SpellDistance)
        {
            continue;
        }

        if (botAI->HasAnyAuraOf(player, "weakened soul", "power word: shield", nullptr))
        {
            continue;
        }

        calc.probe(player->GetHealthPct(), player);
    }

    return static_cast<Unit*>(calc.param);
}

bool CastPowerWordShieldOnNotFullAction::isUseful()
{
    return GetTarget();
}
