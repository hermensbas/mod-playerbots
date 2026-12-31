/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "Chat.h"
#include "ChatCommandTags.h"
#include "PlayerbotAI.h"
#include "PlayerbotCommandHelp.h"
#include "PlayerbotCommands.h"
#include "PlayerbotMgr.h"
#include "ScriptMgr.h"

using namespace Acore::ChatCommands;

/// Gives AzerothCore the list of all ".playerbots" commands.
class playerbots_commandscript : public CommandScript
{
public:
    /// The one "playerbots_commandscript" of a bot.
    playerbots_commandscript() : CommandScript("playerbots_commandscript") {}

    /// All words behind `.playerbots` and `.pb`, who may use them, and whether the console may.
    ChatCommandTable GetCommands() const override
    {
        // The command without a word, or with an unknown one, shows its help.
        static ChatCommandTable playerbotsCommandTable = {
            {"", HandleHelpCommand, SEC_PLAYER, Console::Yes},
            {"bot", PlayerbotCommands::HandleBot, SEC_PLAYER, Console::No},
            {"exec", HandleExecCommand, SEC_GAMEMASTER, Console::Yes},
            {"inspect", HandleInspectCommand, SEC_GAMEMASTER, Console::Yes},
            {"pmon", PlayerbotCommands::HandlePerfMon, SEC_GAMEMASTER, Console::Yes},
            {"rndbot", PlayerbotCommands::HandleRandomBots, SEC_GAMEMASTER, Console::Yes},
            {"travel", PlayerbotCommands::GetTravelTable()},
            {"ah", PlayerbotCommands::GetAuctionHouseTable()},
            {"debug", PlayerbotCommands::GetDebugTable()},
            {"account", PlayerbotCommands::GetAccountTable()},
        };

        static ChatCommandTable commandTable = {
            {"playerbots", playerbotsCommandTable},
            {"pb", playerbotsCommandTable},
        };

        return commandTable;
    }

    /// Shows the main menu of `.playerbots`.
    static bool HandleHelpCommand(ChatHandler* handler, char const* /*args*/)
    {
        PlayerbotCommandHelp::Send(handler, "", "type one of these to see its commands. .pb is short for .playerbots",
                                   PlayerbotCommandHelp::MENU);
        return true;
    }

    /// Sends its own error so the core does not append its generic help text.
    static PlayerbotAI* GetOnlineBotAI(ChatHandler* handler, PlayerIdentifier const& target)
    {
        Player* player = target.GetConnectedPlayer();
        PlayerbotAI* botAI = player ? PlayerbotsMgr::instance().GetPlayerbotAI(player) : nullptr;
        if (!botAI)
        {
            handler->SendErrorMessage("{} is not an online bot", target.GetName());
        }
        return botAI;
    }

    /// From the console or SOAP there is no player object to send the command, so the bot sends it to itself.
    /// The bot's security check always lets a bot command itself.
    static bool HandleExecCommand(ChatHandler* handler, PlayerIdentifier target, Tail command)
    {
        PlayerbotAI* botAI = GetOnlineBotAI(handler, target);
        if (!botAI)
        {
            return false;
        }

        if (command.empty())
        {
            handler->SendErrorMessage(
                "Usage: .playerbots exec <bot> <command> (state-changing commands; "
                "query replies go to the bot's master - use inspect)");
            return false;
        }

        Player* from = handler->GetSession() ? handler->GetSession()->GetPlayer() : botAI->GetBot();
        botAI->HandleCommand(CHAT_MSG_WHISPER, std::string(command), from);
        handler->PSendSysMessage("{}: '{}' sent", target.GetName(), std::string(command));
        return true;
    }

    /// `.playerbots inspect <bot> <what>`: shows what a bot thinks or has.
    static bool HandleInspectCommand(ChatHandler* handler, PlayerIdentifier target, Tail command)
    {
        PlayerbotAI* botAI = GetOnlineBotAI(handler, target);
        if (!botAI)
        {
            return false;
        }

        if (command.empty())
        {
            handler->SendErrorMessage(
                "Usage: .playerbots inspect <bot> <query> (state, position, tpos, "
                "movement, target, hp, strategy, action, values, budget)");
            return false;
        }

        std::string const result = botAI->HandleRemoteCommand(std::string(command));
        handler->PSendSysMessage("{}: {}", target.GetName(), result.empty() ? "<empty>" : result);
        return true;
    }
};

void AddPlayerbotsCommandscripts()
{
    new playerbots_commandscript();
}
