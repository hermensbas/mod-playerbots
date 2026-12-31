/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgDoWanderNpc.h"
#include "AiChat.h"
#include "BotMovementFlags.h"
#include "Creature.h"
#include "GuildCreateActions.h"
#include "NearestNpcsValue.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotFactory.h"
#include "Playerbots.h"
#include "Random.h"
#include "RandomPlayerbotMgr.h"
#include "StartDuelAction.h"
#include "Timer.h"
#include "Trainer.h"
#include <utility>

namespace
{
// DO_WANDER_NPC chooses another target after this many approaches in a row without a navmesh point.
constexpr uint32 DO_WANDER_NPC_MAX_MOVE_FAILS = 3;
// How long a bot stays with somebody at an inn. Elsewhere it is shorter.
constexpr uint32 INN_STAY_MIN = 10 * IN_MILLISECONDS;
constexpr uint32 INN_STAY_MAX = 30 * IN_MILLISECONDS;
constexpr uint32 NPC_STAY_MIN = 6 * IN_MILLISECONDS;
constexpr uint32 NPC_STAY_MAX = 20 * IN_MILLISECONDS;
constexpr uint32 INN_EMOTE_TIME_MIN = 5 * IN_MILLISECONDS;
constexpr uint32 INN_EMOTE_TIME_MAX = 15 * IN_MILLISECONDS;
}  // namespace

ObjectGuid NewRpgDoWanderNpcAction::FindVendor(WorldPosition const& place, uint32 services, GuidSet const* visited)
{
    if (place == WorldPosition())
    {
        return {};
    }

    // The bot can stand in front of the house.
    constexpr float RANGE = 30.0f;
    constexpr uint32 ALL_SERVICES =
        UNIT_NPC_FLAG_VENDOR | UNIT_NPC_FLAG_REPAIR | UNIT_NPC_FLAG_TRAINER | UNIT_NPC_FLAG_BANKER;
    NPCFlags const wanted = NPCFlags(services ? services : ALL_SERVICES);
    WorldObject const* found = nullptr;
    auto const consider = [&](WorldObject const* object)
    {
        if (object && (!found || object->GetExactDist(&place) < found->GetExactDist(&place)))
        {
            found = object;
        }
    };

    GuidVector const npcs = NearestNpcsValue(botAI, RANGE, /*ignoreLos*/ true);
    for (ObjectGuid const& guid : npcs)
    {
        if (Creature const* creature = visited && visited->contains(guid) ? nullptr : botAI->GetCreature(guid);
            creature && creature->HasNpcFlag(wanted))
        {
            consider(creature);
        }
    }

    if (!services)
    {
        consider(botAI->GetGameObject(FindMailbox()));
    }

    return found ? found->GetGUID() : ObjectGuid();
}

// cmangos RpgHomeBindTrigger: the last inn far from its old home is its new home, so its hearthstone brings it to where
// it lives now. The bots of a player keep their home.
void NewRpgDoWanderNpcAction::SetHome(Creature* innkeeper)
{
    // An inn that is this near is good enough.
    constexpr float NEARBY = 500.0f;
    if (!sRandomPlayerbotMgr.IsRandomBot(bot) || botAI->HasGameClientMaster() ||
        AI_VALUE(WorldPosition, "home bind").fDist(WorldPosition(bot)) < NEARBY)
    {
        return;
    }

    // From cmangos: a member only takes one that is nearer to the home of its leader, so that one hearthstone does not
    // split the group.
    PlayerbotAI* leaderAI = GET_PLAYERBOT_AI(botAI->GetGroupLeader());
    if (leaderAI && leaderAI != botAI && botAI->IsSafe(leaderAI->GetBot()))
    {
        WorldPosition const home = leaderAI->GetAiObjectContext()->GetValue<WorldPosition>("home bind")->Get();
        if (WorldPosition(bot).fDist(home) >= AI_VALUE(WorldPosition, "home bind").fDist(home))
        {
            return;
        }
    }

    bot->GetSession()->SendBindPoint(innkeeper);
    RESET_AI_VALUE(WorldPosition, "home bind");
}

bool NewRpgDoWanderNpcAction::IsNearPlayer(ObjectGuid guid)
{
    WorldObject const* object = ObjectAccessor::GetWorldObject(*bot, guid);
    Player const* player = botAI->GetMaster();
    // The bot may stand on the far side of the NPC, and that place counts as well.
    return object && player && player->IsWithinDist(object, botAI->GetRange("wandermax") - INTERACTION_DISTANCE);
}

ObjectGuid NewRpgDoWanderNpcAction::FindMailbox()
{
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest game objects no los"))
    {
        if (GameObject* object = botAI->GetGameObject(guid); object && object->GetGoType() == GAMEOBJECT_TYPE_MAILBOX)
        {
            return guid;
        }
    }

    return {};
}

// The weights of cmangos (ChooseRpgTargetAction).
ObjectGuid NewRpgDoWanderNpcAction::ChooseUseful(GuidVector const& npcs, GuidSet const& visited)
{
    constexpr uint32 AUCTION = 110;
    constexpr uint32 SELL = 100;
    constexpr uint32 REPAIR = 95;
    constexpr uint32 TRAIN = 80;
    constexpr uint32 MAIL = 70;
    bool const canSell = AI_VALUE(bool, "can sell");
    bool const canSellAtAuction = AI_VALUE(bool, "can ah sell");
    bool const canRepair = AI_VALUE(bool, "can repair");
    bool const canTrain = AI_VALUE(bool, "can train");
    auto const teaches = [this](Creature const* creature)
    {
        Trainer::Trainer const* trainer = sObjectMgr->GetTrainer(creature->GetEntry());
        return trainer && trainer->IsTrainerValidForPlayer(bot) &&
               std::ranges::any_of(trainer->GetSpells(), [&](Trainer::Spell const& spell)
                                   { return PlayerbotFactory::CanLearnFrom(bot, trainer, spell); });
    };
    auto const getWeight = [&](Creature const* creature) -> uint32
    {
        if (canSellAtAuction && creature->HasNpcFlag(UNIT_NPC_FLAG_AUCTIONEER))
        {
            return AUCTION;
        }

        if (canSell && creature->HasNpcFlag(UNIT_NPC_FLAG_VENDOR))
        {
            return SELL;
        }

        if (canRepair && creature->HasNpcFlag(UNIT_NPC_FLAG_REPAIR))
        {
            return REPAIR;
        }

        return canTrain && creature->HasNpcFlag(UNIT_NPC_FLAG_TRAINER) && teaches(creature) ? TRAIN : 0;
    };

    std::vector<std::pair<ObjectGuid, uint32>> useful;
    for (ObjectGuid const& guid : npcs)
    {
        if (Creature const* creature = botAI->GetCreature(guid))
        {
            if (uint32 const weight = getWeight(creature); weight && !IsCrowded(guid))
            {
                useful.emplace_back(guid, weight);
            }
        }
    }

    if (ObjectGuid const mailbox = AI_VALUE(bool, "can get mail") ? FindMailbox() : ObjectGuid();
        mailbox && !visited.contains(mailbox))
    {
        useful.emplace_back(mailbox, MAIL);
    }

    uint32 sum = 0;
    for (auto const& [guid, weight] : useful)
    {
        sum += weight;
    }

    uint32 lot = sum ? urand(1, sum) : 0;
    for (auto const& [guid, weight] : useful)
    {
        if (lot <= weight)
        {
            return guid;
        }

        lot -= weight;
    }

    return {};
}

ObjectGuid NewRpgDoWanderNpcAction::ChooseAtInn(NewRpgInfo::DoWanderNpc& data)
{
    uint32 const npc = sPlayerbotAIConfig.RpgCampWeightRandomNpc;
    uint32 const mail = npc + sPlayerbotAIConfig.RpgCampWeightMail;
    uint32 const idle = mail + sPlayerbotAIConfig.RpgCampWeightIdle;
    uint32 const sum = idle + sPlayerbotAIConfig.RpgCampWeightCraft;
    uint32 const lot = sum ? urand(1, sum) : 0;
    if (lot <= npc)
    {
        return {};
    }

    if (lot <= mail)
    {
        return FindMailbox();
    }

    bool const isCraft = lot > idle;
    if (isCraft && !NewRpgHelpers::HasSomethingToMake(botAI))
    {
        return {};
    }

    data.kind = isCraft ? NewRpgInfo::StopKind::Craft : NewRpgInfo::StopKind::Idle;
    data.stay = isCraft ? NewRpgInfo::CRAFT_TIME + INN_STAY_MIN : urand(IDLE_TIME_MIN, IDLE_TIME_MAX);
    data.lastReach = getMSTime();
    data.nextEmote = 0;
    // "can craft" does the rest, without its pause of ten minutes or more.
    if (isCraft)
    {
        botAI->rpgInfo.craftStart = 0;
    }
    else
    {
        SitDownAtTimes();
    }

    return {};
}

bool NewRpgDoWanderNpcAction::HangAround(NewRpgInfo::DoWanderNpc& data)
{
    if (data.kind == NewRpgInfo::StopKind::Visit)
    {
        return false;
    }

    uint32 const time = GetMSTimeDiffToNow(data.lastReach);
    if (time < data.stay)
    {
        if (data.kind == NewRpgInfo::StopKind::Idle && time >= data.nextEmote)
        {
            PlayEmoteWhileIdle();
            data.nextEmote = time + urand(INN_EMOTE_TIME_MIN, INN_EMOTE_TIME_MAX);
        }

        return true;
    }

    if (data.kind == NewRpgInfo::StopKind::Idle)
    {
        EndHangingAround();
    }

    data.kind = NewRpgInfo::StopKind::Visit;
    data.lastReach = 0;
    return false;
}

// From cmangos: not more than 5 to 15 bots at one NPC.
bool NewRpgDoWanderNpcAction::IsCrowded(ObjectGuid guid)
{
    uint32 const max = urand(5, 15);
    uint32 count = 0;
    for (ObjectGuid const& other : AI_VALUE(GuidVector, "nearest friendly players"))
    {
        Player* player = ObjectAccessor::GetPlayer(*bot, other);
        PlayerbotAI* playerAI = player ? GET_PLAYERBOT_AI(player) : nullptr;
        auto const* wander = playerAI ? std::get_if<NewRpgInfo::DoWanderNpc>(&playerAI->rpgInfo.data) : nullptr;
        if (wander && wander->npcOrGo == guid && ++count >= max)
        {
            return true;
        }
    }

    return false;
}

bool NewRpgDoWanderNpcAction::Execute(Event /*event*/)
{
    if (auto* wander = std::get_if<NewRpgInfo::DoWanderNpc>(&botAI->rpgInfo.data); wander && HangAround(*wander))
    {
        return false;
    }

    // The bot of a player only looks around: quests, sales and purchases are for the player to order.
    bool const isLed = NewRpgHelpers::IsLedByPlayer(botAI);
    auto const* before = std::get_if<NewRpgInfo::DoWanderNpc>(&botAI->rpgInfo.data);
    if (!isLed && !(before && (before->hasErrand || before->isOneVisit)) && SearchQuestGiverAndAcceptOrReward())
    {
        return true;
    }

    NewRpgInfo& info = botAI->rpgInfo;
    auto* dataPtr = std::get_if<NewRpgInfo::DoWanderNpc>(&info.data);
    if (!dataPtr)
    {
        return false;
    }
    auto& data = *dataPtr;
    // It came to an inn (GO_INN_OR_VILLAGE), and stays there until its time is over.
    bool const isAtInn = info.activity == RPG_GO_INN_OR_VILLAGE && !isLed;
    if (!data.npcOrGo && data.isOneVisit)
    {
        info.ChangeToIdle();
        return true;
    }

    if (!data.npcOrGo)
    {
        // First the vendor that the bot came for. Then a giver with something to accept or reward, else any nearby npc;
        // none -> IDLE
        // A bot that follows another one goes to the vendor that its leader came for (GoToVendor).
        ObjectGuid npcOrGo = FindVendor(std::exchange(data.vendorPos, WorldPosition()));
        data.hasErrand = !npcOrGo.IsEmpty();
        if (!isLed && NewRpgHelpers::IsLed(botAI))
        {
            uint32 services = 0;
            if (AI_VALUE(bool, "should sell") && AI_VALUE(bool, "can sell"))
            {
                services |= UNIT_NPC_FLAG_VENDOR;
            }

            if (AI_VALUE(bool, "should repair") && AI_VALUE(bool, "can repair"))
            {
                services |= UNIT_NPC_FLAG_REPAIR;
            }

            if (services)
            {
                npcOrGo = FindVendor(WorldPosition(bot), services, &data.visited);
            }
        }

        if (npcOrGo.IsEmpty() && !isLed)
        {
            npcOrGo = NewRpgHelpers::FindQuestGiver(botAI);
        }
        if (npcOrGo.IsEmpty() && isAtInn)
        {
            npcOrGo = ChooseAtInn(data);
            if (data.kind != NewRpgInfo::StopKind::Visit)
            {
                return true;
            }
        }
        if (npcOrGo.IsEmpty())
        {
            // Each NPC once. Without another one the bot chooses something else to do.
            GuidVector possibleTargets = AI_VALUE(GuidVector, "possible new rpg targets");
            std::erase_if(possibleTargets, [&data](ObjectGuid guid) { return data.visited.contains(guid); });
            // From cmangos: first where it has something to do.
            if (ObjectGuid const useful = NewRpgHelpers::IsLed(botAI) || botAI->HasGameClientMaster()
                                              ? ObjectGuid()
                                              : ChooseUseful(possibleTargets, data.visited);
                useful)
            {
                data.npcOrGo = useful;
                data.lastReach = 0;
                return true;
            }

            // From cmangos (ChooseRpgTargetAction): also some bots and players around it, for a greeting, a gift or an
            // enchantment ("give useful item", "enchant for others").
            if (!isLed)
            {
                for (ObjectGuid const& guid : AI_VALUE(GuidVector, "players to buff"))
                {
                    if (!data.visited.contains(guid))
                    {
                        possibleTargets.push_back(guid);
                    }
                }
            }

            // From cmangos: such a bot first visits somebody to duel with, and an NPC without business after that.
            if (!NewRpgHelpers::IsLed(botAI))
            {
                if (GuidVector opponents = StartDuelAction::FindOpponents(botAI, data.visited); !opponents.empty())
                {
                    possibleTargets = std::move(opponents);
                }
            }

            std::erase_if(possibleTargets, [this](ObjectGuid guid) { return IsCrowded(guid); });
            if (NewRpgHelpers::IsLed(botAI))
            {
                std::erase_if(possibleTargets, [this](ObjectGuid guid) { return !IsNearPlayer(guid); });
            }

            if (!possibleTargets.empty())
            {
                uint32 idx = urand(0, possibleTargets.size() - 1);
                WorldObject* object = ObjectAccessor::GetWorldObject(*bot, possibleTargets[idx]);
                if (object && object->IsInWorld())
                {
                    npcOrGo = object->GetGUID();
                }
            }
        }
        // At an inn it begins again, until its time is over.
        if (npcOrGo.IsEmpty() && isAtInn && !data.visited.empty())
        {
            data.visited.clear();
            return true;
        }
        if (npcOrGo.IsEmpty())
        {
            EndQuestGiverVisit();
            info.ChangeToIdle();
            return true;
        }
        data.npcOrGo = npcOrGo;
        data.lastReach = 0;
        return true;
    }

    WorldObject* object = ObjectAccessor::GetWorldObject(*bot, data.npcOrGo);
    // Nobody likes a bot that runs after them.
    if (Player const* player = object ? object->ToPlayer() : nullptr;
        player && (player->isMoving() || player->IsInCombat()))
    {
        data.visited.insert(data.npcOrGo);
        data.npcOrGo = ObjectGuid();
        data.lastReach = 0;
        return true;
    }

    if (object && IsWithinInteractionDist(object) && (data.lastReach || !WalksNearerTo(object)))
    {
        if (!data.lastReach)
        {
            data.lastReach = getMSTime();
            data.hasErrand = false;
            data.stay = isAtInn ? urand(INN_STAY_MIN, INN_STAY_MAX) : urand(NPC_STAY_MIN, NPC_STAY_MAX);
            data.nextEmote = urand(0, 3) * IN_MILLISECONDS;
            info.EndTravel();
            TurnToObject(object);
            GameObject* const mailbox = object->ToGameObject();
            if (mailbox && mailbox->GetGoType() == GAMEOBJECT_TYPE_MAILBOX)
            {
                bot->HandleEmoteCommand(EMOTE_ONESHOT_USE_STANDING);
                TakeMail();
                return true;
            }

            if (object->IsPlayer())
            {
                bot->HandleEmoteCommand(EMOTE_ONESHOT_WAVE);
                // From cmangos ("rpg duel"): one bot out of four has this strategy. A duel has weight 10 there, and the
                // other things to do at a player about 5 together.
                if (botAI->HasStrategy("start duel", BOT_STATE_NON_COMBAT) && urand(0, 2))
                {
                    botAI->DoSpecificAction("start duel", Event("start duel", object->GetGUID()));
                }

                return true;
            }

            if (isLed)
            {
                bot->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
                if (Creature* creature = object->ToCreature(); creature && AiChat::IsUsedBy(botAI))
                {
                    botAI->GetAiChat().StartTalk(creature);
                }

                return true;
            }

            if (bot->CanInteractWithQuestGiver(object))
            {
                InteractWithNpcOrGameObjectForQuest(data.npcOrGo);
            }

            if (Creature* creature = object->ToCreature())
            {
                DoBusinessWith(creature);
                if (creature->HasNpcFlag(UNIT_NPC_FLAG_INNKEEPER))
                {
                    SetHome(creature);
                }

                if (creature->HasNpcFlag(UNIT_NPC_FLAG_PETITIONER) && BuyPetitionAction::canBuyPetition(bot))
                {
                    botAI->DoSpecificAction("buy petition", Event(), true);
                }

                if (AiChat::IsUsedBy(botAI))
                {
                    botAI->GetAiChat().StartTalk(creature);
                }
            }

            return true;
        }

        uint32 const timeAtNpc = GetMSTimeDiffToNow(data.lastReach);
        if (timeAtNpc < data.stay || botAI->IsTalkingToCreature())
        {
            if (Creature* creature = timeAtNpc >= data.nextEmote ? object->ToCreature() : nullptr)
            {
                PlayEmoteAt(creature);
                data.nextEmote = timeAtNpc + urand(INN_EMOTE_TIME_MIN, INN_EMOTE_TIME_MAX);
            }

            return false;
        }

        // It was here long enough: the next one.
        data.visited.insert(data.npcOrGo);
        data.npcOrGo = ObjectGuid();
        data.lastReach = 0;
    }
    else
    {
        if (MoveWorldObjectTo(data.npcOrGo, INTERACTION_DISTANCE, true))
        {
            data.moveFails = 0;
            return true;
        }

        // After a talk the bot waits for some seconds. That says nothing about the way.
        if (IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL) || !botAI->CanMove() ||
            BotMovementFlags::IsFloating(bot))
        {
            return false;
        }

        // No navmesh point next to the NPC several times in a row: choose another target.
        if (++data.moveFails >= DO_WANDER_NPC_MAX_MOVE_FAILS)
        {
            info.IgnoreQuestGiver(data.npcOrGo);
            data.visited.insert(data.npcOrGo);
            data.hasErrand = false;
            RESET_AI_VALUE(ObjectGuid, "new rpg quest giver");
            data.npcOrGo = ObjectGuid();
            data.moveFails = 0;
            return true;
        }

        // NPC pathing failed (random offset in a wall, mmap hiccup, etc).
        // Take a small random step so the next tick retries from a
        // different spot instead of staring at the NPC from afar.
        return MoveRandomNear(15.0f);
    }

    return true;
}
