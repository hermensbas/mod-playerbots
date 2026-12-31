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
    static AiObjectContext* createAiObjectContext(Player* player, PlayerbotAI* botAI);
    static Engine* createCombatEngine(Player* player, PlayerbotAI* const facade, AiObjectContext* aiObjectContext);
    static Engine* createNonCombatEngine(Player* player, PlayerbotAI* const facade, AiObjectContext* aiObjectContext);
    static Engine* createDeadEngine(Player* player, PlayerbotAI* const facade, AiObjectContext* aibjectContext);
    static ReactionEngine* createReactionEngine(Player* player, PlayerbotAI* const facade,
                                                AiObjectContext* aiObjectContext);
    static void AddDefaultNonCombatStrategies(Player* player, PlayerbotAI* const facade, Engine* nonCombatEngine);
    static void AddDefaultDeadStrategies(Player* player, PlayerbotAI* const facade, Engine* deadEngine);
    static void AddDefaultCombatStrategies(Player* player, PlayerbotAI* const facade, Engine* engine);
    static void AddDefaultReactionStrategies(Player* player, PlayerbotAI* const facade, ReactionEngine* reactionEngine);

    static uint8 GetPlayerSpecTab(Player* player);
    static std::map<uint8, uint32> GetPlayerSpecTabs(Player* player);
    static std::string GetPlayerSpecName(Player* player);
    /// From the original mod-playerbots: a bot with the build of a cat, on a level where it only has Bear Form.
    static bool IsCatWithoutCatForm(Player* player);

    /// The bot of a player that stays with its player in a battleground, and does not go for the flags and the bases.
    static bool FollowsMasterInBattleground(Player* player, PlayerbotAI* botAI);
};

#endif
