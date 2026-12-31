/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SetAvoidAreaAction.h"
#include "BotPathGenerator.h"
#include "Creature.h"
#include "DBCStores.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Playerbots.h"
#include "PositionValue.h"

namespace
{
// Mark again only after the bot moved this far from the last mark position (as cmangos).
constexpr float AVOID_AREA_REMARK_DISTANCE = 20.0f;
}

bool SetAvoidAreaAction::Execute(Event /*event*/)
{
    PositionMap& positions = AI_VALUE(PositionMap&, "position");
    positions["last avoid"].Set(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId());

    GuidVector const targets = AI_VALUE(GuidVector, "possible targets");
    if (targets.empty())
    {
        return false;
    }

    // Both factions share the same navmesh, so only mobs hostile to both are marked.
    FactionTemplateEntry const* humanFaction = sFactionTemplateStore.LookupEntry(1);
    FactionTemplateEntry const* orcFaction = sFactionTemplateStore.LookupEntry(2);
    if (!humanFaction || !orcFaction)
    {
        return false;
    }

    Map* map = bot->GetMap();
    int32 const botLevel = static_cast<int32>(bot->GetLevel());

    for (ObjectGuid const& guid : targets)
    {
        Creature* creature = botAI->GetCreature(guid);
        if (!creature || !creature->IsAlive())
        {
            continue;
        }

        // The marks stay on the navmesh for the whole uptime. Mark only spawned creatures that stay near
        // their spawn, at the spawn position: a summon or a patrol would leave marks where no mob is.
        if (!creature->GetSpawnId() || creature->GetDefaultMovementType() == WAYPOINT_MOTION_TYPE)
        {
            continue;
        }

        CreatureTemplate const* creatureTemplate = creature->GetCreatureTemplate();
        if (!creatureTemplate)
        {
            continue;
        }

        // Ignore NPCs and mobs more than 3 levels below the bot.
        if (creatureTemplate->npcflag)
        {
            continue;
        }

        if (static_cast<int32>(creatureTemplate->maxlevel) < botLevel - 3)
        {
            continue;
        }

        FactionTemplateEntry const* factionEntry = sFactionTemplateStore.LookupEntry(creatureTemplate->faction);
        if (!factionEntry)
        {
            continue;
        }

        if (Unit::GetFactionReactionTo(humanFaction, factionEntry) >= REP_NEUTRAL ||
            Unit::GetFactionReactionTo(orcFaction, factionEntry) >= REP_NEUTRAL)
        {
            continue;
        }

        float const aggroRange = creature->GetAggroRange(bot);
        Position const& home = creature->GetHomePosition();
        BotPathGenerator::MarkNavArea(map, home.GetPositionX(), home.GetPositionY(), home.GetPositionZ(),
                                      NAV_AREA_MOB_PROXIMITY, aggroRange * 2.5f);
        BotPathGenerator::MarkNavArea(map, home.GetPositionX(), home.GetPositionY(), home.GetPositionZ(),
                                      NAV_AREA_MOB_AGGRO, aggroRange);
    }

    return true;
}

bool SetAvoidAreaAction::isUseful()
{
    // Instances share the navmesh of their base map, so they are not marked.
    if (bot->GetMap()->Instanceable())
    {
        return false;
    }

    PositionInfo const& lastAvoid = AI_VALUE(PositionMap&, "position")["last avoid"];
    if (!lastAvoid.valueSet || lastAvoid.mapId != bot->GetMapId())
    {
        return true;
    }

    return bot->GetDistance(lastAvoid.x, lastAvoid.y, lastAvoid.z) > AVOID_AREA_REMARK_DISTANCE;
}
