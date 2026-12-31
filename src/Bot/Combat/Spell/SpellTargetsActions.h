/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SPELLTARGETSACTIONS_H
#define PLAYERBOTS_SPELLTARGETSACTIONS_H

#include "Action.h"

class PlayerbotAI;

/// "boost target +<name>", "revive target -<name>", "buff target ?" and "buff target none" (SpellTargetsValue).
class SetSpellTargetsAction : public Action
{
public:
    SetSpellTargetsAction(PlayerbotAI* botAI, std::string const& name) : Action(botAI, name) {}

    bool Execute(Event event) override;
};

/// Innervate, Rebirth, Power Infusion and Fear Ward for the members that the player chose. The soulstone has an action
/// of its own (UseSoulstoneTargetAction).
class CastOnChosenMemberAction : public Action
{
public:
    CastOnChosenMemberAction(PlayerbotAI* botAI) : Action(botAI, "cast on chosen member") {}

    bool isUseful() override { return bool(FindSpell(botAI).target); }
    bool Execute(Event event) override;

    /// The spell to cast now, and on whom.
    struct Choice
    {
        uint32 spellId{0};
        Player* target{nullptr};
    };
    // A spell that is ready, for a member that needs it now.
    static Choice FindSpell(PlayerbotAI* botAI);
};

#endif
