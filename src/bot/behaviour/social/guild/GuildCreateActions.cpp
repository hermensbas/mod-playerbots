/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GuildCreateActions.h"

#include <algorithm>

#include "ArenaTeam.h"
#include "BudgetValues.h"
#include "DBCStores.h"
#include "Event.h"
#include "GuildMgr.h"
#include "PetitionMgr.h"
#include "Playerbots.h"
#include "RandomPlayerbotFactory.h"
#include "ServerFacade.h"
#include "SharedDefines.h"
#include "WorldConfig.h"

bool BuyPetitionAction::Execute(Event /*event*/)
{
    GuidVector vendors = botAI->GetAiObjectContext()->GetValue<GuidVector>("nearest npcs")->Get();
    for (GuidVector::iterator i = vendors.begin(); i != vendors.end(); ++i)
    {
        ObjectGuid vendorguid = *i;
        // Another petitioner only has the charters of arena teams.
        Creature* pCreature = bot->GetNPCIfCanInteractWith(vendorguid, UNIT_NPC_FLAG_PETITIONER);
        if (!pCreature || !pCreature->IsTabardDesigner())
        {
            continue;
        }

        std::string const guildName = RandomPlayerbotFactory::CreateRandomGuildName();
        if (guildName.empty())
        {
            continue;
        }

        WorldPacket data(CMSG_PETITION_BUY);

        data << pCreature->GetGUID();
        data << uint32(0);
        data << uint64(0);
        data << guildName.c_str();
        data << std::string("");
        data << uint32(0);
        data << uint32(0);
        data << uint32(0);
        data << uint32(0);
        data << uint32(0);
        data << uint32(0);
        data << uint32(0);
        data << uint16(0);
        data << uint32(0);
        data << uint32(0);
        data << uint32(0);

        for (uint8 i = 0; i < 10; ++i)
        {
            data << std::string("");
        }

        data << uint32(0);  // index
        data << uint32(0);

        // The petition handlers are not map-thread safe; the session queue runs
        // them on the world thread.
        bot->GetSession()->QueuePacket(new WorldPacket(data));

        return true;
    }

    return false;
}

bool BuyPetitionAction::isUseful()
{
    return canBuyPetition(bot);
};

bool BuyPetitionAction::canBuyPetition(Player* bot)
{
    // The character of a player starts no guild by itself.
    if (!sPlayerbotAIConfig.RandomBotGuildForm || !sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return false;
    }

    if (bot->GetGuildId())
    {
        return false;
    }

    if (bot->GetGuildIdInvited())
    {
        return false;
    }

    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    AiObjectContext* context = botAI->GetAiObjectContext();

    if (AI_VALUE2(uint32, "item count", "Hitem:5863:"))
    {
        return false;
    }

    if (botAI->GetGuilderType() == GuilderType::SOLO)
    {
        return false;
    }

    if (botAI->GetGrouperType() == GrouperType::SOLO)
    {
        return false;
    }

    if (!botAI->HasStrategy("guild", BOT_STATE_NON_COMBAT))
    {
        return false;
    }

    uint32 cost = 1000;  // GUILD_CHARTER_COST;

    if (AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::guild)) < cost)
    {
        return false;
    }

    return true;
}

bool PetitionOfferAction::Execute(Event event)
{
    std::vector<Item*> petitions = AI_VALUE2(std::vector<Item*>, "inventory items", chat->FormatQItem(5863));

    if (petitions.empty())
    {
        return false;
    }

    ObjectGuid guid = event.getObject();

    Player* master = GetMaster();
    if (!master)
    {
        if (!guid)
        {
            guid = bot->GetTarget();
        }
    }
    else
    {
        if (!guid)
        {
            guid = master->GetTarget();
        }
    }

    if (!guid)
    {
        return false;
    }

    Player* player = ObjectAccessor::FindPlayer(guid);

    if (!player)
    {
        return false;
    }

    WorldPacket data(CMSG_OFFER_PETITION);

    data << uint32(0);
    data << petitions.front()->GetGUID();
    data << guid;

    // cmangos asks the database, for each one around the bot, and the map waits for it. This core has them in memory.
    Signatures const* signatures = sPetitionMgr->GetSignature(petitions.front()->GetGUID());
    SignatureMap const signs = signatures ? signatures->signatureMap : SignatureMap();
    context->GetValue<uint8>("petition signs")->Set(uint8(signs.size()));
    uint32 const accountId = player->GetSession()->GetAccountId();
    if (std::any_of(signs.begin(), signs.end(), [accountId](auto const& sign) { return sign.second == accountId; }))
    {
        return false;
    }

    bot->GetSession()->QueuePacket(new WorldPacket(data));

    return true;
}

bool PetitionOfferAction::isUseful()
{
    return !bot->GetGuildId();
}

bool PetitionOfferNearbyAction::Execute(Event /*event*/)
{
    uint32 found = 0;

    GuidVector nearGuids = botAI->GetAiObjectContext()->GetValue<GuidVector>("nearest friendly players")->Get();
    for (auto& i : nearGuids)
    {
        Player* player = ObjectAccessor::FindPlayer(i);

        if (!player)
        {
            continue;
        }

        if (player->GetGuildId())
        {
            continue;
        }

        if (player->GetGuildIdInvited())
        {
            continue;
        }

        if (!sPlayerbotAIConfig.RandomBotInvitePlayer && (IsRealPlayer(player) || IsSelfBot(player)))
        {
            continue;
        }

        // Do not invite bots that belong to an active player.
        PlayerbotAI* memberAI = GET_PLAYERBOT_AI(player);
        if (memberAI && IsRealPlayer(memberAI->GetMaster()))
        {
            continue;
        }

        float const distance = ServerFacade::instance().GetDistance2d(bot, player);
        if (distance > sPlayerbotAIConfig.SightDistance)
        {
            continue;
        }

        if (sPlayerbotAIConfig.InviteChat && distance < sPlayerbotAIConfig.SpellDistance)
        {
            bot->Say(urand(0, 3) ? "Hey " + player->GetName() + " do you want create a guild together?"
                                 : "Hey do you want to form a guild?",
                     bot->GetTeamId() == TEAM_ALLIANCE ? LANG_COMMON : LANG_ORCISH);
        }

        // Parse rpg target to quest action.
        WorldPacket p(CMSG_QUESTGIVER_ACCEPT_QUEST);
        p << i;
        p.rpos(0);

        if (PetitionOfferAction::Execute(Event("petition offer nearby", p)))
        {
            found++;
        }
    }

    return found > 0;
}

bool PetitionOfferNearbyAction::isUseful()
{
    return !bot->GetGuildId() && AI_VALUE2(uint32, "item count", chat->FormatQItem(5863)) &&
           AI_VALUE(uint8, "petition signs") < sWorld->getIntConfig(CONFIG_MIN_PETITION_SIGNS);
}

bool PetitionTurnInAction::Execute(Event /*event*/)
{
    GuidVector vendors = botAI->GetAiObjectContext()->GetValue<GuidVector>("nearest npcs")->Get();
    std::vector<Item*> petitions = AI_VALUE2(std::vector<Item*>, "inventory items", chat->FormatQItem(5863));

    if (petitions.empty())
    {
        return false;
    }

    for (GuidVector::iterator i = vendors.begin(); i != vendors.end(); ++i)
    {
        ObjectGuid vendorguid = *i;
        Creature* pCreature = bot->GetNPCIfCanInteractWith(vendorguid, UNIT_NPC_FLAG_PETITIONER);
        if (!pCreature)
        {
            continue;
        }

        Item* petition = petitions.front();

        if (!petition)
        {
            return false;
        }

        // cmangos: the guild is shared with the players on other maps that signed the petition.
        botAI->RunInWorldThread([petitionGuid = petition->GetGUID()](Player* bot) { CreateGuild(bot, petitionGuid); });
        return true;
    }

    return false;
}

void PetitionTurnInAction::CreateGuild(Player* bot, ObjectGuid petitionGuid)
{
    if (bot->GetGuildId())
    {
        return;
    }

    WorldPacket data(CMSG_TURN_IN_PETITION, 8);
    data << petitionGuid;
    bot->GetSession()->HandleTurnInPetitionOpcode(data);

    Guild* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    if (!guild)
    {
        return;
    }

    // Starter money. HandleSetEmblem without a session does not take any.
    constexpr uint32 STARTER_MONEY = 10 * GOLD;
    if (bot->GetMoney() < STARTER_MONEY)
    {
        bot->SetMoney(STARTER_MONEY);
    }

    guild->HandleSetEmblem(EmblemInfo(urand(0, 180), urand(0, 17), urand(0, 7), urand(0, 17), urand(0, 51)));

    // As in cmangos: a veteran can invite, and everybody can write a public note (Playerbots.TalentsInPublicNote).
    constexpr uint8 VETERAN = 2;
    constexpr uint8 INITIATE = 4;
    constexpr uint32 MEMBER_RIGHTS = GR_RIGHT_GCHATLISTEN | GR_RIGHT_GCHATSPEAK | GR_RIGHT_EPNOTE;
    for (uint8 rank = VETERAN; rank <= INITIATE; ++rank)
    {
        guild->HandleSetRankInfo(rank, {}, rank == VETERAN ? MEMBER_RIGHTS | GR_RIGHT_INVITE : MEMBER_RIGHTS);
    }
}

bool PetitionTurnInAction::isUseful()
{
    if (!sPlayerbotAIConfig.RandomBotGuildForm)
    {
        return false;
    }

    bool inCity = false;
    if (AreaTableEntry const* zone = sAreaTableStore.LookupEntry(bot->GetZoneId()))
    {
        if (zone->flags & AREA_FLAG_CAPITAL)
        {
            inCity = true;
        }
    }

    return inCity && !bot->GetGuildId() && AI_VALUE2(uint32, "item count", chat->FormatQItem(5863)) &&
           AI_VALUE(uint8, "petition signs") >= sWorld->getIntConfig(CONFIG_MIN_PETITION_SIGNS);
}

bool BuyTabardAction::Execute(Event /*event*/)
{
    bool canBuy = botAI->DoSpecificAction("buy", Event("buy tabard", "Hitem:5976:"), true);
    if (canBuy && AI_VALUE2(uint32, "item count", chat->FormatQItem(5976)))
    {
        return true;
    }

    return false;
};

bool BuyTabardAction::isUseful()
{
    bool inCity = false;
    if (AreaTableEntry const* zone = sAreaTableStore.LookupEntry(bot->GetZoneId()))
    {
        if (zone->flags & AREA_FLAG_CAPITAL)
        {
            inCity = true;
        }
    }

    return inCity && bot->GetGuildId() && !AI_VALUE2(uint32, "item count", chat->FormatQItem(5976)) &&
           AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::guild)) >= 10000;
}
