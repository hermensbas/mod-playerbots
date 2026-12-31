/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FORMATIONS_H
#define PLAYERBOTS_FORMATIONS_H

#include "Action.h"
#include "NamedObjectContext.h"
#include "PlayerbotAIConfig.h"
#include "TravelMgr.h"

class Player;
class PlayerbotAI;

/// How a group walks: gives each bot its place near the leader.
class Formation : public AiNamedObject
{
public:
    /// The formation with this name.
    Formation(PlayerbotAI* botAI, std::string const name) : AiNamedObject(botAI, name) {}
    /// Nothing to clean up.
    virtual ~Formation() = default;

    /// What `Load` needs to make it again.
    virtual std::string const Save() { return getName(); }
    /// Its target is the value "".
    virtual std::string const GetTargetName() { return ""; }
    /// Where the bot should be, or `NullLocation`.
    virtual WorldLocation GetLocation() { return NullLocation; }
    /// How far it may be from its place.
    virtual float GetMaxDistance();
    static WorldLocation NullLocation;
    /// Is this no place?
    static bool IsNullLocation(WorldLocation const& loc);

protected:
    /// The side of the leader on which this bot walks.
    float GetFollowAngle();
};

/// The base for places near the leader that move along.
class FollowFormation : public Formation
{
public:
    /// The formation with this name.
    FollowFormation(PlayerbotAI* botAI, std::string const name) : Formation(botAI, name) {}
};

/// The base for formations with rows.
class MoveFormation : public Formation
{
public:
    /// The formation with this name.
    MoveFormation(PlayerbotAI* botAI, std::string const name) : Formation(botAI, name) {}

protected:
    /// The place of the bot in rows of five. `line`: who stands in them, `diff`: how far they move to the side.
    WorldLocation MoveLine(std::vector<Player*> line, float diff, float cx, float cy, float cz, float orientation,
                           float range);
    /// The place of the bot in one row.
    WorldLocation MoveSingleLine(std::vector<Player*> line, float diff, float cx, float cy, float cz, float orientation,
                                 float range);
};

/// The base for formations that look a little ahead of a leader who walks.
class MoveAheadFormation : public MoveFormation
{
public:
    /// The formation with this name.
    MoveAheadFormation(PlayerbotAI* botAI, std::string const name) : MoveFormation(botAI, name) {}

    /// The place a little ahead of a leader who walks.
    WorldLocation GetLocation() override;
    /// The place next to a leader who stands.
    virtual WorldLocation GetLocationInternal() { return NullLocation; }
};

/// The formation of the bot.
class FormationValue : public ManualSetValue<Formation*>
{
public:
    /// The formation "formation" of a bot.
    FormationValue(PlayerbotAI* botAI);
    /// Frees the formation.
    ~FormationValue();

    /// The base class would put back a pointer that is deleted by now.
    void Reset() override;
    /// The name of the formation.
    std::string const Save() override;
    /// Makes the formation with this name.
    /// @return false when there is none
    bool Load(std::string const value) override;
};

/// The order "formation": shows or changes how the bots walk.
class SetFormationAction : public Action
{
public:
    /// The action "set formation" of a bot.
    SetFormationAction(PlayerbotAI* botAI) : Action(botAI, "set formation") {}

    /// Reads the order and does it.
    bool Execute(Event event) override;
};

#endif
