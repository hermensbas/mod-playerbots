/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_REACHTARGETACTIONS_H
#define PLAYERBOTS_REACHTARGETACTIONS_H

#include "GenericSpellActions.h"
#include "MovementActions.h"

class PlayerbotAI;

/// The base for walking up to somebody, as near as needed.
class ReachTargetAction : public MovementAction
{
public:
    ReachTargetAction(PlayerbotAI* botAI, std::string const name, float distance)
        : MovementAction(botAI, name), distance(distance)
    {
    }

    bool Execute(Event event) override;
    bool isUseful() override;
    std::string const GetTargetName() override;

protected:
    // The idea of cmangos (GeneratePathAvoidingHazards), for all hostile area spells: when one lies between the bot and
    // its target, the bot runs past it first. Only with "avoid aoe", which the scripts of dungeons can switch off, and
    // not in raids.
    bool RunPastHazard(Unit* target);
    // The spell for which the bot comes closer, or nothing.
    virtual std::string const GetSpell() { return ""; }
    // Up to the range of that spell. Without one, or for a spell without a range, the distance of the action.
    float GetDistance();

    float distance;

private:
    void DropUnreachable(Unit* target);

    uint32 fails{0};
};

/// A spell that brings the bot to its enemy, such as Charge.
class CastReachTargetSpellAction : public CastSpellAction
{
public:
    CastReachTargetSpellAction(PlayerbotAI* botAI, std::string const spell, float distance)
        : CastSpellAction(botAI, spell), distance(distance)
    {
    }

    bool isUseful() override;

protected:
    float distance;
};

/// The core lets a unit hit up to the size of both and 1.33 yards, or 5 yards when that is more. The bot must stop
/// before that, or it stands out of reach of a large creature.
class ReachMeleeAction : public ReachTargetAction
{
public:
    ReachMeleeAction(PlayerbotAI* botAI)
        : ReachTargetAction(botAI, "reach melee",
                            std::max(0.0f, sPlayerbotAIConfig.MeleeDistance - sPlayerbotAIConfig.ContactDistance))
    {
    }
};

/// "reach spell::frostbolt": up to the range of that spell. Without a name up to SpellDistance.
class ReachSpellAction : public ReachTargetAction, public Qualified
{
public:
    ReachSpellAction(PlayerbotAI* botAI);

protected:
    std::string const GetSpell() override { return qualifier; }
};

/// "reach party member to heal::renew": up to the range of that heal. Without a name (raids) up to HealDistance.
class ReachPartyMemberToHealAction : public ReachTargetAction, public Qualified
{
public:
    ReachPartyMemberToHealAction(PlayerbotAI* botAI);

    std::string const GetTargetName() override;

protected:
    std::string const GetSpell() override { return qualifier; }
};

/// The bot goes to the member that needs this buff: "reach party member to buff::power word: fortitude".
class ReachPartyMemberToBuffAction : public ReachTargetAction, public Qualified
{
public:
    ReachPartyMemberToBuffAction(PlayerbotAI* botAI);

    std::string const GetTargetName() override;

protected:
    std::string const GetSpell() override { return qualifier; }
};

/// Before a totem: closer to the group, when most of it would get nothing from it.
class ReachPartyMemberForTotemAction : public ReachTargetAction
{
public:
    ReachPartyMemberForTotemAction(PlayerbotAI* botAI);

    std::string const GetTargetName() override { return "party member for totem"; }
};

/// The bot walks to the dead member that it wants to bring back to life.
class ReachPartyMemberToResurrectAction : public ReachTargetAction
{
public:
    ReachPartyMemberToResurrectAction(PlayerbotAI* botAI);

    std::string const GetTargetName() override;
};

#endif
