/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PVPVALUES_H
#define PLAYERBOTS_PVPVALUES_H

#include "NamedObjectContext.h"
#include "SharedDefines.h"
#include "Value.h"
#include <map>
#include <vector>

class Player;
class PlayerbotAI;
class Unit;

bool IsUnavailableCombatTarget(Player const* player, Unit const* target);
bool IsValidWsgCarrier(Player const* player, Unit const* carrier, bool friendly);
bool CanRespondToWsgCarrier(PlayerbotAI* botAI, Unit* carrier);
bool IsWsgEscortTargetAllowed(PlayerbotAI* botAI, Unit const* target);
bool ShouldRegroupWsgEscort(PlayerbotAI* botAI);
bool IsWsgSupportTarget(PlayerbotAI* botAI, Unit const* target);

/// For which battleground the bot waits.
class BgTypeValue : public ManualSetValue<uint32>
{
public:
    BgTypeValue(PlayerbotAI* botAI) : ManualSetValue<uint32>(botAI, 0, "bg type") {}
};

/// For which arena the bot waits: 2, 3 or 5 players.
class ArenaTypeValue : public ManualSetValue<uint32>
{
public:
    ArenaTypeValue(PlayerbotAI* botAI) : ManualSetValue<uint32>(botAI, 0, "arena type") {}
};

/// Warsong Gulch: the job of the bot, and how many others have it too.
struct WsgTeamAssignment
{
    uint32 Role = 0;
    uint8 Defenders = 0;
    uint8 Escorts = 0;
    uint8 EscortIndex = 0;
    bool Escort = false;
    bool BaseDefender = false;
    bool Defender = false;
    bool Attacker = false;
    bool Returner = false;
    bool CommittedAttack = false;
    bool Valid = false;
};

/// Gives each bot in Warsong Gulch its job.
class WsgTeamAssignmentValue : public CalculatedValue<WsgTeamAssignment>
{
public:
    WsgTeamAssignmentValue(PlayerbotAI* botAI)
        : CalculatedValue<WsgTeamAssignment>(botAI, "wsg team assignment", 2 * IN_MILLISECONDS)
    {
    }

    WsgTeamAssignment Calculate() override;

private:
    std::vector<ObjectGuid> _escortGuids;
};

/// Warsong Gulch: the enemy that the bot should keep away from its flag carrier.
class WsgSupportTargetValue : public CalculatedValue<ObjectGuid>
{
public:
    WsgSupportTargetValue(PlayerbotAI* botAI) : CalculatedValue<ObjectGuid>(botAI, "wsg support target", 250) {}
    ObjectGuid Calculate() override;
};

/// The job of the bot in its battleground, as a number.
class BgRoleValue : public ManualSetValue<uint32>
{
public:
    BgRoleValue(PlayerbotAI* botAI) : ManualSetValue<uint32>(botAI, 0, "bg role") {}
};

/// The player with the flag, of the own side or of the enemy.
class FlagCarrierValue : public UnitCalculatedValue
{
public:
    FlagCarrierValue(PlayerbotAI* botAI, bool sameTeam = false, bool ignoreRange = false)
        : UnitCalculatedValue(botAI, sameTeam ? "team flag carrier" : "enemy flag carrier"),
          sameTeam(sameTeam),
          ignoreRange(ignoreRange)
    {
    }

    Unit* Calculate() override;

private:
    bool sameTeam;
    bool ignoreRange;
};

#endif
