/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GroupRitualActions.h"
#include "Battleground.h"
#include "Event.h"
#include "GameObject.h"
#include "Group.h"
#include "Playerbots.h"
#include "Spell.h"
#include <algorithm>
#include <array>

namespace
{
/// A spell for several players that leaves a table with items.
struct GroupRitual
{
    uint32 SpellId;
    uint32 Table;          // What it leaves for three minutes.
    uint32 RequiredLevel;  // For the item from that table.
    bool IsFood;
};

constexpr std::array<GroupRitual, 4> RITUALS = {{
    {43987, 186812, 65, true},   // Ritual of Refreshment (Rank 1)
    {58659, 193061, 80, true},   // Ritual of Refreshment (Rank 2)
    {29893, 181621, 60, false},  // Ritual of Souls (Rank 1)
    {58887, 193169, 69, false},  // Ritual of Souls (Rank 2)
}};

// Conjured Mana Biscuit, Pie and Strudel
constexpr std::array<uint32, 3> REFRESHMENTS = {34062, 43518, 43523};
// Master, Demonic and Fel Healthstone, each with 0, 1 and 2 points in Improved Healthstone
constexpr std::array<uint32, 9> HEALTHSTONES = {22103, 22104, 22105, 36889, 36890, 36891, 36892, 36893, 36894};

constexpr uint32 HELPERS = 2;
constexpr float HELP_RANGE = 30.0f;
// Not for one or two bots: it takes the time of three of them.
constexpr uint32 MIN_BOTS_IN_NEED = 3;
// A player who does not take it does not want it. The spell itself is ready after 5 minutes.
constexpr uint32 PAUSE = 15 * MINUTE * IN_MILLISECONDS;

/// The ritual of this spell, or nullptr.
GroupRitual const* FindRitual(uint32 spellId)
{
    auto const itr = std::ranges::find(RITUALS, spellId, &GroupRitual::SpellId);
    return itr != RITUALS.end() ? &*itr : nullptr;
}

/// Does this player need what the ritual gives?
bool Lacks(Player* player, GroupRitual const& ritual)
{
    if (player->GetLevel() < ritual.RequiredLevel)
    {
        return false;
    }

    auto const hasItem = [player](uint32 itemId) { return player->HasItemCount(itemId); };
    if (!ritual.IsFood)
    {
        return std::ranges::none_of(HEALTHSTONES, hasItem);
    }

    // With this cheat a bot eats without food.
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(player);
    return (!botAI || !botAI->HasCheat(BotCheatMask::food)) && std::ranges::none_of(REFRESHMENTS, hasItem);
}

/// A bot that a person plays decides for itself.
bool CanHelp(Player* player)
{
    return player->IsAlive() && !player->IsInCombat() && !player->IsMounted() && !player->GetVehicle() &&
           !player->IsNonMeleeSpellCast(false) && GET_PLAYERBOT_AI(player) && !IsSelfBot(player);
}
}  // namespace

bool CastGroupRitualAction::IsWanted(PlayerbotAI* botAI, uint32 spellId)
{
    Player* bot = botAI->GetBot();
    Group* group = bot->GetGroup();
    GroupRitual const* ritual = FindRitual(spellId);
    if (!group || !ritual || bot->IsInCombat() || bot->isMoving() || bot->GetSpellHistory()->HasCooldown(spellId))
    {
        return false;
    }

    if (bot->InBattleground())
    {
        // In the last 30 seconds the bots mount, and that ends the ritual. It takes about 10 seconds.
        constexpr int32 MIN_TIME = BG_START_DELAY_30S + BG_START_DELAY_15S;
        Battleground const* battleground = bot->GetBattleground();
        if (!battleground || battleground->GetStatus() != STATUS_WAIT_JOIN ||
            battleground->GetStartDelayTime() < MIN_TIME)
        {
            return false;
        }
    }
    else if (!bot->GetMap()->IsDungeon())
    {
        return false;
    }

    uint32 helpers = 0;
    uint32 botsInNeed = 0;
    bool isPlayerInNeed = false;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!botAI->IsSafe(member) || !member->IsAlive())
        {
            continue;
        }

        // The others would go on without the bot.
        if (member->IsInCombat() || (group->IsLeader(member->GetGUID()) && member->isMoving()))
        {
            return false;
        }

        if (!bot->IsWithinDistInMap(member, HELP_RANGE))
        {
            continue;
        }

        if (member != bot && CanHelp(member))
        {
            ++helpers;
        }

        if (!Lacks(member, *ritual))
        {
            continue;
        }

        if (IsRealPlayer(member) || IsSelfBot(member))
        {
            isPlayerInNeed = true;
        }
        else
        {
            ++botsInNeed;
        }
    }

    return helpers >= HELPERS && (isPlayerInNeed || botsInNeed >= MIN_BOTS_IN_NEED);
}

bool CastGroupRitualAction::IsIn(Player const* player)
{
    Spell const* channel = player->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    return channel && FindRitual(channel->GetSpellInfo()->Id);
}

bool CastGroupRitualAction::isUseful()
{
    return (!_lastTime || GetMSTimeDiffToNow(_lastTime) > PAUSE) && CastSpellAction::isUseful();
}

bool CastGroupRitualAction::Execute(Event event)
{
    if (!CastSpellAction::Execute(event))
    {
        return false;
    }

    _lastTime = getMSTime();
    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) begins {}", bot->GetName(), bot->GetLevel(), spell);
    return true;
}

bool GroupRitualObjectAction::GoAndClick(GameObject* object)
{
    if (!object)
    {
        return false;
    }

    if (!object->IsWithinDistInMap(bot, object->GetInteractionDistance()))
    {
        return MoveNear(object, INTERACTION_DISTANCE - 1.0f);
    }

    // The bot channels a spell at the portal: not on its way, and not while it eats.
    if (bot->isMoving())
    {
        bot->StopMoving();
    }
    if (!bot->IsStandState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    }

    WorldPacket packet(CMSG_GAMEOBJ_USE, 8);
    packet << object->GetGUID();
    bot->GetSession()->HandleGameObjectUseOpcode(packet);
    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) clicks {}", bot->GetName(), bot->GetLevel(), object->GetName());
    return true;
}

GameObject* JoinGroupRitualAction::FindPortal(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    Group* group = bot->GetGroup();
    if (!group || !CanHelp(bot))
    {
        return nullptr;
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (member == bot || !botAI->IsSafe(member) || !CastGroupRitualAction::IsIn(member) ||
            !bot->IsWithinDistInMap(member, HELP_RANGE))
        {
            continue;
        }

        // The members who help channel the same spell, but the portal belongs to the one who began.
        GameObject* portal =
            member->GetGameObject(member->GetCurrentSpell(CURRENT_CHANNELED_SPELL)->GetSpellInfo()->Id);
        if (!portal || portal->GetGoType() != GAMEOBJECT_TYPE_SUMMONING_RITUAL || !portal->isSpawned())
        {
            continue;
        }

        uint32 const users = portal->GetUniqueUseCount();
        uint32 const wantedUsers = portal->GetGOInfo()->summoningRitual.reqParticipants;
        if (users >= wantedUsers)
        {
            continue;
        }

        uint32 nearerBots = 0;
        for (GroupReference* other = group->GetFirstMember(); other; other = other->next())
        {
            Player* helper = other->GetSource();
            if (helper != bot && botAI->IsSafe(helper) && CanHelp(helper) &&
                helper->GetExactDist(portal) < bot->GetExactDist(portal))
            {
                ++nearerBots;
            }
        }

        if (nearerBots < wantedUsers - users)
        {
            return portal;
        }
    }

    return nullptr;
}

GameObject* UseGroupRitualAction::FindTable(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    Group* group = bot->GetGroup();
    // With full bags it would click again and again.
    if (!group || !CanHelp(bot) || !bot->GetFreeInventorySpace())
    {
        return nullptr;
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!botAI->IsSafe(member) || (!member->IsClass(CLASS_MAGE) && !member->IsClass(CLASS_WARLOCK)))
        {
            continue;
        }

        for (GroupRitual const& ritual : RITUALS)
        {
            // Without the cooldown there was no ritual, so there is nothing to look for.
            if (!member->HasSpell(ritual.SpellId) || !member->GetSpellHistory()->HasCooldown(ritual.SpellId) ||
                !Lacks(bot, ritual))
            {
                continue;
            }

            GameObject* table = bot->FindNearestGameObject(ritual.Table, HELP_RANGE, true);
            if (table && table->GetOwnerGUID() == member->GetGUID())
            {
                return table;
            }
        }
    }

    return nullptr;
}
