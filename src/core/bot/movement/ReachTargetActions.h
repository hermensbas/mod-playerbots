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
    /// `distance`: how near.
    ReachTargetAction(PlayerbotAI* botAI, std::string const name, float distance)
        : MovementAction(botAI, name), distance(distance)
    {
    }

    /// Goes there, around something harmful on the way.
    bool Execute(Event event) override;
    /// Yes when the target is too far away or out of sight. Not with the strategy "stay".
    bool isUseful() override;
    /// Its target is the value "current target".
    std::string const GetTargetName() override;

protected:
    /// The idea of cmangos (GeneratePathAvoidingHazards), for all hostile area spells: when one lies between the bot
    /// and its target, the bot runs past it first. Only with "avoid aoe", which the scripts of dungeons can switch off,
    /// and not in raids.
    bool RunPastHazard(Unit* target);
    /// The spell for which the bot comes closer, or nothing.
    virtual std::string const GetSpell() { return ""; }
    /// Up to the range of that spell. Without one, or for a spell without a range, the distance of the action.
    float GetDistance();

    float distance;

private:
    /// Gives an enemy up that the bot cannot reach after many tries.
    void DropUnreachable(Unit* target);

    uint32 fails{0};
};

/// A spell that brings the bot to its enemy, such as Charge.
class CastReachTargetSpellAction : public CastSpellAction
{
public:
    /// `distance`: the shortest distance at which it works.
    CastReachTargetSpellAction(PlayerbotAI* botAI, std::string const spell, float distance)
        : CastSpellAction(botAI, spell), distance(distance)
    {
    }

    /// Yes when the enemy is far enough away. Not with the strategy "stay".
    bool isUseful() override;

protected:
    float distance;
};

/// The core lets a unit hit up to the size of both and 1.33 yards, or 5 yards when that is more. The bot must stop
/// before that, or it stands out of reach of a large creature.
class ReachMeleeAction : public ReachTargetAction
{
public:
    /// The action "reach melee" of a bot.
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
    /// The action "reach spell" of a bot.
    ReachSpellAction(PlayerbotAI* botAI);

protected:
    /// The spell for which it comes nearer.
    std::string const GetSpell() override { return qualifier; }
};

/// "reach party member to heal::renew": up to the range of that heal. Without a name (raids) up to HealDistance.
class ReachPartyMemberToHealAction : public ReachTargetAction, public Qualified
{
public:
    /// The action "reach party member to heal" of a bot.
    ReachPartyMemberToHealAction(PlayerbotAI* botAI);

    /// Its target is the value "party member to heal".
    std::string const GetTargetName() override;

protected:
    /// The spell for which it comes nearer.
    std::string const GetSpell() override { return qualifier; }
};

/// The bot goes to the member that needs this buff: "reach party member to buff::power word: fortitude".
class ReachPartyMemberToBuffAction : public ReachTargetAction, public Qualified
{
public:
    /// The action "reach party member to buff" of a bot.
    ReachPartyMemberToBuffAction(PlayerbotAI* botAI);

    /// A member without this buff.
    std::string const GetTargetName() override;

protected:
    /// The spell for which it comes nearer.
    std::string const GetSpell() override { return qualifier; }
};

/// Before a totem: closer to the group, when most of it would get nothing from it.
class ReachPartyMemberForTotemAction : public ReachTargetAction
{
public:
    /// The action "reach party member for totem" of a bot.
    ReachPartyMemberForTotemAction(PlayerbotAI* botAI);

    /// Its target is the value "party member for totem".
    std::string const GetTargetName() override { return "party member for totem"; }
};

/// The bot walks to the dead member that it wants to bring back to life.
class ReachPartyMemberToResurrectAction : public ReachTargetAction
{
public:
    /// The action "reach party member to resurrect" of a bot.
    ReachPartyMemberToResurrectAction(PlayerbotAI* botAI);

    /// Its target is the value "party member to resurrect".
    std::string const GetTargetName() override;
};

#endif
