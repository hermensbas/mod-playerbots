/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHECKMOUNTSTATEACTION_H
#define PLAYERBOTS_CHECKMOUNTSTATEACTION_H

#include "UseItemAction.h"
#include <unordered_map>
#include <vector>

const uint16 SPELL_TRAVEL_FORM = 783;
const uint16 SPELL_FLIGHT_FORM = 33943;
const uint16 SPELL_SWIFT_FLIGHT_FORM = 40120;

/// The mounts that a bot knows, by speed, on the ground and in the air.
struct MountData
{
    bool swiftMount = false;
    // Outer map: index (0 for ground, 1 for flight), inner map: effect speed -> vector of spell IDs.
    std::map<uint32, std::map<int32, std::vector<uint32>>> allSpells;
    // Default mount speed.
    int32 maxSpeed = 59;
};

/// The mounts that a player chose for a bot.
struct PreferredMountCache
{
    std::vector<uint32> groundMounts;
    std::vector<uint32> flightMounts;
};

class PlayerbotAI;

/// Decides whether the bot rides now, and with which mount.
class CheckMountStateAction : public UseItemAction
{
public:
    /// The action "check mount state" of a bot.
    CheckMountStateAction(PlayerbotAI* botAI) : UseItemAction(botAI, "check mount state", true) {}

    /// Gets on, gets off, or does nothing.
    bool Execute(Event event) override;
    /// Yes outside, when the bot is free and it could make a difference.
    bool isUseful() override;
    /// Always.
    bool isPossible() override { return true; }
    /// Gets on the best mount, or takes a form for running.
    bool Mount();

    /// Reads from the database which mounts bots like most.
    static void LoadPreferredMounts();

private:
    /// Does the bot loot something here?
    bool IsLootTargetInRange();
    Player* master = nullptr;
    ShapeshiftForm masterInShapeshiftForm = FORM_NONE;
    ShapeshiftForm botInShapeshiftForm = FORM_NONE;
    static std::unordered_map<uint32, PreferredMountCache> mountCache;
    /// How near an enemy must be before the bot gets off.
    float CalculateDismountDistance() const;
    /// How long a way must be before the bot gets on.
    float CalculateMountDistance() const;
    /// Gets off, and lands first when it is in the air.
    void Dismount();
    /// For a random bot: whether it goes to a place that is worth a mount, and whether it is there.
    bool IsOnTrip() const;
    /// Is the bot where it wanted to go, so that it needs no mount?
    bool IsAtGoal() const;
    /// Can this druid run in its form in place of a mount?
    bool CanRunInForm() const;
    /// Should the bot get on because its player rides?
    bool ShouldFollowMasterMountState(Player* master, bool noAttackers, bool shouldMount) const;
    /// Should the bot get off because its player walks?
    bool ShouldDismountForMaster(Player* master) const;
    /// How fast the bot may ride next to its player.
    int32 CalculateMasterMountSpeed(Player* master) const;
    /// The lowest riding skill in the group, so that nobody stays behind.
    int32 GetGroupRidingSkill() const;
    /// Takes the form of a druid that fits to its player.
    /// @return true when it did
    bool TryForms(Player* master, int32 masterMountType, int32 masterSpeed) const;
    /// Gets on the mount that the bot likes most.
    /// @return true when it did
    bool TryPreferredMount(Player* master) const;
    /// 0 = on the ground, 1 = in the air.
    uint32 GetMountType(Player* master) const;
    /// Gets on one of its fastest mounts. When it leads somebody who rides slower, not on one faster than
    /// `masterSpeed`.
    bool TryRandomMountFiltered(std::map<int32, std::vector<uint32>> const& spells, int32 masterSpeed) const;
};

#endif
