/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SurviveStrategy.h"
#include "Playerbots.h"

namespace
{
// Just above "flee from enemies" (FleeStrategy): first the ability that makes running away work, then the running.
constexpr float ACTION_ESCAPE = ACTION_EMERGENCY - 0.5f;
// Above the damage, the totems and the interrupts, below running away.
constexpr float ACTION_SELF_HEAL = ACTION_EMERGENCY - 5.0f;

/// What to do first, or in place of it, when a heal is not possible.
class SurviveStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    SurviveStrategyActionNodeFactory()
    {
        creators["regrowth"] = &regrowth;
        creators["healing touch"] = &healing_touch;
    }

private:
    /// How to do "regrowth": first "caster form", "healing touch" when it is not possible.
    /// As in cmangos. A druid cannot cast these as a cat, a bear or a moonkin.
    static ActionNode* regrowth(PlayerbotAI* /*botAI*/)
    {
        return new ActionNode("regrowth",
                              /*P*/ {NextAction("caster form")},
                              /*A*/ {NextAction("healing touch")},
                              /*C*/ {});
    }

    /// How to do "healing touch": first "caster form".
    static ActionNode* healing_touch(PlayerbotAI* /*botAI*/)
    {
        return new ActionNode("healing touch",
                              /*P*/ {NextAction("caster form")},
                              /*A*/ {},
                              /*C*/ {});
    }
};
}  // namespace

SurviveStrategy::SurviveStrategy(PlayerbotAI* botAI) : Strategy(botAI)
{
    actionNodeFactories.Add(new SurviveStrategyActionNodeFactory());
}

void SurviveStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    auto const add = [&triggers](std::string const& trigger, std::vector<NextAction> actions)
    { triggers.push_back(new TriggerNode(trigger, std::move(actions))); };

    // The same moments as "flee from enemies".
    auto const addEscape = [&add](std::vector<NextAction> const& actions)
    {
        add("panic", actions);
        add("outnumbered", actions);
    };

    // The racial abilities that give time or health.
    if (botAI->HasSpell("war stomp"))
    {
        add("low health", {NextAction("war stomp", ACTION_SELF_HEAL + 2.0f)});
    }
    if (botAI->HasSpell("gift of the naaru"))
    {
        add("low health", {NextAction("gift of the naaru", ACTION_SELF_HEAL + 0.5f)});
    }

    // It ends the fight, so before a fear, and after the better ones of the classes, such as Vanish.
    if (botAI->HasSpell("shadowmeld"))
    {
        add("critical health", {NextAction("shadowmeld", ACTION_EMERGENCY + 0.2f)});
    }

    switch (botAI->GetBot()->getClass())
    {
        case CLASS_WARRIOR:
            add("critical health", {NextAction("shield wall", ACTION_EMERGENCY + 2.0f),
                                    NextAction("intimidating shout", ACTION_EMERGENCY)});
            break;
        case CLASS_HUNTER:
            // After the trap the bot steps back from the slowed enemies (EnemyTooCloseForAutoShotTrigger).
            add("enemy within melee", {NextAction("frost trap", ACTION_INTERRUPT - 2.0f)});
            break;
        case CLASS_PALADIN:
            // cmangos RetributionPaladinStrategy: before Divine Shield.
            add("critical health", {NextAction("repentance", ACTION_EMERGENCY + 0.5f)});
            // The stun gives the time for the heal.
            add("low health",
                {NextAction("hammer of justice", ACTION_SELF_HEAL + 1.0f), NextAction("holy light", ACTION_SELF_HEAL)});
            break;
        case CLASS_ROGUE:
            // cmangos RogueStrategy. There Blind goes first; here Vanish does, because it also ends the fight with the
            // other attackers.
            // The first strike out of stealth stuns the enemy for four seconds. The bot is seldom behind it.
            add("high energy available", {NextAction("cheap shot", ACTION_HIGH + 8.0f)});
            add("low health", {NextAction("evasion", ACTION_EMERGENCY)});
            add("critical health",
                {NextAction("vanish", ACTION_EMERGENCY + 1.0f), NextAction("blind", ACTION_EMERGENCY + 0.5f)});
            addEscape({NextAction("sprint", ACTION_ESCAPE)});
            break;
        case CLASS_PRIEST:
            add("low health",
                {NextAction("psychic scream", ACTION_EMERGENCY), NextAction("flash heal", ACTION_SELF_HEAL)});
            break;
        case CLASS_DEATH_KNIGHT:
            add("low health",
                {NextAction("icebound fortitude", ACTION_EMERGENCY), NextAction("death strike", ACTION_SELF_HEAL)});
            add("critical health",
                {NextAction("death pact", ACTION_EMERGENCY + 1.0f), NextAction("raise dead", ACTION_EMERGENCY + 0.5f)});
            break;
        case CLASS_SHAMAN:
            add("low health", {NextAction("stoneclaw totem", ACTION_SELF_HEAL + 1.0f),
                               NextAction("lesser healing wave", ACTION_SELF_HEAL),
                               NextAction("healing wave", ACTION_SELF_HEAL - 0.5f)});
            addEscape({NextAction("earthbind totem", ACTION_ESCAPE)});
            break;
        case CLASS_MAGE:
            // cmangos MageStrategy: the last hit without a cast time.
            add("target critical health", {NextAction("fire blast", ACTION_HIGH + 1.0f)});
            addEscape({NextAction("frost nova", ACTION_ESCAPE)});
            break;
        case CLASS_WARLOCK:
            add("critical health",
                {NextAction("death coil", ACTION_EMERGENCY + 1.0f), NextAction("howl of terror", ACTION_EMERGENCY)});
            // The Voidwalker casts it, so it costs the bot no time.
            add("low health", {NextAction("sacrifice", ACTION_EMERGENCY + 2.0f)});
            // Above the curses and the other spells over time, which a warlock has on the enemy by then.
            add("low health", {NextAction("drain life", ACTION_HIGH + 1.0f)});
            addEscape({NextAction("howl of terror", ACTION_ESCAPE)});
            break;
        case CLASS_DRUID:
            add("low health", {NextAction("regrowth", ACTION_SELF_HEAL)});
            addEscape({NextAction("dash", ACTION_ESCAPE), NextAction("travel form", ACTION_ESCAPE - 0.1f)});
            break;
        default:
            break;
    }
}

SelfHealStrategy::SelfHealStrategy(PlayerbotAI* botAI) : Strategy(botAI)
{
    actionNodeFactories.Add(new SurviveStrategyActionNodeFactory());
}

void SelfHealStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    std::string const low = "low health without healer";
    switch (botAI->GetBot()->getClass())
    {
        case CLASS_PALADIN:
            triggers.push_back(new TriggerNode(low, {NextAction("holy light", ACTION_SELF_HEAL)}));
            break;
        case CLASS_PRIEST:
            triggers.push_back(new TriggerNode(low, {NextAction("flash heal", ACTION_SELF_HEAL)}));
            break;
        case CLASS_SHAMAN:
            triggers.push_back(new TriggerNode(low, {NextAction("lesser healing wave", ACTION_SELF_HEAL),
                                                     NextAction("healing wave", ACTION_SELF_HEAL - 0.5f)}));
            break;
        case CLASS_DRUID:
            triggers.push_back(new TriggerNode(low, {NextAction("regrowth", ACTION_SELF_HEAL)}));
            break;
        case CLASS_ROGUE:
            triggers.push_back(new TriggerNode(
                low, {NextAction("blind", ACTION_SELF_HEAL), NextAction("vanish", ACTION_SELF_HEAL - 0.5f)}));
            break;
        default:
            break;
    }
}
