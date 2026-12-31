/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGMULTIPLIERS_H
#define PLAYERBOTS_NEWRPGMULTIPLIERS_H

#include "Multiplier.h"

/// Drops "attack anything" while a giver the current RPG status would visit is nearby, so the status action runs.
class NewRpgQuestGiverMultiplier : public Multiplier
{
public:
    /// The multiplier "new rpg quest giver" of a bot.
    NewRpgQuestGiverMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "new rpg quest giver") {}

    /// 0 for "attack anything" while there is a quest giver to visit, else 1.
    float GetValue(Action* action) override;
};

/// Drops the RPG actions and "attack anything" while the bot has little health or mana, so it eats and drinks
/// first. Without food it waits until the health and mana come back by themselves. In deep water, where it cannot sit
/// down, only "attack anything" is dropped.
class NewRpgRestMultiplier : public Multiplier
{
public:
    /// The multiplier "new rpg rest" of a bot.
    NewRpgRestMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "new rpg rest") {}

    /// 0 for what has to wait until the bot has eaten and drunk, else 1.
    float GetValue(Action* action) override;
};

#endif
