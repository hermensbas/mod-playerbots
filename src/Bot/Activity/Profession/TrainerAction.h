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
    TrainerAction(PlayerbotAI* botAI) : Action(botAI, "trainer") {}

    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override;
    Unit* GetTarget() override;
    // What a bot does at a trainer by itself, as in cmangos: it learns all that it can pay.
    void LearnFrom(Creature* creature);

private:
    Creature* GetCreatureTarget();
    // Whether the bot learned something.
    bool Iterate(Creature* creature, bool learnSpells, uint32 spellId);
    bool Learn(SpellInfo const* spellInfo, uint32 cost, uint32 purse, std::ostringstream& out);
    bool CanLearnNow(Trainer::Trainer const* trainer) const;
    void TellHeader(Creature* creature);
    void TellFooter(uint32 totalCost);
};

/// The order "maintenance": the bot gets what it needs for its level.
class MaintenanceAction : public Action
{
public:
    MaintenanceAction(PlayerbotAI* botAI) : Action(botAI, "maintenance") {}
    bool Execute(Event event) override;
};

/// The bot takes all its glyphs out.
class RemoveGlyphAction : public Action
{
public:
    RemoveGlyphAction(PlayerbotAI* botAI) : Action(botAI, "remove glyph") {}
    bool Execute(Event event) override;
};

/// The order "autogear": the bot gets new gear for its level.
class AutoGearAction : public Action
{
public:
    AutoGearAction(PlayerbotAI* botAI) : Action(botAI, "autogear") {}
    bool Execute(Event event) override;
};

/// The order "autogear bis": the bot gets the best gear of a raid.
class BisGearAction : public Action
{
public:
    BisGearAction(PlayerbotAI* botAI) : Action(botAI, "autogear bis") {}
    bool Execute(Event event) override;

private:
    bool RunAutogearFallback(uint16 effectiveIlvl);
};

#endif
