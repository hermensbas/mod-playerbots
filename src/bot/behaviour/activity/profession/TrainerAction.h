/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TRAINERACTION_H
#define PLAYERBOTS_TRAINERACTION_H

#include "Action.h"
#include "ChatHelper.h"

class Creature;
class PlayerbotAI;

struct TrainerSpell;

namespace Trainer
{
class Trainer;
}

/// The order "trainer": the bot shows or learns what a trainer teaches.
class TrainerAction : public Action
{
public:
    /// The action "trainer" of a bot.
    TrainerAction(PlayerbotAI* botAI) : Action(botAI, "trainer") {}

    /// Shows what the trainer teaches with the prices, or learns it.
    bool Execute(Event event) override;
    /// Yes for a living trainer.
    bool isUseful() override;
    /// Yes when the trainer teaches something that the bot can learn now.
    bool isPossible() override;
    /// The target of its player, or its own without a player.
    Unit* GetTarget() override;
    /// What a bot does at a trainer by itself, as in cmangos: it learns all that it can pay.
    void LearnFrom(Creature* creature);

private:
    /// The target, when it is a creature.
    Creature* GetCreatureTarget();
    /// Whether the bot learned something.
    bool Iterate(Creature* creature, bool learnSpells, uint32 spellId);
    /// Pays and learns one spell. `purse`: which part of its money it may use. False when it is too expensive.
    bool Learn(SpellInfo const* spellInfo, uint32 cost, uint32 purse, std::ostringstream& out);
    /// Does this trainer teach something that the bot can learn now?
    bool CanLearnNow(Trainer::Trainer const* trainer) const;
    /// Tells whose list follows.
    void TellHeader(Creature* creature);
    /// Tells what all of it costs.
    void TellFooter(uint32 totalCost);
};

/// The order "maintenance": the bot gets what it needs for its level.
class MaintenanceAction : public Action
{
public:
    /// The action "maintenance" of a bot.
    MaintenanceAction(PlayerbotAI* botAI) : Action(botAI, "maintenance") {}
    /// Gives the bot its spells, talents, supplies and repairs, as the settings allow.
    bool Execute(Event event) override;
};

/// The bot takes all its glyphs out.
class RemoveGlyphAction : public Action
{
public:
    /// The action "remove glyph" of a bot.
    RemoveGlyphAction(PlayerbotAI* botAI) : Action(botAI, "remove glyph") {}
    /// Takes all glyphs out.
    bool Execute(Event event) override;
};

/// The order "autogear": the bot gets new gear for its level.
class AutoGearAction : public Action
{
public:
    /// The action "autogear" of a bot.
    AutoGearAction(PlayerbotAI* botAI) : Action(botAI, "autogear") {}
    /// Gives the bot gear for its level. The quality and the item level come from the order or the settings.
    bool Execute(Event event) override;
};

/// The order "autogear bis": the bot gets the best gear of a raid.
class BisGearAction : public Action
{
public:
    /// The action "autogear bis" of a bot.
    BisGearAction(PlayerbotAI* botAI) : Action(botAI, "autogear bis") {}
    /// Gives the bot the best items of a phase or an item level, and gems and enchants for them.
    bool Execute(Event event) override;

private:
    /// Without a list for this bot: the normal "autogear" with this item level.
    bool RunAutogearFallback(uint16 effectiveIlvl);
};

#endif
