/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDCREATEACTIONS_H
#define PLAYERBOTS_GUILDCREATEACTIONS_H

#include "MovementActions.h"
#include "InventoryAction.h"

class PlayerbotAI;

/// The bot buys a charter for a new guild.
class BuyPetitionAction : public InventoryAction
{
public:
    /// The action "buy petition" of a bot.
    BuyPetitionAction(PlayerbotAI* botAI) : InventoryAction(botAI, "buy petition") {}

    /// Buys it from a guild master near it.
    bool Execute(Event event) override;
    /// Yes when it may and can.
    bool isUseful() override;

    /// Does this bot want its own guild, and has it the money for it?
    static bool canBuyPetition(Player* bot);
};

/// The bot asks a player to sign its charter.
class PetitionOfferAction : public Action
{
public:
    /// Its name is "petition offer", unless a class that builds on it gives another one.
    PetitionOfferAction(PlayerbotAI* botAI, std::string const name = "petition offer") : Action(botAI, name) {}

    /// Shows it to the player.
    bool Execute(Event event) override;
    /// Yes when it has no guild.
    bool isUseful() override;
};

/// The bot asks players near it to sign its charter.
class PetitionOfferNearbyAction : public PetitionOfferAction
{
public:
    /// The action "petition offer nearby" of a bot.
    PetitionOfferNearbyAction(PlayerbotAI* botAI) : PetitionOfferAction(botAI, "petition offer nearby") {}

    /// Asks some of those who are near.
    bool Execute(Event event) override;
    /// Yes when names are still missing.
    bool isUseful() override;
};

/// The bot hands in its charter, and the guild is there.
class PetitionTurnInAction : public MovementAction
{
public:
    /// The action "turn in petition" of a bot.
    PetitionTurnInAction(PlayerbotAI* botAI) : MovementAction(botAI, "turn in petition") {}

    /// Goes to a guild master and hands it in.
    bool Execute(Event event) override;
    /// Yes in a capital with enough names.
    bool isUseful() override;

private:
    /// Makes the guild, with its ranks and rights. In the world thread.
    static void CreateGuild(Player* bot, ObjectGuid petitionGuid);
};

/// The bot buys a tabard of its guild.
class BuyTabardAction : public MovementAction
{
public:
    /// The action "buy tabard" of a bot.
    BuyTabardAction(PlayerbotAI* botAI) : MovementAction(botAI, "buy tabard") {}

    /// Buys it.
    bool Execute(Event event) override;
    /// Yes in a capital, with a guild and the money, but without a tabard.
    bool isUseful() override;
};

#endif
