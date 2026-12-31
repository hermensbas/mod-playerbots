/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_POSSIBLERPGTARGETSVALUE_H
#define PLAYERBOTS_POSSIBLERPGTARGETSVALUE_H

#include "NearestGameObjects.h"
#include "NearestUnitsValue.h"
#include "PlayerbotAIConfig.h"
#include "SharedDefines.h"

class PlayerbotAI;

/// The people near the bot whom it could visit.
class PossibleNewRpgTargetsValue : public NearestUnitsValue
{
public:
    /// The value "possible new rpg targets" of a bot.
    PossibleNewRpgTargetsValue(PlayerbotAI* botAI);

    /// Candidate-cache radius: Playerbots.RpgTargetSearchDistance above 0, otherwise the map visibility range.
    static float GetSearchRange(Player* bot);

    static const std::vector<uint32> allowedNpcFlags;
    /// Looks around, the nearest first.
    GuidVector Calculate() override;

protected:
    /// Adds everybody within the range.
    void FindUnits(std::list<Unit*>& targets) override;
    /// A living, friendly person that stands still. Of others only a part, so that not all bots visit the same one.
    bool AcceptUnit(Unit* unit) override;
};

/// The objects near the bot that it could visit, such as a chest or one with a quest.
class PossibleNewRpgGameObjectsValue : public ObjectGuidListCalculatedValue
{
public:
    /// `ignoreLos`: also what the bot cannot see from here.
    PossibleNewRpgGameObjectsValue(PlayerbotAI* botAI, bool ignoreLos = true)
        : ObjectGuidListCalculatedValue(botAI, "possible new rpg game objects", ONCE_PER_TURN), ignoreLos(ignoreLos)
    {
    }

    static const std::vector<GameobjectTypes> allowedGOFlags;
    /// Looks around, the nearest first.
    GuidVector Calculate() override;

private:
    bool ignoreLos;
};

#endif
