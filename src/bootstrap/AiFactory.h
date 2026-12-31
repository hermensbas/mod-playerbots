/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AIFACTORY_H
#define PLAYERBOTS_AIFACTORY_H

#include "Common.h"
#include <map>

class AiObjectContext;
class Engine;
class Player;
class PlayerbotAI;
class ReactionEngine;

enum BotRoles : uint8;

/// Makes the engines of a bot, with the strategies that fit its class and talents.
class AiFactory
{
public:
    /// Makes the lists of names for the class of this bot.
    static AiObjectContext* createAiObjectContext(Player* player, PlayerbotAI* botAI);
    /// Makes the engine for fights.
    static Engine* createCombatEngine(Player* player, PlayerbotAI* const facade, AiObjectContext* aiObjectContext);
    /// Makes the engine for the time outside of fights.
    static Engine* createNonCombatEngine(Player* player, PlayerbotAI* const facade, AiObjectContext* aiObjectContext);
    /// Makes the engine for a dead bot.
    static Engine* createDeadEngine(Player* player, PlayerbotAI* const facade, AiObjectContext* aibjectContext);
    /// Makes the engine for what cannot wait.
    static ReactionEngine* createReactionEngine(Player* player, PlayerbotAI* const facade,
                                                AiObjectContext* aiObjectContext);
    /// Adds what a bot of this class and build does outside of a fight.
    static void AddDefaultNonCombatStrategies(Player* player, PlayerbotAI* const facade, Engine* nonCombatEngine);
    /// Adds what a dead bot does.
    static void AddDefaultDeadStrategies(Player* player, PlayerbotAI* const facade, Engine* deadEngine);
    /// Adds what a bot of this class and build does in a fight.
    static void AddDefaultCombatStrategies(Player* player, PlayerbotAI* const facade, Engine* engine);
    /// Adds what a bot does at once, by the settings.
    static void AddDefaultReactionStrategies(Player* player, PlayerbotAI* const facade, ReactionEngine* reactionEngine);

    /// The tree in which it has the most talents: 0, 1 or 2. Below level 10 the usual one of its class.
    static uint8 GetPlayerSpecTab(Player* player);
    /// How many talents it has in each tree.
    static std::map<uint8, uint32> GetPlayerSpecTabs(Player* player);
    /// The short name of its build, such as "destro".
    static std::string GetPlayerSpecName(Player* player);
    /// From the original mod-playerbots: a bot with the build of a cat, on a level where it only has Bear Form.
    static bool IsCatWithoutCatForm(Player* player);

    /// The bot of a player that stays with its player in a battleground, and does not go for the flags and the bases.
    static bool FollowsMasterInBattleground(Player* player, PlayerbotAI* botAI);
};

#endif
