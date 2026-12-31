/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AOEVALUES_H
#define PLAYERBOTS_AOEVALUES_H

#include "AiObjectContext.h"
#include "GameObject.h"
#include "Object.h"
#include "Position.h"
#include "Value.h"
#include <vector>

class PlayerbotAI;

class AoePositionValue : public CalculatedValue<WorldLocation>
{
public:
    AoePositionValue(PlayerbotAI* botAI) : CalculatedValue<WorldLocation>(botAI, "aoe position") {}

    WorldLocation Calculate() override;
};

class AoeCountValue : public CalculatedValue<uint8>
{
public:
    AoeCountValue(PlayerbotAI* botAI) : CalculatedValue<uint8>(botAI, "aoe count") {}

    uint8 Calculate() override;
};

class HasAreaDebuffValue : public BoolCalculatedValue, public Qualified
{
public:
    HasAreaDebuffValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "has area debuff") {}

    Unit* GetTarget()
    {
        AiObjectContext* ctx = AiObject::context;

        return ctx->GetValue<Unit*>(qualifier)->Get();
    }
    virtual bool Calculate();
};

class AreaDebuffValue : public CalculatedValue<Aura*>
{
public:
    AreaDebuffValue(PlayerbotAI* botAI) : CalculatedValue<Aura*>(botAI, "area debuff", 1) {}

    Aura* Calculate() override;
};

// A place that hurts the bot when it stands nearer to the middle than `range`.
struct Hazard
{
    Position middle;
    float range;
};

// The hostile area spells around the bot. The name is from cmangos. There the scripts of two raids fill the list.
class HazardsValue : public CalculatedValue<std::vector<Hazard>>
{
public:
    HazardsValue(PlayerbotAI* botAI) : CalculatedValue<std::vector<Hazard>>(botAI, "hazards", 1 * IN_MILLISECONDS) {}

    std::vector<Hazard> Calculate() override;
};

// A spell of an enemy that hits everybody around it when its cast ends.
struct RingCast
{
    ObjectGuid caster;
    uint32 spellId{0};
    // It hits the bot when the bot is nearer to the caster than this.
    float range{0.0f};
};

// The one that the bot stands in, or just beside. From cmangos, which has this rule for two bosses (Shade of Aran,
// Baron Geddon). Here for all enemies in a dungeon or raid, for healers and bots that fight from afar. Where we have a
// script, it knows better what to do at a boss: some hide behind a pillar, or go at another moment.
class RingCastValue : public CalculatedValue<RingCast>
{
public:
    RingCastValue(PlayerbotAI* botAI) : CalculatedValue<RingCast>(botAI, "ring cast", 1) {}

    RingCast Calculate() override;
};

#endif
