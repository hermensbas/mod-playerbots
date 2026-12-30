/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DruidCatActions.h"

#include "Playerbots.h"
#include <algorithm>

bool DruidUnstealthAction::Execute(Event /*event*/)
{
    botAI->RemoveAura("prowl");
    return true;
}

bool CastCowerAction::isUseful()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return CastBuffSpellAction::isUseful() && !(target && target->IsPlayer());  // players have no threat
}

bool CastProwlAction::isPossible()
{
    constexpr uint32 FLAGS[] = {/*Warsong*/ 23333, /*Silverwing*/ 23335, /*Eye of the Storm*/ 34976};
    return std::ranges::none_of(FLAGS, [this](uint32 spellId) { return bot->HasAura(spellId); }) &&
           CastBuffSpellAction::isPossible();
}
