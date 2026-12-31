/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CombatOrderValue.h"
#include "DpsTargetValue.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "RtiTargetValue.h"
#include "Strategy.h"

/// Finds the enemy where the tank has the most threat, so the bot does not take it over.
class FindMaxThreatGapTargetStrategy : public FindTargetStrategy
{
public:
    /// The strategy of a bot.
    FindMaxThreatGapTargetStrategy(PlayerbotAI* botAI) : FindTargetStrategy(botAI), minThreat(0) {}

    /// Looks at one attacker. An icon for the damage dealers comes first.
    void CheckAttacker(Unit* attacker, ThreatManager* threatMgr) override
    {
        if (!attacker->IsAlive())
        {
            return;
        }

        if (foundHighPriority)
        {
            return;
        }

        if (IsHighPriority(attacker))
        {
            result = attacker;
            foundHighPriority = true;
            return;
        }
        if (!result || CalcThreatGap(attacker, threatMgr) > CalcThreatGap(result, &result->GetThreatMgr()))
        {
            result = attacker;
        }
    }
    /// How much more threat the one has whom this creature attacks.
    float CalcThreatGap(Unit* attacker, ThreatManager* threatMgr)
    {
        Unit* victim = attacker->GetVictim();
        return threatMgr->GetThreat(victim) - threatMgr->GetThreat(attacker);
    }

protected:
    float minThreat;
};

/// Finds the best enemy for a bot that casts spells.
class CasterFindTargetSmartStrategy : public FindTargetStrategy
{
public:
    /// `dps`: the damage of the group in a second.
    CasterFindTargetSmartStrategy(PlayerbotAI* botAI, float dps)
        : FindTargetStrategy(botAI), dps_(dps), targetExpectedLifeTime(1000000)
    {
        result = nullptr;
    }

    /// Looks at one attacker. An icon for the damage dealers comes first, never one for a crowd control.
    void CheckAttacker(Unit* attacker, ThreatManager* /*threatMgr*/) override
    {
        if (botAI->GetBot()->GetGroup())
        {
            ObjectGuid guid = RtiTargetValue::GetCcIcon(botAI);
            if (guid && attacker->GetGUID() == guid)
            {
                return;
            }
        }
        if (!attacker->IsAlive())
        {
            return;
        }

        if (foundHighPriority)
        {
            return;
        }

        if (IsHighPriority(attacker))
        {
            result = attacker;
            foundHighPriority = true;
            return;
        }
        float expectedLifeTime = attacker->GetHealth() / dps_;
        // Unit* victim = attacker->GetVictim();
        if (!result || IsBetter(attacker, result))
        {
            targetExpectedLifeTime = expectedLifeTime;
            result = attacker;
        }
    }
    /// Is the new one a better enemy than the old one?
    bool IsBetter(Unit* new_unit, Unit* old_unit)
    {
        float new_time = new_unit->GetHealth() / dps_;
        float old_time = old_unit->GetHealth() / dps_;
        // [5-30] > (5-0] > (20-inf)
        int new_level = GetIntervalLevel(new_unit);
        int old_level = GetIntervalLevel(old_unit);
        if (new_level != old_level)
        {
            return new_level > old_level;
        }

        int32_t level = new_level;
        if (level % 10 == 2 || level % 10 == 0)
        {
            return new_time < old_time;
        }
        // dont switch targets when all of them with low health
        Unit* currentTarget = botAI->GetAiObjectContext()->GetValue<Unit*>("current target")->Get();
        if (currentTarget == new_unit)
        {
            return true;
        }

        if (currentTarget == old_unit)
        {
            return false;
        }

        return new_time > old_time;
    }
    /// How good an enemy is: near enough, and not dead too soon. More = better.
    int32_t GetIntervalLevel(Unit* unit)
    {
        float time = unit->GetHealth() / dps_;
        float dis = unit->GetDistance(botAI->GetBot());
        float attackRange = PlayerbotAI::IsRanged(botAI->GetBot()) ? sPlayerbotAIConfig.SpellDistance
                                                                   : sPlayerbotAIConfig.MeleeDistance;
        attackRange += 5.0f;
        int level = dis < attackRange ? 10 : 0;
        if (time >= 5 && time <= 30)
        {
            return level + 2;
        }

        if (time > 30)
        {
            return level;
        }

        return level + 1;
    }

protected:
    float dps_;
    float targetExpectedLifeTime;
};

/// Finds the best enemy for a bot without combo points.
class GeneralFindTargetSmartStrategy : public FindTargetStrategy
{
public:
    /// `dps`: the damage of the group in a second.
    GeneralFindTargetSmartStrategy(PlayerbotAI* botAI, float dps)
        : FindTargetStrategy(botAI), dps_(dps), targetExpectedLifeTime(1000000)
    {
    }

    /// Looks at one attacker. An icon for the damage dealers comes first, never one for a crowd control.
    void CheckAttacker(Unit* attacker, ThreatManager*) override
    {
        if (botAI->GetBot()->GetGroup())
        {
            ObjectGuid guid = RtiTargetValue::GetCcIcon(botAI);
            if (guid && attacker->GetGUID() == guid)
            {
                return;
            }
        }
        if (!attacker->IsAlive())
        {
            return;
        }

        if (foundHighPriority)
        {
            return;
        }

        if (IsHighPriority(attacker))
        {
            result = attacker;
            foundHighPriority = true;
            return;
        }
        float expectedLifeTime = attacker->GetHealth() / dps_;
        // Unit* victim = attacker->GetVictim();
        if (!result || IsBetter(attacker, result))
        {
            targetExpectedLifeTime = expectedLifeTime;
            result = attacker;
        }
    }
    /// Is the new one a better enemy than the old one?
    bool IsBetter(Unit* new_unit, Unit* old_unit)
    {
        float new_time = new_unit->GetHealth() / dps_;
        float old_time = old_unit->GetHealth() / dps_;
        int new_level = GetIntervalLevel(new_unit);
        int old_level = GetIntervalLevel(old_unit);
        if (new_level != old_level)
        {
            return new_level > old_level;
        }
        // attack enemy in range and with lowest health
        int level = new_level;
        if (level == 10)
        {
            return new_time < old_time;
        }

        // all targets are far away, choose the closest one
        return botAI->GetBot()->GetDistance(new_unit) < botAI->GetBot()->GetDistance(old_unit);
    }
    /// How good an enemy is: more when it is near enough.
    int32_t GetIntervalLevel(Unit* unit)
    {
        float dis = unit->GetDistance(botAI->GetBot());
        float attackRange = PlayerbotAI::IsRanged(botAI->GetBot()) ? sPlayerbotAIConfig.SpellDistance
                                                                   : sPlayerbotAIConfig.MeleeDistance;
        attackRange += 5.0f;
        int level = dis < attackRange ? 10 : 0;
        return level;
    }

protected:
    float dps_;
    float targetExpectedLifeTime;
};

/// Finds the best enemy for a bot with combo points.
class ComboFindTargetSmartStrategy : public FindTargetStrategy
{
public:
    /// `dps`: the damage of the group in a second.
    ComboFindTargetSmartStrategy(PlayerbotAI* botAI, float dps)
        : FindTargetStrategy(botAI), dps_(dps), targetExpectedLifeTime(1000000)
    {
    }

    /// Looks at one attacker. An icon for the damage dealers comes first, never one for a crowd control.
    void CheckAttacker(Unit* attacker, ThreatManager*) override
    {
        if (botAI->GetBot()->GetGroup())
        {
            ObjectGuid guid = RtiTargetValue::GetCcIcon(botAI);
            if (guid && attacker->GetGUID() == guid)
            {
                return;
            }
        }
        if (!attacker->IsAlive())
        {
            return;
        }

        if (foundHighPriority)
        {
            return;
        }

        if (IsHighPriority(attacker))
        {
            result = attacker;
            foundHighPriority = true;
            return;
        }
        float expectedLifeTime = attacker->GetHealth() / dps_;
        // Unit* victim = attacker->GetVictim();
        if (!result || IsBetter(attacker, result))
        {
            targetExpectedLifeTime = expectedLifeTime;
            result = attacker;
        }
    }
    /// Is the new one a better enemy than the old one? The bot stays with the one on which it has combo points.
    bool IsBetter(Unit* new_unit, Unit* old_unit)
    {
        float new_time = new_unit->GetHealth() / dps_;
        float old_time = old_unit->GetHealth() / dps_;
        // [5-20] > (5-0] > (20-inf)
        int new_level = GetIntervalLevel(new_unit);
        int old_level = GetIntervalLevel(old_unit);
        if (new_level != old_level)
        {
            return new_level > old_level;
        }

        // attack enemy in range and with lowest health
        int level = new_level;
        Player* bot = botAI->GetBot();
        if (level == 10)
        {
            Unit* combo_unit = bot->GetComboTarget();
            if (new_unit == combo_unit)
            {
                return true;
            }

            return new_time < old_time;
        }
        // all targets are far away, choose the closest one
        return bot->GetDistance(new_unit) < bot->GetDistance(old_unit);
    }
    /// How good an enemy is: more when it is near enough.
    int32_t GetIntervalLevel(Unit* unit)
    {
        float dis = unit->GetDistance(botAI->GetBot());
        float attackRange = PlayerbotAI::IsRanged(botAI->GetBot()) ? sPlayerbotAIConfig.SpellDistance
                                                                   : sPlayerbotAIConfig.MeleeDistance;
        attackRange += 5.0f;
        int level = dis < attackRange ? 10 : 0;
        return level;
    }

protected:
    float dps_;
    float targetExpectedLifeTime;
};

Unit* DpsTargetValue::Calculate()
{
    GuidSet const exclusions = GatherStrategyTargetExclusions(botAI, TargetValueExclusionType::DpsTarget);
    if (Unit* ordered = CombatOrderValue::FindTarget(botAI, /*isTank*/ false);
        ordered && !exclusions.contains(ordered->GetGUID()))
    {
        return ordered;
    }

    Unit* rti = RtiTargetValue::Calculate();
    if (rti && exclusions.find(rti->GetGUID()) == exclusions.end())
    {
        return rti;
    }

    float dps = AI_VALUE(float, "estimated group dps");

    if (botAI->GetNearGroupMemberCount() > 3)
    {
        if (PlayerbotAI::IsCaster(bot))
        {
            // Caster find target strategy avoids casting spells on enemies
            // with too low health to ensure the effectiveness of casting
            CasterFindTargetSmartStrategy strategy(botAI, dps);
            return TargetValue::FindTarget(&strategy, exclusions);
        }
        else if (PlayerbotAI::IsCombo(bot))
        {
            ComboFindTargetSmartStrategy strategy(botAI, dps);
            return TargetValue::FindTarget(&strategy, exclusions);
        }
    }
    GeneralFindTargetSmartStrategy strategy(botAI, dps);
    return TargetValue::FindTarget(&strategy, exclusions);
}

/// Finds the enemy with the most health.
class FindMaxHpTargetStrategy : public FindTargetStrategy
{
public:
    /// The strategy of a bot.
    FindMaxHpTargetStrategy(PlayerbotAI* botAI) : FindTargetStrategy(botAI), maxHealth(0) {}

    /// Looks at one attacker. Never one with the icon for a crowd control.
    void CheckAttacker(Unit* attacker, ThreatManager*) override
    {
        if (botAI->GetBot()->GetGroup())
        {
            ObjectGuid guid = RtiTargetValue::GetCcIcon(botAI);
            if (guid && attacker->GetGUID() == guid)
            {
                return;
            }
        }

        if (!result || result->GetHealth() < attacker->GetHealth())
        {
            result = attacker;
        }
    }

protected:
    float maxHealth;
};

Unit* DpsAoeTargetValue::Calculate()
{
    GuidSet const exclusions = GatherStrategyTargetExclusions(botAI, TargetValueExclusionType::DpsTarget);
    Unit* rti = RtiTargetValue::Calculate();
    if (rti && exclusions.find(rti->GetGUID()) == exclusions.end())
    {
        return rti;
    }

    FindMaxHpTargetStrategy strategy(botAI);
    return TargetValue::FindTarget(&strategy, exclusions);
}
