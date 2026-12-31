/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PVPTRIGGERS_H
#define PLAYERBOTS_PVPTRIGGERS_H

#include "ObjectGuid.h"
#include "Trigger.h"

class PlayerbotAI;

/// Warsong Gulch: somebody threatens the flag carrier that the bot helps.
class WsgSupportThreat : public Trigger
{
public:
    /// The trigger "wsg support threat" of a bot.
    WsgSupportThreat(PlayerbotAI* botAI) : Trigger(botAI, "wsg support threat", 250) {}
    /// Yes when there is such an enemy.
    bool IsActive() override;
};

/// A player of the other side is near, and the bot does not fight it yet.
class EnemyPlayerNear : public Trigger
{
public:
    /// The trigger "enemy player near" of a bot.
    EnemyPlayerNear(PlayerbotAI* botAI) : Trigger(botAI, "enemy player near", 3) {}

    /// Yes when there is such an enemy.
    bool IsActive() override;
};

/// The bot ran with the flag, and is still in the form for it. It cannot cast in there.
class FastFormWithoutFlag : public Trigger
{
public:
    /// The trigger "fast form without flag" of a bot.
    FastFormWithoutFlag(PlayerbotAI* botAI) : Trigger(botAI, "fast form without flag") {}

    /// Yes when it is in such a form without the flag.
    bool IsActive() override;
};

/// The bot brings the flag home. Not while it hides in its base because the enemy has the other flag.
class PlayerHasFlag : public Trigger
{
public:
    /// The trigger "player has flag" of a bot.
    PlayerHasFlag(PlayerbotAI* botAI) : Trigger(botAI, "player has flag") {}

    /// Yes when the bot has the flag and should bring it home.
    bool IsActive() override;
    /// Has this player a flag that it should bring home?
    static bool IsCapturingFlag(Player* bot);
    /// Also next to the own flag stand, where IsCapturingFlag says no. The core takes the flag from a player that gets
    /// immune or invisible.
    static bool CarriesFlag(Player* bot);
};

/// The enemy with the flag is near.
class EnemyFlagCarrierNear : public Trigger
{
public:
    /// The trigger "enemy flagcarrier near" of a bot.
    EnemyFlagCarrierNear(PlayerbotAI* botAI) : Trigger(botAI, "enemy flagcarrier near") {}

    /// Yes when the bot can reach it before the others.
    bool IsActive() override;
};

/// Warsong Gulch: the bot has lost the flag carrier that it should go with.
class WsgEscortSeparated : public Trigger
{
public:
    /// The trigger "wsg escort separated" of a bot.
    WsgEscortSeparated(PlayerbotAI* botAI) : Trigger(botAI, "wsg escort separated", 250) {}
    /// Yes when it should go back to its carrier.
    bool IsActive() override;
};

/// Warsong Gulch: a flag was taken, dropped or brought back.
class WsgFlagStateChanged : public Trigger
{
public:
    /// The trigger "wsg flag state changed" of a bot.
    WsgFlagStateChanged(PlayerbotAI* botAI) : Trigger(botAI, "wsg flag state changed", 250) {}

    /// Yes when a flag or the job of the bot changed.
    bool IsActive() override;

private:
    bool _initialized = false;
    uint32 _instanceId = 0;
    uint8 _allianceFlagState = 0;
    uint8 _hordeFlagState = 0;
    ObjectGuid _alliancePicker;
    ObjectGuid _hordePicker;
    ObjectGuid _allianceDropped;
    ObjectGuid _hordeDropped;
    bool _allianceBaseReady = false;
    bool _hordeBaseReady = false;
    uint32 _role = 0;
    uint8 _defenders = 0;
    uint8 _escorts = 0;
    uint8 _escortIndex = 0;
    bool _escort = false;
    bool _baseDefender = false;
    bool _defender = false;
    bool _attacker = false;
    bool _returner = false;
    bool _committedAttack = false;
    bool _assignmentValid = false;
    uint32 _lastMarkerSampleMs = 0;
    ObjectGuid _markerGuid;
    float _markerX = 0.0f;
    float _markerY = 0.0f;
    bool _markerValid = false;
};

/// The battleground has not started yet.
class BgWaitingTrigger : public Trigger
{
public:
    /// The trigger "bg waiting" of a bot.
    BgWaitingTrigger(PlayerbotAI* botAI) : Trigger(botAI, "bg waiting", 30) {}

    /// Yes before the start.
    bool IsActive() override;
};

/// The battleground runs.
class BgActiveTrigger : public Trigger
{
public:
    /// The trigger "bg active" of a bot.
    BgActiveTrigger(PlayerbotAI* botAI) : Trigger(botAI, "bg active", 1) {}

    /// Yes after the start.
    bool IsActive() override;
};

/// A battleground invites the bot.
class BgInviteActiveTrigger : public Trigger
{
public:
    /// The trigger "bg invite active" of a bot.
    BgInviteActiveTrigger(PlayerbotAI* botAI) : Trigger(botAI, "bg invite active", 10) {}

    /// Yes when there is an invitation.
    bool IsActive() override;
};

/// The bot sits in a vehicle.
class InVehicleTrigger : public Trigger
{
public:
    /// The trigger "in vehicle" of a bot.
    InVehicleTrigger(PlayerbotAI* botAI) : Trigger(botAI, "in vehicle") {}

    /// Yes when it sits in one.
    bool IsActive() override;
};

#endif
