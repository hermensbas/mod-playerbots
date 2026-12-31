/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DRUIDTRIGGERS_H
#define PLAYERBOTS_DRUIDTRIGGERS_H

#include "CureTriggers.h"
#include "GenericTriggers.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "RtiTriggers.h"
#include "SharedDefines.h"
#include "Trigger.h"
#include <set>

inline constexpr uint32 AURA_OMEN_OF_CLARITY = 16864;
inline constexpr uint32 SPELL_TREE_OF_LIFE = 33891;

class PlayerbotAI;

/// A member does not have Mark of the Wild.
class MarkOfTheWildOnPartyTrigger : public BuffOnPartyTrigger
{
public:
    /// The trigger for "mark of the wild".
    MarkOfTheWildOnPartyTrigger(PlayerbotAI* botAI) : BuffOnPartyTrigger(botAI, "mark of the wild", 8 * IN_MILLISECONDS)
    {
    }
};

/// The bot has neither Mark of the Wild nor Gift of the Wild.
class MarkOfTheWildTrigger : public BuffTrigger
{
public:
    /// The trigger for "mark of the wild".
    MarkOfTheWildTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "mark of the wild", 8 * IN_MILLISECONDS) {}

    /// Yes when both are gone.
    bool IsActive() override;
};

/// The main tank does not have Thorns.
class ThornsOnMainTankTrigger : public BuffOnMainTankTrigger
{
public:
    /// The trigger for "thorns".
    ThornsOnMainTankTrigger(PlayerbotAI* botAI) : BuffOnMainTankTrigger(botAI, "thorns", false, 4 * IN_MILLISECONDS) {}
};

/// The bot does not have Thorns.
class ThornsTrigger : public BuffTrigger
{
public:
    /// The trigger for "thorns".
    ThornsTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "thorns", 4 * IN_MILLISECONDS) {}

    /// Yes when it is gone.
    bool IsActive() override;
};

/// The bot has Clearcasting.
class ClearcastingTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "clearcasting".
    ClearcastingTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "clearcasting") {}
};

/// The bot has Predator's Swiftness.
class PredatorsSwiftnessTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "predator's swiftness".
    PredatorsSwiftnessTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "predator's swiftness") {}
};

/// The next spell of the bot has no cast time.
class NaturesSwiftnessActiveTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "nature's swiftness".
    NaturesSwiftnessActiveTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "nature's swiftness") {}
    /// Yes when it is so.
    bool IsActive() override { return botAI->HasAura("nature's swiftness", bot); }
};

/// The enemy does not have Rake, and the cat does not hide.
class RakeTrigger : public DebuffTrigger
{
public:
    /// The trigger for "rake".
    RakeTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "rake", 1, true) {}
    /// Yes when it is gone.
    bool IsActive() override { return !botAI->HasAura("prowl", bot) && DebuffTrigger::IsActive(); }
};

/// The enemy does not have Insect Swarm.
class InsectSwarmTrigger : public DebuffTrigger
{
public:
    /// The trigger for "insect swarm".
    InsectSwarmTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "insect swarm", 1, true) {}
};

/// An attacker does not have Insect Swarm.
class InsectSwarmOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    /// The trigger for "insect swarm".
    InsectSwarmOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "insect swarm", true) {}
    /// Yes when it is gone, also when the attacker dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Moonfire.
class MoonfireTrigger : public DebuffTrigger
{
public:
    /// The trigger for "moonfire".
    MoonfireTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "moonfire", 1, true) {}
};

/// An attacker does not have Moonfire.
class MoonfireOnAttackerTrigger : public DebuffOnAttackerTrigger
{
public:
    /// The trigger for "moonfire".
    MoonfireOnAttackerTrigger(PlayerbotAI* botAI) : DebuffOnAttackerTrigger(botAI, "moonfire", true) {}
    /// Yes when it is gone, also when the attacker dies soon.
    bool IsActive() override { return BuffTrigger::IsActive(); }
};

/// The enemy does not have Faerie Fire. Of the players only rogues and druids, who can hide.
class FaerieFireTrigger : public DebuffTrigger
{
public:
    /// The trigger for "faerie fire".
    FaerieFireTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "faerie fire", 1, false, 25.0f) {}
    /// Yes when it is gone.
    bool IsActive() override;
};

/// Faerie Fire for a bear or a cat: a bear uses it all the time for threat.
class FaerieFireFeralTrigger : public DebuffTrigger
{
public:
    /// The trigger for "faerie fire (feral)".
    FaerieFireFeralTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "faerie fire (feral)") {}

    /// Yes for a bear in each turn, for a cat when it is gone.
    bool IsActive() override
    {
        if (!bot->IsInCombat())
        {
            return false;
        }

        // Bear: every cast generates immediate threat/damage for free — spam it
        if (botAI->HasAnyAuraOf(bot, "bear form", "dire bear form", nullptr))
        {
            Unit* target = GetTarget();
            return target && target->IsAlive() && target->IsInWorld();
        }

        if (!botAI->HasAura("cat form", bot))
        {
            return false;
        }

        if (botAI->HasAura("prowl", bot))
        {
            return false;
        }

        // Cat with Omen of Clarity: spam to fish for Clearcasting procs
        if (bot->HasAura(AURA_OMEN_OF_CLARITY))
        {
            Unit* target = GetTarget();
            return target && target->IsAlive() && target->IsInWorld();
        }

        // Cat without Omen of Clarity: apply as a normal debuff, don't reapply
        return DebuffTrigger::IsActive();
    }
};

/// The enemy casts something that Bash can stop.
class BashInterruptSpellTrigger : public InterruptSpellTrigger
{
public:
    /// The trigger for "bash".
    BashInterruptSpellTrigger(PlayerbotAI* botAI) : InterruptSpellTrigger(botAI, "bash") {}
};

/// The fight is hard enough for Berserk.
class BerserkTrigger : public BoostTrigger
{
public:
    /// The trigger "berserk" of a bot.
    BerserkTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "berserk") {}
};

/// The bot has Berserk.
class BerserkActiveTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "berserk".
    BerserkActiveTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "berserk") {}
};

/// The bot does not have Savage Roar, or it ends soon.
class SavageRoarTrigger : public BuffTrigger
{
public:
    /// The trigger for "savage roar".
    SavageRoarTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "savage roar") {}
};

/// An enemy with the icon for it should be taken out of the fight with Entangling Roots.
class EntanglingRootsTrigger : public RtiCcTrigger
{
public:
    /// The trigger "entangling roots" of a bot.
    EntanglingRootsTrigger(PlayerbotAI* botAI) : RtiCcTrigger(botAI, "entangling roots") {}
};

/// A player without mana runs after the bot: roots hold them.
class EntanglingRootsKiteTrigger : public DebuffTrigger
{
public:
    /// The trigger for "entangling roots".
    EntanglingRootsKiteTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "entangling roots") {}

    /// Yes against such a player, when few others attack.
    bool IsActive() override;
};

/// An enemy with the icon for it should be taken out of the fight with Hibernate.
class HibernateTrigger : public RtiCcTrigger
{
public:
    /// The trigger "hibernate" of a bot.
    HibernateTrigger(PlayerbotAI* botAI) : RtiCcTrigger(botAI, "hibernate") {}
};

/// Against a second enemy player, as a mage does with Polymorph.
class CyclonePlayerTrigger : public HasCcTargetTrigger
{
public:
    /// The trigger "cyclone" of a bot.
    CyclonePlayerTrigger(PlayerbotAI* botAI) : HasCcTargetTrigger(botAI, "cyclone") {}
    /// Yes when there is one on whom it still works.
    bool IsActive() override;
};

/// An enemy with the icon for it should be taken out of the fight with Cyclone.
class CycloneTrigger : public RtiCcTrigger
{
public:
    /// The trigger "cyclone" of a bot.
    CycloneTrigger(PlayerbotAI* botAI) : RtiCcTrigger(botAI, "cyclone") {}
};

/// A member has a poison that Cure Poison takes away.
class PartyMemberCurePoisonTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "cure poison" of a bot.
    PartyMemberCurePoisonTrigger(PlayerbotAI* botAI) : PartyMemberNeedCureTrigger(botAI, "cure poison", DISPEL_POISON)
    {
    }
};

/// The bot is no bear.
class BearFormTrigger : public BuffTrigger
{
public:
    /// The trigger for "bear form".
    BearFormTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "bear form") {}

    /// Yes when it is none.
    bool IsActive() override;
};

/// The bot is no cat.
class CatFormTrigger : public BuffTrigger
{
public:
    /// The trigger for "cat form".
    CatFormTrigger(PlayerbotAI* botAI) : BuffTrigger(botAI, "cat form") {}

    /// Yes when it is none.
    bool IsActive() override;
};

/// The bot swims under water, and is no seal.
class AquaticFormTrigger : public Trigger
{
public:
    /// The trigger "aquatic form" of a bot.
    AquaticFormTrigger(PlayerbotAI* botAI) : Trigger(botAI, "aquatic form") {}

    /// Yes outside of a fight.
    bool IsActive() override;
};

/// The core takes the form off on land. In the water a druid could not cast a single spell at its enemy.
class AquaticFormInCombatTrigger : public Trigger
{
public:
    /// The trigger "aquatic form in combat" of a bot.
    AquaticFormInCombatTrigger(PlayerbotAI* botAI) : Trigger(botAI, "aquatic form in combat") {}
    /// Yes when it fights as a seal.
    bool IsActive() override;
};

/// From cmangos ("rooted"): a change of the form frees a druid from roots and slows.
class SnaredInFormTrigger : public Trigger
{
public:
    /// The trigger "snared in form" of a bot.
    SnaredInFormTrigger(PlayerbotAI* botAI) : Trigger(botAI, "snared in form", 2) {}

    /// Yes when the bot does not reach its enemy.
    bool IsActive() override;
};

/// The bot has Eclipse (solar).
class EclipseSolarTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "eclipse (solar)".
    EclipseSolarTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "eclipse (solar)") {}
};

/// The bot has Eclipse (lunar).
class EclipseLunarTrigger : public HasAuraTrigger
{
public:
    /// The trigger for "eclipse (lunar)".
    EclipseLunarTrigger(PlayerbotAI* botAI) : HasAuraTrigger(botAI, "eclipse (lunar)") {}
};

/// A healer of the enemy casts something that Bash can stop.
class BashInterruptEnemyHealerSpellTrigger : public InterruptEnemyHealerTrigger
{
public:
    /// The trigger for "bash".
    BashInterruptEnemyHealerSpellTrigger(PlayerbotAI* botAI) : InterruptEnemyHealerTrigger(botAI, "bash") {}
};

/// A member has a curse that Remove Curse takes away.
class DruidPartyMemberRemoveCurseTrigger : public PartyMemberNeedCureTrigger
{
public:
    /// The trigger "druid remove curse" of a bot.
    DruidPartyMemberRemoveCurseTrigger(PlayerbotAI* botAI)
        : PartyMemberNeedCureTrigger(botAI, "druid remove curse", DISPEL_CURSE)
    {
    }
};

/// Starfall is ready.
class StarfallTrigger : public SpellNoCooldownTrigger
{
public:
    /// The trigger for "starfall".
    StarfallTrigger(PlayerbotAI* botAI) : SpellNoCooldownTrigger(botAI, "starfall") {}
};

/// The fight is hard enough for Force of Nature.
class ForceOfNatureTrigger : public BoostTrigger
{
public:
    /// The trigger "force of nature" of a bot.
    ForceOfNatureTrigger(PlayerbotAI* botAI) : BoostTrigger(botAI, "force of nature") {}
};

/// A bear fights, and can use Mangle.
class MangleBearTrigger : public DebuffTrigger
{
public:
    /// The trigger for "mangle (bear)".
    MangleBearTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "mangle (bear)") {}

    /// Yes when both are so.
    bool IsActive() override
    {
        if (!bot->IsInCombat() || !botAI->HasAnyAuraOf(bot, "bear form", "dire bear form", nullptr))
        {
            return false;
        }
        Unit* target = GetTarget();
        return target && target->IsAlive() && target->IsInWorld();
    }
};

/// The enemy of a bear needs Lacerate: more of it, or again.
class LacerateTrigger : public DebuffTrigger
{
public:
    /// The trigger for "lacerate".
    LacerateTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "lacerate") {}

    /// Yes with fewer than five, or when it ends within 6 seconds.
    bool IsActive() override
    {
        if (!bot->IsInCombat() || !botAI->HasAnyAuraOf(bot, "bear form", "dire bear form", nullptr))
        {
            return false;
        }

        Unit* target = GetTarget();
        if (!target || !target->IsAlive() || !target->IsInWorld())
        {
            return false;
        }

        Aura* lacerate = botAI->GetAura("lacerate", target, false, false);
        if (!lacerate)
        {
            return true;
        }

        if (lacerate->GetStackAmount() < 5)
        {
            return true;
        }

        return lacerate->GetDuration() <= 6000;
    }
};

/// The enemy has neither Demoralizing Roar nor something like it.
class DemoralizeRoarTrigger : public DebuffTrigger
{
public:
    /// The trigger for "demoralizing roar".
    DemoralizeRoarTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "demoralizing roar") {}

    /// Yes when none of them is there.
    bool IsActive() override
    {
        return DebuffTrigger::IsActive() && !botAI->HasAura("curse of weakness", GetTarget(), false, false) &&
               !botAI->HasAura("demoralizing shout", GetTarget(), false, false) &&
               !botAI->HasAura("vindication", GetTarget(), false, false);
    }
};

/// The enemy has neither Mangle nor something like it.
class MangleCatTrigger : public DebuffTrigger
{
public:
    /// The trigger for "mangle (cat)".
    MangleCatTrigger(PlayerbotAI* botAI) : DebuffTrigger(botAI, "mangle (cat)", 1, false, 0.0f) {}
    /// Yes when none of them is there. Not while the cat hides.
    bool IsActive() override
    {
        if (botAI->HasAura("prowl", bot))
        {
            return false;
        }
        return DebuffTrigger::IsActive() && !botAI->HasAura("mangle (bear)", GetTarget(), false, false, -1, true) &&
               !botAI->HasAura("trauma", GetTarget(), false, false, -1, true);
    }
};

/// Five combo points, and Savage Roar and Rip last long enough for Ferocious Bite.
class FerociousBiteTimeTrigger : public Trigger
{
public:
    /// The trigger "ferocious bite time" of a bot.
    FerociousBiteTimeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "ferocious bite time") {}
    /// Yes when both last for 10 seconds or longer.
    bool IsActive() override
    {
        Unit* target = AI_VALUE(Unit*, "current target");
        if (!target)
        {
            return false;
        }

        uint8 cp = AI_VALUE2(uint8, "combo", "current target");
        if (cp < 5)
        {
            return false;
        }

        Aura* roar = botAI->GetAura("savage roar", bot);
        bool roarCheck = !roar || roar->GetDuration() > 10000;
        if (!roarCheck)
        {
            return false;
        }

        Aura* rip = botAI->GetAura("rip", target, true);
        bool ripCheck = !rip || rip->GetDuration() > 10000;
        if (!ripCheck)
        {
            return false;
        }

        return true;
    }
};

/// The enemy dies soon: time for Ferocious Bite.
class FerociousBiteExecuteTrigger : public Trigger
{
public:
    /// The trigger "ferocious bite execute" of a bot.
    FerociousBiteExecuteTrigger(PlayerbotAI* botAI) : Trigger(botAI, "ferocious bite execute") {}
    /// Yes when it has few health left, and there are enough points.
    bool IsActive() override
    {
        Unit* target = AI_VALUE(Unit*, "current target");
        if (!target || !target->IsAlive())
        {
            return false;
        }

        if (!botAI->HasSpell("ferocious bite"))
        {
            return false;
        }

        if (AI_VALUE2(uint8, "combo", "current target") < 1)
        {
            return false;
        }

        if (target->GetHealthPct() >= 25.0f)
        {
            return false;
        }

        if (target->GetHealth() >= 20000)
        {
            return false;
        }

        return true;
    }
};

/// The bot casts Hurricane, but too few enemies stand in it.
class HurricaneChannelCheckTrigger : public Trigger
{
public:
    /// `minEnemies`: from how many on it is worth it.
    HurricaneChannelCheckTrigger(PlayerbotAI* botAI, uint32 minEnemies = 3)
        : Trigger(botAI, "hurricane channel check"), minEnemies(minEnemies)
    {
    }

    /// Yes when there are fewer.
    bool IsActive() override;

protected:
    uint32 minEnemies;
    static const std::set<uint32> HURRICANE_SPELL_IDS;
};

/// The healer has no order to fight along.
class NoHealerDpsStrategyTrigger : public Trigger
{
public:
    /// The trigger "no healer dps strategy" of a bot.
    NoHealerDpsStrategyTrigger(PlayerbotAI* botAI) : Trigger(botAI, "no healer dps strategy") {}

    /// Yes without the strategy "healer dps".
    bool IsActive() override { return !botAI->HasStrategy("healer dps", BOT_STATE_COMBAT); }
};

/// Blanketing and healer dps compete for a druid in tree form, so healer dps does not take effect
/// for a grouped resto druid with tree form.
class HealerShouldAttackAndNotBlanketingTrigger : public HealerShouldAttackTrigger
{
public:
    /// For one bot.
    HealerShouldAttackAndNotBlanketingTrigger(PlayerbotAI* botAI) : HealerShouldAttackTrigger(botAI) {}

    /// Its name: "healer should attack and not blanketing".
    std::string const getName() override { return "healer should attack and not blanketing"; }
    /// Yes when it has time, and is no tree.
    bool IsActive() override;
};

/// In a raid: there is a member for the next heal over time.
class BlanketHotTrigger : public Trigger
{
public:
    /// `spell`: the heal.
    BlanketHotTrigger(PlayerbotAI* botAI, std::string const& name, std::string const& spell)
        : Trigger(botAI, name), _spell(spell)
    {
    }

    /// The next member.
    Unit* GetTarget() override;
    /// Yes when there is one.
    bool IsActive() override;

private:
    std::string _spell;
};

/// An enemy is near, and the cat can hide.
class ProwlTrigger : public Trigger
{
public:
    /// The trigger "prowl" of a bot.
    ProwlTrigger(PlayerbotAI* botAI) : Trigger(botAI, "prowl") {}

    /// Yes when it does not hide yet, it is ready, and an enemy is near enough.
    bool IsActive() override;
};

/// The enemy is gone, and the druid walks on.
class DruidUnstealthTrigger : public Trigger
{
public:
    /// The trigger "unstealth" of a bot.
    DruidUnstealthTrigger(PlayerbotAI* botAI) : Trigger(botAI, "unstealth", 2) {}

    /// Yes when nobody is near and its player is far away.
    bool IsActive() override;
};

#endif
