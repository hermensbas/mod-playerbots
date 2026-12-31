/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "Formations.h"
#include "Arrow.h"
#include "BotMovementFlags.h"
#include "Event.h"
#include "Map.h"
#include "PlayerbotRepository.h"
#include "Playerbots.h"
#include "ServerFacade.h"

WorldLocation Formation::NullLocation = WorldLocation();

/// Are these two places the same?
bool IsSameLocation(WorldLocation const& a, WorldLocation const& b)
{
    return a.GetPositionX() == b.GetPositionX() && a.GetPositionY() == b.GetPositionY() &&
           a.GetPositionZ() == b.GetPositionZ() && a.GetMapId() == b.GetMapId();
}

bool Formation::IsNullLocation(WorldLocation const& loc)
{
    return IsSameLocation(loc, Formation::NullLocation);
}

float Formation::GetMaxDistance()
{
    return botAI->GetRange("follow");
}

/// First the maps: when they are the same, no other thread moves `a` or takes it out of the world meanwhile. Not
/// GetMap, that stops the server for a player who is between two maps.
bool ValidateTargetContext(Unit* a, Unit* b, Map*& outMap)
{
    if (!a || !b || a == b)
    {
        return false;
    }

    Map* map = b->FindMap();
    if (!map || a->FindMap() != map)
    {
        return false;
    }

    if (!a->IsInWorld() || !b->IsInWorld() || a->IsDuringRemoveFromWorld() || b->IsDuringRemoveFromWorld() ||
        !a->IsPositionValid())
    {
        return false;
    }

    outMap = map;

    return true;
}

/// Are both in the world and on the same map?
bool ValidateTargetContext(Unit* a, Unit* b)
{
    Map* unused = nullptr;
    return ValidateTargetContext(a, b, unused);
}

namespace
{
/// As in cmangos: a bot that cannot fly has its place on the ground, below somebody who flies. In the air it finds no
/// path, and the core moves it there in a straight line. Without any ground there is no place for it.
WorldLocation GetPlace(Player const* bot, Unit const* target, float x, float y, float z)
{
    if (BotMovementFlags::StaysBelow(bot, target) && !BotMovementFlags::PutBelow(bot, x, y, z))
    {
        return Formation::NullLocation;
    }

    return WorldLocation(target->GetMapId(), x, y, z);
}
}  // namespace

WorldLocation MoveAheadFormation::GetLocation()
{
    Player* master = botAI->GetFollowTarget();
    if (!ValidateTargetContext(master, bot))
    {
        return Formation::NullLocation;
    }

    WorldLocation loc = GetLocationInternal();
    if (Formation::IsNullLocation(loc))
    {
        return loc;
    }

    float x = loc.GetPositionX();
    float y = loc.GetPositionY();
    float z = loc.GetPositionZ();

    // if (master->isMoving())
    // {
    //     float ori = master->GetOrientation();
    //     float x1 = x + sPlayerbotAIConfig.TooCloseDistance * cos(ori);
    //     float y1 = y + sPlayerbotAIConfig.TooCloseDistance * sin(ori);
    //     float ground = map->GetHeight(x1, y1, z);
    //     if (ground > INVALID_HEIGHT)
    //     {
    //         x = x1;
    //         y = y1;
    //     }
    // }

    // float ground = map->GetHeight(x, y, z);
    // if (ground <= INVALID_HEIGHT)
    //     return Formation::NullLocation;

    return GetPlace(bot, master, x, y, z);
}

/// Each bot walks directly behind the leader.
class MeleeFormation : public FollowFormation
{
public:
    /// The formation "melee" of a bot.
    MeleeFormation(PlayerbotAI* botAI) : FollowFormation(botAI, "melee") {}

    /// Its target is the value "group leader".
    std::string const GetTargetName() override { return "group leader"; }
};

/// Each bot walks behind the member before it, in a queue.
class QueueFormation : public FollowFormation
{
public:
    /// The formation "queue" of a bot.
    QueueFormation(PlayerbotAI* botAI) : FollowFormation(botAI, "queue") {}

    /// Its target is the value "line target".
    std::string const GetTargetName() override { return "line target"; }
};

/// The bots walk around the leader, each at its own angle.
class NearFormation : public MoveAheadFormation
{
public:
    /// The formation "near" of a bot.
    NearFormation(PlayerbotAI* botAI) : MoveAheadFormation(botAI, "near") {}

    /// The place of the bot next to the leader.
    WorldLocation GetLocationInternal() override
    {
        Player* master = botAI->GetFollowTarget();
        Map* map = nullptr;
        if (!ValidateTargetContext(master, bot, map))
        {
            return Formation::NullLocation;
        }

        float range = botAI->GetRange("follow");
        float angle = GetFollowAngle();
        float x = master->GetPositionX() + cos(angle) * range;
        float y = master->GetPositionY() + sin(angle) * range;
        float z = master->GetPositionZ() + master->GetHoverHeight();
        if (!map->CheckCollisionAndGetValidCoords(master, master->GetPositionX(), master->GetPositionY(),
                                                  master->GetPositionZ(), x, y, z))
        {
            x = master->GetPositionX() + cos(angle) * range;
            y = master->GetPositionY() + sin(angle) * range;
            z = master->GetPositionZ() + master->GetHoverHeight();
            master->UpdateAllowedPositionZ(x, y, z);
        }
        return WorldLocation(master->GetMapId(), x, y, z);
    }

    /// How far it may be from its place.
    float GetMaxDistance() override { return botAI->GetRange("follow"); }
};

/// The bots walk near the leader, and change their place now and then.
class ChaosFormation : public MoveAheadFormation
{
public:
    /// The formation "chaos" of a bot.
    ChaosFormation(PlayerbotAI* botAI) : MoveAheadFormation(botAI, "chaos"), lastChangeTime(0) {}

    /// A place that changes from time to time.
    WorldLocation GetLocationInternal() override
    {
        Player* master = botAI->GetFollowTarget();
        Map* map = nullptr;
        if (!ValidateTargetContext(master, bot, map))
        {
            return Formation::NullLocation;
        }

        float range = botAI->GetRange("follow");
        float angle = GetFollowAngle();

        time_t now = time(nullptr);
        if (!lastChangeTime || now - lastChangeTime >= 3)
        {
            lastChangeTime = now;

            dx = (urand(0, 10) / 10.0f - 0.5f) * sPlayerbotAIConfig.TooCloseDistance;
            dy = (urand(0, 10) / 10.0f - 0.5f) * sPlayerbotAIConfig.TooCloseDistance;
            dr = std::sqrt(dx * dx + dy * dy);
        }

        float x = master->GetPositionX() + std::cos(angle) * range + dx;
        float y = master->GetPositionY() + std::sin(angle) * range + dy;
        float z = master->GetPositionZ() + master->GetHoverHeight();

        if (!map->CheckCollisionAndGetValidCoords(master, master->GetPositionX(), master->GetPositionY(),
                                                  master->GetPositionZ(), x, y, z))
        {
            // Recompute a clean fallback and clamp Z
            x = master->GetPositionX() + std::cos(angle) * range + dx;
            y = master->GetPositionY() + std::sin(angle) * range + dy;
            z = master->GetPositionZ() + master->GetHoverHeight();

            master->UpdateAllowedPositionZ(x, y, z);
        }

        return WorldLocation(master->GetMapId(), x, y, z);
    }

    /// How far it may be from its place.
    float GetMaxDistance() override { return botAI->GetRange("follow") + dr; }

private:
    time_t lastChangeTime;
    float dx = 0.f;
    float dy = 0.f;
    float dr = 0.f;
};

/// The bots stand in a circle around the enemy, or around the leader.
class CircleFormation : public MoveFormation
{
public:
    /// The formation "circle" of a bot.
    CircleFormation(PlayerbotAI* botAI) : MoveFormation(botAI, "circle") {}

    /// The place of the bot on the circle.
    WorldLocation GetLocation() override
    {
        Unit* target = AI_VALUE(Unit*, "current target");
        Player* master = botAI->GetFollowTarget();

        // Fix: if no target OR target is the bot, fall back to master
        if (!target || target == bot)
        {
            target = master;
        }

        Map* map = nullptr;
        if (!ValidateTargetContext(target, bot, map))
        {
            return Formation::NullLocation;
        }

        float range = std::max(2.0f, botAI->GetRange("follow"));
        switch (bot->getClass())
        {
            case CLASS_HUNTER:
            case CLASS_MAGE:
            case CLASS_PRIEST:
            case CLASS_WARLOCK:
                range = botAI->GetRange("flee");
                break;
            case CLASS_DRUID:
                if (!PlayerbotAI::IsTank(bot))
                {
                    range = botAI->GetRange("flee");
                }
                break;
            case CLASS_SHAMAN:
                if (PlayerbotAI::IsHeal(bot))
                {
                    range = botAI->GetRange("flee");
                }
                break;
        }

        float angle = GetFollowAngle();
        float x = target->GetPositionX() + cos(angle) * range;
        float y = target->GetPositionY() + sin(angle) * range;
        float z = target->GetPositionZ();

        if (!map->CheckCollisionAndGetValidCoords(target, target->GetPositionX(), target->GetPositionY(),
                                                  target->GetPositionZ(), x, y, z))
        {
            x = target->GetPositionX() + cos(angle) * range;
            y = target->GetPositionY() + sin(angle) * range;
            z = target->GetPositionZ();
            target->UpdateAllowedPositionZ(x, y, z);
        }

        return GetPlace(bot, target, x, y, z);
    }
};

/// The bots walk beside each other in one line.
class LineFormation : public MoveAheadFormation
{
public:
    /// The formation "line" of a bot.
    LineFormation(PlayerbotAI* botAI) : MoveAheadFormation(botAI, "line") {}

    /// The place of the bot in the line.
    WorldLocation GetLocationInternal() override
    {
        Group* group = bot->GetGroup();
        if (!group)
        {
            return Formation::NullLocation;
        }

        float range = std::max(2.0f, botAI->GetRange("follow"));

        Player* master = botAI->GetFollowTarget();
        if (!master)
        {
            return Formation::NullLocation;
        }

        float x = master->GetPositionX();
        float y = master->GetPositionY();
        float z = master->GetPositionZ();
        float orientation = master->GetOrientation();

        std::vector<Player*> players;
        players.reserve(group->GetMembersCount());

        for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
        {
            Player* member = gref->GetSource();
            if (!botAI->IsSafe(member) || member == master)
            {
                continue;
            }

            players.push_back(member);
        }

        players.insert(players.begin() + players.size() / 2, master);
        return MoveLine(players, 0.0f, x, y, z, orientation, range);
    }
};

/// The tanks walk in front, the others behind them.
class ShieldFormation : public MoveFormation
{
public:
    /// The formation "shield" of a bot.
    ShieldFormation(PlayerbotAI* botAI) : MoveFormation(botAI, "shield") {}

    /// The place of the bot in its row.
    WorldLocation GetLocation() override
    {
        Group* group = bot->GetGroup();
        if (!group)
        {
            return Formation::NullLocation;
        }

        float range = botAI->GetRange("follow");

        Player* master = botAI->GetFollowTarget();
        if (!ValidateTargetContext(master, bot))
        {
            return Formation::NullLocation;
        }

        float x = master->GetPositionX();
        float y = master->GetPositionY();
        float z = master->GetPositionZ();
        float orientation = master->GetOrientation();

        std::vector<Player*> tanks;
        std::vector<Player*> dps;

        for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
        {
            Player* member = gref->GetSource();
            if (!botAI->IsSafe(member) || member == master)
            {
                continue;
            }

            if (PlayerbotAI::IsTank(member))
            {
                tanks.push_back(member);
            }
            else
            {
                dps.push_back(member);
            }
        }

        if (PlayerbotAI::IsTank(master))
        {
            tanks.insert(tanks.begin() + (tanks.size() + 1) / 2, master);
        }
        else
        {
            dps.insert(dps.begin() + (dps.size() + 1) / 2, master);
        }

        if (PlayerbotAI::IsTank(bot) && PlayerbotAI::IsTank(master))
        {
            return MoveLine(tanks, 0.0f, x, y, z, orientation, range);
        }

        if (!PlayerbotAI::IsTank(bot) && !PlayerbotAI::IsTank(master))
        {
            return MoveLine(dps, 0.0f, x, y, z, orientation, range);
        }

        if (PlayerbotAI::IsTank(bot) && !PlayerbotAI::IsTank(master))
        {
            float diff = (tanks.size() % 2 == 0) ? -sPlayerbotAIConfig.TooCloseDistance / 2.0f : 0.0f;
            return MoveLine(tanks, diff, x + cos(orientation) * range, y + sin(orientation) * range, z, orientation,
                            range);
        }

        if (!PlayerbotAI::IsTank(bot) && PlayerbotAI::IsTank(master))
        {
            float diff = (dps.size() % 2 == 0) ? -sPlayerbotAIConfig.TooCloseDistance / 2.0f : 0.0f;
            return MoveLine(dps, diff, x - cos(orientation) * range, y - sin(orientation) * range, z, orientation,
                            range);
        }

        return Formation::NullLocation;
    }
};

/// The bots fall back step by step, until they walk right behind the leader.
class FarFormation : public FollowFormation
{
public:
    /// The formation "far" of a bot.
    FarFormation(PlayerbotAI* botAI) : FollowFormation(botAI, "far") {}

    /// The nearest place behind the leader on the way of the bot.
    WorldLocation GetLocation() override
    {
        Player* master = botAI->GetFollowTarget();
        Map* map = nullptr;
        if (!ValidateTargetContext(master, bot, map))
        {
            return Formation::NullLocation;
        }

        // cmangos: as near as in the other formations. The bot falls back step by step, until it walks right behind the
        // player.
        constexpr float MIN_STEP = 0.01f;
        float const range = std::max(botAI->GetRange("follow"), CONTACT_DISTANCE) + master->GetCombatReach();
        float const current = Position::NormalizeOrientation(master->GetAngle(bot) - master->GetOrientation());
        float const step = (static_cast<float>(M_PI) - current) * 0.5f;
        float const angle = master->GetOrientation() + current + (std::fabs(step) < MIN_STEP ? 0.0f : step);

        float x = master->GetPositionX() + std::cos(angle) * range;
        float y = master->GetPositionY() + std::sin(angle) * range;
        float z = master->GetPositionZ();
        if (!map->CheckCollisionAndGetValidCoords(master, master->GetPositionX(), master->GetPositionY(),
                                                  master->GetPositionZ(), x, y, z))
        {
            x = master->GetPositionX() + std::cos(angle) * range;
            y = master->GetPositionY() + std::sin(angle) * range;
            z = master->GetPositionZ() + master->GetHoverHeight();
            master->UpdateAllowedPositionZ(x, y, z);
        }

        return GetPlace(bot, master, x, y, z);
    }
};

/// From cmangos: the bot keeps the place that it has now, seen from the player.
class CustomFormation : public MoveAheadFormation
{
public:
    /// `stored`: "custom", the distance and the angle. Without numbers it takes the place of now.
    CustomFormation(PlayerbotAI* botAI, std::string const& stored) : MoveAheadFormation(botAI, "custom")
    {
        std::istringstream values(stored);
        std::string word;
        if (values >> word >> range >> angle)
        {
            range = std::clamp(range, 0.0f, sPlayerbotAIConfig.SightDistance);
            return;
        }

        Player* master = botAI->GetFollowTarget();
        bool const isNear =
            master && botAI->IsSafe(master) && bot->GetExactDist2d(master) <= sPlayerbotAIConfig.ReactDistance;
        range = isNear ? bot->GetExactDist2d(master) : botAI->GetRange("follow");
        angle = isNear ? Position::NormalizeOrientation(master->GetAngle(bot) - master->GetOrientation())
                       : static_cast<float>(M_PI);
    }

    /// "custom", the distance and the angle.
    std::string const Save() override { return Acore::StringFormat("custom {:.1f} {:.2f}", range, angle); }

    /// The place of the bot, seen from the player.
    WorldLocation GetLocationInternal() override
    {
        Player* master = botAI->GetFollowTarget();
        Map* map = nullptr;
        if (!ValidateTargetContext(master, bot, map))
        {
            return Formation::NullLocation;
        }

        float x = master->GetPositionX() + std::cos(master->GetOrientation() + angle) * range;
        float y = master->GetPositionY() + std::sin(master->GetOrientation() + angle) * range;
        float z = master->GetPositionZ();
        master->UpdateAllowedPositionZ(x, y, z);
        return GetPlace(bot, master, x, y, z);
    }

private:
    float range{0.0f};
    float angle{0.0f};
};

float Formation::GetFollowAngle()
{
    Player* master = botAI->GetFollowTarget();
    Group* group = bot->GetGroup();

    // If there's no master and no group
    if (!master && !group)
    {
        return 0.0f;
    }

    uint32 index = 1;
    uint32 total = 1;

    std::vector<Player*> roster;

    if (group)
    {
        bool left = true;  // Used for alternating tanks' positions

        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
        {
            Player* member = ref->GetSource();

            // Skip invalid, dead, or out-of-map members
            if (!botAI->IsSafe(member) || !member->IsAlive())
            {
                continue;
            }

            // Skip the master
            if (member == master)
            {
                continue;
            }

            // Put DPS in the middle
            if (!PlayerbotAI::IsTank(member) && !PlayerbotAI::IsHeal(member))
            {
                roster.insert(roster.begin() + roster.size() / 2, member);
            }

            // Put Healers in the middle
            else if (PlayerbotAI::IsHeal(member))
            {
                roster.insert(roster.begin() + roster.size() / 2, member);
            }

            // Handle tanks (alternate between front and back)
            else if (PlayerbotAI::IsTank(member))
            {
                if (left)
                {
                    roster.push_back(member);  // Place tank at the back
                }
                else
                {
                    roster.insert(roster.begin(), member);  // Place tank at the front
                }

                left = !left;  // Alternate for the next tank
            }

            total++;
        }
    }
    else if (master)
    {
        // If the bot is following a master, look up the bot's position in the master's list
        PlayerbotMgr* masterBotMgr = GET_PLAYERBOT_MGR(master);
        if (masterBotMgr && !GET_PLAYERBOT_AI(master))
        {
            for (auto it = masterBotMgr->GetPlayerBotsBegin(); it != masterBotMgr->GetPlayerBotsEnd(); ++it)
            {
                if (it->second == bot)
                {
                    index = total;  // Found bot in master's list, set the index
                    break;
                }
                ++total;
            }
        }
    }

    // Find the bot's position in the roster
    auto it = std::find(roster.begin(), roster.end(), bot);
    if (it != roster.end())
    {
        index = std::distance(roster.begin(), it) + 1;  // Find bot's index in the roster
    }

    // Return
    float start = (master ? master->GetOrientation() : 0.0f);
    return start + (0.125f + 1.75f * index / total + (total == 2 ? 0.125f : 0.0f)) * M_PI;
}

FormationValue::FormationValue(PlayerbotAI* botAI) : ManualSetValue<Formation*>(botAI, nullptr, "formation")
{
    Load("default");
}

FormationValue::~FormationValue()
{
    if (value)
    {
        delete value;
        value = nullptr;
    }
}

void FormationValue::Reset()
{
    Load("default");
}

std::string const FormationValue::Save()
{
    return value ? value->Save() : "?";
}

bool FormationValue::Load(std::string const formation)
{
    if (formation == "melee")
    {
        if (value)
        {
            delete value;
        }

        value = new MeleeFormation(botAI);
    }
    else if (formation == "queue")
    {
        if (value)
        {
            delete value;
        }

        value = new QueueFormation(botAI);
    }
    else if (formation == "default" || formation == "reset")
    {
        std::string const& wanted = sPlayerbotAIConfig.DefaultFormation;
        bool const isName = wanted != "default" && wanted != "reset" && !wanted.starts_with("custom");
        return (isName && Load(wanted)) || Load("chaos");
    }
    else if (formation == "custom" || formation.starts_with("custom "))
    {
        if (value)
        {
            delete value;
        }

        value = new CustomFormation(botAI, formation);
    }
    else if (formation == "chaos")
    {
        if (value)
        {
            delete value;
        }

        value = new ChaosFormation(botAI);
    }
    else if (formation == "circle")
    {
        if (value)
        {
            delete value;
        }

        value = new CircleFormation(botAI);
    }
    else if (formation == "line")
    {
        if (value)
        {
            delete value;
        }

        value = new LineFormation(botAI);
    }
    else if (formation == "shield")
    {
        if (value)
        {
            delete value;
        }

        value = new ShieldFormation(botAI);
    }
    else if (formation == "arrow")
    {
        if (value)
        {
            delete value;
        }

        value = new ArrowFormation(botAI);
    }
    else if (formation == "near")
    {
        if (value)
        {
            delete value;
        }

        value = new NearFormation(botAI);
    }
    else if (formation == "far")
    {
        if (value)
        {
            delete value;
        }

        value = new FarFormation(botAI);
    }
    else
    {
        return false;
    }

    return true;
}

bool SetFormationAction::Execute(Event event)
{
    std::string const formation = event.getParam();

    FormationValue* value = (FormationValue*)context->GetValue<Formation*>("formation");
    if (formation == "?" || formation.empty())
    {
        std::ostringstream str;
        str << "Formation: |cff00ff00" << value->Save();
        botAI->TellMaster(str);
        return true;
    }

    if (formation == "show")
    {
        WorldLocation loc = value->Get()->GetLocation();
        if (!Formation::IsNullLocation(loc))
        {
            botAI->Ping(loc.GetPositionX(), loc.GetPositionY());
        }

        return true;
    }

    if (!value->Load(formation))
    {
        std::ostringstream str;
        str << "Invalid formation: |cffff0000" << formation;
        botAI->TellMaster(str);
        botAI->TellMaster(
            "Please set to any of:|cffffffff chaos (default), near, queue, circle, line, shield, arrow, melee, far, "
            "custom");
        return false;
    }

    PlayerbotRepository::instance().Save(botAI);

    std::ostringstream str;
    str << "Formation set to: " << formation;
    botAI->TellMaster(str);
    return true;
}

WorldLocation MoveFormation::MoveLine(std::vector<Player*> line, float diff, float cx, float cy, float cz,
                                      float orientation, float range)
{
    if (line.size() < 5)
    {
        return MoveSingleLine(line, diff, cx, cy, cz, orientation, range);
    }

    uint32 lines = ceil((double)line.size() / 5.0);
    for (uint32 i = 0; i < lines; i++)
    {
        float radius = range * i;
        float x = cx + cos(orientation) * radius;
        float y = cy + sin(orientation) * radius;

        std::vector<Player*> singleLine;
        for (uint32 j = 0; j < 5 && !line.empty(); j++)
        {
            singleLine.push_back(line[line.size() - 1]);
            line.pop_back();
        }

        WorldLocation loc = MoveSingleLine(singleLine, diff, x, y, cz, orientation, range);
        if (!Formation::IsNullLocation(loc))
        {
            return loc;
        }
    }

    return Formation::NullLocation;
}

WorldLocation MoveFormation::MoveSingleLine(std::vector<Player*> line, float diff, float cx, float cy, float cz,
                                            float orientation, float range)
{
    float count = line.size();
    float angleLeft = orientation - M_PI / 2.0f;
    float x0 = cx + std::cos(angleLeft) * (range * std::floor(count / 2.0f) + diff);
    float y0 = cy + std::sin(angleLeft) * (range * std::floor(count / 2.0f) + diff);

    uint32 index = 0;
    for (Player* member : line)
    {
        if (member == bot)
        {
            float angleRight = orientation + M_PI / 2.0f;
            float radius = range * index;

            float lx = x0 + std::cos(angleRight) * radius;
            float ly = y0 + std::sin(angleRight) * radius;
            float lz = cz;

            // Without a player on this map the place would be a point of another map.
            Player* master = botAI->GetFollowTarget();
            Map* map = nullptr;
            if (!ValidateTargetContext(master, bot, map))
            {
                return Formation::NullLocation;
            }

            map->CheckCollisionAndGetValidCoords(master, master->GetPositionX(), master->GetPositionY(),
                                                 master->GetPositionZ(), lx, ly, lz);

            return GetPlace(bot, master, lx, ly, lz);
        }

        ++index;
    }

    return Formation::NullLocation;
}
