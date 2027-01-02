/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GoAction.h"
#include "DBCStores.h"
#include "Event.h"
#include "Formations.h"
#include "GridDefines.h"
#include "NewRpgHelpers.h"
#include "PathGenerator.h"
#include "Playerbots.h"
#include "PositionValue.h"
#include "ServerFacade.h"
#include "TravelMgr.h"
#include "WhereAction.h"

std::vector<std::string> split(std::string const s, char delim);
char* strstri(char const* haystack, char const* needle);

bool GoAction::GoToPlace(std::string const& how, std::string const& name)
{
    bool const isArea = how != "npc" && how != "mob" && how != "boss";
    std::vector<WorldPosition> places;
    if (isArea)
    {
        for (uint32 const areaId : sTravelMgr.FindAreas(name))
        {
            for (WorldPosition const& place : sTravelMgr.GetCreaturePlaces(areaId))
            {
                places.push_back(place);
            }
        }
    }

    if (places.empty() && how != "zone")
    {
        places = TravelMgr::GetPlacesOf(TravelMgr::FindCreatures(name));
    }

    if (places.empty())
    {
        botAI->TellError("I do not know a place or creature with the name " + name);
        return false;
    }

    WorldPosition here(bot);
    WorldPosition const place =
        *std::ranges::min_element(places, {}, [&here](WorldPosition const& other) { return here.distance(other); });
    // From cmangos: a bot that follows only tells the way.
    if (how == "how" || (how != "travel" && NewRpgHelpers::IsLed(botAI)))
    {
        std::string text = name + " is on another continent";
        if (place.GetMapId() == bot->GetMapId())
        {
            // From cmangos: it points there.
            if (!bot->isMoving() && !bot->IsInCombat() && bot->IsAlive())
            {
                bot->SetFacingTo(bot->GetAngle(&place));
                bot->HandleEmoteCommand(EMOTE_ONESHOT_POINT);
            }

            text = Acore::StringFormat("{} is {:.0f} yards to the {} of me", name, bot->GetExactDist2d(&place),
                                       WhereAction::GetDirection(*bot, place));
        }

        botAI->TellMaster(text + (how == "how" ? "" : ". Say 'go travel " + name + "' and I go there without you"));
        return true;
    }

    botAI->rpgInfo.ChangeToGoInnOrVillage(place);
    NewRpgHelpers::StartOrder(botAI);
    botAI->TellMaster("I go to " + name);
    return true;
}

bool GoAction::Execute(Event event)
{
    Player* master = GetMaster();
    if (!master)
    {
        return false;
    }

    std::string const param = event.getParam();
    if (param == "?")
    {
        float x = bot->GetPositionX();
        float y = bot->GetPositionY();
        Map2ZoneCoordinates(x, y, bot->GetZoneId());

        std::ostringstream out;
        out << "I am at " << x << "," << y;
        botAI->TellMaster(out.str());
        return true;
    }

    if (std::size_t const space = param.find(' '); space != std::string::npos)
    {
        for (char const* how : {"to", "zone", "npc", "mob", "boss", "travel", "how"})
        {
            if (param.substr(0, space) == how)
            {
                return GoToPlace(how, Acore::String::Trim(param.substr(space)));
            }
        }
    }

    GuidVector gos = ChatHelper::parseGameobjects(param);
    if (!gos.empty())
    {
        for (ObjectGuid const guid : gos)
        {
            if (GameObject* go = botAI->GetGameObject(guid))
            {
                if (go->isSpawned())
                {
                    if (ServerFacade::instance().IsDistanceGreaterThan(ServerFacade::instance().GetDistance2d(bot, go),
                                                                       sPlayerbotAIConfig.ReactDistance))
                    {
                        botAI->TellError("It is too far away");
                        return false;
                    }

                    std::ostringstream out;
                    out << "Moving to " << ChatHelper::FormatGameobject(go);
                    botAI->TellMasterNoFacing(out.str());
                    return GoNear(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
                }
            }
        }
        return false;
    }

    GuidVector units;
    GuidVector npcs = AI_VALUE(GuidVector, "nearest npcs");
    units.insert(units.end(), npcs.begin(), npcs.end());
    GuidVector players = AI_VALUE(GuidVector, "nearest friendly players");
    units.insert(units.end(), players.begin(), players.end());
    for (ObjectGuid const guid : units)
    {
        if (Unit* unit = botAI->GetUnit(guid))
        {
            if (strstri(unit->GetName().c_str(), param.c_str()))
            {
                std::ostringstream out;
                out << "Moving to " << unit->GetName();
                botAI->TellMasterNoFacing(out.str());
                return GoNear(unit->GetPositionX(), unit->GetPositionY(), unit->GetPositionZ());
            }
        }
    }

    if (param.find(";") != std::string::npos)
    {
        std::vector<std::string> const coords = split(param, ';');
        if (coords.size() < 2)
        {
            return TellUsage();
        }

        float const x = atof(coords[0].c_str());
        float const y = atof(coords[1].c_str());
        float const z = coords.size() > 2 ? atof(coords[2].c_str()) : bot->GetPositionZ();
        if (!Acore::IsValidMapCoord(x, y, z))
        {
            botAI->TellError("I can't go there");
            return false;
        }

        if (botAI->HasStrategy("debug move", BOT_STATE_NON_COMBAT))
        {
            PathGenerator path(bot);

            path.CalculatePath(x, y, z, false);

            Movement::Vector3 end = path.GetEndPosition();
            Movement::Vector3 aend = path.GetActualEndPosition();

            Movement::PointsArray const& points = path.GetPath();
            PathType type = path.GetPathType();

            std::ostringstream out;

            out << x << ";" << y << ";" << z << " =";

            out << "path is: ";

            out << type;

            out << " of length ";

            out << points.size();

            out << " with offset ";

            out << (end - aend).length();

            for (auto i : points)
            {
                CreateWp(bot, i.x, i.y, i.z, 0.f, 11144);
            }

            botAI->TellMaster(out);
        }

        bool const goes = bot->IsWithinLOS(x, y, z) ? MoveNear(bot->GetMapId(), x, y, z, 0)
                                                    : MoveTo(bot->GetMapId(), x, y, z, false, false);
        if (goes)
        {
            MovePlace(x, y, z);
        }

        return goes;
    }

    if (param.find(",") != std::string::npos)
    {
        std::vector<std::string> const coords = split(param, ',');
        if (coords.size() < 2)
        {
            return TellUsage();
        }

        float x = atof(coords[0].c_str());
        float y = atof(coords[1].c_str());
        Zone2MapCoordinates(x, y, bot->GetZoneId());
        if (!Acore::IsValidMapCoord(x, y))
        {
            botAI->TellError("I can't go there");
            return false;
        }

        Map* map = bot->GetMap();
        float z = bot->GetPositionZ();
        bot->UpdateAllowedPositionZ(x, y, z);

        if (ServerFacade::instance().IsDistanceGreaterThan(ServerFacade::instance().GetDistance2d(bot, x, y),
                                                           sPlayerbotAIConfig.ReactDistance))
        {
            botAI->TellMaster("It is too far away");
            return false;
        }

        if (map->IsInWater(bot->GetPhaseMask(), x, y, z, bot->GetCollisionHeight()))
        {
            botAI->TellError("It is in water");
            return false;
        }

        float ground = map->GetHeight(x, y, z + 0.5f);
        if (ground <= INVALID_HEIGHT)
        {
            botAI->TellError("I can't go there");
            return false;
        }

        float x1 = x, y1 = y;
        Map2ZoneCoordinates(x1, y1, bot->GetZoneId());

        std::ostringstream out;
        out << "Moving to " << x1 << "," << y1;
        botAI->TellMasterNoFacing(out.str());
        return GoNear(x, y, z);
    }

    PositionInfo pos = context->GetValue<PositionMap&>("position")->Get()[param];
    if (pos.isSet())
    {
        if (ServerFacade::instance().IsDistanceGreaterThan(ServerFacade::instance().GetDistance2d(bot, pos.x, pos.y),
                                                           sPlayerbotAIConfig.ReactDistance))
        {
            botAI->TellError("It is too far away");
            return false;
        }

        std::ostringstream out;
        out << "Moving to position " << param;
        botAI->TellMasterNoFacing(out.str());
        return GoNear(pos.x, pos.y, pos.z);
    }

    return TellUsage();
}

void GoAction::MovePlace(float x, float y, float z)
{
    for (char const* order : {"stay", "guard"})
    {
        if (botAI->HasStrategy(order, botAI->GetState()))
        {
            AI_VALUE(PositionMap&, "position")[order].Set(x, y, z, bot->GetMapId());
        }
    }
}

bool GoAction::GoNear(float x, float y, float z)
{
    if (!MoveNear(bot->GetMapId(), x, y, z + 0.5f, botAI->GetRange("follow")))
    {
        return false;
    }

    MovePlace(x, y, z);
    return true;
}

bool GoAction::TellUsage()
{
    botAI->TellMaster(
        "Whisper 'go x,y', 'go [game object]', 'go unit' or 'go position' and I will go there. "
        "For a long way: 'go to <area or creature>', 'go how <name>'");
    return false;
}
