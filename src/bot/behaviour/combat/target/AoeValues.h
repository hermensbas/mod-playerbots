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

/// The middle of the place where most enemies stand together.
class AoePositionValue : public CalculatedValue<WorldLocation>
{
public:
    /// The value "aoe position" of a bot.
    AoePositionValue(PlayerbotAI* botAI) : CalculatedValue<WorldLocation>(botAI, "aoe position") {}

    /// An empty place when nobody is there.
    WorldLocation Calculate() override;
};

/// How many enemies stand together.
class AoeCountValue : public CalculatedValue<uint8>
{
public:
    /// The value "aoe count" of a bot.
    AoeCountValue(PlayerbotAI* botAI) : CalculatedValue<uint8>(botAI, "aoe count") {}

    /// 0 when nobody is there.
    uint8 Calculate() override;
};

/// Whether the bot stands in a harmful spell on the ground.
class HasAreaDebuffValue : public BoolCalculatedValue, public Qualified
{
public:
    /// The value "has area debuff" of a bot.
    HasAreaDebuffValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "has area debuff") {}

    /// The unit that the parameter names.
    Unit* GetTarget()
    {
        AiObjectContext* ctx = AiObject::context;

        return ctx->GetValue<Unit*>(qualifier)->Get();
    }
    /// Yes when there is one.
    virtual bool Calculate();
};

/// The harmful spell on the ground in which the bot stands.
class AreaDebuffValue : public CalculatedValue<Aura*>
{
public:
    /// The value "area debuff" of a bot.
    AreaDebuffValue(PlayerbotAI* botAI) : CalculatedValue<Aura*>(botAI, "area debuff", 1) {}

    /// nullptr when there is none.
    Aura* Calculate() override;
};

/// A place that hurts the bot when it stands nearer to the middle than `range`.
struct Hazard
{
    Position middle;
    float range;
};

/// The hostile area spells around the bot. The name is from cmangos. There the scripts of two raids fill the list.
class HazardsValue : public CalculatedValue<std::vector<Hazard>>
{
public:
    /// The value "hazards" of a bot, looked up again after 1 second.
    HazardsValue(PlayerbotAI* botAI) : CalculatedValue<std::vector<Hazard>>(botAI, "hazards", 1 * IN_MILLISECONDS) {}

    /// Where each of them is, and how far it reaches.
    std::vector<Hazard> Calculate() override;
};

/// A spell of an enemy that hits everybody around it when its cast ends.
struct RingCast
{
    ObjectGuid caster;
    uint32 spellId{0};
    // It hits the bot when the bot is nearer to the caster than this.
    float range{0.0f};
};

/// The one that the bot stands in, or just beside. From cmangos, which has this rule for two bosses (Shade of Aran,
/// Baron Geddon). Here for all enemies in a dungeon or raid, for healers and bots that fight from afar. Where we have a
/// script, it knows better what to do at a boss: some hide behind a pillar, or go at another moment.
class RingCastValue : public CalculatedValue<RingCast>
{
public:
    /// The value "ring cast" of a bot.
    RingCastValue(PlayerbotAI* botAI) : CalculatedValue<RingCast>(botAI, "ring cast", 1) {}

    /// The caster is empty when there is none.
    RingCast Calculate() override;
};

#endif
