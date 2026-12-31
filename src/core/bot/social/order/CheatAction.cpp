/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CheatAction.h"
#include "Playerbots.h"

bool CheatAction::Execute(Event event)
{
    // As in cmangos: a bot with endless health or gold is not for every player.
    Player const* requester = event.getOwner() ? event.getOwner() : GetMaster();
    if (!requester || requester->GetSession()->GetSecurity() < SEC_GAMEMASTER)
    {
        botAI->TellError("Only a game master can use this command");
        return false;
    }

    std::string const param = event.getParam();

    uint32 cheatMask = (uint32)botAI->GetCheat();

    std::vector<std::string> splitted = split(param, ',');
    for (std::vector<std::string>::iterator i = splitted.begin(); i != splitted.end(); i++)
    {
        char const* name = i->c_str();
        switch (name[0])
        {
            case '+':
                cheatMask |= (uint32)GetCheatMask(name + 1);
                break;
            case '-':
                cheatMask &= ~(uint32)GetCheatMask(name + 1);
                break;
            case '?':
                ListCheats();
                return true;
        }
    }

    botAI->SetCheat(BotCheatMask(cheatMask));

    return true;
}

BotCheatMask CheatAction::GetCheatMask(std::string const cheat)
{
    if (cheat == "taxi")
    {
        return BotCheatMask::taxi;
    }

    if (cheat == "gold")
    {
        return BotCheatMask::gold;
    }

    if (cheat == "health")
    {
        return BotCheatMask::health;
    }

    if (cheat == "mana")
    {
        return BotCheatMask::mana;
    }

    if (cheat == "power")
    {
        return BotCheatMask::power;
    }

    if (cheat == "raid")
    {
        return BotCheatMask::raid;
    }

    if (cheat == "food")
    {
        return BotCheatMask::food;
    }

    if (cheat == "item")
    {
        return BotCheatMask::item;
    }

    if (cheat == "glyph")
    {
        return BotCheatMask::glyph;
    }

    return BotCheatMask::none;
}

std::string const CheatAction::GetCheatName(BotCheatMask cheatMask)
{
    switch (cheatMask)
    {
        case BotCheatMask::taxi:
            return "taxi";
        case BotCheatMask::gold:
            return "gold";
        case BotCheatMask::health:
            return "health";
        case BotCheatMask::mana:
            return "mana";
        case BotCheatMask::power:
            return "power";
        case BotCheatMask::raid:
            return "raid";
        case BotCheatMask::food:
            return "food";
        case BotCheatMask::item:
            return "item";
        case BotCheatMask::glyph:
            return "glyph";
        case BotCheatMask::breath:
            return "breath";
        default:
            return "none";
    }
}

void CheatAction::ListCheats()
{
    std::ostringstream out;
    for (int i = 0; i < log2((uint32)BotCheatMask::maxMask); i++)
    {
        BotCheatMask cheatMask = BotCheatMask(1 << i);
        if ((uint32)cheatMask & (uint32)sPlayerbotAIConfig.BotCheatMask)
        {
            out << "[conf:" << GetCheatName(BotCheatMask(cheatMask)) << "]";
        }
        else if (botAI->HasCheat(cheatMask))
        {
            out << "[" << GetCheatName(BotCheatMask(cheatMask)) << "]";
        }
    }

    botAI->TellMasterNoFacing(out.str().empty() ? "I have no cheats" : out.str());
}
