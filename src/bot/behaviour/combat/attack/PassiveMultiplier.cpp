/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PassiveMultiplier.h"
#include "Action.h"
#include "GenericSpellActions.h"
#include "Playerbots.h"
#include "SpellMgr.h"
#include <algorithm>
#include <array>
#include <string>
#include <string_view>

namespace
{
constexpr std::array<std::string_view, 12> ALLOWED_ACTIONS = {
    "co",      "nc",          "save ai",           "load ai",
    "list ai", "reset botAI", "check mount state", "accept invitation",
    "join",    "lfg",         "area trigger",      "reach area trigger"};
constexpr std::array<std::string_view, 4> ALLOWED_PARTS = {"follow", "move from group", "stay", "chat shortcut"};
}  // namespace

PassiveMultiplier::PassiveMultiplier(PlayerbotAI* botAI) : Multiplier(botAI, "passive") {}

float PassiveMultiplier::GetValue(Action* action)
{
    if (!action)
    {
        return 1.0f;
    }

    std::string const name = action->getName();

    bool const isAllowed = std::ranges::find(ALLOWED_ACTIONS, name) != ALLOWED_ACTIONS.end() ||
                           std::ranges::any_of(ALLOWED_PARTS, [&name](std::string_view part)
                                               { return name.find(part) != std::string::npos; });
    if (isAllowed)
    {
        return 1.0f;
    }

    // From cmangos: what takes no time goes on the run too.
    CastSpellAction* cast = dynamic_cast<CastSpellAction*>(action);
    SpellInfo const* spell = cast ? sSpellMgr->GetSpellInfo(AI_VALUE2(uint32, "spell id", cast->getSpell())) : nullptr;
    return spell && !spell->IsChanneled() && !spell->CalcCastTime(bot) ? 1.0f : 0.0f;
}
