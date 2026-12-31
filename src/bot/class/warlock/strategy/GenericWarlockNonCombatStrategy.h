/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICWARLOCKNONCOMBATSTRATEGY_H
#define PLAYERBOTS_GENERICWARLOCKNONCOMBATSTRATEGY_H

#include "NonCombatStrategy.h"

class PlayerbotAI;

/// What a warlock does outside of a fight.
class GenericWarlockNonCombatStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    GenericWarlockNonCombatStrategy(PlayerbotAI* botAI);

    /// Its name: "nc".
    std::string const getName() override { return "nc"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock should have an imp.
class SummonImpStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SummonImpStrategy(PlayerbotAI* botAI);
    /// Its name: "imp".
    virtual std::string const getName() override { return "imp"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock should have a voidwalker.
class SummonVoidwalkerStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SummonVoidwalkerStrategy(PlayerbotAI* botAI);
    /// Its name: "voidwalker".
    virtual std::string const getName() override { return "voidwalker"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock should have a succubus.
class SummonSuccubusStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SummonSuccubusStrategy(PlayerbotAI* botAI);
    /// Its name: "succubus".
    virtual std::string const getName() override { return "succubus"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock should have a felhunter.
class SummonFelhunterStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SummonFelhunterStrategy(PlayerbotAI* botAI);
    /// Its name: "felhunter".
    virtual std::string const getName() override { return "felhunter"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock should have a felguard.
class SummonFelguardStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SummonFelguardStrategy(PlayerbotAI* botAI);
    /// Its name: "felguard".
    virtual std::string const getName() override { return "felguard"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock keeps its soulstone for itself.
class SoulstoneSelfStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SoulstoneSelfStrategy(PlayerbotAI* botAI);
    /// Its name: "ss self".
    virtual std::string const getName() override { return "ss self"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock gives its soulstone to its player.
class SoulstoneMasterStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SoulstoneMasterStrategy(PlayerbotAI* botAI);
    /// Its name: "ss master".
    virtual std::string const getName() override { return "ss master"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock gives its soulstone to a tank.
class SoulstoneTankStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SoulstoneTankStrategy(PlayerbotAI* botAI);
    /// Its name: "ss tank".
    virtual std::string const getName() override { return "ss tank"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock gives its soulstone to a healer, or else to a tank.
class SoulstoneHealerStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    SoulstoneHealerStrategy(PlayerbotAI* botAI);
    /// Its name: "ss healer".
    virtual std::string const getName() override { return "ss healer"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses a spellstone on its weapon.
class UseSpellstoneStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    UseSpellstoneStrategy(PlayerbotAI* botAI);
    /// Its name: "spellstone".
    virtual std::string const getName() override { return "spellstone"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses a firestone on its weapon.
class UseFirestoneStrategy : public NonCombatStrategy
{
public:
    /// The strategy of a bot.
    UseFirestoneStrategy(PlayerbotAI* botAI);
    /// Its name: "firestone".
    virtual std::string const getName() override { return "firestone"; }

public:
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
