/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PartyMemberToHeal.h"
#include "BattlegroundEY.h"
#include "BattlegroundWS.h"
#include "Playerbots.h"
#include "ServerFacade.h"
#include <algorithm>

namespace
{
/// Does something on this unit stop all heals?
bool CannotBeHealed(Unit* unit)
{
    return unit && unit->GetMaxNegativeAuraModifier(SPELL_AURA_MOD_HEALING_PCT) <= -100;
}
}  // namespace

/// The members of the group whom the order "focus heal" names. The strategy is saved at the logout, but not the names,
/// and a member can leave. When nobody is left the healer heals everybody again, and not nobody.
static std::list<ObjectGuid> GetFocusTargets(PlayerbotAI* botAI, Group const* group)
{
    std::list<ObjectGuid> targets;
    if (botAI->HasStrategy("focus heal targets", BOT_STATE_COMBAT))
    {
        targets = botAI->GetAiObjectContext()->GetValue<std::list<ObjectGuid>>("focus heal targets")->Get();
        targets.remove_if([group](ObjectGuid const& target) { return !group->IsMember(target); });
    }

    return targets;
}

/// Is this spell a heal?
class IsTargetOfHealingSpell : public SpellEntryPredicate
{
public:
    /// Yes when it heals.
    bool Check(SpellInfo const* spellInfo) override
    {
        for (uint8 i = 0; i < 3; ++i)
        {
            if (spellInfo->Effects[i].Effect == SPELL_EFFECT_HEAL ||
                spellInfo->Effects[i].Effect == SPELL_EFFECT_HEAL_MAX_HEALTH ||
                spellInfo->Effects[i].Effect == SPELL_EFFECT_HEAL_MECHANICAL)
            {
                return true;
            }
        }

        return false;
    }
};

Unit* PartyMemberToHeal::Calculate()
{
    IsTargetOfHealingSpell predicate;

    Group* group = bot->GetGroup();
    Battleground* bg = bot->GetBattleground();
    bool isWarsong = bg && bg->GetBgTypeID(true) == BATTLEGROUND_WS;
    ObjectGuid carrierGuid;
    if (isWarsong && bg->GetStatus() == STATUS_IN_PROGRESS && PlayerbotAI::IsHeal(bot))
    {
        carrierGuid = static_cast<BattlegroundWS*>(bg)->GetFlagPickerGUID(bg->GetOtherTeamId(bot->GetTeamId()));
    }
    if (!group)
    {
        return bot;
    }

    bool isRaid = group->isRaidGroup();
    MinValueCalculator calc(100);
    // When there is no qualified target to heal, then heal the unhealable target anyway. This allows application of
    // shields. To prevent actual heals on the target, use a multiplier in the raid strategy.
    MinValueCalculator lastResort(100);
    // From cmangos: two healers heal two members. Not in raids: their scripts tell who heals whom.
    uint32 const place = bot->GetMap()->IsRaid() ? 0 : GetPlaceAmongHealers();
    std::vector<std::pair<float, Unit*>> wounded;
    auto const probe = [&](float probeValue, Unit* unit)
    {
        if (place && unit->IsInMap(bot) && unit->GetHealthPct() < sPlayerbotAIConfig.AlmostFullHealth)
        {
            wounded.emplace_back(probeValue, unit);
        }

        if (probeValue >= calc.minValue || !unit->IsInMap(bot))
        {
            return;
        }

        bool const isLastResort = IsLastResort(unit);
        if (isLastResort && (calc.param || probeValue >= lastResort.minValue))
        {
            return;
        }

        if (Check(unit))
        {
            (isLastResort ? lastResort : calc).probe(probeValue, unit);
        }
    };

    if (std::list<ObjectGuid> const focusHealTargets = GetFocusTargets(botAI, group); !focusHealTargets.empty())
    {
        for (ObjectGuid const& focusHealTarget : focusHealTargets)
        {
            Player* player = ObjectAccessor::FindPlayer(focusHealTarget);
            // cmangos: not one on another map, whose thread changes it meanwhile.
            if (!botAI->IsSafe(player) || !player->IsInWorld() || !player->IsAlive() || !player->IsInSameRaidWith(bot))
            {
                continue;
            }

            float health = player->GetHealthPct();
            if (isRaid || health < sPlayerbotAIConfig.MediumHealth || !IsTargetOfSpellCast(player, predicate))
            {
                float probeValue = 100.0f;
                if (player->GetDistance2d(bot) > sPlayerbotAIConfig.HealDistance)
                {
                    probeValue = health + 30.0f;
                }
                else
                {
                    probeValue = health + player->GetDistance2d(bot) / 10.0f;
                }

                probe(probeValue, player);
            }
        }

        return static_cast<Unit*>(calc.param ? calc.param : lastResort.param);
    }

    for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
    {
        Player* player = gref->GetSource();
        if (!botAI->IsSafe(player) || player->IsGameMaster())
        {
            continue;
        }

        // The core refuses to heal somebody else in a duel (cmangos).
        if (player != bot && player->duel && player->duel->State == DUEL_STATE_IN_PROGRESS)
        {
            continue;
        }

        if (player->IsAlive() && !player->HasSpiritOfRedemptionAura())
        {
            float health = player->GetHealthPct();
            if (isRaid || health < sPlayerbotAIConfig.MediumHealth || !IsTargetOfSpellCast(player, predicate))
            {
                float probeValue = 100.0f;
                if (player->GetDistance2d(bot) > sPlayerbotAIConfig.HealDistance)
                {
                    probeValue = health + 30.0f;
                }
                else
                {
                    probeValue = health + player->GetDistance2d(bot) / 10.0f;
                }
                constexpr float carrierPriority = 15.0f;
                if (!carrierGuid.IsEmpty() && player->GetGUID() == carrierGuid &&
                    player->GetHealthPct() < sPlayerbotAIConfig.MediumHealth &&
                    player->GetDistance2d(bot) <= sPlayerbotAIConfig.HealDistance && player->IsInWorld() &&
                    player->GetMap() == bot->GetMap())
                {
                    probeValue -= carrierPriority;
                }
                probe(probeValue, player);
            }
        }

        Pet* pet = player->GetPet();
        if (pet && pet->IsAlive())
        {
            float health = ((Unit*)pet)->GetHealthPct();
            float probeValue = 100.0f;
            if (isRaid || health < sPlayerbotAIConfig.MediumHealth)
            {
                probeValue = health + 30.0f;
            }
            probe(probeValue, pet);
        }
    }

    if (Unit* next = wounded.size() > 1 ? FindWounded(wounded, place) : nullptr)
    {
        return next;
    }

    return static_cast<Unit*>(calc.param ? calc.param : lastResort.param);
}

// How many healers near the bot take a wounded member before it does. Those with little mana do not count, and players
// neither: nobody knows whom they heal next.
uint32 PartyMemberToHeal::GetPlaceAmongHealers() const
{
    if (!PlayerbotAI::IsHeal(bot))
    {
        return 0;
    }

    uint32 place = 0;
    for (GroupReference* ref = bot->GetGroup()->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (member && member != bot && member->GetGUID() < bot->GetGUID() && GET_PLAYERBOT_AI(member) &&
            !IsSelfBot(member) && botAI->IsSafe(member) && member->IsAlive() && PlayerbotAI::IsHeal(member) &&
            member->GetPowerPct(POWER_MANA) > sPlayerbotAIConfig.LowMana &&
            bot->IsWithinDistInMap(member, sPlayerbotAIConfig.HealDistance))
        {
            ++place;
        }
    }

    return place;
}

// The one at this place in the list, the worst one first. With fewer of them than healers the last ones help the first.
Unit* PartyMemberToHeal::FindWounded(std::vector<std::pair<float, Unit*>>& wounded, uint32 place)
{
    std::ranges::sort(wounded, {}, &std::pair<float, Unit*>::first);
    std::vector<Unit*> found;
    for (auto const& [value, unit] : wounded)
    {
        if (IsLastResort(unit) || !Check(unit))
        {
            continue;
        }

        found.push_back(unit);
        if (found.size() <= place)
        {
            continue;
        }

        // Not when the first one is nearly dead and this one can wait.
        bool const isUrgent = found.front()->GetHealthPct() < sPlayerbotAIConfig.CriticalHealth &&
                              unit->GetHealthPct() > sPlayerbotAIConfig.MediumHealth;
        return isUrgent ? found.front() : unit;
    }

    return found.empty() ? nullptr : found[place % found.size()];
}

bool PartyMemberToHeal::IsLastResort(Unit* unit)
{
    return CannotBeHealed(unit);
}

bool PartyMemberToHeal::Check(Unit* player)
{
    return player->GetMapId() == bot->GetMapId() && !player->IsCharmed() &&
           bot->GetDistance2d(player) < GetSearchDistance() && bot->IsWithinLOSInMap(player);
}

// From cmangos: far, because a healer walks up to the range of its heal. The scripts of raids count on the old
// distance.
float PartyMemberToHeal::GetSearchDistance() const
{
    if (bot->GetMap()->IsRaid())
    {
        return sPlayerbotAIConfig.HealDistance * 2.0f;
    }

    return bot->InBattleground() ? sPlayerbotAIConfig.HealSearchDistance * 0.5f : sPlayerbotAIConfig.HealSearchDistance;
}

// No bot walks to somebody only for a shield.
float PartyMemberToShield::GetSearchDistance() const
{
    return sPlayerbotAIConfig.HealDistance * 2.0f;
}

bool PartyMemberToShield::Check(Unit* player)
{
    return PartyMemberToHeal::Check(player) &&
           !botAI->HasAnyAuraOf(player, "weakened soul", "power word: shield", nullptr);
}

bool PartyMemberToShield::IsLastResort(Unit* /*unit*/)
{
    return false;
}

Unit* HealerLowMana::Calculate()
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
        if (!botAI->IsSafe(player) || player == bot)
        {
            continue;
        }
        if (player->IsGameMaster() || !player->IsAlive())
        {
            continue;
        }
        if (!PlayerbotAI::IsHeal(player))
        {
            continue;
        }

        float mana = player->GetPowerPct(POWER_MANA);
        if (mana < calc.minValue)
        {
            calc.probe(mana, player);
        }
    }

    return (Unit*)calc.param;
}

Unit* PartyMemberToProtect::Calculate()
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        return nullptr;
    }

    constexpr float protectHealthPct = 30.0f;
    constexpr float protectTankHealthPct = 25.0f;  // cmangos
    MinValueCalculator calc(protectHealthPct);

    for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
    {
        Player* player = gref->GetSource();
        if (!botAI->IsSafe(player) || player == bot)
        {
            continue;
        }
        if (player->IsGameMaster() || !player->IsAlive())
        {
            continue;
        }
        if (player->HasAura(BG_WS_SPELL_WARSONG_FLAG) || player->HasAura(BG_WS_SPELL_SILVERWING_FLAG) ||
            player->HasAura(BG_EY_NETHERSTORM_FLAG_SPELL))
        {
            continue;
        }

        float health = player->GetHealthPct();
        if (health < calc.minValue && player->IsInMap(bot) && !player->getAttackers().empty() &&
            (!PlayerbotAI::IsTank(player) || (withTank && health <= protectTankHealthPct)) && Check(player))
        {
            calc.probe(health, player);
        }
    }

    return static_cast<Unit*>(calc.param);
}
