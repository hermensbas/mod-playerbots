/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_HUNTERTRIGGERS_H
#define PLAYERBOTS_HUNTERTRIGGERS_H

#include "CureTriggers.h"
#include "GenericTriggers.h"
#include "PlayerbotAI.h"
#include "Trigger.h"
#include <set>

class PlayerbotAI;

// Buff and Out of Combat Triggers

/// The hunter has no aspect for damage, and mana enough for it.
class HunterAspectOfTheDragonhawkTrigger : public BuffTrigger
{
public:
    /// The trigger for "aspect of the dragonhawk".
    HunterAspectOfTheDragonhawkTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "aspect of the dragonhawk") {}
    /// Yes with 60% of its mana or more, when it comes back from the viper.
    bool IsActive() override;
};

/// The bot does not have Aspect of the Wild, or it ends soon.
class HunterAspectOfTheWildTrigger : public BuffTrigger
{
public:
    /// The trigger for "aspect of the wild".
    HunterAspectOfTheWildTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "aspect of the wild") {}
};

/// The hunter has little mana, and should change to Aspect of the Viper.
class HunterAspectOfTheViperTrigger : public BuffTrigger
{
public:
    /// The trigger for "aspect of the viper".
    HunterAspectOfTheViperTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "aspect of the viper") {}
    /// Yes with very little mana. Not with a strategy for another aspect.
    bool IsActive() override;
};

/// The hunter has neither Aspect of the Pack nor of the Cheetah.
class HunterAspectOfThePackTrigger : public BuffTrigger
{
public:
    /// The trigger for "aspect of the pack".
    HunterAspectOfThePackTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "aspect of the pack") {}
    /// Yes when both are gone.
    bool IsActive() override;
};

/// The bot does not have Trueshot Aura, or it ends soon.
class TrueshotAuraTrigger : public BuffTrigger
{
public:
    /// The trigger for "trueshot aura".
    TrueshotAuraTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "trueshot aura") {}
};

/// The hunter tracks nothing.
class NoTrackTrigger : public BuffTrigger
{
public:
    /// The trigger for "no track".
    NoTrackTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "no track") {}
    /// Yes when it tracks nothing.
    bool IsActive() override;
};

/// In a group: the hunter has fewer than 100 arrows or bullets left.
class HunterLowAmmoTrigger : public AmmoCountTrigger
{
public:
    /// The trigger "ammo" of a bot.
    HunterLowAmmoTrigger(PlayerbotAI* botAI) : AmmoCountTrigger(botAI, "ammo", 1, 30) {}

    /// Yes when there are fewer, but still some.
    bool IsActive() override;
};

/// The hunter has no ammunition.
class HunterNoAmmoTrigger : public AmmoCountTrigger
{
public:
    /// The trigger "ammo" of a bot.
    HunterNoAmmoTrigger(PlayerbotAI* botAI) : AmmoCountTrigger(botAI, "ammo", 1, 10) {}
};

// Cooldown Triggers

/// The fight is hard enough for Rapid Fire.
class RapidFireTrigger : public BoostTrigger
{
public:
    /// The trigger "rapid fire" of a bot.
    RapidFireTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "rapid fire") {}
};

/// The bot does not have Bestial Wrath, or it ends soon.
class BestialWrathTrigger : public BuffTrigger
{
public:
    /// The trigger for "bestial wrath".
    BestialWrathTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "bestial wrath") {}
};

/// The bot does not have Intimidation, or it ends soon.
class IntimidationTrigger : public BuffTrigger
{
public:
    /// The trigger for "intimidation".
    IntimidationTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "intimidation") {}
};

/// Kill Command does not work on the pet now.
class KillCommandTrigger : public BuffTrigger
{
public:
    /// The trigger for "kill command".
    KillCommandTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "kill command") {}
    /// Yes when it is gone.
    bool IsActive() override;
};

/// Lock and Load: the next shots cost nothing.
class LockAndLoadTrigger : public BuffTrigger
{
public:
    /// The trigger for "lock and load".
    LockAndLoadTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "lock and load") {}

    /// Yes while it is there.
    bool IsActive() override { return botAI->HasAura("lock and load", botAI->GetBot()); }
};

// CC Triggers

/// There is an enemy that Freezing Trap should take out of the fight.
class FreezingTrapTrigger : public HasCcTargetTrigger
{
public:
    /// The trigger "freezing trap" of a bot.
    FreezingTrapTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "freezing trap") {}
};

/// Something holds a member, and the pet can set them free.
class MastersCallTrigger : public SpellTrigger
{
public:
    /// The trigger for "master's call".
    MastersCallTrigger(PlayerbotAI* botAI) : SpellTrigger(botAI, "master's call") {}

    /// Yes when the pet is there and somebody needs it.
    bool IsActive() override;
};

/// An enemy should be slowed down with Concussive Shot.
class ConcussiveShotOnSnareTargetTrigger : public SnareTargetTrigger
{
public:
    /// The trigger "concussive shot" of a bot.
    ConcussiveShotOnSnareTargetTrigger(PlayerbotAI* botAI) : SnareTargetTrigger(botAI, "concussive shot") {}
};

/// There is an enemy that Scare Beast should take out of the fight.
class ScareBeastTrigger : public HasCcTargetTrigger
{
public:
    /// The trigger "scare beast" of a bot.
    ScareBeastTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "scare beast") {}
};

/// There is an enemy that Wyvern Sting should take out of the fight.
class WyvernStingTrigger : public HasCcTargetTrigger
{
public:
    /// The trigger "wyvern sting" of a bot.
    WyvernStingTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "wyvern sting") {}
};

/// The enemy casts something that Silencing Shot can stop.
class SilencingShotTrigger : public InterruptSpellTrigger
{
public:
    /// The trigger for "silencing shot".
    SilencingShotTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "silencing shot") {}
};

INTERRUPT_HEALER_TRIGGER(SilencingShotOnEnemyHealerTrigger, "silencing shot");

/// Somebody hides near the hunter, and it knows Flare.
class StealthedNearbyTrigger : public Trigger
{
public:
    /// The trigger "stealthed nearby" of a bot.
    StealthedNearbyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "stealthed nearby", 5) {}

    /// Yes when both are so.
    bool IsActive() override;
};

/// The enemy is so near that the hunter should use its weapon.
class SwitchToMeleeTrigger : public Trigger
{
public:
    /// The trigger "switch to melee" of a bot.
    SwitchToMeleeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "switch to melee") {}

    /// Yes when it still shoots and the enemy is next to it.
    bool IsActive() override;
};

/// The enemy is far enough away to shoot again.
class SwitchToRangedTrigger : public Trigger
{
public:
    /// The trigger "switch to ranged" of a bot.
    SwitchToRangedTrigger(PlayerbotAI* botAI) : Trigger(botAI, "switch to ranged") {}

    /// Yes when it still strikes and the enemy is 8 yards away.
    bool IsActive() override;
};

/// With the flag, as long as nobody attacks the bot: a hit in this aspect dazes it.
class CheetahWithFlagTrigger : public Trigger
{
public:
    /// The trigger "cheetah with flag" of a bot.
    CheetahWithFlagTrigger(PlayerbotAI* botAI) : Trigger(botAI, "cheetah with flag") {}

    /// Yes when it wants the aspect and does not have it.
    bool IsActive() override;
    /// Should this hunter run with the aspect?
    static bool IsWanted(Player* bot);
};

/// In a battleground: the hunter no longer needs Aspect of the Cheetah.
class CheetahWithoutFlagTrigger : public Trigger
{
public:
    /// The trigger "cheetah without flag" of a bot.
    CheetahWithoutFlagTrigger(PlayerbotAI* botAI) : Trigger(botAI, "cheetah without flag") {}

    /// Yes when it still has it.
    bool IsActive() override;
};

/// From cmangos: a hunter that has no pet at all, also none to call or to revive, tames the beast that it fights.
class NoPetToCallTrigger : public Trigger
{
public:
    /// The trigger "no pet to call" of a bot.
    NoPetToCallTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no pet to call", 2) {}

    /// Yes when its target is a beast that it can tame, with enough health.
    bool IsActive() override;
};

/// Two seconds on the ground are enough. While it lies there the core moves nobody.
class FeignDeathOverTrigger : public Trigger
{
public:
    /// The trigger "feign death over" of a bot.
    FeignDeathOverTrigger(PlayerbotAI* botAI) : Trigger(botAI, "feign death over") {}

    /// Yes after two seconds.
    bool IsActive() override;
};

// DoT/Debuff Triggers

/// The enemy does not have Hunter's Mark. In a battleground only for those who hide or carry a flag.
class HuntersMarkTrigger : public DebuffTrigger
{
public:
    /// The trigger for "hunter's mark".
    HuntersMarkTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "hunter's mark", 1, true, 0.5f) {}
    /// Yes when it is gone.
    bool IsActive() override;
};

/// The enemy does not have Explosive Shot.
class ExplosiveShotTrigger : public DebuffTrigger
{
public:
    /// The trigger for "explosive shot".
    ExplosiveShotTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "explosive shot", 1, true) {}
    /// Yes when it is gone, also when the enemy dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Black Arrow, and the bot does not use "trap weave".
class BlackArrowTrigger : public DebuffTrigger
{
public:
    /// The trigger for "black arrow".
    BlackArrowTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "black arrow", 1, true) {}
    /// Yes when it is gone.
    bool IsActive() override;
};

/// The enemy has no sting of the bot.
class HunterNoStingsActiveTrigger : public DebuffTrigger
{
public:
    /// The trigger for "no stings".
    HunterNoStingsActiveTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "no stings") {}
    /// Yes when none is there.
    bool IsActive() override;
};

/// An attacker has no sting of the bot.
class SerpentStingOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    /// The trigger for "serpent sting".
    SerpentStingOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "serpent sting", true) {}
    /// Yes when none is there.
    bool IsActive() override;
};

// Damage/Combat Triggers

/// Never active: there is no question behind it.
class AutoShotTrigger : public Trigger
{
public:
    /// The trigger "auto shot" of a bot.
    AutoShotTrigger(PlayerbotAI* botAI) : Trigger(botAI, "auto shot") {}
};

/// The enemy has a buff that Tranquilizing Shot takes away.
class TargetRemoveEnrageTrigger : public TargetAuraDispelTrigger
{
public:
    /// The trigger for "tranquilizing shot".
    TargetRemoveEnrageTrigger(PlayerbotAI* botAI) : TargetAuraDispelTrigger(botAI, "tranquilizing shot", DISPEL_ENRAGE)
    {
    }
};

/// The enemy has a buff that Tranquilizing Shot takes away.
class TargetRemoveMagicTrigger : public TargetAuraDispelTrigger
{
public:
    /// The trigger for "tranquilizing shot".
    TargetRemoveMagicTrigger(PlayerbotAI* botAI) : TargetAuraDispelTrigger(botAI, "tranquilizing shot", DISPEL_MAGIC) {}
};

/// Immolation Trap is ready.
class ImmolationTrapNoCdTrigger : public SpellNoCooldownTrigger
{
public:
    /// The trigger for "immolation trap".
    ImmolationTrapNoCdTrigger(PlayerbotAI* botAI) : SpellNoCooldownTrigger(botAI, "immolation trap") {}
};

BEGIN_TRIGGER(HuntersPetDeadTrigger, Trigger)
END_TRIGGER()

BEGIN_TRIGGER(HuntersPetLowHealthTrigger, Trigger)
END_TRIGGER()

BEGIN_TRIGGER(HuntersPetMediumHealthTrigger, Trigger)
END_TRIGGER()

BEGIN_TRIGGER(HunterPetNotHappy, Trigger)
END_TRIGGER()

/// Volley still runs, but too few enemies are left for it.
class VolleyChannelCheckTrigger : public Trigger
{
public:
    /// `minEnemies`: from how many on it is worth it.
    VolleyChannelCheckTrigger(PlayerbotAI* botAI, uint32 minEnemies = 2)
        : Trigger(botAI, "volley channel check"), minEnemies(minEnemies)
    {
    }

    /// Yes when there are fewer.
    bool IsActive() override;

protected:
    uint32 minEnemies;
    static const std::set<uint32> VOLLEY_SPELL_IDS;
};

#endif
