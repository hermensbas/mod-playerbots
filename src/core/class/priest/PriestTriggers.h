/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PRIESTTRIGGERS_H
#define PLAYERBOTS_PRIESTTRIGGERS_H

#include "CureTriggers.h"
#include "SharedDefines.h"
#include "Trigger.h"
#include <set>

class PlayerbotAI;

DEBUFF_CHECKISOWNER_TRIGGER(HolyFireTrigger, "holy fire");
DEBUFF_CHECKISOWNER_TRIGGER(ShadowWordPainTrigger, "shadow word: pain");
DEBUFF_ENEMY_TRIGGER(ShadowWordPainOnAttackerTrigger, "shadow word: pain");
DEBUFF_CHECKISOWNER_TRIGGER(VampiricTouchTrigger, "vampiric touch");
DEBUFF_ENEMY_TRIGGER(VampiricTouchOnAttackerTrigger, "vampiric touch");
BUFF_TRIGGER(VampiricEmbraceTrigger, "vampiric embrace");
CURE_TRIGGER(DispelMagicTrigger, "dispel magic", DISPEL_MAGIC);
CURE_PARTY_TRIGGER(DispelMagicPartyMemberTrigger, "dispel magic", DISPEL_MAGIC);
CURE_TRIGGER(CureDiseaseTrigger, "cure disease", DISPEL_DISEASE);
CURE_PARTY_TRIGGER(PartyMemberCureDiseaseTrigger, "cure disease", DISPEL_DISEASE);
BUFF_TRIGGER_A(InnerFireTrigger, "inner fire");
BUFF_TRIGGER_A(ShadowformTrigger, "shadowform");
BOOST_TRIGGER(PowerInfusionTrigger, "power infusion");

/// A member or a tank is in danger.
class PainSuppressionOnPartyTrigger : public Trigger
{
public:
    /// The trigger "pain suppression on party" of a bot.
    PainSuppressionOnPartyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "pain suppression on party") {}

    /// Its target is the value "party member or tank to protect".
    std::string const GetTargetName() override { return "party member or tank to protect"; }
    /// Yes when there is one.
    bool IsActive() override { return GetTarget(); }
};

/// There is an undead to shackle. In a raid only with the icon for it.
class ShackleUndeadTrigger : public HasCcTargetTrigger
{
public:
    /// The trigger "shackle undead" of a bot.
    ShackleUndeadTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "shackle undead") {}

    /// Yes when there is one.
    bool IsActive() override;
};
INTERRUPT_TRIGGER(SilenceTrigger, "silence");
INTERRUPT_HEALER_TRIGGER(SilenceEnemyHealerTrigger, "silence");
DEBUFF_CHECKISOWNER_TRIGGER(DevouringPlagueTrigger, "devouring plague");
BOOST_TRIGGER_A(ShadowfiendTrigger, "shadowfiend");

/// The bot has no Shadow Protection, and also not the version for the group.
class ShadowProtectionTrigger : public BuffTrigger
{
public:
    /// The trigger for "shadow protection".
    ShadowProtectionTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "shadow protection", 8 * IN_MILLISECONDS) {}

    /// Yes when both are gone.
    bool IsActive() override;
};

/// A member does not have Shadow Protection.
class ShadowProtectionOnPartyTrigger : public BuffOnPartyTrigger
{
public:
    /// The trigger for "shadow protection".
    ShadowProtectionOnPartyTrigger(PlayerbotAI* botAI)
        : BuffOnPartyTrigger(botAI, "shadow protection", 8 * IN_MILLISECONDS)
    {
    }
};

/// A member does not have Power Word: Fortitude.
class PowerWordFortitudeOnPartyTrigger : public BuffOnPartyTrigger
{
public:
    /// The trigger for "power word: fortitude".
    PowerWordFortitudeOnPartyTrigger(PlayerbotAI* botAI)
        : BuffOnPartyTrigger(botAI, "power word: fortitude", 8 * IN_MILLISECONDS)
    {
    }
};

/// A member does not have Divine Spirit.
class DivineSpiritOnPartyTrigger : public BuffOnPartyTrigger
{
public:
    /// The trigger for "divine spirit".
    DivineSpiritOnPartyTrigger(PlayerbotAI* botAI) : BuffOnPartyTrigger(botAI, "divine spirit", 8 * IN_MILLISECONDS) {}
};

/// From cmangos: on itself when there is no tank that needs it.
class FearWardTrigger : public BuffTrigger
{
public:
    /// The trigger for "fear ward".
    FearWardTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "fear ward", 2 * IN_MILLISECONDS) {}

    /// Yes in a battleground or without a group, when it is ready.
    bool IsActive() override;
};

/// Fear Ward is ready, and the main tank does not have it.
class FearWardOnMainTankTrigger : public BuffOnMainTankTrigger
{
public:
    /// The trigger for "fear ward".
    FearWardOnMainTankTrigger(PlayerbotAI* botAI)
        : BuffOnMainTankTrigger(botAI, "fear ward", false, 2 * IN_MILLISECONDS)
    {
    }

    /// Yes when both are so.
    bool IsActive() override;
};

/// Both a member and the priest are hurt.
class BindingHealTrigger : public PartyMemberLowHealthTrigger
{
public:
    /// The trigger for "binding heal".
    BindingHealTrigger(PlayerbotAI* botAI);

    /// Yes when both are so.
    bool IsActive() override;
};

/// At a boss, when the bot has none.
class LightwellTrigger : public Trigger
{
public:
    /// The trigger "lightwell" of a bot.
    LightwellTrigger(PlayerbotAI* botAI) : Trigger(botAI, "lightwell", 2) {}

    /// Yes when it is ready and a boss fights.
    bool IsActive() override;
};

/// Mass Dispel is worth it, and nobody needs a heal first.
class MassDispelTrigger : public NeedCureTrigger
{
public:
    /// The trigger "mass dispel" of a bot.
    MassDispelTrigger(PlayerbotAI* botAI) : NeedCureTrigger(botAI, "mass dispel", DISPEL_MAGIC) {}

    /// Yes when both are so.
    bool IsActive() override;
};

/// The priest casts Mind Sear, but too few enemies stand near the target.
class MindSearChannelCheckTrigger : public Trigger
{
public:
    /// `minEnemies`: from how many on it is worth it.
    MindSearChannelCheckTrigger(PlayerbotAI* botAI, uint32 minEnemies = 2)
        : Trigger(botAI, "mind sear channel check"), minEnemies(minEnemies)
    {
    }

    /// Yes when there are fewer.
    bool IsActive() override;

protected:
    uint32 minEnemies;
    static const std::set<uint32> MIND_SEAR_SPELL_IDS;
};

#endif
