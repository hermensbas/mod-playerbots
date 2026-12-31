/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */
#ifndef PLAYERBOTS_PALADINBLESSINGACTION_H
#define PLAYERBOTS_PALADINBLESSINGACTION_H

#include "GenericSpellActions.h"
#include "PaladinBlessingHelper.h"
#include "PaladinBlessingPlan.h"
#include "PaladinBlessingTypes.h"
#include <cstddef>
#include <unordered_map>
#include <vector>

class Event;
class Player;
class PlayerbotAI;
class Unit;

namespace ai::blessing
{
/// Chooses the next blessing that this paladin casts. It only looks, and changes nothing.
class PaladinBlessingPlanner
{
public:
    /// For one bot.
    PaladinBlessingPlanner(PlayerbotAI* botAI);

    /// The next blessing and for whom. Empty when all have what they need.
    PendingBlessing Plan();

private:
    /// All members of one class, for the greater blessings.
    struct ClassGroup
    {
        uint8 cls = 0;
        std::vector<Unit*> members;
    };

    /// Notes what a member and its pet need, and what they have.
    void ProcessMember(Player* member, BlessingConstraints& constraints,
                       std::unordered_map<uint8, ClassGroup>& classGroups, bool& renewedHopePresent, bool& recentLogin);

    /// Shares the blessings between the paladins, and chooses the next one of this bot.
    PendingBlessing SelectCast(BlessingConstraints const& constraints,
                               std::unordered_map<uint8, ClassGroup> const& classGroups, bool renewedHopePresent);

    /// Finds the blessings of this paladin for one class.
    /// @return the one for the whole class
    ai::blessing::BaseBlessingCategory PlanClass(ClassGroup const& group, std::vector<PaladinFlags> const& bots,
                                                 std::size_t selfIdx, BlessingConstraints const& constraints,
                                                 bool renewedHopePresent,
                                                 std::vector<ai::blessing::BaseBlessingCategory>& myCats);

    /// The next blessing for a whole class, or an empty one.
    PendingBlessing SelectGreater(std::unordered_map<uint8, ClassGroup> const& groups,
                                  std::unordered_map<uint8, ai::blessing::BaseBlessingCategory> const& classMajority,
                                  std::vector<ai::blessing::BaseBlessingCategory> const& myCats);
    /// The next blessing for one member, or an empty one.
    PendingBlessing SelectSingle(std::unordered_map<uint8, ClassGroup> const& groups,
                                 std::unordered_map<uint8, ai::blessing::BaseBlessingCategory> const& classMajority,
                                 std::vector<ai::blessing::BaseBlessingCategory> const& myCats);

    /// A valid cast target: alive, assist-valid, in range, and castable now.
    bool CanBlessNow(Unit* member, uint32 spellId) const;

    PlayerbotAI* _botAI;
    Player* _bot;
    std::unordered_map<ObjectGuid, std::vector<MemberBlessing>> _coverage;
    std::unordered_map<ObjectGuid, ai::blessing::BaseBlessingCategory> _intended;
    std::unordered_map<ObjectGuid, bool> _humanCaster;
};
}

/// The bot casts the blessing that the planner chose.
class CastBlessingAction : public CastBuffSpellAction
{
public:
    /// For the spell "cast blessing".
    CastBlessingAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "cast blessing") {}

    /// Who gets it.
    Unit* GetTarget() override;
    /// Yes when the planner has something for the bot.
    bool isUseful() override;
    /// Always: the planner has looked already.
    bool isPossible() override;
    /// Casts it, and tells when a reagent is missing.
    bool Execute(Event event) override;

private:
    ai::blessing::PendingBlessing _pending;
};

#endif
