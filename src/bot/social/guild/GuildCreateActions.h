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
    BuyPetitionAction(PlayerbotAI* botAI) : InventoryAction(botAI, "buy petition") {}

    bool Execute(Event event) override;
    bool isUseful() override;

    static bool canBuyPetition(Player* bot);
};

/// The bot asks a player to sign its charter.
class PetitionOfferAction : public Action
{
public:
    PetitionOfferAction(PlayerbotAI* botAI, std::string const name = "petition offer") : Action(botAI, name) {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

/// The bot asks players near it to sign its charter.
class PetitionOfferNearbyAction : public PetitionOfferAction
{
public:
    PetitionOfferNearbyAction(PlayerbotAI* botAI) : PetitionOfferAction(botAI, "petition offer nearby") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

/// The bot hands in its charter, and the guild is there.
class PetitionTurnInAction : public MovementAction
{
public:
    PetitionTurnInAction(PlayerbotAI* botAI) : MovementAction(botAI, "turn in petition") {}

    bool Execute(Event event) override;
    bool isUseful() override;

private:
    static void CreateGuild(Player* bot, ObjectGuid petitionGuid);
};

/// The bot buys a tabard of its guild.
class BuyTabardAction : public MovementAction
{
public:
    BuyTabardAction(PlayerbotAI* botAI) : MovementAction(botAI, "buy tabard") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

#endif
