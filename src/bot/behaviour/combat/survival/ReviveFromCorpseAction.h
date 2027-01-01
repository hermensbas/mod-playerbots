/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_REVIVEFROMCORPSEACTION_H
#define PLAYERBOTS_REVIVEFROMCORPSEACTION_H

#include "MovementActions.h"

class PlayerbotAI;

struct GraveyardStruct;

/// The ghost comes back to life at its body.
class ReviveFromCorpseAction : public MovementAction
{
public:
    /// The action "revive from corpse" of a bot.
    ReviveFromCorpseAction(PlayerbotAI* botAI) : MovementAction(botAI, "revive from corpse") {}

    /// Comes back to life, when it is near enough and waited long enough.
    bool Execute(Event event) override;
};

/// The ghost runs to its body.
class FindCorpseAction : public MovementAction
{
public:
    /// The action "find corpse" of a bot.
    FindCorpseAction(PlayerbotAI* botAI) : MovementAction(botAI, "find corpse") {}

    /// Runs there, or goes to a spirit healer when that takes too long.
    bool Execute(Event event) override;
    /// Yes when there is a body.
    bool isUseful() override;

private:
    /// A place beside the corpse where no enemy notices the bot. It counts for some seconds.
    WorldPosition GetSafeSpot(WorldPosition const& corpsePos, float maxDistance);
    /// Looks for that place. There is none? Then the corpse, and the bot goes to the spirit healer
    /// (ShouldSpiritHealerValue).
    WorldPosition SearchSafeSpot(WorldPosition const& corpsePos, float maxDistance) const;

    WorldPosition _safeSpot;
    uint32 _safeSpotTime = 0;
};

/// The ghost comes back to life at a spirit healer.
class SpiritHealerAction : public MovementAction
{
public:
    /// Its name is "spirit healer", unless a class that builds on it gives another one.
    SpiritHealerAction(PlayerbotAI* botAI, std::string const name = "spirit healer") : MovementAction(botAI, name) {}

    /// The graveyard near the place where the bot wants to go, or nullptr.
    GraveyardStruct const* GetGraveNearDestination();
    /// The nearest graveyard: to its leader, or to its body. `startZone`: one of the zone where it began.
    GraveyardStruct const* GetGrave(bool startZone);
    /// Teleports the ghost there, and brings it back to life.
    bool Execute(Event event) override;
    /// Yes for a ghost.
    bool isUseful() override;
};

#endif
