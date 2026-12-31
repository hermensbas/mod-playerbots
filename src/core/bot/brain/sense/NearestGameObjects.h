/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEARESTGAMEOBJECTS_H
#define PLAYERBOTS_NEARESTGAMEOBJECTS_H

#include "GameObject.h"
#include "PlayerbotAIConfig.h"
#include "Value.h"

class PlayerbotAI;

/// Finds all objects near somebody.
class AnyGameObjectInObjectRangeCheck
{
public:
    /// `obj`: around whom. `range`: how far.
    AnyGameObjectInObjectRangeCheck(WorldObject const* obj, float range) : i_obj(obj), i_range(range) {}
    /// Around whom it looks.
    WorldObject const& GetFocusObject() const { return *i_obj; }
    /// Is this object there, and near enough?
    bool operator()(GameObject* u)
    {
        if (u && i_obj->IsWithinDistInMap(u, i_range) && u->isSpawned() && u->GetGOInfo())
        {
            return true;
        }

        return false;
    }

private:
    WorldObject const* i_obj;
    float i_range;
};

/// The objects near the bot.
class NearestGameObjects : public ObjectGuidListCalculatedValue
{
public:
    /// `range`: how far around the bot.
    NearestGameObjects(PlayerbotAI* botAI, float range = sPlayerbotAIConfig.SightDistance, bool /*ignoreLos*/ = false,
                       std::string const name = "nearest game objects")
        : ObjectGuidListCalculatedValue(botAI, name, 1 * IN_MILLISECONDS), range(range)
    {
    }

protected:
    /// All objects that the bot could see.
    GuidVector Calculate() override;

private:
    float range;
};

/// The traps near the bot that hurt.
class NearestTrapWithDamageValue : public ObjectGuidListCalculatedValue
{
public:
    /// `range`: how far around the bot.
    NearestTrapWithDamageValue(PlayerbotAI* botAI, float range = 15.0f)
        : ObjectGuidListCalculatedValue(botAI, "nearest trap with damage", 1 * IN_MILLISECONDS), range(range)
    {
    }

protected:
    /// All traps with a spell that makes damage.
    GuidVector Calculate() override;

private:
    float range;
};

#endif
