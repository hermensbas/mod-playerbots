/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CharacterCache.h"
#include "Opcodes.h"
#include "PlayerbotMgr.h"
#include "ScriptMgr.h"
#include "ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"

/// A player can log in with a character that is online as a bot. The core does not look for a bot, and would load the
/// character a second time. In cmangos the core gives the character of the bot to the player.
class PlayerbotsSecureLoginServerScript : public ServerScript
{
public:
    /// The one "PlayerbotsSecureLoginServerScript" of a bot.
    PlayerbotsSecureLoginServerScript()
        : ServerScript("PlayerbotsSecureLoginServerScript", {SERVERHOOK_CAN_PACKET_RECEIVE})
    {
    }

    /// Comes just before the core handles the packet. For a login that is in the world thread.
    bool CanPacketReceive(WorldSession* session, WorldPacket const& packet) override
    {
        if (packet.GetOpcode() != CMSG_PLAYER_LOGIN || packet.size() < sizeof(uint64))
        {
            return true;
        }

        WorldPacket login(packet);
        login.rpos(0);
        ObjectGuid guid;
        login >> guid;
        // The core refuses the login with a character of another account.
        if (sCharacterCache->GetCharacterAccountIdByGuid(guid) == session->GetAccountId())
        {
            PlayerbotHolder::MakeWayForPlayer(guid);
        }
        return true;
    }
};

/// Registers the script.
void AddPlayerbotsSecureLoginScripts()
{
    new PlayerbotsSecureLoginServerScript();
}
