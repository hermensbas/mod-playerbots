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
    PossibleNewRpgTargetsValue(PlayerbotAI* botAI);

    // Candidate-cache radius: Playerbots.RpgTargetSearchDistance above 0, otherwise the map visibility range.
    static float GetSearchRange(Player* bot);

    static const std::vector<uint32> allowedNpcFlags;
    GuidVector Calculate() override;

protected:
    void FindUnits(std::list<Unit*>& targets) override;
    bool AcceptUnit(Unit* unit) override;
};

/// The objects near the bot that it could visit, such as a chest or one with a quest.
class PossibleNewRpgGameObjectsValue : public ObjectGuidListCalculatedValue
{
public:
    PossibleNewRpgGameObjectsValue(PlayerbotAI* botAI, bool ignoreLos = true)
        : ObjectGuidListCalculatedValue(botAI, "possible new rpg game objects", ONCE_PER_TURN), ignoreLos(ignoreLos)
    {
    }

    static const std::vector<GameobjectTypes> allowedGOFlags;
    GuidVector Calculate() override;

private:
    bool ignoreLos;
};

#endif
