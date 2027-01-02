/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ItemOrdersValue.h"
#include "CharacterCache.h"
#include "PetOrderValues.h"
#include "PetsAction.h"
#include "PlayerbotAI.h"
#include "AiChat.h"
#include "AiFactory.h"
#include "AttackersValue.h"
#include "Bag.h"
#include "BotActivity.h"
#include "BotEventCounter.h"
#include "BotMovementFlags.h"
#include "BudgetValues.h"
#include "ChannelMgr.h"
#include "CharacterPackets.h"
#include "ChatHelper.h"
#include "CheckMountStateAction.h"
#include "Common.h"
#include "CreatureData.h"
#include "DBCStores.h"
#include "EmoteAction.h"
#include "Engine.h"
#include "EventProcessor.h"
#include "ExternalEventHelper.h"
#include "GameObjectData.h"
#include "GameTime.h"
#include "GenericBuffUtils.h"
#include "GuildMgr.h"
#include "JumpArc.h"
#include "LFGMgr.h"
#include "LastMovementValue.h"
#include "LastSpellCastValue.h"
#include "LockpickTargetValue.h"
#include "LogLevelAction.h"
#include "LootObjectStack.h"
#include "MapMgr.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "MovementActions.h"
#include "NewRpgHelpers.h"
#include "NewRpgStrategy.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "PerfMonitor.h"
#include "Player.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotGuildMgr.h"
#include "PlayerbotMgr.h"
#include "PlayerbotRepository.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include "PositionValue.h"
#include "RaceMgr.h"
#include "RandomPlayerbotMgr.h"
#include "ReactionEngine.h"
#include "SayAction.h"
#include "ScriptMgr.h"
#include "ServerFacade.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Transport.h"
#include "Unit.h"
#include "UpdateTime.h"
#include "Vehicle.h"
#include "WorldThread.h"
#include "WsgRouteState.h"
#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>
#include <mutex>
#include <sstream>
#include <string>

namespace
{
constexpr uint32 SPELL_TITAN_GRIP = 49152;
constexpr uint32 SPELL_DK_FROST_PRESENCE = 48263;
constexpr uint32 SPELL_GRAVITY_LAPSE_TK = 39432;
constexpr uint32 SPELL_GRAVITY_LAPSE_MGT = 44226;

// A full reset ends a fight that takes longer than this, in seconds.
constexpr time_t MAX_COMBAT_TIME = 5 * MINUTE;
constexpr uint32 STANDING_STILL_TIME = 3 * MINUTE * IN_MILLISECONDS;
constexpr float STANDING_STILL_DISTANCE = 3.0f;

/// Whether a search in the group of `player` can ask for the build of `member` (`bySpec`). Not that of a bot on another
/// map, whose thread can change it meanwhile. That of a player is safe everywhere, see PlayerbotMgr::HasRole.
bool CanReadBuild(Player const* player, Player* member)
{
    return member->FindMap() == player->FindMap() || !GET_PLAYERBOT_AI(member);
}
}

std::vector<std::string> PlayerbotAI::dispel_whitelist = {
    "mutating injection", "frostbolt", "dreamless sleep", "greater dreamless sleep", "major dreamless sleep",
};

std::vector<std::string>& split(std::string const s, char delim, std::vector<std::string>& elems);
std::vector<std::string> split(std::string const s, char delim);
char* strstri(char const* str1, char const* str2);
std::string& trim(std::string& s);

std::set<std::string> PlayerbotAI::unsecuredCommands;

PlayerbotChatHandler::PlayerbotChatHandler(Player* pMasterPlayer) : ChatHandler(pMasterPlayer->GetSession()) {}

/// The numbers of a link: |color|Hkey:id:value|h[name]|h|r. Returns false when the text has no link with this key.
static bool ParseLink(std::string const& str, std::string const& key, uint32& id, uint32& value)
{
    std::string const start = "|H" + key + ":";
    size_t const pos = str.find(start);
    if (pos == std::string::npos)
    {
        return false;
    }

    char* end = nullptr;
    id = std::strtoul(str.c_str() + pos + start.size(), &end, 10);
    value = *end == ':' ? std::strtoul(end + 1, nullptr, 10) : 0;
    return true;
}

/// The number at the beginning of the text, or 0.
static uint32 ParseNumber(std::string const& str)
{
    size_t const pos = str.find_first_not_of(" \t\b");
    return pos != std::string::npos && std::isdigit(static_cast<unsigned char>(str[pos]))
               ? std::strtoul(str.c_str() + pos, nullptr, 10)
               : 0;
}

uint32 PlayerbotChatHandler::extractQuestId(std::string const& str)
{
    uint32 id = 0;
    uint32 value = 0;
    return ParseLink(str, "quest", id, value) ? id : ParseNumber(str);
}

uint32 PlayerbotChatHandler::extractSpellId(std::string const& str)
{
    uint32 id = 0;
    uint32 value = 0;
    for (char const* key : {"spell", "enchant", "trade"})
    {
        if (ParseLink(str, key, id, value))
        {
            return id;
        }
    }

    if (ParseLink(str, "talent", id, value))
    {
        TalentEntry const* talent = sTalentStore.LookupEntry(id);
        return talent && value < MAX_TALENT_RANK ? talent->RankID[value] : 0;
    }

    if (ParseLink(str, "glyph", id, value))
    {
        GlyphPropertiesEntry const* glyph = sGlyphPropertiesStore.LookupEntry(value);
        return glyph ? glyph->SpellId : 0;
    }

    return ParseNumber(str);
}

// Which trigger handles which packet.
PacketHandlers const PlayerbotAI::MASTER_INCOMING_PACKETS = {
    {CMSG_GAMEOBJ_USE, "use game object"},
    {CMSG_AREATRIGGER, "area trigger"},
    {CMSG_GOSSIP_HELLO, "gossip hello"},
    {CMSG_QUESTGIVER_HELLO, "gossip hello"},
    {CMSG_ACTIVATETAXI, "activate taxi"},
    {CMSG_ACTIVATETAXIEXPRESS, "activate taxi"},
    {CMSG_TAXICLEARALLNODES, "taxi done"},
    {CMSG_TAXICLEARNODE, "taxi done"},
    {CMSG_GROUP_UNINVITE, "uninvite"},
    {CMSG_GROUP_UNINVITE_GUID, "uninvite guid"},
    {CMSG_LFG_TELEPORT, "lfg teleport"},
    {CMSG_CAST_SPELL, "see spell"},
    {CMSG_REPOP_REQUEST, "release spirit"},
    {CMSG_RECLAIM_CORPSE, "revive from corpse"},
    {CMSG_QUESTGIVER_COMPLETE_QUEST, "complete quest"},
    {CMSG_QUESTGIVER_ACCEPT_QUEST, {"accept quest", true}},
    {CMSG_QUEST_CONFIRM_ACCEPT, "confirm quest"},
    {CMSG_PUSHQUESTTOPARTY, "quest share"},
};

PacketHandlers const PlayerbotAI::MASTER_OUTGOING_PACKETS = {
    {SMSG_PARTY_COMMAND_RESULT, "party command"},
    {MSG_RAID_READY_CHECK, "ready check"},
    {MSG_RAID_READY_CHECK_FINISHED, "ready check finished"},
    {SMSG_QUESTGIVER_OFFER_REWARD, "questgiver quest details"},
};

PacketHandlers const PlayerbotAI::BOT_OUTGOING_PACKETS = {
    {SMSG_PETITION_SHOW_SIGNATURES, "petition offer"},
    {SMSG_GROUP_INVITE, "group invite"},
    {SMSG_GUILD_INVITE, "guild invite"},
    {SMSG_BUY_FAILED, "buy failed"},
    {SMSG_GROUP_SET_LEADER, "group set leader"},
    {SMSG_FORCE_RUN_SPEED_CHANGE, "check mount state"},
    {SMSG_RESURRECT_REQUEST, {"resurrect request", true}},
    {SMSG_SUMMON_REQUEST, "summon request"},
    {SMSG_TRADE_STATUS, "trade status"},
    {SMSG_TRADE_STATUS_EXTENDED, "trade status extended"},
    {SMSG_LOOT_RESPONSE, {"loot response", true}},
    {SMSG_ITEM_PUSH_RESULT, {"item push result", true}},
    {SMSG_LOOT_ROLL_WON, "loot roll won"},
    {SMSG_PARTY_COMMAND_RESULT, "party command"},
    {SMSG_LEVELUP_INFO, {"levelup", true}},
    {SMSG_LOG_XPGAIN, {"xpgain", true}},
    {SMSG_DUEL_REQUESTED, "duel requested"},
    {SMSG_INVENTORY_CHANGE_FAILURE, "inventory change failure"},
    {SMSG_BATTLEFIELD_STATUS, "bg status"},
    {SMSG_LFG_ROLE_CHECK_UPDATE, "lfg role check"},
    {SMSG_LFG_PROPOSAL_UPDATE, "lfg proposal"},
    {SMSG_LFG_BOOT_PROPOSAL_UPDATE, "lfg boot vote"},
    {SMSG_TEXT_EMOTE, "receive text emote"},
    {SMSG_EMOTE, "receive emote"},
    {SMSG_LOOT_START_ROLL, "loot roll"},  // it looks at all open rolls
    {SMSG_ARENA_TEAM_INVITE, "arena team invite"},
    {SMSG_GROUP_LIST, "group list"},
    {SMSG_QUESTUPDATE_COMPLETE, {"quest update complete", true}},
    {SMSG_QUESTUPDATE_ADD_KILL, {"quest update add kill", true}},
    {SMSG_QUESTUPDATE_FAILEDTIMER, {"quest update failed timer", true}},
    {SMSG_QUESTGIVER_QUEST_DETAILS, "quest details"},
    {SMSG_QUEST_CONFIRM_ACCEPT, "confirm quest"},
};

// What another player or the group waits for.
static std::unordered_set<uint16> const QUESTIONS = {
    SMSG_GROUP_INVITE,
    SMSG_GUILD_INVITE,
    SMSG_ARENA_TEAM_INVITE,
    SMSG_PETITION_SHOW_SIGNATURES,
    SMSG_QUESTGIVER_QUEST_DETAILS,
    SMSG_QUEST_CONFIRM_ACCEPT,
    SMSG_SUMMON_REQUEST,
    SMSG_LFG_ROLE_CHECK_UPDATE,
    SMSG_LFG_PROPOSAL_UPDATE,
    SMSG_LFG_BOOT_PROPOSAL_UPDATE,
};

void PacketHandlingHelper::Handle(ExternalEventHelper& helper)
{
    // Handling a packet can add new ones. They wait for the next time.
    std::vector<WorldPacket> packets;
    {
        std::lock_guard<std::mutex> const guard(queueLock);
        packets.swap(queue);
    }

    // From cmangos: the newest packet first. A trigger keeps one packet until the bot has thought about it. Until then
    // the older ones of that kind wait, or they are out of date.
    std::vector<WorldPacket> waiting;
    for (auto packet = packets.rbegin(); packet != packets.rend(); ++packet)
    {
        PacketHandler const& handler = handlers.at(packet->GetOpcode());
        if (!helper.HandlePacket(handler.trigger, *packet) && handler.canWait)
        {
            waiting.push_back(std::move(*packet));
        }
    }

    if (waiting.empty())
    {
        return;
    }

    constexpr size_t MAX_WAITING = 30;
    if (waiting.size() > MAX_WAITING)
    {
        waiting.resize(MAX_WAITING);
    }

    std::lock_guard<std::mutex> const guard(queueLock);
    queue.insert(queue.begin(), std::make_move_iterator(waiting.rbegin()), std::make_move_iterator(waiting.rend()));
}

void PacketHandlingHelper::AddPacket(WorldPacket const& packet)
{
    if (packet.empty() || !handlers.contains(packet.GetOpcode()))
    {
        return;
    }

    std::lock_guard<std::mutex> const guard(queueLock);
    queue.push_back(packet);
}

PlayerbotAI::PlayerbotAI()
    : bot(nullptr),
      master(nullptr),
      accountId(0),
      aiObjectContext(nullptr),
      currentEngine(nullptr),
      currentState(BOT_STATE_NON_COMBAT),
      chatHelper(this),
      chatFilter(this),
      security(nullptr)
{
    _activity = std::make_unique<BotActivity>(this);
    for (uint8 i = 0; i < BOT_STATE_MAX; i++)
    {
        engines[i] = nullptr;
    }
}

PlayerbotAI::PlayerbotAI(Player* bot)
    : forceRebuff(bot),
      bot(bot),
      master(nullptr),
      chatHelper(this),
      chatFilter(this),
      security(bot)  // reorder args - whipowill
{
    _activity = std::make_unique<BotActivity>(this);
    if (!bot->isTaxiCheater() && HasCheat((BotCheatMask::taxi)))
    {
        bot->SetTaxiCheater(true);
    }

    accountId = bot->GetSession()->GetAccountId();
    aiObjectContext = AiFactory::createAiObjectContext(bot, this);

    engines[BOT_STATE_COMBAT] = AiFactory::createCombatEngine(bot, this, aiObjectContext);
    engines[BOT_STATE_NON_COMBAT] = AiFactory::createNonCombatEngine(bot, this, aiObjectContext);
    engines[BOT_STATE_DEAD] = AiFactory::createDeadEngine(bot, this, aiObjectContext);
    engines[BOT_STATE_REACTION] = reactionEngine = AiFactory::createReactionEngine(bot, this, aiObjectContext);

    if (sPlayerbotAIConfig.ApplyInstanceStrategies)
    {
        ApplyInstanceStrategies(bot->GetMapId());
    }

    currentEngine = engines[BOT_STATE_NON_COMBAT];
    currentState = BOT_STATE_NON_COMBAT;
}

PlayerbotAI::~PlayerbotAI()
{
    for (uint8 i = 0; i < BOT_STATE_MAX; i++)
    {
        if (engines[i])
        {
            delete engines[i];
        }
    }

    if (aiObjectContext)
    {
        delete aiObjectContext;
    }
}

void PlayerbotAI::UpdateAI(uint32 elapsed, bool minimal)
{
    nextAICheckDelay = nextAICheckDelay > elapsed ? nextAICheckDelay - elapsed : 0;

    if (!bot || !bot->GetSession() || !bot->IsInWorld() || bot->GetMovementMgr().IsBeingTeleported() ||
        bot->GetSession()->IsLoggingOut() || bot->IsDuringRemoveFromWorld())
    {
        return;
    }

    PerfMonitorOperation pmo("PlayerbotAI::UpdateAI", bot->GetMapId());

    // Bots send no movement opcodes, so m_lastFallZ stays frozen and Player::IsFalling() (a Z test
    // against it) blocks LFG teleports. Unit::IsFalling() is the flag test, so real falls keep theirs.
    if (!bot->Unit::IsFalling())
    {
        bot->GetMovementMgr().SetFallInformation(0, bot->GetPositionZ());
    }

    nextMovementFlagsCheck = nextMovementFlagsCheck > elapsed ? nextMovementFlagsCheck - elapsed : 0;
    if (!nextMovementFlagsCheck && !IsSelfBot(bot))
    {
        nextMovementFlagsCheck = 200;
        BotMovementFlags::Update(bot, GetMaster());
    }

    // The core ends a dance when the client moves. A bot has no client.
    if (bot->GetUInt32Value(UNIT_NPC_EMOTESTATE) && !IsSelfBot(bot) && (bot->isMoving() || bot->IsInCombat()))
    {
        bot->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0);
    }

    ApplyCheats();
    UpdateCombatState();

    // In the air of a jump the bot waits for the landing. As in cmangos it can act during a knockback.
    if (bot->IsOnParabolicSpline())
    {
        LastMovement const& lastMove = aiObjectContext->GetValue<LastMovement&>("last movement")->Get();
        if (lastMove.IsJumping(bot) && !lastMove.isKnocked)
        {
            return;
        }
    }

    bool doMinimalReaction = minimal || !AllowActivity(REACT_ACTIVITY);
    if (UpdateAIReaction(elapsed, doMinimalReaction, !bot->IsInFlight()))
    {
        return;
    }

    if (!CanUpdateAI())
    {
        return;
    }

    _isWaiting = false;
    UpdateBattlegroundStrategies();

    if (UpdateCurrentSpell())
    {
        YieldThread(bot, GetReactDelay());
        return;
    }

    UpdateTransport(elapsed);
    UpdateAIGroupMaster();
    UpdateAIInternal(elapsed, minimal);
    YieldThread(bot, GetReactDelay());

    if (uint32 const timeLeft = GetMoveTimeLeft(); timeLeft && !bot->IsInCombat() && !_isWaiting)
    {
        nextAICheckDelay = std::min(nextAICheckDelay, timeLeft > NEXT_PART_TIME ? timeLeft - NEXT_PART_TIME : timeLeft);
    }
}

bool PlayerbotAI::HasCheat(BotCheatMask mask)
{
    if (uint32(mask) & uint32(cheatMask))
    {
        return true;
    }

    if (!(uint32(mask) & sPlayerbotAIConfig.BotCheatMask))
    {
        return false;
    }

    // Not in cmangos: what the bot of a player buys for free, the player could take and sell. And a character of a
    // player must get the money for what it sells.
    return mask != BotCheatMask::gold ||
           (sRandomPlayerbotMgr.IsRandomBot(bot) && !HasGameClientMaster() && !IsInRealGuild());
}

void PlayerbotAI::ApplyCheats()
{
    if (bot->IsAlive() &&
        (static_cast<uint32>(GetCheat()) > 0 || static_cast<uint32>(sPlayerbotAIConfig.BotCheatMask) > 0))
    {
        if (HasCheat(BotCheatMask::health))
        {
            bot->SetFullHealth();
        }

        if (HasCheat(BotCheatMask::mana) && bot->getPowerType() == POWER_MANA)
        {
            bot->SetPower(POWER_MANA, bot->GetMaxPower(POWER_MANA));
        }

        if (HasCheat(BotCheatMask::power) && bot->getPowerType() != POWER_MANA)
        {
            bot->SetPower(bot->getPowerType(), bot->GetMaxPower(bot->getPowerType()));
        }

        constexpr uint32 SPELL_UNENDING_BREATH = 5697;
        if (bot->IsUnderWater() && !bot->HasWaterBreathingAura() && !IsSelfBot(bot) && HasCheat(BotCheatMask::breath))
        {
            bot->AddAura(SPELL_UNENDING_BREATH, bot);
        }
    }
}

void PlayerbotAI::UpdateCombatState()
{
    // A paused bot wakes up at once when it gets active: a player comes near, or something attacks it.
    bool const isCasting = bot->IsNonMeleeSpellCast(true);
    bool const wasActive = IsActivityAllowedCached();
    if (AllowActivity(ALL_ACTIVITY, bot->IsInCombat() && !inCombat) && !wasActive && !isCasting && !_isWaiting)
    {
        ResetActionDuration();
    }

    _activity->UpdatePeace();

    // Wake up if combat state changed (unless casting).
    if (bot->IsInCombat())
    {
        if (!inCombat)
        {
            // "attackers" is cached for 1 s; refresh it so the assist actions see the new attacker
            // this tick.
            aiObjectContext->GetValue<GuidVector>("attackers")->Reset();

            // Nothing reads this value during the peace before the fight. Without the reset the stuck triggers
            // count that time as fight.
            aiObjectContext->GetValue<bool>("combat::self target")->Reset();
            if (!isCasting && !_isWaiting)
            {
                ResetActionDuration();
            }
        }

        inCombat = true;
    }
    else
    {
        if (inCombat && !isCasting && !_isWaiting)
        {
            ResetActionDuration();
        }

        inCombat = false;
    }
}

namespace
{
/// From cmangos (HealTargetFullHealthTrigger): somebody else was faster, and more than half of the heal would be
/// wasted.
bool IsHealWasted(Player* bot, Unit* target, SpellInfo const* spellInfo)
{
    // Never below the health at which a healer starts a heal, or it would start and stop all the time.
    float const almostFull = std::max(90.0f, float(sPlayerbotAIConfig.AlmostFullHealth));
    if (target->GetHealthPct() <= almostFull)
    {
        return false;
    }

    uint32 heal = 0;
    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
    {
        if (effect.Effect == SPELL_EFFECT_HEAL)
        {
            heal += bot->SpellHealingBonusDone(target, spellInfo, std::max(0, effect.CalcValue(bot, nullptr, target)),
                                               HEAL, effect.EffectIndex);
        }
    }

    return heal > 2 * (target->GetMaxHealth() - target->GetHealth());
}
}  // namespace

// Waits for a spell in its cast time, or breaks it off. True when the bot has nothing else to do in this update.
bool PlayerbotAI::UpdateCurrentSpell()
{
    // Handle a spell that is still in its preparing phase (including channeled spells).
    Spell* currentSpell = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    if (!currentSpell)
    {
        currentSpell = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    }

    if (currentSpell && currentSpell->getState() == SPELL_STATE_PREPARING)
    {
        // Allow external scripts to interrupt a cast in progress
        if (spellInterruptRequested)
        {
            spellInterruptRequested = false;
            bot->InterruptSpell(currentSpell->GetCurrentContainer());
            return true;
        }

        SpellInfo const* spellInfo = currentSpell->GetSpellInfo();
        Unit* spellTarget = currentSpell->m_targets.GetUnitTarget();
        // Interrupt if target is dead or spell can't target dead units
        if (spellTarget && !spellTarget->IsAlive() && !spellInfo->IsAllowingDeadTarget())
        {
            bot->InterruptSpell(currentSpell->GetCurrentContainer());
            return true;
        }

        GameObject* goSpellTarget = currentSpell->m_targets.GetGOTarget();

        if (goSpellTarget && !goSpellTarget->isSpawned())
        {
            bot->InterruptSpell(currentSpell->GetCurrentContainer());
            return true;
        }

        bool isHeal = false;
        bool isSingleTarget = true;

        for (uint8 i = 0; i < 3; ++i)
        {
            if (!spellInfo->Effects[i].Effect)
            {
                continue;
            }

            // Check if spell is a heal
            if (spellInfo->Effects[i].Effect == SPELL_EFFECT_HEAL ||
                spellInfo->Effects[i].Effect == SPELL_EFFECT_HEAL_MAX_HEALTH ||
                spellInfo->Effects[i].Effect == SPELL_EFFECT_HEAL_MECHANICAL)
            {
                isHeal = true;
            }

            // Check if spell is single-target
            if ((spellInfo->Effects[i].TargetA.GetTarget() &&
                 spellInfo->Effects[i].TargetA.GetTarget() != TARGET_UNIT_TARGET_ALLY) ||
                (spellInfo->Effects[i].TargetB.GetTarget() &&
                 spellInfo->Effects[i].TargetB.GetTarget() != TARGET_UNIT_TARGET_ALLY))
            {
                isSingleTarget = false;
            }
        }

        // Interrupt if target ally has full health (heal by other member)
        if (isHeal && isSingleTarget && spellTarget &&
            (spellTarget->IsFullHealth() || IsHealWasted(bot, spellTarget, spellInfo)))
        {
            bot->InterruptSpell(currentSpell->GetCurrentContainer());
            return true;
        }

        // Ensure bot is facing target if necessary
        if (spellTarget && !bot->HasInArc(CAST_ANGLE_IN_FRONT, spellTarget) &&
            (spellInfo->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT))
        {
            ServerFacade::instance().SetFacingTo(bot, spellTarget);
        }

        return true;
    }

    if (spellInterruptRequested)
    {
        // At this point the preparing-cast branch above did not consume the request.
        // Interrupt a current channel if one still exists; otherwise, clear the stale request.
        if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
        {
            spellInterruptRequested = false;
            bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
            return true;
        }

        spellInterruptRequested = false;
    }

    // In cmangos a bot waits for the end of each channel. Here only while it tames: the beast is no enemy then
    // (AttackersValue), so the bot would leave the fight, and its journey would end the channel.
    Spell const* channel = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    return channel && AttackersValue::IsTamingSpell(channel->GetSpellInfo());
}

void PlayerbotAI::UpdateTransport(uint32 elapsed)
{
    nextTransportCheck = nextTransportCheck > elapsed ? nextTransportCheck - elapsed : 0;

    // A bot that flies over a ship is not its passenger, and the stop below would end the flight in the air.
    if (nextTransportCheck || bot->IsInFlight())
    {
        return;
    }

    nextTransportCheck = 1000;

    // The bots of a player ride along with the player, and in an instance a fight can be on a ship (the gunships of
    // Icecrown Citadel). Any other bot crosses with a teleport (MovementAction::HandleSpecialMovement). It must not
    // become a passenger while it waits at the dock and the ship comes in below it: the ship takes it away. In
    // cmangos too, such a bot is a passenger only when it goes on board itself.
    if (bot->GetTransport() || (HasGameClientMaster() && master->GetTransport()) || bot->GetMap()->Instanceable())
    {
        Transport* newTransport = bot->GetMap()->GetTransportForPos(bot->GetPhaseMask(), bot->GetPositionX(),
                                                                    bot->GetPositionY(), bot->GetPositionZ(), bot);

        if (newTransport != bot->GetTransport())
        {
            LOG_DEBUG("playerbots", "Bot {} is on a transport", bot->GetName());

            if (bot->GetTransport())
            {
                bot->GetTransport()->RemovePassenger(bot, true);
            }

            if (newTransport)
            {
                newTransport->AddPassenger(bot, true);
            }

            bot->StopMovingOnCurrentPos();
        }
    }

    // A ship sets this state on its passengers. A teleport takes a passenger off the ship but leaves the state,
    // and then the bot finds no path any more.
    if (!bot->GetTransport() && bot->HasUnitState(UNIT_STATE_IGNORE_PATHFINDING))
    {
        bot->ClearUnitState(UNIT_STATE_IGNORE_PATHFINDING);
    }
}

bool PlayerbotAI::UpdateAIReaction(uint32 elapsed, bool minimal, bool canControlSelf)
{
    if (!reactionEngine)
    {
        return false;
    }

    PerfMonitorOperation pmo("PlayerbotAI::UpdateAIReaction", bot->GetMapId());
    bool reactionFound = false;
    bool const reactionInProgress = reactionEngine->Update(elapsed, minimal, canControlSelf, reactionFound);

    if (reactionFound)
    {
        Reaction const* reaction = reactionEngine->GetReaction();
        if (reaction)
        {
            if (reaction->ShouldInterruptCast())
            {
                bot->CastStop();
            }

            if (reaction->ShouldInterruptMovement())
            {
                bot->StopMoving();
                // There is no arrival to wait for now. With it the new move would be refused.
                LastMovement& lastMove = aiObjectContext->GetValue<LastMovement&>("last movement")->Get();
                lastMove.msTime = 0;
                lastMove.lastdelayTime = 0.0f;
            }
        }
    }

    return reactionInProgress;
}

void PlayerbotAI::SetActionDuration(Action const* action)
{
    if (!action)
    {
        return;
    }

    if (action->IsReaction())
    {
        if (reactionEngine)
        {
            reactionEngine->SetReactionDuration(action);
        }
    }
    else
    {
        PlayerbotAIBase::SetActionDuration(action->GetDuration());
    }
}

// Helper function for UpdateAI to check group membership and handle removal if necessary
void PlayerbotAI::UpdateAIGroupMaster()
{
    if (!bot)
    {
        return;
    }

    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return;
    }

    Group* group = bot->GetGroup();
    // In a battleground its own group waits.
    Group const* ownGroup = bot->GetOriginalGroup() ? bot->GetOriginalGroup() : group;
    if (_orderGiver && (!ownGroup || !ownGroup->IsMember(_orderGiver)))
    {
        ForgetOldOrders();
    }

    // If bot is not in group verify that for is RandomBot before clearing  master and resetting.
    if (!group)
    {
        _lostMaster.Clear();
        if (master && (sRandomPlayerbotMgr.IsRandomBot(bot) || sRandomPlayerbotMgr.IsFreeAlt(bot)))
        {
            SetMaster(nullptr);
            Reset(true);
            ResetStrategies();
        }
        return;
    }

    // Bot in BG, but master no longer part of a group: release master
    // Exclude alt and addclass bots as they rely on current (real player) master, security-wise.
    if (bot->InBattleground() && sRandomPlayerbotMgr.IsRandomBot(bot) && master && !master->GetGroup())
    {
        SetMaster(nullptr);
    }

    // The leader sent the player away whom the bot follows.
    if (master && !bot->InBattleground() && sRandomPlayerbotMgr.IsRandomBot(bot) &&
        (IsRealPlayer(master) || IsSelfBot(master)) && !ownGroup->IsMember(master->GetGUID()))
    {
        SetMaster(nullptr);
        ResetStrategies();
    }

    PlayerbotAI* masterBotAI = nullptr;
    if (master)
    {
        masterBotAI = GET_PLAYERBOT_AI(master);
    }

    if (!master || (masterBotAI && !IsSelfBot(master)))
    {
        Player* newMaster = FindNewMaster();
        if (!newMaster && master && !bot->InBattleground() && sRandomPlayerbotMgr.IsRandomBot(bot) &&
            (master->GetGroup() != group || group->IsLeader(bot->GetGUID())))
        {
            // The bot that led it is no longer in the group, or this bot leads it now.
            SetMaster(nullptr);
            ResetStrategies();
        }
        else if (newMaster && newMaster != master)
        {
            master = newMaster;
            botAI->SetMaster(newMaster);
            botAI->ResetStrategies();

            if (!bot->InBattleground())
            {
                botAI->ChangeStrategy(std::string("+") + sPlayerbotAIConfig.GetFollowStrategy(), BOT_STATE_NON_COMBAT);

                if (botAI->GetMaster() == botAI->GetGroupLeader())
                {
                    botAI->TellMaster(
                        PlayerbotTextMgr::instance().GetBotTextOrDefault("hello_follow", "Hello, I follow you!", {}));
                }
                else
                {
                    botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("hello", "Hello!", {}));
                }
            }
            else
            {
                // we're in a battleground, stay with the pack and focus on objective
                botAI->ChangeStrategy("-follow,-wander", BOT_STATE_NON_COMBAT);
            }
        }
    }
}

void PlayerbotAI::UpdateAIInternal([[maybe_unused]] uint32 elapsed, bool minimal)
{
    if (!bot || !bot->GetSession())
    {
        return;
    }

    if (!bot->IsInWorld() || bot->GetMovementMgr().IsBeingTeleported() || bot->IsDuringRemoveFromWorld())
    {
        return;
    }

    if (!bot->GetMap())
    {
        return;  // instances are created and destroyed on demand
    }

    PerfMonitorOperation pmo("PlayerbotAI::UpdateAIInternal", bot->GetMapId());

    ExternalEventHelper helper(aiObjectContext);

    HandleHeardChat();
    if (_aiChat)
    {
        _aiChat->Update();
    }

    // chat replies
    for (auto it = chatReplies.begin(); it != chatReplies.end();)
    {
        time_t checkTime = it->m_time;
        if (checkTime && time(0) < checkTime)
        {
            ++it;
            continue;
        }

        ChatReplyAction::ChatReplyDo(bot, *it);
        it = chatReplies.erase(it);
    }

    HandleCommands();

    botOutgoingPacketHandlers.Handle(helper);
    masterIncomingPacketHandlers.Handle(helper);
    masterOutgoingPacketHandlers.Handle(helper);

    DoNextAction(minimal);
    LogStandingStill();
}

bool PlayerbotAI::HasReasonToStandStill()
{
    return !bot->IsAlive() || !IsActivityAllowedCached() || bot->IsInFlight() || bot->InBattleground() ||
           rpgInfo.GetStatus() == RPG_GO_FISH;
}

void PlayerbotAI::LogStandingStill()
{
    if (!stillSince || bot->GetMapId() != stillPosition.GetMapId() ||
        bot->GetExactDist(&stillPosition) > STANDING_STILL_DISTANCE || HasGameClientMaster() || HasReasonToStandStill())
    {
        stillPosition = bot->GetWorldLocation();
        stillSince = getMSTime();
        return;
    }

    uint32 const time = GetMSTimeDiffToNow(stillSince);
    if (time < STANDING_STILL_TIME)
    {
        return;
    }

    stillSince = getMSTime();
    auto const* doQuest = std::get_if<NewRpgInfo::DoQuest>(&rpgInfo.data);
    Unit* target =
        aiObjectContext->GetValue<Unit*>(currentState == BOT_STATE_COMBAT ? "current target" : "grind target")->Get();
    LOG_DEBUG(
        "playerbots",
        "[Still] {} (level {}) has not moved for {} minutes at ({:.0f},{:.0f},{:.0f}) map {}: "
        "{}, status {}, {}% health, last action {}, quest {}, {}, target {} at {:.0f} yards, last failed attack: {}",
        bot->GetName(), bot->GetLevel(), time / (MINUTE * IN_MILLISECONDS), bot->GetPositionX(), bot->GetPositionY(),
        bot->GetPositionZ(), bot->GetMapId(), currentState == BOT_STATE_COMBAT ? "in a fight" : "not in a fight",
        uint32(rpgInfo.GetStatus()), uint32(bot->GetHealthPct()),
        currentEngine ? currentEngine->GetLastSuccess() : "none", doQuest ? doQuest->questId : 0, rpgInfo.questStep,
        target ? target->GetName() : "none", target ? bot->GetDistance(target) : 0.0f, rpgInfo.attackFailure);
}

bool PlayerbotAI::IsOrderWaiting(Trigger* trigger)
{
    if (!trigger || !trigger->IsExternal())
    {
        return false;
    }

    std::string const name = trigger->getName();
    return trigger->needCheck(getMSTime()) || (reactionEngine && reactionEngine->HasOrder(name)) ||
           (currentEngine && currentEngine->HasOrder(name));
}

void PlayerbotAI::HandleCommands()
{
    // Longer than an order stays in the queue. A trigger that no strategy uses keeps its order for ever.
    constexpr uint32 MAX_WAIT = 6 * IN_MILLISECONDS;

    ExternalEventHelper helper(aiObjectContext);

    for (auto it = chatCommands.begin(); it != chatCommands.end();)
    {
        time_t& checkTime = it->GetTime();
        if (checkTime && time(nullptr) < checkTime)
        {
            ++it;
            continue;
        }

        // The sender may have logged out or lost permission while the command waited; drop it silently.
        Player* owner = ObjectAccessor::FindPlayer(it->GetOwnerGuid());
        if (!owner || !GetSecurity()->CheckLevelFor(it->GetRequiredLevel(), true, owner))
        {
            it = chatCommands.erase(it);
            continue;
        }

        std::string const& command = it->GetCommand();
        if (command.empty())
        {
            it = chatCommands.erase(it);
            continue;
        }

        // Not in cmangos: a macro with "co +aoe" and "co -boost". The trigger and the queue keep only one of them, so
        // the second one waits for the first.
        if (IsOrderWaiting(helper.FindOrder(command).first) && it->CanStillWait(MAX_WAIT))
        {
            ++it;
            continue;
        }

        if (!helper.ParseChatCommand(command, owner) && it->GetType() == CHAT_MSG_WHISPER)
        {
            // ostringstream out; out << "Unknown command " << command;
            // TellPlayer(out);
            // helper.ParseChatCommand("help");
        }

        it = chatCommands.erase(it);
    }
}

std::map<std::string, ChatMsg> chatMap;
void PlayerbotAI::HandleCommand(uint32 type, std::string const& text, Player& fromPlayer, const uint32 lang)
{
    if (!bot)
    {
        return;
    }

    std::string filtered = text;

    if (!IsAllowedCommand(filtered) && !GetSecurity()->CheckLevelFor(PlayerbotSecurityLevel::PLAYERBOT_SECURITY_INVITE,
                                                                     type != CHAT_MSG_WHISPER, &fromPlayer))
    {
        return;
    }

    if (type == CHAT_MSG_ADDON)
    {
        return;
    }

    if (filtered.find("BOT\t") == 0)  // Mangosbot has BOT prefix so we remove that.
    {
        filtered = filtered.substr(4);
    }
    else if (lang == LANG_ADDON)  // Other addon messages should not command bots.
    {
        return;
    }

    if (type == CHAT_MSG_SYSTEM)
    {
        return;
    }

    if (sPlayerbotAIConfig.HasSeveralCommands(filtered))
    {
        std::vector<std::string> commands;
        split(commands, filtered, sPlayerbotAIConfig.CommandSeparator.c_str());
        for (std::vector<std::string>::iterator i = commands.begin(); i != commands.end(); ++i)
        {
            HandleCommand(type, *i, fromPlayer);
        }
        return;
    }

    if (!sPlayerbotAIConfig.CommandPrefix.empty())
    {
        if (filtered.find(sPlayerbotAIConfig.CommandPrefix) != 0)
        {
            return;
        }

        filtered = filtered.substr(sPlayerbotAIConfig.CommandPrefix.size());
    }

    if (chatMap.empty())
    {
        chatMap["#w "] = CHAT_MSG_WHISPER;
        chatMap["#p "] = CHAT_MSG_PARTY;
        chatMap["#r "] = CHAT_MSG_RAID;
        chatMap["#a "] = CHAT_MSG_ADDON;
        chatMap["#g "] = CHAT_MSG_GUILD;
    }
    currentChat = std::pair<ChatMsg, time_t>(CHAT_MSG_WHISPER, 0);
    for (std::map<std::string, ChatMsg>::iterator i = chatMap.begin(); i != chatMap.end(); ++i)
    {
        if (filtered.find(i->first) == 0)
        {
            filtered = filtered.substr(3);
            currentChat = std::pair<ChatMsg, time_t>(i->second, time(0) + 2);
            break;
        }
    }

    // With a filter that is left over it is for others.
    filtered = chatFilter.Filter(trim((std::string&)filtered));
    if (filtered.empty() || filtered.starts_with('@'))
    {
        return;
    }

    // Security gate for all commands, including "debug" (same rule as the Player* overload).
    if (!IsAllowedCommand(filtered, &fromPlayer) &&
        !GetSecurity()->CheckLevelFor(PlayerbotSecurityLevel::PLAYERBOT_SECURITY_ALLOW_ALL, type != CHAT_MSG_WHISPER,
                                      &fromPlayer))
    {
        return;
    }

    if (filtered.substr(0, 6) == "debug ")
    {
        std::string response = HandleRemoteCommand(filtered.substr(6));
        WorldPacket data;
        ChatHandler::BuildChatPacket(data, CHAT_MSG_ADDON, LANG_ADDON, bot->GetGUID(), {}, response, CHAT_TAG_NONE,
                                     bot->GetName());
        ServerFacade::instance().SendPacket(&fromPlayer, &data);
        return;
    }

    bool const allowedCommand = IsAllowedCommand(filtered, &fromPlayer);

    PlayerbotSecurityLevel const requiredLevel =
        allowedCommand ? PLAYERBOT_SECURITY_DENY_ALL : PLAYERBOT_SECURITY_ALLOW_ALL;

    if (type == CHAT_MSG_RAID_WARNING && filtered.find(bot->GetName()) != std::string::npos &&
        filtered.find("award") == std::string::npos)
    {
        chatCommands.push_back(ChatCommandHolder("warning", fromPlayer.GetGUID(), requiredLevel, type));
        return;
    }

    if ((filtered.size() > 2 && filtered.substr(0, 2) == "d ") ||
        (filtered.size() > 3 && filtered.substr(0, 3) == "do "))
    {
        Event event("do", "", &fromPlayer);
        std::string action = filtered.substr(filtered.find(" ") + 1);
        DoSpecificAction(action, event);
    }

    if (ChatHelper::parseValue("command", filtered).substr(0, 3) == "do ")
    {
        Event event("do", "", &fromPlayer);
        std::string action = ChatHelper::parseValue("command", filtered);
        action = action.substr(3);
        DoSpecificAction(action, event);
    }
    else if (type != CHAT_MSG_WHISPER && filtered.size() > 6 && filtered.substr(0, 6) == "queue ")
    {
        std::string remaining = filtered.substr(filtered.find(" ") + 1);
        int index = 1;
        Group* group = bot->GetGroup();
        if (group)
        {
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
            {
                if (ref->GetSource() == master)
                {
                    continue;
                }

                if (ref->GetSource() == bot)
                {
                    break;
                }

                index++;
            }
        }

        chatCommands.push_back(
            ChatCommandHolder(remaining, fromPlayer.GetGUID(), requiredLevel, type, time(0) + index));
    }
    else if (filtered == "reset")
    {
        Reset(true);
    }

    // TODO: missing implementation to port
    /*else if (filtered == "logout")
    {
        if (!(bot->IsStunnedByLogout() || bot->GetSession()->IsLoggingOut()))
        {
            if (type == CHAT_MSG_WHISPER)
                TellPlayer(&fromPlayer, BOT_TEXT("logout_start"));

            if (master && master->GetPlayerbotMgr())
                SetShouldLogOut(true);
        }
    }
    else if (filtered == "logout cancel")
    {
        if (bot->IsStunnedByLogout() || bot->GetSession()->IsLoggingOut())
        {
            if (type == CHAT_MSG_WHISPER)
                TellPlayer(&fromPlayer, BOT_TEXT("logout_cancel"));

            WorldPacket p;
            bot->GetSession()->HandleLogoutCancelOpcode(p);
            SetShouldLogOut(false);
        }
    }
    else if ((filtered.size() > 5) && (filtered.substr(0, 5) == "wait ") && (filtered.find("wait for attack") ==
    std::string::npos))
    {
        std::string remaining = filtered.substr(filtered.find(" ") + 1);
        uint32 delay = atof(remaining.c_str()) * IN_MILLISECONDS;
        if (delay > 20000)
        {
            bot->TellMaster(&fromPlayer, "Max wait time is 20 seconds!");
            return;
        }

        IncreaseAIInternalUpdateDelay(delay);
        isWaiting = true;
        TellPlayer(&fromPlayer, "Waiting for " + remaining + " seconds!");
        return;
    }*/

    else
    {
        chatCommands.push_back(ChatCommandHolder(filtered, fromPlayer.GetGUID(), requiredLevel, type));
    }
}

void PlayerbotAI::TeleportTo(WorldLocation loc, bool resetAI)
{
    if (!bot || bot->GetMovementMgr().IsBeingTeleported() || !bot->IsInWorld())
    {
        return;
    }

    bot->GetMotionMaster()->Clear();
    if (resetAI)
    {
        Reset(true);
    }
    else
    {
        bot->InterruptNonMeleeSpells(true);
    }
    bot->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_TELEPORTED | AURA_INTERRUPT_FLAG_CHANGE_MAP);
    bot->GetMovementMgr().TeleportTo(loc.GetMapId(), loc.GetPositionX(), loc.GetPositionY(), loc.GetPositionZ(),
                                     loc.GetOrientation());
    bot->SendMovementFlagUpdate();
}

// cmangos: "fix bots in BG not having proper strategies". The strategies are reset when the bot accepts the invitation,
// but it is not in the battleground yet. So it came in with those for the world and planned quest trips there. The same
// on the way back, when the server ends the battleground.
void PlayerbotAI::UpdateBattlegroundStrategies()
{
    if (bot->GetMovementMgr().IsBeingTeleported() || !bot->IsInWorld())
    {
        return;
    }

    uint32 const battlegroundId = bot->GetBattleground() ? bot->GetBattlegroundId() : 0;
    if (battlegroundId == strategiesBattlegroundId)
    {
        return;
    }

    strategiesBattlegroundId = battlegroundId;
    rpgInfo.ChangeToIdle();
    ResetStrategies(true);
}

void PlayerbotAI::RunInWorldThread(std::function<void(Player*)> function)
{
    if (WorldThread::IsCurrent())
    {
        function(bot);
        return;
    }

    WorldThread::Add(
        [guid = bot->GetGUID(), function = std::move(function)]()
        {
            Player* bot = ObjectAccessor::FindPlayer(guid);
            if (bot && GET_PLAYERBOT_AI(bot))
            {
                function(bot);
            }
        });
}

bool PlayerbotAI::RunActionInWorldThread(std::string const& name, Event const& event)
{
    if (WorldThread::IsCurrent())
    {
        return false;
    }

    RunInWorldThread(
        [name, event](Player* bot)
        {
            // The player that gave the command can be gone.
            if (!event.HasOwner() || event.getOwner())
            {
                GET_PLAYERBOT_AI(bot)->DoSpecificAction(name, event, true);
            }
        });
    return true;
}

void PlayerbotAI::OrderAgain(std::string const& order, Player* player)
{
    HandleCommand(CHAT_MSG_WHISPER, sPlayerbotAIConfig.CommandPrefix + order, player);
}

void PlayerbotAI::DoActionLater(std::string const& name)
{
    WorldThread::Add(
        [guid = bot->GetGUID(), name]()
        {
            Player* bot = ObjectAccessor::FindPlayer(guid);
            if (PlayerbotAI* botAI = bot ? GET_PLAYERBOT_AI(bot) : nullptr)
            {
                botAI->DoSpecificAction(name);
            }
        });
}

void PlayerbotAI::HandleTeleportAck()
{
    if (!bot || !bot->GetSession())
    {
        return;
    }

    // Skip acknowledgment for SelfBots. The player's client handles that.
    if (IsSelfBot(bot))
    {
        return;
    }

    /*
     * FAR TELEPORT (worldport / map change)
     * Player may NOT be in world or grid here.
     * Handle this FIRST.
     */
    if (bot->GetMovementMgr().IsBeingTeleportedFar())
    {
        bot->GetSession()->HandleMoveWorldportAck();

        // after worldport ACK the player should be in a valid map
        if (!bot->GetMap())
        {
            LOG_ERROR("playerbot", "Bot {} has no map after worldport ACK", bot->GetGUID().ToString());
            return;
        }

        // apply instance-related strategies after map attach
        if (sPlayerbotAIConfig.ApplyInstanceStrategies)
        {
            ApplyInstanceStrategies(bot->GetMapId(), true);
        }

        // Without a player, a bot only leaves area spells outside of dungeons (AiFactory).
        if (sPlayerbotAIConfig.AutoAvoidAoe && !HasGameClientMaster())
        {
            ChangeStrategy(bot->GetMap()->IsDungeon() ? "-avoid aoe" : "+avoid aoe", BOT_STATE_COMBAT);
        }

        if (sPlayerbotAIConfig.RestrictHealerDPS)
        {
            EvaluateHealerDpsStrategy();
        }

        // Reset the AI state after the teleport, but keep the RPG status, as cmangos keeps its travel
        // target here. A route leg (ship, portal, dungeon entrance) changes the map in the middle of a
        // status. A teleport that must end the status (random teleport) resets in TeleportTo.
        NewRpgInfo const keptRpgInfo = rpgInfo;
        aiObjectContext->GetValue<LastMovement&>("last movement")->Get().KeepTrip(WorldPosition(bot));
        Reset(true, true);
        rpgInfo = keptRpgInfo;

        // clear movement only AFTER teleport is finalized and bot is in world. Skip during a taxi map-transfer
        if (bot->IsInWorld() && bot->GetMotionMaster() && !bot->IsInFlight())
        {
            bot->GetMotionMaster()->Clear(true);
            bot->StopMoving();

            // After a battleground a bot comes back to where it was, also in the middle of a flight.
            BotMovementFlags::PutOnGround(bot);
        }

        // simulate far teleport latency
        SetNextCheckDelay(urand(2000, 5000));
        return;
    }

    /*
     * NEAR TELEPORT (same map / instance)
     * Player MUST be in world (and in grid).
     */
    if (bot->GetMovementMgr().IsBeingTeleportedNear())
    {
        if (!bot->IsInWorld())
        {
            return;
        }

        // The answer of a client needs the number of this teleport. A bot has no client: the core finishes it.
        bot->GetSession()->CompleteNearTeleport();

        // clear movement after successful relocation
        if (bot->GetMotionMaster())
        {
            bot->GetMotionMaster()->Clear(true);
            bot->StopMoving();
        }

        // simulate near teleport latency, but not after the Killing Spree of the bot
        if (!bot->IsInCombat())
        {
            SetNextCheckDelay(urand(1000, 2000));
        }

        return;
    }
}

void PlayerbotAI::Reset(bool full, bool keepsOrders)
{
    if (bot->HasUnitState(UNIT_STATE_IN_FLIGHT))
    {
        return;
    }

    WorldSession* botWorldSessionPtr = bot->GetSession();
    bool logout = botWorldSessionPtr->ShouldLogOut(time(nullptr));

    // cancel logout
    if (!logout && bot->GetSession()->IsLoggingOut())
    {
        WorldPackets::Character::LogoutCancel data = WorldPacket(CMSG_LOGOUT_CANCEL);
        bot->GetSession()->HandleLogoutCancelOpcode(data);
        TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("logout_cancel", "Logout cancelled!", {}));
    }

    // As in cmangos: a fight that takes this long does not end by itself, for example with a creature that
    // neither side can reach.
    time_t const combatStart = aiObjectContext->GetValue<time_t>("combat start time")->Get();
    if (full && currentState == BOT_STATE_COMBAT && bot->IsInCombat() && !HasGameClientMaster() && combatStart &&
        time(nullptr) - combatStart > MAX_COMBAT_TIME)
    {
        LOG_DEBUG("playerbots", "[Unstuck] {}: end a fight of {} seconds", bot->GetName(),
                  uint32(time(nullptr) - combatStart));
        bot->CombatStopWithPets();
        aiObjectContext->GetValue<bool>("combat::self target")->Reset();
    }

    // As in cmangos: the clock runs on while the bot is in combat, or a reset every 5 seconds starts it again.
    if (!bot->IsInCombat())
    {
        aiObjectContext->GetValue<time_t>("combat start time")->Set(0);
    }

    currentEngine = engines[BOT_STATE_NON_COMBAT];
    currentState = BOT_STATE_NON_COMBAT;
    nextAICheckDelay = 0;
    if (reactionEngine)
    {
        reactionEngine->ResetReactions();
    }
    whispers.clear();

    aiObjectContext->GetValue<Unit*>("old target")->Set(nullptr);
    aiObjectContext->GetValue<Unit*>("current target")->Set(nullptr);
    aiObjectContext->GetValue<GuidVector>("prioritized targets")->Reset();
    aiObjectContext->GetValue<ObjectGuid>("pull target")->Set(ObjectGuid::Empty);
    aiObjectContext->GetValue<ObjectGuid>("pull strategy target")->Set(ObjectGuid::Empty);
    aiObjectContext->GetValue<LootObject>("loot target")->Set(LootObject());
    aiObjectContext->GetValue<LockpickTarget>("lockpick target")->Set(LockpickTarget());
    aiObjectContext->GetValue<uint32>("lfg proposal")->Set(0);
    bot->SetTarget();

    LastSpellCast& lastSpell = aiObjectContext->GetValue<LastSpellCast&>("last spell cast")->Get();
    lastSpell.Reset();

    // As in cmangos, or two bots could stay in a trade that no one ends.
    if (bot->GetTradeData())
    {
        bot->TradeCancel(true);
    }

    if (full)
    {
        // clear() also drops the teleport throttle and the wait at a dock: they belong to the old place.
        aiObjectContext->GetValue<LastMovement&>("last movement")->Get().clear();
        aiObjectContext->GetValue<LastMovement&>("last movement")->Get().Set(nullptr);
        aiObjectContext->GetValue<LastMovement&>("last area trigger")->Get().Set(nullptr);
        aiObjectContext->GetValue<LastMovement&>("last taxi")->Get().Set(nullptr);
        rpgInfo = NewRpgInfo();
    }

    bot->GetMotionMaster()->Clear();
    bot->CastStop();

    if (full)
    {
        for (uint8 i = 0; i < BOT_STATE_MAX; i++)
        {
            if (!keepsOrders)
            {
                engines[i]->Reset();
            }

            engines[i]->Init();
        }
    }
}

void PlayerbotAI::LeaveOrDisbandGroup()
{
    if (!bot || !bot->GetGroup() || IsSelfBot(bot))
    {
        return;
    }

    // In the world thread at once: the bot can be on its way into another group.
    if (WorldThread::IsCurrent())
    {
        WorldPacket packet(CMSG_GROUP_DISBAND);
        bot->GetSession()->HandleGroupDisbandOpcode(packet);
    }
    else
    {
        bot->GetSession()->QueuePacket(new WorldPacket(CMSG_GROUP_DISBAND));
    }
}

bool PlayerbotAI::IsAllowedCommand(std::string const text, Player* from)
{
    if (from && from != master && !sPlayerbotAIConfig.IsInRandomAccountList(bot->GetSession()->GetAccountId()))
    {
        return text.starts_with("who") || text.starts_with("where") || text.starts_with("pvp stats") ||
               text == "rpg status";
    }

    if (unsecuredCommands.empty())
    {
        unsecuredCommands.insert("who");
        unsecuredCommands.insert("wts");
        unsecuredCommands.insert("sendmail");
        unsecuredCommands.insert("invite");
        unsecuredCommands.insert("leave");
        unsecuredCommands.insert("join");
        unsecuredCommands.insert("lfg");
        unsecuredCommands.insert("pvp stats");
        unsecuredCommands.insert("rpg status");
        // "guild invite" of cmangos
        unsecuredCommands.insert("ginvite");
        unsecuredCommands.insert("where");
    }

    for (std::set<std::string>::iterator i = unsecuredCommands.begin(); i != unsecuredCommands.end(); ++i)
    {
        if (text.find(*i) == 0)
        {
            return true;
        }
    }

    return false;
}

/// All random bots hear a channel. "where is the mailbox?" is not for them, but with a filter ("@60 where") it is. And
/// in a channel only some of the bots of a full server look at an offer ("wts [item]"), else hundreds whisper.
static bool IsForOthers(uint32 type, std::string const& text)
{
    constexpr uint32 MAX_BUYERS = 300;
    bool const isPublic =
        type == CHAT_MSG_CHANNEL || type == CHAT_MSG_SAY || type == CHAT_MSG_YELL || type == CHAT_MSG_GUILD;
    return (isPublic && text.starts_with("where")) || (type == CHAT_MSG_CHANNEL && text.starts_with("wts ") &&
                                                       urand(0, sRandomPlayerbotMgr.GetPlayerbotsCount()) > MAX_BUYERS);
}

void PlayerbotAI::HandleCommand(uint32 type, std::string const text, Player* fromPlayer)
{
    // cmangos: for these commands a bot leaves a group of bots, so that group is no reason to refuse.
    bool const isForOtherGroup = (text == "join" || text.starts_with("lfg")) && bot->GetGroup() &&
                                 bot->GetGroup() != fromPlayer->GetGroup() &&
                                 (!HasGameClientMaster() || master == fromPlayer);

    // From cmangos: random bots answer these to everybody, whatever their level or group is. Only a whisper: in a
    // channel all bots of the server would answer.
    bool const isQuestion = type == CHAT_MSG_WHISPER && sRandomPlayerbotMgr.IsRandomBot(bot) &&
                            (text == "who" || text.starts_with("who ") || text == "where" || text.starts_with("wts "));
    if (!isQuestion &&
        !GetSecurity()->CheckLevelFor(PLAYERBOT_SECURITY_INVITE, type != CHAT_MSG_WHISPER, fromPlayer, isForOtherGroup))
    {
        return;
    }

    if (type == CHAT_MSG_ADDON || type == CHAT_MSG_SYSTEM)
    {
        return;
    }

    if (sPlayerbotAIConfig.HasSeveralCommands(text))
    {
        std::vector<std::string> commands;
        split(commands, text, sPlayerbotAIConfig.CommandSeparator.c_str());
        for (std::vector<std::string>::iterator i = commands.begin(); i != commands.end(); ++i)
        {
            HandleCommand(type, *i, fromPlayer);
        }

        return;
    }

    std::string filtered = text;
    if (!sPlayerbotAIConfig.CommandPrefix.empty())
    {
        if (filtered.find(sPlayerbotAIConfig.CommandPrefix) != 0)
        {
            return;
        }

        filtered = filtered.substr(sPlayerbotAIConfig.CommandPrefix.size());
    }

    if (chatMap.empty())
    {
        chatMap["#w "] = CHAT_MSG_WHISPER;
        chatMap["#p "] = CHAT_MSG_PARTY;
        chatMap["#r "] = CHAT_MSG_RAID;
        chatMap["#a "] = CHAT_MSG_ADDON;
        chatMap["#g "] = CHAT_MSG_GUILD;
    }

    currentChat = std::pair<ChatMsg, time_t>(CHAT_MSG_WHISPER, 0);
    for (std::map<std::string, ChatMsg>::iterator i = chatMap.begin(); i != chatMap.end(); ++i)
    {
        if (filtered.find(i->first) == 0)
        {
            filtered = filtered.substr(3);
            currentChat = std::pair<ChatMsg, time_t>(i->second, time(nullptr) + 2);
            break;
        }
    }

    // With a filter that is left over it is for others.
    bool const isForOthers = fromPlayer != master && IsForOthers(type, trim(filtered));
    filtered = chatFilter.Filter(filtered);
    if (filtered.empty() || filtered.starts_with('@') || isForOthers)
    {
        return;
    }

    // Gate "debug" to prevent AI state leaking to INVITE-level players.
    if (!IsAllowedCommand(filtered, fromPlayer) &&
        (!GetSecurity()->CheckLevelFor(PLAYERBOT_SECURITY_ALLOW_ALL, type != CHAT_MSG_WHISPER, fromPlayer)))
    {
        return;
    }

    if (filtered.substr(0, 6) == "debug ")
    {
        std::string const response = HandleRemoteCommand(filtered.substr(6));
        WorldPacket data;
        ChatHandler::BuildChatPacket(data, (ChatMsg)type, type == CHAT_MSG_ADDON ? LANG_ADDON : LANG_UNIVERSAL, bot,
                                     nullptr, response.c_str());
        fromPlayer->SendDirectMessage(&data);
        return;
    }
    bool const allowedCommand = IsAllowedCommand(filtered, fromPlayer);

    // A bot in a group of bots is at the level TALK for everybody else.
    PlayerbotSecurityLevel const allowedLevel =
        isForOtherGroup || isQuestion ? PLAYERBOT_SECURITY_TALK : PLAYERBOT_SECURITY_INVITE;
    PlayerbotSecurityLevel const requiredLevel = allowedCommand ? allowedLevel : PLAYERBOT_SECURITY_ALLOW_ALL;

    if (type == CHAT_MSG_RAID_WARNING && filtered.find(bot->GetName()) != std::string::npos &&
        filtered.find("award") == std::string::npos)
    {
        chatCommands.push_back(ChatCommandHolder("warning", fromPlayer->GetGUID(), requiredLevel, type));
        return;
    }

    if ((filtered.size() > 2 && filtered.substr(0, 2) == "d ") ||
        (filtered.size() > 3 && filtered.substr(0, 3) == "do "))
    {
        DoActionLater(filtered.substr(filtered.find(" ") + 1));
    }
    else if (type != CHAT_MSG_WHISPER && filtered.size() > 6 && filtered.substr(0, 6) == "queue ")
    {
        std::string const remaining = filtered.substr(filtered.find(" ") + 1);
        uint32 index = 1;

        if (Group* group = bot->GetGroup())
        {
            for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
            {
                if (ref->GetSource() == master)
                {
                    continue;
                }

                if (ref->GetSource() == bot)
                {
                    break;
                }

                ++index;
            }
        }

        chatCommands.push_back(
            ChatCommandHolder(remaining, fromPlayer->GetGUID(), requiredLevel, type, time(nullptr) + index));
    }
    else if (filtered == "reset")
    {
        Reset(true);
    }
    else if (filtered == "logout")
    {
        if (bot->GetSession()->IsLoggingOut())
        {
            return;
        }

        // Verify the command came from this bot's master. Also handles nullptr
        if (fromPlayer != master)
        {
            if (type == CHAT_MSG_WHISPER)
            {
                std::string message = PlayerbotTextMgr::instance().GetBotTextOrDefault("bot_not_your_master",
                                                                                       "You are not my master!", {});
                bot->Whisper(message, LANG_UNIVERSAL, fromPlayer);
            }
            return;
        }

        PlayerbotMgr* masterBotMgr = GET_PLAYERBOT_MGR(master);
        if (!masterBotMgr)
        {
            return;
        }

        // Only respond if this bot is in master's collection (alt/addclass)
        if (masterBotMgr->GetPlayerBot(bot->GetGUID()))
        {
            if (type == CHAT_MSG_WHISPER)
            {
                std::string message =
                    PlayerbotTextMgr::instance().GetBotTextOrDefault("logout_start", "I'm logging out!", {});
                TellMaster(message);
            }

            // Not at once: the chat code that called us still uses the bot and its group.
            WorldThread::Add(
                [botGuid = bot->GetGUID(), masterGuid = master->GetGUID()]()
                {
                    Player* master = ObjectAccessor::FindConnectedPlayer(masterGuid);
                    if (PlayerbotMgr* mgr = master ? GET_PLAYERBOT_MGR(master) : nullptr)
                    {
                        mgr->LogoutPlayerBot(botGuid);
                    }
                });
        }
        else if (type == CHAT_MSG_WHISPER)
        {
            std::string message = PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "bot_rndbot_no_logout", "You can't command me to logout!", {});
            TellMaster(message);
        }
    }
    else if (filtered == "logout cancel")
    {
        if (!bot->GetSession()->IsLoggingOut())
        {
            return;
        }

        if (type == CHAT_MSG_WHISPER)
        {
            std::string message =
                PlayerbotTextMgr::instance().GetBotTextOrDefault("logout_cancel", "Logout cancelled!", {});
            TellMaster(message);
        }

        WorldPackets::Character::LogoutCancel data = WorldPacket(CMSG_LOGOUT_CANCEL);
        bot->GetSession()->HandleLogoutCancelOpcode(data);
    }
    else
    {
        chatCommands.push_back(ChatCommandHolder(filtered, fromPlayer->GetGUID(), requiredLevel, type));
    }
}

AiChat& PlayerbotAI::GetAiChat()
{
    if (!_aiChat)
    {
        _aiChat = std::make_unique<AiChat>(this);
    }

    return *_aiChat;
}

bool PlayerbotAI::IsTalkingToCreature() const
{
    return _aiChat && _aiChat->IsTalking();
}

void PlayerbotAI::HandleHeardChat()
{
    listensToChat =
        (sPlayerbotAIConfig.RandomBotTalk || AiChat::IsUsedBy(this)) && !HasStrategy("silent", BOT_STATE_NON_COMBAT);

    std::vector<WorldPacket> packets;
    {
        std::lock_guard<std::mutex> const guard(heardChatLock);
        packets.swap(heardChat);
    }

    if (packets.empty() || !AllowActivity())
    {
        return;
    }

    for (WorldPacket& packet : packets)
    {
        ThinkOfAnswer(packet);
    }
}

// Whether the bot answers what it heard, and when (from cmangos). It mostly answers a player, and other bots seldom.
void PlayerbotAI::ThinkOfAnswer(WorldPacket& packet)
{
    if (packet.size() > WorldPacket::DEFAULT_SIZE)
    {
        return;
    }

    uint8 type;
    uint32 language, flags, length;
    ObjectGuid speaker, target;
    std::string channel, message;
    packet.rpos(0);
    packet >> type >> language >> speaker >> flags;
    if (packet.GetOpcode() == SMSG_GM_MESSAGECHAT)
    {
        std::string gameMaster;
        packet >> length >> gameMaster;
    }

    switch (type)
    {
        case CHAT_MSG_CHANNEL:
            packet >> channel;
            break;
        case CHAT_MSG_SAY:
        case CHAT_MSG_PARTY:
        case CHAT_MSG_PARTY_LEADER:
        case CHAT_MSG_YELL:
        case CHAT_MSG_WHISPER:
        case CHAT_MSG_GUILD:
            break;
        default:
            return;
    }

    packet >> target >> length >> message;
    if (language == LANG_ADDON || message.empty())
    {
        return;
    }

    // It hears its own words too. "d:" marks the messages of the strategy "debug llm".
    bool const isAiChat = AiChat::IsUsedBy(this);
    if (speaker == bot->GetGUID() || (isAiChat && message.starts_with("d:")))
    {
        if (isAiChat && speaker == bot->GetGUID())
        {
            GetAiChat().Remember(GetChatChannelSource(type, channel), message);
        }

        return;
    }

    // Everybody hears this channel. With 3,000 bots each word of a player gets 600 answers, and each answer more than
    // one other. cmangos lets them talk.
    bool const isMentioned = message.find(bot->GetName()) != std::string::npos;
    if (channel == "World" && !isMentioned)
    {
        return;
    }

    Value<time_t>* lastSaid = GetAiObjectContext()->GetValue<time_t>("last said", "chat");
    // As in cmangos: a free altbot counts as a bot too, but not while its player plays it.
    Player* const speakingPlayer = ObjectAccessor::FindPlayer(speaker);
    bool const isBot =
        sPlayerbotAIConfig.IsInRandomAccountList(sCharacterCache->GetCharacterAccountIdByGuid(speaker)) ||
        (speakingPlayer && sRandomPlayerbotMgr.IsFreeAlt(speakingPlayer) && !IsRealPlayer(speakingPlayer));
    bool const isPaused = time(nullptr) < lastSaid->Get();
    // The language model always answers a player, and needs its time to think.
    if ((!isAiChat || isBot) && !WantsToAnswer(message, type, isBot, isMentioned, isPaused, speaker))
    {
        return;
    }

    uint32 const delay = isAiChat ? 0 : (inCombat ? urand(15, 30) : urand(10, 20));
    std::string name;
    sCharacterCache->GetCharacterNameByGuid(speaker, name);
    chatReplies.emplace_back(type, speaker.GetCounter(), target.GetCounter(), message, channel, name,
                             time(nullptr) + delay);
    lastSaid->Set(time(nullptr) + urand(5, 25));
}

bool PlayerbotAI::WantsToAnswer(std::string const& message, uint32 type, bool isBot, bool isMentioned, bool isPaused,
                                ObjectGuid speaker)
{
    if (isBot && isPaused)
    {
        return false;
    }

    // In a battleground only to its name, or to a player near it.
    if (bot->InBattleground() && !isMentioned && (type == CHAT_MSG_CHANNEL || isBot))
    {
        return false;
    }

    if (HasGameClientMaster() && speaker != GetMaster()->GetGUID())
    {
        return false;
    }

    std::set<uint32> const itemIds = ChatHelper::ExtractAllItemIds(message);
    if (sPlayerbotAIConfig.ToxicLinksRepliesChance && StringStartsWithI(message, sPlayerbotAIConfig.ToxicLinksPrefix) &&
        (!itemIds.empty() || !ChatHelper::ExtractAllQuestIds(message).empty()))
    {
        return !urand(0, 50) && urand(1, 100) <= sPlayerbotAIConfig.ToxicLinksRepliesChance;
    }

    if (sPlayerbotAIConfig.ThunderfuryRepliesChance && itemIds.contains(19019))
    {
        return !urand(0, 60) && urand(1, 100) <= sPlayerbotAIConfig.ThunderfuryRepliesChance;
    }

    if (type == CHAT_MSG_GUILD && urand(1, 100) > sPlayerbotAIConfig.GuildRepliesRate)
    {
        return false;
    }

    if (isBot)
    {
        return !urand(0, 20) && !urand(0, 20 + 10 * isMentioned);
    }

    return isMentioned || !urand(0, 4);
}

void PlayerbotAI::HandleBotOutgoingPacket(WorldPacket const& packet)
{
    if (packet.empty())
    {
        return;
    }

    if (!bot)
    {
        return;
    }

    // "You will be saved to this instance", on the way into it. The core takes that as a yes after 60 seconds, and
    // until then the bot may not loot.
    if (packet.GetOpcode() == SMSG_INSTANCE_LOCK_WARNING_QUERY && !IsSelfBot(bot))
    {
        WorldPacket* answer = new WorldPacket(CMSG_INSTANCE_LOCK_RESPONSE, 1);
        *answer << uint8(1);
        bot->GetSession()->QueuePacket(answer);
        return;
    }

    if (!bot->IsInWorld() || bot->IsDuringRemoveFromWorld())
    {
        // In a teleport it keeps the questions of others (cmangos keeps every packet). The core does not ask again, and
        // refuses a new invitation as long as the first one has no answer.
        if (QUESTIONS.contains(packet.GetOpcode()))
        {
            botOutgoingPacketHandlers.AddPacket(packet);
        }

        return;
    }

    switch (packet.GetOpcode())
    {
        case SMSG_SPELL_FAILURE:
        {
            WorldPacket p(packet);
            p.rpos(0);
            ObjectGuid casterGuid;
            p >> casterGuid.ReadAsPacked();
            if (casterGuid != bot->GetGUID())
            {
                return;
            }
            uint8 count, result;
            uint32 spellId;
            p >> count >> spellId >> result;
            SpellInterrupted(spellId);
            return;
        }
        case SMSG_SPELL_DELAYED:
        {
            WorldPacket p(packet);
            p.rpos(0);
            ObjectGuid casterGuid;
            p >> casterGuid.ReadAsPacked();
            if (casterGuid != bot->GetGUID())
            {
                return;
            }

            uint32 delaytime;
            p >> delaytime;
            if (delaytime <= 1000)
            {
                IncreaseNextCheckDelay(delaytime);
            }
            return;
        }
        case SMSG_EMOTE:  // do not react to NPC emotes
        {
            WorldPacket p(packet);
            ObjectGuid source;
            uint32 emoteId;
            p.rpos(0);
            p >> emoteId >> source;
            if (source.IsPlayer())
            {
                botOutgoingPacketHandlers.AddPacket(packet);
            }

            return;
        }
        // The bot reads it in its own update: this is the thread of the one who speaks.
        case SMSG_MESSAGECHAT:
        case SMSG_GM_MESSAGECHAT:  // everything that somebody with the rights of a game master says
        {
            constexpr size_t MAX_HEARD_CHAT = 20;
            if (!listensToChat)
            {
                return;
            }

            std::lock_guard<std::mutex> const guard(heardChatLock);
            if (heardChat.size() < MAX_HEARD_CHAT)
            {
                heardChat.push_back(packet);
            }

            return;
        }
        case SMSG_FORCE_MOVE_ROOT:    // CMSG_FORCE_MOVE_ROOT_ACK
        case SMSG_FORCE_MOVE_UNROOT:  // CMSG_FORCE_MOVE_UNROOT_ACK
        {
            // It can be about another unit, that the bot controls.
            WorldPacket p(packet);
            p.rpos(0);
            ObjectGuid guid;
            p >> guid.ReadAsPacked();
            if (guid != bot->GetGUID())
            {
                return;
            }

            // Quick fix for CMSG_FORCE_MOVE_ROOT_ACK and CMSG_FORCE_MOVE_UNROOT_ACK:
            // this should resolve issues with MOVEMENTFLAG_ROOT being permanently set
            // when rooted during lost client control (charm + root effects)
            // @see https://github.com/azerothcore/azerothcore-wotlk/pull/23147
            bool forceRoot = (packet.GetOpcode() == SMSG_FORCE_MOVE_ROOT);
            if (forceRoot)
            {
                bot->m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_MASK_MOVING_FLY);
                bot->m_movementInfo.AddMovementFlag(MOVEMENTFLAG_ROOT);

                // A flight goes on to its landing, but the way after it ends here. The root flag must not be there
                // together with the flags of a move.
                if (aiObjectContext->GetValue<LastMovement&>("last movement")->Get().IsJumping(bot))
                {
                    bot->m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_MASK_MOVING);
                    bot->GetMotionMaster()->MovementExpiredOnSlot(MOTION_SLOT_ACTIVE, false);
                }
                else
                {
                    bot->StopMoving();
                }
            }
            else
            {
                bot->m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_ROOT);
            }

            return;
        }
        case SMSG_MOVE_KNOCK_BACK:  // CMSG_MOVE_KNOCK_BACK_ACK
        {
            WorldPacket p(packet);
            p.rpos(0);

            ObjectGuid guid;
            uint32 counter;
            float vcos, vsin, horizontalSpeed, verticalSpeed = 0.f;

            p >> guid.ReadAsPacked() >> counter >> vcos >> vsin >> horizontalSpeed >> verticalSpeed;
            // With a negative speed it is a pull, to the other side.
            if (horizontalSpeed < 0.0f)
            {
                horizontalSpeed = -horizontalSpeed;
                vcos = -vcos;
                vsin = -vsin;
            }

            if (horizontalSpeed <= 0.1f)
            {
                horizontalSpeed = 0.11f;
            }
            verticalSpeed = -verticalSpeed;

            // A client stops at a ceiling, a bot's spline has no collision. Keep the rise under the first model
            // straight above the bot's head.
            if (verticalSpeed > 0.0f)
            {
                constexpr float minRise = 0.3f;
                float const botX = bot->GetPositionX();
                float const botY = bot->GetPositionY();
                float const headZ = bot->GetPositionZ() + bot->GetCollisionHeight();
                // The head of a bot that floats under a ceiling can be in it.
                bool const isFloating = BotMovementFlags::IsFloating(bot);
                float const startZ = isFloating ? bot->GetPositionZ() : headZ;
                float const rise = verticalSpeed * verticalSpeed / (2.0f * Movement::gravity);
                float ceilingZ = headZ + rise;
                float hitX, hitY, hitZ;
                auto const& collision = bot->GetMap()->GetMapCollisionData();
                if (collision.GetStaticTree().GetObjectHitPos(botX, botY, startZ, botX, botY, headZ + rise, hitX, hitY,
                                                              hitZ, 0.0f))
                {
                    ceilingZ = std::min(ceilingZ, hitZ);
                }

                if (collision.GetDynamicTree().GetObjectHitPos(bot->GetPhaseMask(), botX, botY, startZ, botX, botY,
                                                               headZ + rise, hitX, hitY, hitZ, 0.0f))
                {
                    ceilingZ = std::min(ceilingZ, hitZ);
                }

                // Each push would lift it a little farther through the ceiling.
                if (isFloating && ceilingZ < headZ + minRise)
                {
                    return;
                }

                if (ceilingZ < headZ + rise)
                {
                    verticalSpeed = std::sqrt(2.0f * Movement::gravity * std::max(ceilingZ - headZ, minRise));
                }
            }

            bot->CastStop();
            bot->StopMoving();
            bot->GetMotionMaster()->Clear();

            // From cmangos: the real arc, also over an edge, with the damage of the fall. Without a good landing the
            // flight stops at the edge of the navmesh.
            float const angle = std::atan2(vsin, vcos);
            JumpArc arc = JumpArc::Knockback(bot, angle, horizontalSpeed, verticalSpeed);
            bool const isRealArc = !arc.IsEmpty();
            if (!isRealArc)
            {
                arc = JumpArc::KnockbackToEdge(bot, angle, horizontalSpeed, verticalSpeed);
            }

            if (arc.IsEmpty())
            {
                return;
            }

            arc.Fly(bot, JumpArc::Facing::FIXED, true);

            float const time = 2.0f * verticalSpeed / float(Movement::gravity);
            G3D::Vector3 const way = bot->movespline->FinalDestination() - G3D::Vector3(bot->GetPosition());
            LOG_DEBUG("playerbots",
                      "[Knockback] {} at ({:.0f},{:.0f},{:.0f}) map {}: speed {:.1f}, up {:.1f}, goes "
                      "{:.1f} of {:.1f} yards in {} of {:.0f} ms, {:.1f} down, {}, #{}",
                      bot->GetName(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId(),
                      horizontalSpeed, verticalSpeed, way.length(), time * horizontalSpeed, bot->movespline->Duration(),
                      time * IN_MILLISECONDS, -way.z, isRealArc ? "real arc" : "stops at the edge", counter);
            return;
        }
        case SMSG_DISMOUNT:
        {
            WorldPacket p(packet);
            p.rpos(0);
            ObjectGuid guid;
            p >> guid.ReadAsPacked();
            if (guid != bot->GetGUID())
            {
                return;
            }
            BotMovementFlags::EndFlight(bot);
            return;
        }
        default:
            botOutgoingPacketHandlers.AddPacket(packet);
    }
}

void PlayerbotAI::SpellInterrupted(uint32 spellid)
{
    for (uint8 type = CURRENT_MELEE_SPELL; type <= CURRENT_CHANNELED_SPELL; type++)
    {
        Spell* spell = bot->GetCurrentSpell((CurrentSpellTypes)type);
        if (!spell)
        {
            continue;
        }

        SpellInfo const* spellInfo = spell->GetSpellInfo();
        if (!spellInfo)
        {
            continue;
        }

        if (spellInfo->Id == spellid)
        {
            bot->InterruptSpell((CurrentSpellTypes)type);
        }
    }
    // LastSpellCast& lastSpell = aiObjectContext->GetValue<LastSpellCast&>("last spell cast")->Get();
    // lastSpell.id = 0;
}

void PlayerbotAI::HandleMasterIncomingPacket(WorldPacket const& packet)
{
    masterIncomingPacketHandlers.AddPacket(packet);
}

void PlayerbotAI::HandleMasterOutgoingPacket(WorldPacket const& packet)
{
    masterOutgoingPacketHandlers.AddPacket(packet);
}

void PlayerbotAI::ChangeEngine(BotState type)
{
    Engine* engine = engines[type];

    if (currentEngine != engine)
    {
        currentEngine = engine;
        currentState = type;
        ReInitCurrentEngine();

        switch (type)
        {
            case BOT_STATE_COMBAT:
                ChangeEngineOnCombat();
                break;
            case BOT_STATE_NON_COMBAT:
                ChangeEngineOnNonCombat();
                break;
            case BOT_STATE_DEAD:
                // LOG_DEBUG("playerbots",  "=== {} DEAD ===", bot->GetName().c_str());
                break;
            default:
                break;
        }
    }
}

void PlayerbotAI::ChangeEngineOnCombat()
{
    // A bot changes the engine for each new target. The fight is as old as the combat, except for the strategy
    // that waits at each target.
    Value<time_t>* combatStart = aiObjectContext->GetValue<time_t>("combat start time");
    if (!combatStart->Get())
    {
        fightStart = {uint32(bot->GetHealthPct()), uint32(bot->GetPowerPct(POWER_MANA)), progressKills};
        ++rpgInfo.travelFights;
    }

    if (!combatStart->Get() || HasStrategy("wait for attack", BOT_STATE_COMBAT))
    {
        combatStart->Set(time(nullptr));
    }

    // The formations "melee" and "queue" use the follow movement of the core, which has no end: the bot would run after
    // its player in the fight, and its casts break off.
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE &&
        !HasStrategy("follow", BOT_STATE_COMBAT) && !HasStrategy("wander", BOT_STATE_COMBAT))
    {
        bot->StopMoving();
        bot->GetMotionMaster()->Clear();
    }

    // As in cmangos. A bot that stays all the time keeps the place of the order.
    if (HasStrategy("stay", BOT_STATE_COMBAT) && !HasStrategy("stay", BOT_STATE_NON_COMBAT))
    {
        aiObjectContext->GetValue<PositionInfo>("pos", "stay")
            ->Set(PositionInfo(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId()));
    }

    // As in cmangos: an attack or a pull ends the meal.
    if (bot->IsSitState())
    {
        ResetActionDuration();
    }
}

void PlayerbotAI::ChangeEngineOnNonCombat()
{
    if (!bot->IsInCombat())
    {
        aiObjectContext->GetValue<time_t>("combat start time")->Set(0);
    }
}

void PlayerbotAI::TakeOverPosture(Player* master)
{
    if (IsSafe(master) && master->IsInWorld())
    {
        float distance = ServerFacade::instance().GetDistance2d(bot, master);

        // A SelfBot is its own master: it would copy the walking from itself, and never run again.
        if (master != bot && master->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_WALKING) && distance < 20.0f)
        {
            bot->m_movementInfo.AddMovementFlag(MOVEMENTFLAG_WALKING);
        }
        else
        {
            bot->m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_WALKING);
        }

        if (master->IsSitState() && nextAICheckDelay < 1000)
        {
            if (!bot->isMoving() && distance < 10.0f)
            {
                bot->SetStandState(UNIT_STAND_STATE_SIT);
            }
        }
        else if (nextAICheckDelay < 1000)
        {
            bot->SetStandState(UNIT_STAND_STATE_STAND);
        }
    }
    else if (bot->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_WALKING))
    {
        bot->m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_WALKING);
    }
    else if (nextAICheckDelay < 1000 && bot->IsSitState() && (bot->IsInCombat() || !rpgInfo.IsHangingAround()))
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    }
}

void PlayerbotAI::DoNextAction(bool min)
{
    // Blink, Shadowstep and the like are near teleports: they do not stop the bots of a player.
    if (!bot->IsInWorld() || bot->GetMovementMgr().IsBeingTeleported() ||
        (GetMaster() && GetMaster()->GetMovementMgr().IsBeingTeleportedFar()))
    {
        SetNextCheckDelay(sPlayerbotAIConfig.GlobalCoolDown);
        return;
    }

    // Change engine if just died
    bool isBotAlive = bot->IsAlive();
    if (currentEngine != engines[BOT_STATE_DEAD] && !isBotAlive)
    {
        // The time of a trip goes on while the bot is dead. As after a fight, the trip then gets new time.
        ++rpgInfo.travelFights;

        // The core stops a unit that dies in the air. The client of a player lets the body fall.
        JumpArc::Drop(bot);

        // The trip goes on after the corpse run.
        LastMovement& lastMovement = aiObjectContext->GetValue<LastMovement&>("last movement")->Get();
        lastMovement.KeepTrip(WorldPosition(bot));
        lastMovement.setPath(TravelPath());

        // Death Count to prevent skeleton piles
        if (!IsRealPlayer(master) && !bot->InBattleground())
        {
            uint32 dCount = aiObjectContext->GetValue<uint32>("death count")->Get();
            aiObjectContext->GetValue<uint32>("death count")->Set(++dCount);

            // The count starts again when the bot gets experience. With each death in a row it chooses places of a
            // lower level, as in cmangos (GetAreaLevelMax).
        }

        aiObjectContext->GetValue<Unit*>("current target")->Set(nullptr);
        aiObjectContext->GetValue<Unit*>("enemy player target")->Set(nullptr);
        aiObjectContext->GetValue<bool>("manual bool", "enemies near corpse")->Set(false);
        aiObjectContext->GetValue<bool>("manual bool", "enemies near graveyard")->Set(false);
        aiObjectContext->GetValue<bool>("manual bool", "no way to corpse")->Set(false);
        aiObjectContext->GetValue<ObjectGuid>("pull target")->Set(ObjectGuid::Empty);
        aiObjectContext->GetValue<ObjectGuid>("pull strategy target")->Set(ObjectGuid::Empty);
        // As in cmangos ("attack target"). It counts as an attacker, so the bot would attack it again after its revive.
        aiObjectContext->GetValue<GuidVector>("prioritized targets")->Reset();
        aiObjectContext->GetValue<LootObject>("loot target")->Set(LootObject());

        // The dead engine has no battleground strategy, so its "dead" trigger cannot reset this route.
        if (Battleground* bg = bot->GetBattleground())
        {
            if (bg->GetBgTypeID(true) == BATTLEGROUND_WS)
            {
                aiObjectContext->GetValue<WsgRouteState>("wsg route")->Reset();
            }
        }

        ChangeEngine(BOT_STATE_DEAD);
        return;
    }

    // Change engine if just ressed (no movement update when rooted)
    if (currentEngine == engines[BOT_STATE_DEAD] && isBotAlive && !bot->IsRooted())
    {
        bot->SendMovementFlagUpdate();

        // The way to the corpse is not the way of a trip.
        aiObjectContext->GetValue<LastMovement&>("last movement")->Get().setPath(TravelPath());

        ChangeEngine(BOT_STATE_NON_COMBAT);
        return;
    }

    // Clear targets if in combat but sticking with old data
    if (currentEngine == engines[BOT_STATE_NON_COMBAT] && bot->IsInCombat())
    {
        Unit* currentTarget = aiObjectContext->GetValue<Unit*>("current target")->Get();
        if (currentTarget != nullptr)
        {
            aiObjectContext->GetValue<Unit*>("current target")->Set(nullptr);
        }
    }

    bool minimal = !this->AllowActivity();

    currentEngine->DoNextAction(nullptr, 0, (minimal || min));

    if (minimal)
    {
        // The stuck triggers do not run for a paused bot. Without this, the pause counts as stuck when the
        // bot wakes up.
        aiObjectContext->GetValue<WorldPosition>("current position")->Reset();
        aiObjectContext->GetValue<uint32>("progress")->Reset();

        if (!MovementAction::MinimalMove(this) && !bot->isAFK() && !bot->InBattleground() && !HasGameClientMaster())
        {
            bot->ToggleAFK();
        }

        SetNextCheckDelay(sPlayerbotAIConfig.ReactDelayWhenBotInactive);
        return;
    }
    else if (bot->isAFK() && !IsSelfBot(bot))
    {
        bot->ToggleAFK();
    }

    TakeOverPosture(master);

    bool hasMountAura = bot->HasAuraType(SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED) ||
                        bot->HasAuraType(SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED);
    if (hasMountAura && !bot->IsMounted())
    {
        bot->RemoveAurasByType(SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED);
        bot->RemoveAurasByType(SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED);
    }
}

void PlayerbotAI::ReInitCurrentEngine()
{
    currentEngine->Init();
}

void PlayerbotAI::ChangeStrategy(std::string const names, BotState type)
{
    Engine* e = engines[type];
    if (!e)
    {
        return;
    }

    e->ChangeStrategy(names);
}

void PlayerbotAI::ClearStrategies(BotState type)
{
    Engine* e = engines[type];
    if (!e)
    {
        return;
    }

    e->removeAllStrategies();
}

// Resets only the combat or non-combat engine: wipe strategies, repopulate with class/spec defaults,
// re-apply current map's instance strategy (if any), and call Init() to rebuild trigger/action lists.
void PlayerbotAI::SelectiveResetStrategies(BotState type)
{
    Engine* e = engines[type];
    if (!e)
    {
        return;
    }

    e->removeAllStrategies();

    if (type == BOT_STATE_COMBAT)
    {
        AiFactory::AddDefaultCombatStrategies(bot, this, e);
    }
    else if (type == BOT_STATE_NON_COMBAT)
    {
        AiFactory::AddDefaultNonCombatStrategies(bot, this, e);
    }

    if (sPlayerbotAIConfig.ApplyInstanceStrategies)
    {
        ApplyInstanceStrategies(bot->GetMapId());
    }

    e->Init();
}

std::vector<std::string> PlayerbotAI::GetStrategies(BotState type)
{
    Engine* e = engines[type];
    if (!e)
    {
        return std::vector<std::string>();
    }

    return e->GetStrategies();
}

void PlayerbotAI::ApplyInstanceStrategies(uint32 mapId, bool tellMaster)
{
    static const std::vector<std::string> allInstanceStrategies = {
        "aq20",        "aq40",      "blacktemple", "bwl",       "gruulslair", "hyjal",     "icc",         "karazhan",
        "magtheridon", "maraudon",  "moltencore",  "naxx",      "onyxia",     "rs",        "ssc",         "sunwell",
        "tbc-ac",      "tbc-mech",  "tbc-mgt",     "tbc-ramp",  "tbc-seth",   "tbc-ub",    "tempestkeep", "ulduar",
        "voa",         "wotlk-an",  "wotlk-cos",   "wotlk-dtk", "wotlk-eoe",  "wotlk-fos", "wotlk-gd",    "wotlk-hol",
        "wotlk-hos",   "wotlk-nex", "wotlk-occ",   "wotlk-ok",  "wotlk-os",   "wotlk-pos", "wotlk-toc",   "wotlk-uk",
        "wotlk-up",    "wotlk-vh",  "zulaman",     "zulgurub"};

    for (std::string const& strat : allInstanceStrategies)
    {
        engines[BOT_STATE_COMBAT]->removeStrategy(strat);
        engines[BOT_STATE_NON_COMBAT]->removeStrategy(strat);
    }

    std::string strategyName;
    switch (mapId)
    {
        case 249:
            strategyName = "onyxia";  // Onyxia's Lair
            break;
        case 309:
            strategyName = "zulgurub";  // Zul'Gurub
            break;
        case 349:
            strategyName = "maraudon";  // Maraudon
            break;
        case 409:
            strategyName = "moltencore";  // Molten Core
            break;
        case 469:
            strategyName = "bwl";  // Blackwing Lair
            break;
        case 509:
            strategyName = "aq20";  // Ruins of Ahn'Qiraj
            break;
        case 531:
            strategyName = "aq40";  // Temple of Ahn'Qiraj
            break;
        case 532:
            strategyName = "karazhan";  // Karazhan
            break;
        case 533:
            strategyName = "naxx";  // Naxxramas
            break;
        case 534:
            strategyName = "hyjal";  // The Battle for Mount Hyjal (Hyjal Summit)
            break;
        case 543:
            strategyName = "tbc-ramp";  // Hellfire Citadel: Hellfire Ramparts
            break;
        case 544:
            strategyName = "magtheridon";  // Magtheridon's Lair
            break;
        case 546:
            strategyName = "tbc-ub";  // Coilfang Reservoir: The Underbog
            break;
        case 548:
            strategyName = "ssc";  // Serpentshrine Cavern
            break;
        case 550:
            strategyName = "tempestkeep";  // Tempest Keep: The Eye
            break;
        case 556:
            strategyName = "tbc-seth";  // Auchindoun: Sethekk Halls
            break;
        case 554:
            strategyName = "tbc-mech";  // Tempest Keep: The Mechanar
            break;
        case 558:
            strategyName = "tbc-ac";  // Auchindoun: Auchenai Crypts
            break;
        case 564:
            strategyName = "blacktemple";  // Black Temple
            break;
        case 565:
            strategyName = "gruulslair";  // Gruul's Lair
            break;
        case 568:
            strategyName = "zulaman";  // Zul'Aman
            break;
        case 574:
            strategyName = "wotlk-uk";  // Utgarde Keep
            break;
        case 575:
            strategyName = "wotlk-up";  // Utgarde Pinnacle
            break;
        case 576:
            strategyName = "wotlk-nex";  // The Nexus
            break;
        case 578:
            strategyName = "wotlk-occ";  // The Oculus
            break;
        case 580:
            strategyName = "sunwell";  // Sunwell Plateau
            break;
        case 585:
            strategyName = "tbc-mgt";  // Magisters' Terrace
            break;
        case 595:
            strategyName = "wotlk-cos";  // The Culling of Stratholme
            break;
        case 599:
            strategyName = "wotlk-hos";  // Halls of Stone
            break;
        case 600:
            strategyName = "wotlk-dtk";  // Drak'Tharon Keep
            break;
        case 601:
            strategyName = "wotlk-an";  // Azjol-Nerub
            break;
        case 602:
            strategyName = "wotlk-hol";  // Halls of Lightning
            break;
        case 603:
            strategyName = "ulduar";  // Ulduar
            break;
        case 604:
            strategyName = "wotlk-gd";  // Gundrak
            break;
        case 608:
            strategyName = "wotlk-vh";  // Violet Hold
            break;
        case 615:
            strategyName = "wotlk-os";  // Obsidian Sanctum
            break;
        case 616:
            strategyName = "wotlk-eoe";  // Eye Of Eternity
            break;
        case 619:
            strategyName = "wotlk-ok";  // Ahn'kahet: The Old Kingdom
            break;
        case 624:
            strategyName = "voa";  // Vault of Archavon
            break;
        case 631:
            strategyName = "icc";  // Icecrown Citadel
            break;
        case 632:
            strategyName = "wotlk-fos";  // The Forge of Souls
            break;
        case 650:
            strategyName = "wotlk-toc";  // Trial of the Champion
            break;
        case 658:
            strategyName = "wotlk-pos";  // Pit of Saron
            break;
        case 724:
            strategyName = "rs";  // Ruby Sanctum
            break;
        default:
            break;
    }

    _hasInstanceScript = !strategyName.empty();
    if (strategyName.empty())
    {
        return;
    }

    engines[BOT_STATE_COMBAT]->addStrategy(strategyName);
    engines[BOT_STATE_NON_COMBAT]->addStrategy(strategyName);

    if (tellMaster && !strategyName.empty())
    {
        std::ostringstream out;
        out << "Added " << strategyName << " instance strategy";
        TellMasterNoFacing(out.str());
    }
}

bool PlayerbotAI::IsInNonRaidDungeon() const
{
    MapEntry const* mapEntry = sMapStore.LookupEntry(bot->GetMapId());
    return mapEntry && mapEntry->IsNonRaidDungeon();
}

bool PlayerbotAI::HasTargetExclusions() const
{
    return engines[BOT_STATE_COMBAT] && engines[BOT_STATE_COMBAT]->HasTargetExclusions();
}

bool PlayerbotAI::DoSpecificAction(std::string const name, Event event, bool silent, std::string const qualifier)
{
    std::ostringstream out;

    for (uint8 i = 0; i < BOT_STATE_MAX; i++)
    {
        ActionResult res = engines[i]->ExecuteAction(name, event, qualifier);
        switch (res)
        {
            case ACTION_RESULT_UNKNOWN:
                continue;
            case ACTION_RESULT_OK:
                if (!silent)
                {
                    PlaySound(TEXT_EMOTE_NOD);
                }
                return true;
            case ACTION_RESULT_IMPOSSIBLE:
                out << name << ": impossible";
                if (!silent)
                {
                    TellError(out.str());
                    PlaySound(TEXT_EMOTE_NO);
                }
                return false;
            case ACTION_RESULT_USELESS:
                out << name << ": useless";
                if (!silent)
                {
                    TellError(out.str());
                    PlaySound(TEXT_EMOTE_NO);
                }
                return false;
            case ACTION_RESULT_FAILED:
                if (!silent)
                {
                    out << name << ": failed";
                    TellError(out.str());
                }
                return false;
        }
    }

    if (!silent)
    {
        out << name << ": unknown action";
        TellError(out.str());
    }
    else  // the name comes from our own code
    {
        LOG_ERROR("playerbots", "There is no action \"{}\", asked for by {}", name, event.GetSource());
    }

    return false;
}

bool PlayerbotAI::PlaySound(uint32 emote)
{
    if (EmotesTextSoundEntry const* soundEntry = FindTextSoundEmoteFor(emote, bot->getRace(), bot->getGender()))
    {
        bot->PlayDistanceSound(soundEntry->SoundId);
        return true;
    }

    return false;
}

bool PlayerbotAI::PlayEmote(uint32 emote)
{
    WorldPacket data(SMSG_TEXT_EMOTE);
    data << (TextEmotes)emote;
    data << EmoteAction::GetRandomEmoteVariant((TextEmotes)emote, bot);
    data << ((master && (ServerFacade::instance().GetDistance2d(bot, master) < 30.0f) && urand(0, 1))
                 ? master->GetGUID()
             : (bot->GetTarget() && urand(0, 1)) ? bot->GetTarget()
                                                 : ObjectGuid::Empty);
    bot->GetSession()->HandleTextEmoteOpcode(data);

    return false;
}

bool PlayerbotAI::ContainsStrategy(StrategyType type)
{
    for (uint8 i = 0; i < BOT_STATE_MAX; i++)
    {
        if (engines[i]->HasStrategyType(type))
        {
            return true;
        }
    }

    return false;
}

bool PlayerbotAI::HasStrategy(std::string const name, BotState type)
{
    return engines[type]->HasStrategy(name);
}

Strategy* PlayerbotAI::GetStrategy(std::string const name, BotState type)
{
    return engines[type] ? engines[type]->GetStrategy(name) : nullptr;
}

void PlayerbotAI::ResetStrategies(bool load)
{
    for (uint8 i = 0; i < BOT_STATE_MAX; i++)
    {
        engines[i]->removeAllStrategies();
    }

    AiFactory::AddDefaultCombatStrategies(bot, this, engines[BOT_STATE_COMBAT]);
    AiFactory::AddDefaultNonCombatStrategies(bot, this, engines[BOT_STATE_NON_COMBAT]);
    AiFactory::AddDefaultDeadStrategies(bot, this, engines[BOT_STATE_DEAD]);
    AiFactory::AddDefaultReactionStrategies(bot, this, reactionEngine);
    if (sPlayerbotAIConfig.ApplyInstanceStrategies)
    {
        ApplyInstanceStrategies(bot->GetMapId());
    }

    for (uint8 i = 0; i < BOT_STATE_MAX; i++)
    {
        engines[i]->Init();
    }

    // From cmangos: with what its player changed. Those of a random bot count only while it has a player. In a
    // battleground a bot has other strategies.
    if (!load || !hasStoredSettings || bot->InBattleground() || sRandomPlayerbotMgr.IsFreeAlt(bot) ||
        (sRandomPlayerbotMgr.IsRandomBot(bot) && !HasGameClientMaster()))
    {
        return;
    }

    PlayerbotRepository::instance().Load(this);
    // They can hold the strategy of another dungeon.
    if (sPlayerbotAIConfig.ApplyInstanceStrategies)
    {
        ApplyInstanceStrategies(bot->GetMapId());
    }
}

/// Does a player with these talents fight from a distance?
static bool IsRangedByBuild(Player* player)
{
    int tab = AiFactory::GetPlayerSpecTab(player);
    switch (player->getClass())
    {
        case CLASS_DEATH_KNIGHT:
        case CLASS_WARRIOR:
        case CLASS_ROGUE:
            return false;
            break;
        case CLASS_DRUID:
            if (tab == 1)
            {
                return false;
            }
            break;
        case CLASS_PALADIN:
            if (tab != 0)
            {
                return false;
            }
            break;
        case CLASS_SHAMAN:
            if (tab == 1)
            {
                return false;
            }
            break;
    }

    return true;
}

bool PlayerbotAI::IsMelee(Player* player, bool bySpec)
{
    return !IsRanged(player, bySpec);
}

bool PlayerbotAI::IsCaster(Player* player, bool bySpec)
{
    return IsRanged(player, bySpec) && player->getClass() != CLASS_HUNTER;
}

bool PlayerbotAI::IsCombo(Player* player)
{
    // int tab = AiFactory::GetPlayerSpecTab(player);
    return player->getClass() == CLASS_ROGUE ||
           (player->getClass() == CLASS_DRUID && player->HasAura(768));  // cat druid
}

bool PlayerbotAI::IsRangedDps(Player* player, bool bySpec)
{
    return IsRanged(player, bySpec) && IsDps(player, bySpec);
}

// If true, indexLivingOnly excludes dead group members from the index, meaning living members shift
// up to fill the gap. Example: if assist heal 0 dies, then assist heal 1 becomes assist heal 0.
// By default, it is false, meaning roles remain stable across deaths.
bool PlayerbotAI::IsAssistHealOfIndex(Player* player, uint8 index, bool indexLivingOnly)
{
    if (!IsHeal(player))
    {
        return false;
    }

    if (indexLivingOnly && !player->IsAlive())
    {
        return false;
    }

    Group* group = player->GetGroup();
    if (!group)
    {
        return false;
    }

    uint8 totalAssistants = 0;
    uint8 assistantsBeforePlayer = 0;
    uint8 nonAssistantsBeforePlayer = 0;
    bool playerFound = false;

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member || (indexLivingOnly && !member->IsAlive()) || !IsHeal(member))
        {
            continue;
        }

        bool isAssistant = group->IsAssistant(member->GetGUID());

        if (isAssistant)
        {
            totalAssistants++;
        }

        if (member == player)
        {
            playerFound = true;
        }
        else if (!playerFound)
        {
            if (isAssistant)
            {
                assistantsBeforePlayer++;
            }
            else
            {
                nonAssistantsBeforePlayer++;
            }
        }
    }

    if (!playerFound)
    {
        return false;
    }

    // If the player is an assistant, their index is just the number of assistants before them.
    // If they are a non-assistant, their index is shifted by the total number of assistants.
    uint8 playerIndex =
        group->IsAssistant(player->GetGUID()) ? assistantsBeforePlayer : (totalAssistants + nonAssistantsBeforePlayer);

    return playerIndex == index;
}

// If true, indexLivingOnly excludes dead group members from the index, meaning living members shift
// up to fill the gap. Example: if assist ranged dps 0 dies, then assist ranged dps 1 becomes assist
// ranged dps 0. By default, it is false, meaning roles remain stable across deaths.
bool PlayerbotAI::IsAssistRangedDpsOfIndex(Player* player, uint8 index, bool indexLivingOnly)
{
    if (!IsRangedDps(player))
    {
        return false;
    }

    if (indexLivingOnly && !player->IsAlive())
    {
        return false;
    }

    Group* group = player->GetGroup();
    if (!group)
    {
        return false;
    }

    uint8 totalAssistants = 0;
    uint8 assistantsBeforePlayer = 0;
    uint8 nonAssistantsBeforePlayer = 0;
    bool playerFound = false;

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member || (indexLivingOnly && !member->IsAlive()) || !IsRangedDps(member))
        {
            continue;
        }

        bool isAssistant = group->IsAssistant(member->GetGUID());

        if (isAssistant)
        {
            totalAssistants++;
        }

        if (member == player)
        {
            playerFound = true;
        }
        else if (!playerFound)
        {
            if (isAssistant)
            {
                assistantsBeforePlayer++;
            }
            else
            {
                nonAssistantsBeforePlayer++;
            }
        }
    }

    if (!playerFound)
    {
        return false;
    }

    // If the player is an assistant, their index is just the number of assistants before them.
    // If they are a non-assistant, their index is shifted by the total number of assistants.
    uint8 playerIndex =
        group->IsAssistant(player->GetGUID()) ? assistantsBeforePlayer : (totalAssistants + nonAssistantsBeforePlayer);

    return playerIndex == index;
}

bool PlayerbotAI::HasAggro(Unit* unit)
{
    if (!IsValidUnit(unit))
    {
        return false;
    }

    bool isMT = IsExplicitMainTank(bot);
    Unit* victim = unit->GetVictim();
    if (victim && (victim->GetGUID() == bot->GetGUID() || (!isMT && victim->ToPlayer() && IsTank(victim->ToPlayer()))))
    {
        return true;
    }
    return false;
}

bool PlayerbotAI::IsMovementImpaired(Unit* unit)
{
    // Not Unit::IsRooted(): it is also true for a stun, and Hand of Freedom or Escape Artist do not end that.
    return unit && (unit->HasAuraType(SPELL_AURA_MOD_ROOT) || unit->HasUnitState(UNIT_STATE_ROOT) ||
                    unit->GetSpeedRate(MOVE_RUN) < 1.0f);
}

int32 PlayerbotAI::GetAssistTankIndex(Player* player)
{
    Group* group = player->GetGroup();
    if (!group)
    {
        return -1;
    }

    int counter = 0;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member)
        {
            continue;
        }

        if (player == member)
        {
            return counter;
        }

        if (CanReadBuild(player, member) && IsTank(member, true) && group->IsAssistant(member->GetGUID()))
        {
            counter++;
        }
    }

    return 0;
}

int32 PlayerbotAI::GetGroupSlotIndex(Player* player)
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        return -1;
    }
    int counter = 0;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();

        if (!member)
        {
            continue;
        }

        if (player == member)
        {
            return counter;
        }
        counter++;
    }
    return 0;
}

int32 PlayerbotAI::GetRangedIndex(Player* player)
{
    if (!IsRanged(player))
    {
        return -1;
    }
    Group* group = bot->GetGroup();
    if (!group)
    {
        return -1;
    }
    int counter = 0;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();

        if (!member)
        {
            continue;
        }

        if (player == member)
        {
            return counter;
        }
        if (IsRanged(member))
        {
            counter++;
        }
    }
    return 0;
}

int32 PlayerbotAI::GetClassIndex(Player* player, uint8 cls)
{
    if (player->getClass() != cls)
    {
        return -1;
    }
    Group* group = bot->GetGroup();
    if (!group)
    {
        return -1;
    }
    int counter = 0;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();

        if (!member)
        {
            continue;
        }

        if (player == member)
        {
            return counter;
        }
        if (member->getClass() == cls)
        {
            counter++;
        }
    }
    return 0;
}
int32 PlayerbotAI::GetRangedDpsIndex(Player* player)
{
    if (!IsRangedDps(player))
    {
        return -1;
    }
    Group* group = bot->GetGroup();
    if (!group)
    {
        return -1;
    }
    int counter = 0;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();

        if (!member)
        {
            continue;
        }

        if (player == member)
        {
            return counter;
        }
        if (IsRangedDps(member))
        {
            counter++;
        }
    }
    return 0;
}

bool PlayerbotAI::IsBoss(Unit const* unit)
{
    Creature const* creature = unit ? unit->ToCreature() : nullptr;
    return creature && (creature->IsDungeonBoss() || creature->isWorldBoss());
}

/// Is a player with these talents a tank?
static bool IsTankByBuild(Player* player)
{
    int tab = AiFactory::GetPlayerSpecTab(player);
    switch (player->getClass())
    {
        case CLASS_DEATH_KNIGHT:
            if (tab == DEATH_KNIGHT_TAB_BLOOD || player->HasAura(SPELL_DK_FROST_PRESENCE))
            {
                return true;
            }
            break;
        case CLASS_PALADIN:
            if (tab == PALADIN_TAB_PROTECTION)
            {
                return true;
            }
            break;
        case CLASS_WARRIOR:
            if (tab == WARRIOR_TAB_PROTECTION)
            {
                return true;
            }
            break;
        case CLASS_DRUID:
            if (tab == DRUID_TAB_FERAL &&
                (player->GetShapeshiftForm() == FORM_BEAR || player->GetShapeshiftForm() == FORM_DIREBEAR ||
                 player->HasAura(16931)) &&
                !AiFactory::IsCatWithoutCatForm(player))
            {
                return true;
            }
            break;
    }
    return false;
}

/// Is a player with these talents a healer?
static bool IsHealByBuild(Player* player)
{
    int tab = AiFactory::GetPlayerSpecTab(player);
    switch (player->getClass())
    {
        case CLASS_PRIEST:
            if (tab == PRIEST_TAB_DISCIPLINE || tab == PRIEST_TAB_HOLY)
            {
                return true;
            }
            break;
        case CLASS_DRUID:
            if (tab == DRUID_TAB_RESTORATION)
            {
                return true;
            }
            break;
        case CLASS_SHAMAN:
            if (tab == SHAMAN_TAB_RESTORATION)
            {
                return true;
            }
            break;
        case CLASS_PALADIN:
            if (tab == PALADIN_TAB_HOLY)
            {
                return true;
            }
            break;
    }
    return false;
}

/// Does a player with these talents make damage, and not tank or heal?
static bool IsDpsByBuild(Player* player)
{
    int tab = AiFactory::GetPlayerSpecTab(player);
    switch (player->getClass())
    {
        case CLASS_MAGE:
        case CLASS_WARLOCK:
        case CLASS_HUNTER:
        case CLASS_ROGUE:
            return true;
        case CLASS_PRIEST:
            if (tab == PRIEST_TAB_SHADOW)
            {
                return true;
            }
            break;
        case CLASS_DRUID:
            if (tab == DRUID_TAB_BALANCE)
            {
                return true;
            }
            if (tab == DRUID_TAB_FERAL && !IsTankByBuild(player))
            {
                return true;
            }
            break;
        case CLASS_SHAMAN:
            if (tab != SHAMAN_TAB_RESTORATION)
            {
                return true;
            }
            break;
        case CLASS_PALADIN:
            if (tab == PALADIN_TAB_RETRIBUTION)
            {
                return true;
            }
            break;
        case CLASS_DEATH_KNIGHT:
            if (tab != DEATH_KNIGHT_TAB_BLOOD)
            {
                return true;
            }
            break;
        case CLASS_WARRIOR:
            if (tab != WARRIOR_TAB_PROTECTION)
            {
                return true;
            }
            break;
    }
    return false;
}

uint32 PlayerbotAI::GetRolesByBuild(Player* player)
{
    uint32 roles = 0;
    if (IsTankByBuild(player))
    {
        roles |= STRATEGY_TYPE_TANK;
    }

    if (IsHealByBuild(player))
    {
        roles |= STRATEGY_TYPE_HEAL;
    }

    if (IsDpsByBuild(player))
    {
        roles |= STRATEGY_TYPE_DPS;
    }

    if (IsRangedByBuild(player))
    {
        roles |= STRATEGY_TYPE_RANGED;
    }

    return roles;
}

/// The role of a bot comes from its strategies, or from its build. That of a player always comes from the build, and
/// the manager of the player keeps it: bots on other maps ask for it too, for example those of a raid.
static bool HasRole(Player* player, StrategyType role, bool bySpec)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(player);
    if (botAI && !bySpec)
    {
        return botAI->ContainsStrategy(role);
    }

    if (PlayerbotMgr const* playerbotMgr = botAI ? nullptr : GET_PLAYERBOT_MGR(player))
    {
        return playerbotMgr->HasRole(role);
    }

    switch (role)
    {
        case STRATEGY_TYPE_TANK:
            return IsTankByBuild(player);
        case STRATEGY_TYPE_HEAL:
            return IsHealByBuild(player);
        case STRATEGY_TYPE_DPS:
            return IsDpsByBuild(player);
        case STRATEGY_TYPE_RANGED:
            return IsRangedByBuild(player);
        default:
            return false;
    }
}

bool PlayerbotAI::IsTank(Player* player, bool bySpec)
{
    return HasRole(player, STRATEGY_TYPE_TANK, bySpec);
}

bool PlayerbotAI::IsHeal(Player* player, bool bySpec)
{
    return HasRole(player, STRATEGY_TYPE_HEAL, bySpec);
}

bool PlayerbotAI::IsDps(Player* player, bool bySpec)
{
    return HasRole(player, STRATEGY_TYPE_DPS, bySpec);
}

bool PlayerbotAI::IsRanged(Player* player, bool bySpec)
{
    return HasRole(player, STRATEGY_TYPE_RANGED, bySpec);
}

ObjectGuid PlayerbotAI::GetMainTankGuid(Group* group, Player const* player)
{
    if (!group)
    {
        return ObjectGuid::Empty;
    }

    Group::MemberSlotList const& slots = group->GetMemberSlots();
    for (Group::member_citerator itr = slots.begin(); itr != slots.end(); ++itr)
    {
        if (itr->flags & MEMBER_FLAG_MAINTANK)
        {
            return itr->guid;
        }
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (member && (!player || member->IsInMap(player)) && IsTank(member) && member->IsAlive())
        {
            return member->GetGUID();
        }
    }

    return ObjectGuid::Empty;
}

bool PlayerbotAI::HasPlayer(Group const* group)
{
    return group && std::ranges::any_of(group->GetMemberSlots(),
                                        [](Group::MemberSlot const& slot)
                                        {
                                            uint32 const accountId =
                                                sCharacterCache->GetCharacterAccountIdByGuid(slot.guid);
                                            return accountId && !sPlayerbotAIConfig.IsInRandomAccountList(accountId);
                                        });
}

bool PlayerbotAI::IsMainTank(Player* player)
{
    Group* group = player->GetGroup();
    if (!group)
    {
        return IsTank(player);
    }

    ObjectGuid const mainTankGuid = GetMainTankGuid(group, player);
    return !mainTankGuid.IsEmpty() && player->GetGUID() == mainTankGuid;
}

bool PlayerbotAI::IsExplicitMainTank(Player* player)
{
    Group* group = player->GetGroup();
    if (!group)
    {
        return false;
    }

    for (Group::member_citerator itr = group->GetMemberSlots().begin(); itr != group->GetMemberSlots().end(); ++itr)
    {
        if (itr->flags & MEMBER_FLAG_MAINTANK)
        {
            return player->GetGUID() == itr->guid;
        }
    }
    return false;
}

bool PlayerbotAI::IsBotMainTank(Player* player)
{
    if (!player || !player->IsInWorld() || player->IsDuringRemoveFromWorld())
    {
        return false;
    }

    WorldSession* session = player->GetSession();
    if (!session || !session->IsHeadless())
    {
        return false;
    }

    if (!IsTank(player))
    {
        return false;
    }

    if (IsMainTank(player))
    {
        return true;
    }

    Group* group = player->GetGroup();
    if (!group)
    {
        return true;
    }

    int32 botAssistTankIndex = GetAssistTankIndex(player);
    if (botAssistTankIndex == -1)
    {
        return false;
    }

    for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
    {
        Player* member = gref->GetSource();
        // On another map: the search below would ask for the build of the bots there.
        if (!member || member->FindMap() != player->FindMap())
        {
            continue;
        }

        int32 memberAssistTankIndex = GetAssistTankIndex(member);
        if (memberAssistTankIndex == -1)
        {
            continue;
        }

        if (memberAssistTankIndex == botAssistTankIndex && player == member)
        {
            return true;
        }

        if (memberAssistTankIndex < botAssistTankIndex && member->GetSession()->IsHeadless())
        {
            return false;
        }
    }

    return false;
}

uint32 PlayerbotAI::GetGroupTankNum(Player* player)
{
    Group* group = player->GetGroup();
    if (!group)
    {
        return 0;
    }

    uint32 result = 0;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();

        if (!member)
        {
            continue;
        }

        if (IsTank(member) && member->IsAlive())
        {
            result++;
        }
    }

    return result;
}

bool PlayerbotAI::IsAssistTank(Player* player)
{
    if (!IsTank(player))
    {
        return false;
    }

    Group* group = player->GetGroup();
    if (!group)
    {
        return false;
    }

    return player->GetGUID() != GetMainTankGuid(group, player);
}

// If true, indexLivingOnly excludes dead group members from the index, meaning living members shift
// up to fill the gap. Example: if assist tank 0 dies, then assist tank 1 becomes assist tank 0.
// By default, it is false, meaning roles remain stable across deaths.
bool PlayerbotAI::IsAssistTankOfIndex(Player* player, uint8 index, bool indexLivingOnly)
{
    if (!IsTank(player))
    {
        return false;
    }

    Group* group = player->GetGroup();
    if (!group)
    {
        return false;
    }

    ObjectGuid const mainTankGuid = GetMainTankGuid(group, player);

    if (player->GetGUID() == mainTankGuid)
    {
        return false;
    }

    if (indexLivingOnly && !player->IsAlive())
    {
        return false;
    }

    uint8 totalAssistants = 0;
    uint8 assistantsBeforePlayer = 0;
    uint8 nonAssistantsBeforePlayer = 0;
    bool playerFound = false;

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member || (indexLivingOnly && !member->IsAlive()) || !IsTank(member) || member->GetGUID() == mainTankGuid)
        {
            continue;
        }

        bool isAssistant = group->IsAssistant(member->GetGUID());

        if (isAssistant)
        {
            totalAssistants++;
        }

        if (member == player)
        {
            playerFound = true;
        }
        else if (!playerFound)
        {
            if (isAssistant)
            {
                assistantsBeforePlayer++;
            }
            else
            {
                nonAssistantsBeforePlayer++;
            }
        }
    }

    if (!playerFound)
    {
        return false;
    }

    // If the player is an assistant, their index is just the number of assistants before them.
    // If they are a non-assistant, their index is shifted by the total number of assistants.
    uint8 playerIndex =
        group->IsAssistant(player->GetGUID()) ? assistantsBeforePlayer : (totalAssistants + nonAssistantsBeforePlayer);

    return playerIndex == index;
}

namespace acore
{
/// Finds one player or creature near the bot, by its GUID.
class UnitByGuidInRangeCheck
{
public:
    /// Looks for `guid` within this range of `obj`.
    UnitByGuidInRangeCheck(WorldObject const* obj, ObjectGuid guid, float range)
        : i_obj(obj), i_range(range), i_guid(guid)
    {
    }
    /// Around whom it looks.
    WorldObject const& GetFocusObject() const { return *i_obj; }
    /// Is this the one, and near enough?
    bool operator()(Unit* u) { return u->GetGUID() == i_guid && i_obj->IsWithinDistInMap(u, i_range); }

private:
    WorldObject const* i_obj;
    float i_range;
    ObjectGuid i_guid;
};

/// Finds one object near the bot, by its GUID.
class GameObjectByGuidInRangeCheck
{
public:
    /// Looks for `guid` within this range of `obj`.
    GameObjectByGuidInRangeCheck(WorldObject const* obj, ObjectGuid guid, float range)
        : i_obj(obj), i_range(range), i_guid(guid)
    {
    }
    /// Around whom it looks.
    WorldObject const& GetFocusObject() const { return *i_obj; }
    /// Is this the one, is it there, and near enough?
    bool operator()(GameObject* u)
    {
        if (u && i_obj->IsWithinDistInMap(u, i_range) && u->isSpawned() && u->GetGOInfo() && u->GetGUID() == i_guid)
        {
            return true;
        }

        return false;
    }

private:
    WorldObject const* i_obj;
    float i_range;
    ObjectGuid i_guid;
};
};  // namespace acore

Unit* PlayerbotAI::GetUnit(ObjectGuid guid)
{
    if (!guid)
    {
        return nullptr;
    }

    return ObjectAccessor::GetUnit(*bot, guid);
}

Player* PlayerbotAI::GetPlayer(ObjectGuid guid)
{
    Unit* unit = GetUnit(guid);
    return unit ? unit->ToPlayer() : nullptr;
}

/// The number of a place where this creature lives, or 0.
uint32 GetCreatureIdForCreatureTemplateId(uint32 creatureTemplateId)
{
    // Map-thread safe: resolve from memory, never the world DB.
    for (auto const& [spawnId, creatureData] : sObjectMgr->GetAllCreatureData())
    {
        if (creatureData.id == creatureTemplateId)
        {
            return spawnId;
        }
    }

    return 0;
}

Unit* PlayerbotAI::GetUnit(CreatureData const* creatureData)
{
    if (!creatureData)
    {
        return nullptr;
    }

    Map* map = sMapMgr->FindMap(creatureData->mapid, 0);
    if (!map)
    {
        return nullptr;
    }

    uint32 spawnId = creatureData->spawnId;
    if (!spawnId)  // workaround for CreatureData with missing spawnId (this just uses first matching creatureId in DB,
                   // but thats ok this method is only used for battlemasters and theres only 1 of each type)
    {
        spawnId = GetCreatureIdForCreatureTemplateId(creatureData->id);
    }
    auto creatureBounds = map->GetCreatureBySpawnIdStore().equal_range(spawnId);
    if (creatureBounds.first == creatureBounds.second)
    {
        return nullptr;
    }

    return creatureBounds.first->second;
}

Creature* PlayerbotAI::GetCreature(ObjectGuid guid)
{
    if (!guid)
    {
        return nullptr;
    }

    return ObjectAccessor::GetCreature(*bot, guid);
}

GameObject* PlayerbotAI::GetGameObject(ObjectGuid guid)
{
    if (!guid)
    {
        return nullptr;
    }

    return ObjectAccessor::GetGameObject(*bot, guid);
}

// GameObject* PlayerbotAI::GetGameObject(GameObjectData const* gameObjectData)
// {
//     if (!gameObjectData)
//         return nullptr;

//     Map* map = sMapMgr->FindMap(gameObjectData->mapid, 0);
//     if (!map)
//         return nullptr;

//     auto gameobjectBounds = map->GetGameObjectBySpawnIdStore().equal_range(gameObjectData->spawnId);
//     if (gameobjectBounds.first == gameobjectBounds.second)
//         return nullptr;

//     return gameobjectBounds.first->second;
// }

WorldObject* PlayerbotAI::GetWorldObject(ObjectGuid guid)
{
    if (!guid)
    {
        return nullptr;
    }

    return ObjectAccessor::GetWorldObject(*bot, guid);
}

AreaTableEntry const* PlayerbotAI::GetCurrentArea()
{
    return sAreaTableStore.LookupEntry(
        bot->GetMap()->GetAreaId(bot->GetPhaseMask(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()));
}

AreaTableEntry const* PlayerbotAI::GetCurrentZone()
{
    return sAreaTableStore.LookupEntry(
        bot->GetMap()->GetZoneId(bot->GetPhaseMask(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()));
}

std::string PlayerbotAI::GetLocalizedAreaName(AreaTableEntry const* entry)
{
    std::string name;
    if (entry)
    {
        name = entry->area_name[sWorld->GetDefaultDbcLocale()];
        if (name.empty())
        {
            name = entry->area_name[LOCALE_enUS];
        }
    }

    return name;
}

std::string PlayerbotAI::GetLocalizedCreatureName(uint32 entry)
{
    std::string name;
    CreatureLocale const* cl = sObjectMgr->GetCreatureLocale(entry);
    if (cl)
    {
        ObjectMgr::GetLocaleString(cl->Name, sWorld->GetDefaultDbcLocale(), name);
    }
    if (name.empty())
    {
        CreatureTemplate const* ct = sObjectMgr->GetCreatureTemplate(entry);
        if (ct)
        {
            name = ct->Name;
        }
    }
    return name;
}

std::string PlayerbotAI::GetLocalizedGameObjectName(uint32 entry)
{
    std::string name;
    GameObjectLocale const* gl = sObjectMgr->GetGameObjectLocale(entry);
    if (gl)
    {
        ObjectMgr::GetLocaleString(gl->Name, sWorld->GetDefaultDbcLocale(), name);
    }
    if (name.empty())
    {
        GameObjectTemplate const* gt = sObjectMgr->GetGameObjectTemplate(entry);
        if (gt)
        {
            name = gt->name;
        }
    }
    return name;
}

std::vector<Player*> PlayerbotAI::GetRealPlayersInGroup()
{
    std::vector<Player*> members;

    Group* group = bot->GetGroup();

    if (!group)
    {
        return members;
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();

        if (!member)
        {
            continue;
        }

        if (GET_PLAYERBOT_AI(member) && !IsSelfBot(member))
        {
            continue;
        }

        members.push_back(ref->GetSource());
    }

    return members;
}

std::vector<Player*> PlayerbotAI::GetAllPlayersInGroup()
{
    std::vector<Player*> members;

    Group* group = bot->GetGroup();

    if (!group)
    {
        return members;
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();

        if (!member)
        {
            continue;
        }

        members.push_back(ref->GetSource());
    }

    return members;
}

bool PlayerbotAI::SayToGuild(std::string const& msg, bool likePlayer)
{
    Guild* guild = msg.empty() ? nullptr : sGuildMgr->GetGuildById(bot->GetGuildId());
    if (!guild || !guild->HasRankRight(bot, GR_RIGHT_GCHATSPEAK))
    {
        return false;
    }

    if (likePlayer)
    {
        SendChatPacket(CHAT_MSG_GUILD, msg);
    }
    else
    {
        guild->BroadcastToGuild(bot->GetSession(), false, msg.c_str(), LANG_UNIVERSAL);
    }

    return true;
}

bool PlayerbotAI::SayToWorld(std::string const& msg)
{
    if (msg.empty())
    {
        return false;
    }

    // Bots on other maps join and leave the channels when they change zone.
    if (!WorldThread::IsCurrent())
    {
        RunInWorldThread([msg](Player* bot) { GET_PLAYERBOT_AI(bot)->SayToWorld(msg); });
        return true;
    }

    ChannelMgr* cMgr = ChannelMgr::forTeam(bot->GetTeamId());
    if (!cMgr)
    {
        return false;
    }

    // no zone
    if (Channel* worldChannel = cMgr->GetChannel("World", bot))
    {
        worldChannel->Say(bot->GetGUID(), msg.c_str(), LANG_UNIVERSAL);
        return true;
    }

    return false;
}

bool PlayerbotAI::SayToChannel(std::string const& msg, ChatChannelId const& chanId)
{
    if (msg.empty())
    {
        return false;
    }

    // Bots on other maps join and leave the channels when they change zone, and make new ones.
    if (!WorldThread::IsCurrent())
    {
        RunInWorldThread([msg, chanId](Player* bot) { GET_PLAYERBOT_AI(bot)->SayToChannel(msg, chanId); });
        return true;
    }

    ChannelMgr* cMgr = ChannelMgr::forTeam(bot->GetTeamId());
    AreaTableEntry const* zone = GetCurrentZone();
    if (!cMgr || !zone)
    {
        return false;
    }

    // Of the channels that each zone has only the one of this zone. The others are the same everywhere: those of the
    // cities ("Trade - City"), and the two for the whole world.
    std::string zoneName;
    switch (chanId)
    {
        case ChatChannelId::TRADE:
        case ChatChannelId::GUILD_RECRUITMENT:
            if (!(zone->flags & AREA_FLAG_SLAVE_CAPITAL))
            {
                return false;
            }

            break;
        case ChatChannelId::LOOKING_FOR_GROUP:
        case ChatChannelId::WORLD_DEFENSE:
            break;
        default:
            zoneName = GetLocalizedAreaName(zone);
            break;
    }

    for (auto const& [key, channel] : cMgr->GetChannels())
    {
        if (channel && channel->GetChannelId() == uint32(chanId) &&
            channel->GetName().find(zoneName) != std::string::npos)
        {
            channel->Say(bot->GetGUID(), msg, LANG_UNIVERSAL);
            return true;
        }
    }

    return false;
}

bool PlayerbotAI::SayToParty(std::string const& msg, bool likePlayer)
{
    if (!bot->GetGroup())
    {
        return false;
    }

    if (likePlayer)
    {
        SendChatPacket(CHAT_MSG_PARTY, msg);
        return true;
    }

    WorldPacket data;
    ChatHandler::BuildChatPacket(data, CHAT_MSG_PARTY, LANG_UNIVERSAL, bot->GetGUID(), {}, msg, CHAT_TAG_NONE,
                                 bot->GetName());

    for (auto receiver : GetRealPlayersInGroup())
    {
        ServerFacade::instance().SendPacket(receiver, &data);
    }

    return true;
}

bool PlayerbotAI::SayToRaid(std::string const& msg)
{
    if (!bot->GetGroup() || !bot->GetGroup()->isRaidGroup())
    {
        return false;
    }

    WorldPacket data;
    ChatHandler::BuildChatPacket(data, CHAT_MSG_RAID, LANG_UNIVERSAL, bot->GetGUID(), {}, msg, CHAT_TAG_NONE,
                                 bot->GetName());

    for (auto receiver : GetRealPlayersInGroup())
    {
        ServerFacade::instance().SendPacket(receiver, &data);
    }

    return true;
}

Language PlayerbotAI::GetLanguage() const
{
    return bot->GetTeamId() == TEAM_ALLIANCE ? LANG_COMMON : LANG_ORCISH;
}

void PlayerbotAI::SendChatPacket(ChatMsg type, std::string msg, std::string const& target)
{
    // The core takes a text that starts with one of these for a command, and a bot can be on the account of a game
    // master.
    msg.erase(0, msg.find_first_not_of("!. "));
    if (msg.size() > MAX_CHAT_MESSAGE_BYTES)
    {
        msg.resize(MAX_CHAT_MESSAGE_BYTES);
    }

    if (msg.empty() || !ChatHandler::TrimTrailingIncompleteUtf8(msg))
    {
        return;
    }

    auto packet = std::make_unique<WorldPacket>(CMSG_MESSAGECHAT);
    *packet << uint32(type) << uint32(GetLanguage());
    if (!target.empty())
    {
        *packet << target;
    }

    *packet << msg;
    bot->GetSession()->QueuePacket(packet.release());
}

bool PlayerbotAI::Yell(std::string const& msg, bool likePlayer)
{
    if (likePlayer)
    {
        SendChatPacket(CHAT_MSG_YELL, msg);
    }
    else
    {
        bot->Yell(msg, GetLanguage());
    }

    return true;
}

bool PlayerbotAI::Say(std::string const& msg, bool likePlayer)
{
    if (likePlayer)
    {
        SendChatPacket(CHAT_MSG_SAY, msg);
    }
    else
    {
        bot->Say(msg, GetLanguage());
    }

    return true;
}

bool PlayerbotAI::Whisper(std::string const& msg, std::string const& receiverName)
{
    Player* receiver = ObjectAccessor::FindPlayerByName(receiverName);
    if (!receiver)
    {
        return false;
    }

    bot->Whisper(msg, GetLanguage(), receiver);
    return true;
}

bool PlayerbotAI::TellMasterNoFacing(std::ostringstream& stream, PlayerbotSecurityLevel securityLevel)
{
    return TellMasterNoFacing(stream.str(), securityLevel);
}

bool PlayerbotAI::TellMasterNoFacing(std::string const text, PlayerbotSecurityLevel securityLevel)
{
    if (HasStrategy("silent", BOT_STATE_NON_COMBAT))
    {
        return false;
    }

    Player* master = GetMaster();
    PlayerbotAI* masterBotAI = nullptr;
    if (master)
    {
        masterBotAI = GET_PLAYERBOT_AI(master);
    }

    if ((!master || (masterBotAI && !IsSelfBot(master))) &&
        (sPlayerbotAIConfig.RandomBotSayWithoutMaster || HasStrategy("debug", BOT_STATE_NON_COMBAT)))
    {
        bot->Say(text, GetLanguage());
        return true;
    }

    if (!IsTellAllowed(securityLevel))
    {
        return false;
    }

    time_t lastSaid = whispers[text];

    if (!lastSaid || (time(nullptr) - lastSaid) >= sPlayerbotAIConfig.RepeatDelay / 1000)
    {
        whispers[text] = time(nullptr);

        ChatMsg type = CHAT_MSG_WHISPER;
        if (currentChat.second - time(nullptr) >= 1)
        {
            type = currentChat.first;
        }

        WorldPacket data;
        ChatHandler::BuildChatPacket(data, type == CHAT_MSG_ADDON ? CHAT_MSG_PARTY : type,
                                     type == CHAT_MSG_ADDON ? LANG_ADDON : LANG_UNIVERSAL, bot, nullptr, text.c_str());
        master->SendDirectMessage(&data);
    }

    return true;
}

bool PlayerbotAI::TellError(std::string const text, PlayerbotSecurityLevel securityLevel)
{
    if (HasStrategy("silent", BOT_STATE_NON_COMBAT))
    {
        return false;
    }

    Player* master = GetMaster();
    if (!IsTellAllowed(securityLevel) || !master || GET_PLAYERBOT_AI(master))
    {
        return false;
    }

    if (PlayerbotMgr* mgr = GET_PLAYERBOT_MGR(master))
    {
        mgr->TellError(bot->GetName(), text);
    }

    return false;
}

bool PlayerbotAI::IsTellAllowed(PlayerbotSecurityLevel securityLevel)
{
    Player* master = GetMaster();
    if (!master || master->GetMovementMgr().IsBeingTeleported())
    {
        return false;
    }

    if (!GetSecurity()->CheckLevelFor(securityLevel, true, master))
    {
        return false;
    }

    if (sPlayerbotAIConfig.WhisperDistance && !bot->GetGroup() && sRandomPlayerbotMgr.IsRandomBot(bot) &&
        !master->CanBeGameMaster() &&
        (bot->GetMapId() != master->GetMapId() ||
         ServerFacade::instance().GetDistance2d(bot, master) > sPlayerbotAIConfig.WhisperDistance))
    {
        return false;
    }

    return true;
}

bool PlayerbotAI::TellMaster(std::ostringstream& stream, PlayerbotSecurityLevel securityLevel)
{
    return TellMaster(stream.str(), securityLevel);
}

bool PlayerbotAI::TellMaster(std::string const text, PlayerbotSecurityLevel securityLevel)
{
    if (!master)
    {
        if (sPlayerbotAIConfig.RandomBotSayWithoutMaster)
        {
            return TellMasterNoFacing(text, securityLevel);
        }

        return false;
    }
    if (!TellMasterNoFacing(text, securityLevel))
    {
        return false;
    }

    if (!bot->isMoving() && !bot->IsInCombat() && bot->GetMapId() == master->GetMapId() &&
        !bot->HasUnitState(UNIT_STATE_IN_FLIGHT) && !bot->IsFlying())
    {
        if (!bot->HasInArc(EMOTE_ANGLE_IN_FRONT, master))
        {
            bot->SetFacingToObject(master);
        }

        bot->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
    }

    return true;
}

/// Does this aura count for the bot: its own, a good one, or one for everybody in an area?
bool IsRealAura(Player* bot, AuraEffect const* aurEff, Unit const* unit)
{
    if (!unit || !unit->IsInWorld() || unit->IsDuringRemoveFromWorld())
    {
        return false;
    }

    if (!aurEff)
    {
        return false;
    }

    if (!unit->IsHostileTo(bot))
    {
        return true;
    }

    SpellInfo const* spellInfo = aurEff->GetSpellInfo();
    if (!spellInfo)
    {
        return false;
    }

    uint32 stacks = aurEff->GetBase()->GetStackAmount();
    if (stacks >= spellInfo->StackAmount)
    {
        return true;
    }

    if (aurEff->GetCaster() == bot || spellInfo->IsPositive() ||
        spellInfo->Effects[aurEff->GetEffIndex()].IsAreaAuraEffect())
    {
        return true;
    }

    return false;
}

/// The effects of the auras with this name on a unit, in the order in which the core lists them: by their kind.
static std::vector<AuraEffect const*> GetAuraEffects(Unit* unit, std::string const& name)
{
    auto const hasName = [&name](SpellInfo const* spellInfo)
    {
        std::string_view const auraName = spellInfo->SpellName[0];
        return !auraName.empty() && StringEqualI(auraName, name);
    };

    // A unit has some auras, but there are over 300 kinds of effects, and most of the time no aura has the name.
    std::vector<AuraEffect const*> effects;
    uint32 found = 0;
    for (auto const& [spellId, application] : unit->GetAppliedAuras())
    {
        Aura const* aura = application->GetBase();
        if (!hasName(aura->GetSpellInfo()))
        {
            continue;
        }

        ++found;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (application->HasEffect(i) && aura->GetEffect(i)->GetAuraType() != SPELL_AURA_NONE)
            {
                effects.push_back(aura->GetEffect(i));
            }
        }
    }

    if (found <= 1)
    {
        std::stable_sort(effects.begin(), effects.end(), [](AuraEffect const* left, AuraEffect const* right)
                         { return left->GetAuraType() < right->GetAuraType(); });
        return effects;
    }

    // Only the lists of the core know in which order several auras with the same name came.
    effects.clear();
    for (uint32 auraType = SPELL_AURA_BIND_SIGHT; auraType < TOTAL_AURAS; ++auraType)
    {
        for (AuraEffect const* effect : unit->GetAuraEffectsByType(AuraType(auraType)))
        {
            if (hasName(effect->GetSpellInfo()))
            {
                effects.push_back(effect);
            }
        }
    }

    return effects;
}

bool PlayerbotAI::HasAura(std::string const name, Unit* unit, bool maxStack, bool checkIsOwner, int maxAuraAmount,
                          bool checkDuration)
{
    // The thread of another map can change its auras at this moment.
    if (!IsValidUnit(unit) || unit->FindMap() != bot->FindMap())
    {
        return false;
    }

    int auraAmount = 0;
    for (AuraEffect const* aurEff : GetAuraEffects(unit, name))
    {
        // Check if this is a valid aura for the bot
        if (!IsRealAura(bot, aurEff, unit))
        {
            continue;
        }

        // Check caster if necessary
        if (checkIsOwner && aurEff->GetCasterGUID() != bot->GetGUID())
        {
            continue;
        }

        // Check aura duration if necessary
        if (checkDuration && aurEff->GetBase()->GetDuration() == -1)
        {
            continue;
        }

        // Count the aura based on max stack and proc charges
        if (maxStack)
        {
            SpellInfo const* spellInfo = aurEff->GetSpellInfo();
            uint32 maxStackAmount = spellInfo->StackAmount;
            uint32 maxProcCharges = spellInfo->ProcCharges;

            if (maxStackAmount && aurEff->GetBase()->GetStackAmount() >= maxStackAmount)
            {
                auraAmount++;
            }

            if (maxProcCharges && aurEff->GetBase()->GetCharges() >= maxProcCharges)
            {
                auraAmount++;
            }
        }
        else
        {
            auraAmount++;
        }

        // Early exit if maxAuraAmount is reached
        if (maxAuraAmount < 0 && auraAmount > 0)
        {
            return true;
        }
    }

    // Return based on the maximum aura amount conditions
    if (maxAuraAmount >= 0)
    {
        return auraAmount == maxAuraAmount || (auraAmount > 0 && auraAmount <= maxAuraAmount);
    }

    return false;
}

bool PlayerbotAI::HasSpell(std::string const spellName) const
{
    uint32 const spellId = aiObjectContext->GetValue<uint32>("spell id", spellName)->Get();
    return spellId && bot->HasSpell(spellId);
}

Aura* PlayerbotAI::GetAura(std::string const name, Unit* unit, bool checkIsOwner, bool checkDuration, int checkStack)
{
    // As in HasAura.
    if (!IsValidUnit(unit) || unit->FindMap() != bot->FindMap())
    {
        return nullptr;
    }

    for (AuraEffect const* aurEff : GetAuraEffects(unit, name))
    {
        if (!IsRealAura(bot, aurEff, unit))
        {
            continue;
        }

        // Check owner if necessary
        if (checkIsOwner && aurEff->GetCasterGUID() != bot->GetGUID())
        {
            continue;
        }

        // Check duration if necessary
        if (checkDuration && aurEff->GetBase()->GetDuration() == -1)
        {
            continue;
        }

        // Check stack if necessary
        if (checkStack != -1 && aurEff->GetBase()->GetStackAmount() < checkStack)
        {
            continue;
        }

        return aurEff->GetBase();
    }

    return nullptr;
}

bool PlayerbotAI::HasAnyAuraOf(Unit* player, ...)
{
    if (!player)
    {
        return false;
    }

    va_list vl;
    va_start(vl, player);

    char const* cur;
    while ((cur = va_arg(vl, char const*)) != nullptr)
    {
        if (HasAura(cur, player))
        {
            va_end(vl);
            return true;
        }
    }

    va_end(vl);
    return false;
}

bool PlayerbotAI::CanCastSpell(std::string const name, Unit* target, Item* itemTarget)
{
    return CanCastSpell(aiObjectContext->GetValue<uint32>("spell id", name)->Get(), target, true, itemTarget);
}

float PlayerbotAI::GetSpellReach(std::string const& name, Unit* target)
{
    uint32 const spellId = aiObjectContext->GetValue<uint32>("spell id", name)->Get();
    SpellInfo const* spellInfo = spellId && bot->HasSpell(spellId) ? sSpellMgr->GetSpellInfo(spellId) : nullptr;
    if (!spellInfo || !spellInfo->RangeEntry || (spellInfo->RangeEntry->Flags & SPELL_RANGE_MELEE))
    {
        return 0.0f;
    }

    bool const isEnemy = bot->IsValidAttackTarget(target);
    float reach = spellInfo->GetMaxRange(!isEnemy, bot);
    if (spellInfo->HasAttribute(SPELL_ATTR0_USES_RANGED_SLOT))
    {
        if (Item const* weapon = bot->GetWeaponForAttack(RANGED_ATTACK, true))
        {
            reach *= weapon->GetTemplate()->RangedModRange * 0.01f;
        }
    }

    float const ordered = aiObjectContext->GetValue<float>("range", isEnemy ? "spell" : "heal")->Get();
    return ordered >= 0.1f ? std::min(reach, ordered) : reach;
}

bool PlayerbotAI::IsWalkToCastAt(Unit* target)
{
    return target && CanMove() &&
           aiObjectContext->GetValue<LastMovement&>("last movement")->Get().castTarget == target->GetGUID();
}

bool PlayerbotAI::CanCastSpell(uint32 spellid, Unit* target, bool checkHasSpell, Item* itemTarget, Item* castItem)
{
    if (!spellid)
    {
        return false;
    }

    // Stunned, feared or confused, a bot can still cast a few spells: Blink, Divine Shield, Berserker Rage. cmangos has
    // a list of them. Here the core decides (CheckCasterAuras).
    bool const isControlled = bot->HasUnitState(UNIT_STATE_CONTROLLED);
    SpellInfo const* const controlledSpell = isControlled ? sSpellMgr->GetSpellInfo(spellid) : nullptr;
    bool const isForControlled =
        controlledSpell && (controlledSpell->HasAttribute(SPELL_ATTR1_IMMUNITY_PURGES_EFFECT) ||
                            controlledSpell->HasAttribute(SPELL_ATTR5_ALLOW_WHILE_STUNNED) ||
                            controlledSpell->HasAttribute(SPELL_ATTR5_ALLOW_WHILE_FLEEING) ||
                            controlledSpell->HasAttribute(SPELL_ATTR5_ALLOW_WHILE_CONFUSED));
    if (bot->HasUnitState(UNIT_STATE_LOST_CONTROL) && !isForControlled)
    {
        if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
        {
            LOG_DEBUG("playerbots", "Can cast spell failed. Unit state lost control. - spellid: {}, bot name: {}",
                      spellid, bot->GetName());
        }

        return false;
    }

    if (!target)
    {
        target = bot;
    }

    if (!IsValidUnit(target))
    {
        return false;
    }

    if (Pet* pet = bot->GetPet())
    {
        if (pet->HasSpell(spellid))
        {
            return true;
        }
    }

    if (checkHasSpell && !bot->HasSpell(spellid))
    {
        if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
        {
            LOG_DEBUG("playerbots",
                      "Can cast spell failed. Bot not has spell. - target name: {}, spellid: {}, bot name: {}",
                      target->GetName(), spellid, bot->GetName());
        }

        return false;
    }

    if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) != nullptr)
    {
        if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
        {
            LOG_DEBUG(
                "playerbots",
                "CanCastSpell() target name: {}, spellid: {}, bot name: {}, failed because has current channeled spell",
                target->GetName(), spellid, bot->GetName());
        }

        return false;
    }

    if (bot->GetSpellHistory()->HasCooldown(spellid))
    {
        if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
        {
            LOG_DEBUG("playerbots",
                      "Can cast spell failed. Spell not has cooldown. - target name: {}, spellid: {}, bot name: {}",
                      target->GetName(), spellid, bot->GetName());
        }

        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellid);
    if (!spellInfo)
    {
        if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
        {
            LOG_DEBUG("playerbots", "Can cast spell failed. No spellInfo. - target name: {}, spellid: {}, bot name: {}",
                      target->GetName(), spellid, bot->GetName());
        }

        return false;
    }

    if ((bot->GetShapeshiftForm() == FORM_FLIGHT || bot->GetShapeshiftForm() == FORM_FLIGHT_EPIC) && !bot->IsInCombat())
    {
        if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
        {
            LOG_DEBUG(
                "playerbots",
                "Can cast spell failed. In flight form (not in combat). - target name: {}, spellid: {}, bot name: {}",
                target->GetName(), spellid, bot->GetName());
        }

        return false;
    }

    uint32 CastingTime = !spellInfo->IsChanneled() ? spellInfo->CalcCastTime(bot) : spellInfo->GetDuration();
    if ((CastingTime || spellInfo->IsAutoRepeatRangedSpell()) && bot->isMoving() && !IsWalkToCastAt(target))
    {
        if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
        {
            LOG_DEBUG("playerbots", "Casting time and bot is moving - target name: {}, spellid: {}, bot name: {}",
                      target->GetName(), spellid, bot->GetName());
        }

        return false;
    }

    if (target != bot && ai::buff::IsTooLowFor(target, spellInfo))
    {
        return false;
    }

    if (!itemTarget)
    {
        // Exception for Deep Freeze (44572) - allow cast for damage on immune targets (e.g., bosses)
        if (spellid != 44572 && target->IsImmunedToSpell(spellInfo))
        {
            if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
            {
                LOG_DEBUG("playerbots", "target is immuned to spell - target name: {}, spellid: {}, bot name: {}",
                          target->GetName(), spellid, bot->GetName());
            }

            return false;
        }

        if (bot != target && ServerFacade::instance().GetDistance2d(bot, target) > sPlayerbotAIConfig.SightDistance)
        {
            if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
            {
                LOG_DEBUG("playerbots", "target is out of sight distance - target name: {}, spellid: {}, bot name: {}",
                          target->GetName(), spellid, bot->GetName());
            }

            return false;
        }
    }

    Unit* oldSel = bot->GetSelectedUnit();
    // TRIGGERED_IGNORE_POWER_AND_REAGENT_COST flag for not calling CheckPower in check
    // which avoids buff charge to be ineffectively reduced (e.g. dk freezing fog for howling blast)
    /// @TODO: Fix all calls to ApplySpellMod
    Spell* spell = new Spell(bot, spellInfo, TRIGGERED_IGNORE_POWER_AND_REAGENT_COST);
    // Some rules are in a script, such as Forbearance for Lay on Hands, or the 8 yards of Death Grip.
    spell->LoadScripts();

    spell->m_targets.SetUnitTarget(target);
    spell->m_CastItem = castItem;
    if (itemTarget == nullptr)
    {
        itemTarget = aiObjectContext->GetValue<Item*>("item for spell", spellid)->Get();
    }

    spell->m_targets.SetItemTarget(itemTarget);
    SpellCastResult result = isControlled ? spell->CheckCasterAuras(false) : SPELL_CAST_OK;
    if (result == SPELL_CAST_OK)
    {
        result = spell->CheckCast(true);
    }
    delete spell;

    // if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
    // {
    //     if (result != SPELL_FAILED_NOT_READY && result != SPELL_CAST_OK)
    //         LOG_DEBUG("playerbots", "CanCastSpell - target name: {}, spellid: {}, bot name: {}, result: {}",
    //             target->GetName(), spellid, bot->GetName(), result);
    // }

    if (oldSel)
    {
        bot->SetSelection(oldSel->GetGUID());
    }

    switch (result)
    {
        case SPELL_FAILED_NOT_INFRONT:
        case SPELL_FAILED_NOT_STANDING:
        case SPELL_FAILED_UNIT_NOT_INFRONT:
        case SPELL_FAILED_MOVING:
        case SPELL_FAILED_TRY_AGAIN:
        case SPELL_CAST_OK:
        case SPELL_FAILED_NOT_SHAPESHIFT:
        case SPELL_FAILED_OUT_OF_RANGE:
            return true;
        default:
            if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
            {
                LOG_DEBUG("playerbots",
                          "CanCastSpell Check Failed. - target name: {}, spellid: {}, bot name: {}, result: {}",
                          target->GetName(), spellid, bot->GetName(), result);
            }

            return false;
    }
}

bool PlayerbotAI::CanCastSpell(uint32 spellid, GameObject* goTarget, bool checkHasSpell, Item* castItem)
{
    if (!spellid)
    {
        return false;
    }

    if (bot->HasUnitState(UNIT_STATE_LOST_CONTROL))
    {
        return false;
    }

    Pet* pet = bot->GetPet();
    if (pet && pet->HasSpell(spellid))
    {
        return true;
    }

    if (checkHasSpell && !bot->HasSpell(spellid))
    {
        return false;
    }

    if (bot->GetSpellHistory()->HasCooldown(spellid))
    {
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellid);
    if (!spellInfo)
    {
        return false;
    }

    int32 CastingTime = !spellInfo->IsChanneled() ? spellInfo->CalcCastTime(bot) : spellInfo->GetDuration();
    if (CastingTime > 0 && bot->isMoving())
    {
        return false;
    }

    if (ServerFacade::instance().GetDistance2d(bot, goTarget) > sPlayerbotAIConfig.SightDistance)
    {
        return false;
    }

    // ObjectGuid oldSel = bot->GetTarget();
    // bot->SetTarget(goTarget->GetGUID());
    Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);

    spell->m_CastItem = castItem;
    spell->m_targets.SetGOTarget(goTarget);
    Item* item = aiObjectContext->GetValue<Item*>("item for spell", spellid)->Get();
    spell->m_targets.SetItemTarget(item);

    SpellCastResult result = spell->CheckCast(true);
    delete spell;
    // if (oldSel)
    //     bot->SetTarget(oldSel);

    switch (result)
    {
        case SPELL_FAILED_NOT_INFRONT:
        case SPELL_FAILED_NOT_STANDING:
        case SPELL_FAILED_UNIT_NOT_INFRONT:
        case SPELL_FAILED_MOVING:
        case SPELL_FAILED_TRY_AGAIN:
        case SPELL_CAST_OK:
            return true;
        default:
            break;
    }

    return false;
}

bool PlayerbotAI::CanCastSpell(uint32 spellid, float x, float y, float z, bool checkHasSpell, Item* itemTarget)
{
    if (!spellid)
    {
        return false;
    }

    Pet* pet = bot->GetPet();
    if (pet && pet->HasSpell(spellid))
    {
        return true;
    }

    if (checkHasSpell && !bot->HasSpell(spellid))
    {
        return false;
    }

    if (bot->GetSpellHistory()->HasCooldown(spellid))
    {
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellid);
    if (!spellInfo)
    {
        return false;
    }

    if (!itemTarget)
    {
        if (bot->GetDistance(x, y, z) > sPlayerbotAIConfig.SightDistance)
        {
            return false;
        }
    }

    Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);

    spell->m_targets.SetDst(x, y, z, 0.f);

    Item* item = itemTarget ? itemTarget : aiObjectContext->GetValue<Item*>("item for spell", spellid)->Get();
    spell->m_targets.SetItemTarget(item);

    SpellCastResult result = spell->CheckCast(true);
    delete spell;

    switch (result)
    {
        case SPELL_FAILED_NOT_INFRONT:
        case SPELL_FAILED_NOT_STANDING:
        case SPELL_FAILED_UNIT_NOT_INFRONT:
        case SPELL_FAILED_MOVING:
        case SPELL_FAILED_TRY_AGAIN:
        case SPELL_CAST_OK:
            return true;
        default:
            return false;
    }
}

bool PlayerbotAI::CastSpell(std::string const name, Unit* target, Item* itemTarget)
{
    if (!IsValidUnit(target))
    {
        return false;
    }

    bool result = CastSpell(aiObjectContext->GetValue<uint32>("spell id", name)->Get(), target, itemTarget);
    if (result)
    {
        aiObjectContext->GetValue<time_t>("last spell cast time", name)->Set(time(nullptr));
    }

    return result;
}

bool PlayerbotAI::CastSpell(uint32 spellId, Unit* target, Item* itemTarget)
{
    if (!spellId)
    {
        return false;
    }

    if (!target)
    {
        target = bot;
    }

    if (!IsValidUnit(target))
    {
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
    {
        return false;
    }

    Pet* pet = bot->GetPet();
    if (pet && pet->HasSpell(spellId))
    {
        // List of spell IDs for which we do NOT want to toggle auto-cast or send message
        // We are excluding Spell Lock and Devour Magic because they are casted in the GenericWarlockStrategy
        // Without this exclusion, the skill would be togged for auto-cast and the player would
        // be spammed with messages about enabling/disabling auto-cast
        switch (spellId)
        {
            case 19244:  // Spell Lock rank 1
            case 19647:  // Spell Lock rank 2
            case 19505:  // Devour Magic rank 1
            case 19731:  // Devour Magic rank 2
            case 19734:  // Devour Magic rank 3
            case 19736:  // Devour Magic rank 4
            case 27276:  // Devour Magic rank 5
            case 27277:  // Devour Magic rank 6
            case 48011:  // Devour Magic rank 7
                // No message - just break out of the switch and let normal cast logic continue
                break;
            default:
                PetsAction::ChangeAutocast(this, spellInfo);
                return true;
        }
    }

    // aiObjectContext->GetValue<LastMovement&>("last movement")->Get().Set(nullptr);
    // aiObjectContext->GetValue<time_t>("stay time")->Set(0);

    if ((bot->IsFlying() && !bot->HasAura(SPELL_GRAVITY_LAPSE_TK) && !bot->HasAura(SPELL_GRAVITY_LAPSE_MGT)) ||
        bot->HasUnitState(UNIT_STATE_IN_FLIGHT))
    {
        return false;
    }

    // bot->ClearUnitState(UNIT_STATE_CHASE);
    // bot->ClearUnitState(UNIT_STATE_FOLLOW);

    bool failWithDelay = false;
    if (!bot->IsStandState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
        failWithDelay = true;
    }

    ObjectGuid oldSel = bot->GetSelectedUnit() ? bot->GetSelectedUnit()->GetGUID() : ObjectGuid();
    bot->SetSelection(target->GetGUID());
    WorldObject* faceTo = target;
    if (!bot->HasInArc(CAST_ANGLE_IN_FRONT, faceTo) && (spellInfo->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT))
    {
        ServerFacade::instance().SetFacingTo(bot, faceTo);
        // failWithDelay = true;
    }

    if (failWithDelay)
    {
        SetNextCheckDelay(sPlayerbotAIConfig.ReactDelay);
        return false;
    }

    Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);

    bool const isOpeningSpell =
        spellInfo->HasEffect(SPELL_EFFECT_OPEN_LOCK) || spellInfo->HasEffect(SPELL_EFFECT_SKINNING);
    SpellCastTargets targets;
    if (!isOpeningSpell && (spellInfo->Targets & TARGET_FLAG_ITEM || spellInfo->Targets & TARGET_FLAG_GAMEOBJECT_ITEM))
    {
        Item* item = itemTarget ? itemTarget : aiObjectContext->GetValue<Item*>("item for spell", spellId)->Get();
        targets.SetItemTarget(item);

        if (bot->GetTradeData())
        {
            bot->GetTradeData()->SetSpell(spellId);
            delete spell;
            // if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
            //     LOG_DEBUG("playerbots", "Spell cast no item - target name: {}, spellid: {}, bot name: {}",
            //         target->GetName(), spellId, bot->GetName());

            return true;
        }
    }
    else if (spellInfo->Targets & TARGET_FLAG_DEST_LOCATION)
    {
        // WorldLocation aoe = aiObjectContext->GetValue<WorldLocation>("aoe position")->Get();
        // targets.SetDst(aoe);
        targets.SetDst(*target);
    }
    else if (spellInfo->Targets & TARGET_FLAG_SOURCE_LOCATION)
    {
        targets.SetDst(*bot);
    }
    else
    {
        targets.SetUnitTarget(target);
    }

    if (isOpeningSpell)
    {
        LootObject loot = *aiObjectContext->GetValue<LootObject>("loot target");
        GameObject* go = GetGameObject(loot.guid);
        // Use the loot-target object if it exists and is spawned, and either no item was given or the item is its key.
        if (go && go->isSpawned() && (!itemTarget || itemTarget->GetEntry() == loot.reqItem))
        {
            switch (go->GetGoType())
            {
                case GAMEOBJECT_TYPE_DOOR:
                case GAMEOBJECT_TYPE_BUTTON:
                case GAMEOBJECT_TYPE_QUESTGIVER:
                case GAMEOBJECT_TYPE_CHEST:
                case GAMEOBJECT_TYPE_GENERIC:
                case GAMEOBJECT_TYPE_SPELL_FOCUS:
                case GAMEOBJECT_TYPE_GOOBER:
                case GAMEOBJECT_TYPE_FLAGSTAND:
                    break;
                default:
                {
                    WorldPacket packetgouse(CMSG_GAMEOBJ_USE, 8);
                    packetgouse << loot.guid;
                    bot->GetSession()->HandleGameObjectUseOpcode(packetgouse);
                    break;
                }
            }

            targets.SetGOTarget(go);
            faceTo = go;
            ServerFacade::instance().SetFacingTo(bot, go);
            if (itemTarget && spellInfo->HasEffect(SPELL_EFFECT_OPEN_LOCK) && itemTarget->GetEntry() == loot.reqItem)
            {
                spell->m_CastItem = itemTarget;
            }
        }
        else if (itemTarget)
        {
            Player* trader = bot->GetTrader();
            if (trader)
            {
                targets.SetTradeItemTarget(bot);
                targets.SetUnitTarget(bot);
                faceTo = trader;
            }
            else
            {
                targets.SetItemTarget(itemTarget);
            }
        }
        else
        {
            if (Unit* creature = GetUnit(loot.guid))
            {
                targets.SetUnitTarget(creature);
                faceTo = creature;
            }
        }
    }

    // As in cmangos a bot stops to cast, but here only on the walk that it made for a spell on this target. One that
    // runs out of a fire, or to its place, goes on.
    bool const isStandingSpell =
        spellInfo->IsChanneled() || spellInfo->IsAutoRepeatRangedSpell() || spellInfo->CalcCastTime(bot) > 0;
    if (isStandingSpell && bot->isMoving() && IsWalkToCastAt(target))
    {
        bot->StopMoving();
    }

    // Before prepare(): afterwards the event owns it and GetCastTime() becomes valid; a
    // CanPrepare veto returns before the event exists, so the spell would leak instead.
    if (bot->isMoving() && (spellInfo->InterruptFlags & SPELL_INTERRUPT_FLAG_MOVEMENT) &&
        spellInfo->CalcCastTime(bot) > 0)
    {
        SetNextCheckDelay(sPlayerbotAIConfig.ReactDelay);
        delete spell;
        return false;
    }

    // spell->m_targets.SetUnitTarget(target);
    // SpellCastResult spellSuccess = spell->CheckCast(true);
    // if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
    //     LOG_DEBUG("playerbots", "Spell cast result - target name: {}, spellid: {}, bot name: {}, result: {}",
    //         target->GetName(), spellId, bot->GetName(), spellSuccess);

    // if (spellSuccess != SPELL_CAST_OK)
    //     return false;

    SpellCastResult result = spell->prepare(&targets);

    if (result != SPELL_CAST_OK)
    {
        // if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
        //     LOG_DEBUG("playerbots", "Spell cast failed. - target name: {}, spellid: {}, bot name: {}, result: {}",
        //         target->GetName(), spellId, bot->GetName(), result);

        if (HasStrategy("debug spell", BOT_STATE_NON_COMBAT))
        {
            std::ostringstream out;
            out << "Spell cast failed - ";
            out << "Spell ID: " << spellId << " (" << ChatHelper::FormatSpell(spellInfo) << "), ";
            out << "Error Code: " << static_cast<int>(result) << " (0x" << std::hex << static_cast<int>(result)
                << std::dec << "), ";
            out << "Bot: " << bot->GetName() << ", ";

            // Check spell target type
            if (targets.GetUnitTarget())
            {
                out << "Target: Unit (" << targets.GetUnitTarget()->GetName()
                    << ", Low GUID: " << targets.GetUnitTarget()->GetGUID().GetCounter()
                    << ", High GUID: " << static_cast<uint32>(targets.GetUnitTarget()->GetGUID().GetHigh()) << "), ";
            }

            if (targets.GetGOTarget())
            {
                out << "Target: GameObject (Low GUID: " << targets.GetGOTarget()->GetGUID().GetCounter()
                    << ", High GUID: " << static_cast<uint32>(targets.GetGOTarget()->GetGUID().GetHigh()) << "), ";
            }

            if (targets.GetItemTarget())
            {
                out << "Target: Item (Low GUID: " << targets.GetItemTarget()->GetGUID().GetCounter()
                    << ", High GUID: " << static_cast<uint32>(targets.GetItemTarget()->GetGUID().GetHigh()) << "), ";
            }

            // Check if bot is in trade mode
            if (bot->GetTradeData())
            {
                out << "Trade Mode: Active, ";
                Item* tradeItem = bot->GetTradeData()->GetTraderData()->GetItem(TRADE_SLOT_NONTRADED);
                if (tradeItem)
                {
                    out << "Trade Item: " << tradeItem->GetEntry()
                        << " (Low GUID: " << tradeItem->GetGUID().GetCounter()
                        << ", High GUID: " << static_cast<uint32>(tradeItem->GetGUID().GetHigh()) << "), ";
                }
                else
                {
                    out << "Trade Item: None, ";
                }
            }
            else
            {
                out << "Trade Mode: Inactive, ";
            }

            TellMasterNoFacing(out);
        }

        return false;
    }
    // if (spellInfo->Effects[0].Effect == SPELL_EFFECT_OPEN_LOCK || spellInfo->Effects[0].Effect ==
    // SPELL_EFFECT_SKINNING)
    // {
    //     LootObject loot = *aiObjectContext->GetValue<LootObject>("loot target");
    //     if (!loot.IsLootPossible(bot))
    //     {
    //         spell->cancel();
    //         delete spell;
    //         if (!sPlayerbotAIConfig.LogInGroupOnly || (bot->GetGroup() && HasGameClientMaster()))
    //             LOG_DEBUG("playerbots", "Spell cast loot - target name: {}, spellid: {}, bot name: {}",
    //                 target->GetName(), spellId, bot->GetName());

    //         return false;
    //     }
    // }

    // WaitForSpellCast(spell);

    aiObjectContext->GetValue<LastSpellCast&>("last spell cast")->Get().Set(spellId, target->GetGUID(), time(nullptr));

    aiObjectContext->GetValue<PositionMap&>("position")->Get()["random"].Reset();

    if (oldSel)
    {
        bot->SetSelection(oldSel);
    }

    if (HasStrategy("debug spell", BOT_STATE_NON_COMBAT))
    {
        std::ostringstream out;
        out << "Casting " << ChatHelper::FormatSpell(spellInfo);
        TellMasterNoFacing(out);
    }

    forceRebuff.NoteCast(spellInfo);

    return true;
}

bool PlayerbotAI::CastSpell(uint32 spellId, float x, float y, float z, Item* itemTarget)
{
    if (!spellId)
    {
        return false;
    }

    Pet* pet = bot->GetPet();
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (pet && pet->HasSpell(spellId))
    {
        bool autocast = false;
        for (unsigned int& m_autospell : pet->m_autospells)
        {
            if (m_autospell == spellId)
            {
                autocast = true;
                break;
            }
        }

        pet->ToggleAutocast(spellInfo, !autocast);
        std::ostringstream out;
        out << (autocast ? "|cffff0000|Disabling" : "|cFF00ff00|Enabling") << " pet auto-cast for ";
        out << chatHelper.FormatSpell(spellInfo);
        TellMaster(out);
        return true;
    }

    // aiObjectContext->GetValue<LastMovement&>("last movement")->Get().Set(nullptr);
    // aiObjectContext->GetValue<time_t>("stay time")->Set(0);

    // MotionMaster& mm = *bot->GetMotionMaster();

    if ((bot->IsFlying() && !bot->HasAura(SPELL_GRAVITY_LAPSE_TK) && !bot->HasAura(SPELL_GRAVITY_LAPSE_MGT)) ||
        bot->HasUnitState(UNIT_STATE_IN_FLIGHT))
    {
        return false;
    }

    // bot->ClearUnitState(UNIT_STATE_CHASE);
    // bot->ClearUnitState(UNIT_STATE_FOLLOW);

    bool failWithDelay = false;
    if (!bot->IsStandState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
        failWithDelay = true;
    }

    ObjectGuid oldSel = bot->GetSelectedUnit() ? bot->GetSelectedUnit()->GetGUID() : ObjectGuid();

    if (!bot->isMoving())
    {
        bot->SetFacingTo(bot->GetAngle(x, y));
    }

    if (failWithDelay)
    {
        SetNextCheckDelay(sPlayerbotAIConfig.GlobalCoolDown);
        return false;
    }

    Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);

    SpellCastTargets targets;
    if (spellInfo->Targets & TARGET_FLAG_ITEM || spellInfo->Targets & TARGET_FLAG_GAMEOBJECT_ITEM)
    {
        Item* item = itemTarget ? itemTarget : aiObjectContext->GetValue<Item*>("item for spell", spellId)->Get();
        targets.SetItemTarget(item);

        if (bot->GetTradeData())
        {
            bot->GetTradeData()->SetSpell(spellId);
            delete spell;
            return true;
        }
    }
    else if (spellInfo->Targets & TARGET_FLAG_DEST_LOCATION)
    {
        // WorldLocation aoe = aiObjectContext->GetValue<WorldLocation>("aoe position")->Get();
        targets.SetDst(x, y, z, 0.f);
    }
    else if (spellInfo->Targets & TARGET_FLAG_SOURCE_LOCATION)
    {
        targets.SetDst(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0.f);
    }
    else
    {
        delete spell;
        return false;
    }

    bool const isOpeningSpell =
        spellInfo->HasEffect(SPELL_EFFECT_OPEN_LOCK) || spellInfo->HasEffect(SPELL_EFFECT_SKINNING);
    if (isOpeningSpell)
    {
        delete spell;
        return false;
    }

    // Before prepare(): afterwards the event owns and deletes the spell (no double free).
    // A CanPrepare veto returns before the event exists, so the spell would leak instead.
    if (bot->isMoving() && (spellInfo->InterruptFlags & SPELL_INTERRUPT_FLAG_MOVEMENT) &&
        spellInfo->CalcCastTime(bot) > 0)
    {
        // bot->StopMoving();
        SetNextCheckDelay(sPlayerbotAIConfig.ReactDelay);
        delete spell;
        return false;
    }

    SpellCastResult result = spell->prepare(&targets);
    if (result != SPELL_CAST_OK)
    {
        return false;
    }

    // WaitForSpellCast(spell);
    aiObjectContext->GetValue<LastSpellCast&>("last spell cast")->Get().Set(spellId, bot->GetGUID(), time(nullptr));
    aiObjectContext->GetValue<PositionMap&>("position")->Get()["random"].Reset();

    if (oldSel)
    {
        bot->SetSelection(oldSel);
    }

    if (HasStrategy("debug spell", BOT_STATE_NON_COMBAT))
    {
        std::ostringstream out;
        out << "Casting " << ChatHelper::FormatSpell(spellInfo);
        TellMasterNoFacing(out);
    }

    return true;
}

/// Implemented for IoC (extend for SotA if needed): building-damaging missile at the siege position, or Ram at the gate
static bool IsSiegeShot(Player* bot, AiObjectContext* context, uint32 spellId)
{
    SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId);
    PositionInfo siege = context->GetValue<PositionMap&>("position")->Get()["bg siege"];
    if (!bot->GetVehicle() || !info || !siege.isSet())
    {
        return false;
    }
    if (info->Targets & TARGET_FLAG_DEST_LOCATION)
    {
        // a gate shot launches a missile that damages buildings (Boulder, Glaive, Cannon; not Napalm or rockets)
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.Effect == SPELL_EFFECT_TRIGGER_MISSILE)
            {
                if (SpellInfo const* missile = sSpellMgr->GetSpellInfo(effect.TriggerSpell))
                {
                    if (missile->HasEffect(SPELL_EFFECT_GAMEOBJECT_DAMAGE))
                    {
                        return true;
                    }
                }
            }
        }
        return false;
    }
    Unit* base = bot->GetVehicleBase();
    return !info->Targets && info->HasEffect(SPELL_EFFECT_GAMEOBJECT_DAMAGE) && base &&
           base->GetExactDist2d(siege.x, siege.y) < 15.0f;
}

bool PlayerbotAI::CanCastVehicleSpell(uint32 spellId, Unit* target)
{
    if (!spellId)
    {
        return false;
    }

    if (IsSiegeShot(bot, aiObjectContext, spellId))
    {
        target = nullptr;  // the gate at the siege position, not the current target
    }
    else if (!IsValidUnit(target))
    {
        return false;
    }

    Vehicle* vehicle = bot->GetVehicle();
    if (!vehicle)
    {
        return false;
    }

    // do not allow if no spells
    VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(bot);
    if (!seat || !(seat->m_flags & VEHICLE_SEAT_FLAG_CAN_CAST))
    {
        return false;
    }

    Unit* vehicleBase = vehicle->GetBase();
    Unit* spellTarget = target;

    if (!spellTarget)
    {
        spellTarget = vehicleBase;
    }

    if (!IsValidUnit(spellTarget))
    {
        return false;
    }

    if (vehicleBase->GetSpellHistory()->HasCooldown(spellId))
    {
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
    {
        return false;
    }

    // check BG siege position set in BG Tactics
    PositionInfo siegePos = GetAiObjectContext()->GetValue<PositionMap&>("position")->Get()["bg siege"];

    // do not cast spell on self if spell is location based
    if (!(siegePos.isSet() || spellTarget != vehicleBase) && spellInfo->Targets & TARGET_FLAG_DEST_LOCATION)
    {
        return false;
    }

    uint32 CastingTime = !spellInfo->IsChanneled() ? spellInfo->CalcCastTime(vehicleBase) : spellInfo->GetDuration();
    if (CastingTime && vehicleBase->isMoving())
    {
        return false;
    }

    if (vehicleBase != spellTarget && ServerFacade::instance().GetDistance2d(vehicleBase, spellTarget) > 120.0f)
    {
        return false;
    }

    if (!target && siegePos.isSet())
    {
        if (ServerFacade::instance().GetDistance2d(vehicleBase, siegePos.x, siegePos.y) > 120.0f)
        {
            return false;
        }
    }

    Spell* spell = new Spell(vehicleBase, spellInfo, TRIGGERED_NONE);

    WorldLocation dest;
    if (siegePos.isSet())
    {
        dest = WorldLocation(bot->GetMapId(), siegePos.x, siegePos.y, siegePos.z, 0);
    }
    else if (spellTarget != vehicleBase)
    {
        dest = WorldLocation(spellTarget->GetMapId(), spellTarget->GetPosition());
    }

    if (spellInfo->Targets & TARGET_FLAG_DEST_LOCATION)
    {
        spell->m_targets.SetDst(dest);
    }
    else if (spellTarget != vehicleBase)
    {
        spell->m_targets.SetUnitTarget(spellTarget);
    }

    SpellCastResult result = spell->CheckCast(true);
    delete spell;

    switch (result)
    {
        case SPELL_FAILED_NOT_INFRONT:
        case SPELL_FAILED_NOT_STANDING:
        case SPELL_FAILED_UNIT_NOT_INFRONT:
        case SPELL_FAILED_MOVING:
        case SPELL_FAILED_TRY_AGAIN:
        case SPELL_CAST_OK:
            return true;
        default:
            return false;
    }

    return false;
}

bool PlayerbotAI::CastVehicleSpell(uint32 spellId, Unit* target)
{
    if (!spellId)
    {
        return false;
    }

    if (IsSiegeShot(bot, aiObjectContext, spellId))
    {
        target = nullptr;  // the gate at the siege position, not the current target
    }
    else if (!IsValidUnit(target))
    {
        return false;
    }

    Vehicle* vehicle = bot->GetVehicle();
    if (!vehicle)
    {
        return false;
    }

    // do not allow if no spells
    VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(bot);
    if (!seat || !(seat->m_flags & VEHICLE_SEAT_FLAG_CAN_CAST))
    {
        return false;
    }

    Unit* vehicleBase = vehicle->GetBase();
    Unit* spellTarget = target;

    if (!spellTarget)
    {
        spellTarget = vehicleBase;
    }

    if (!IsValidUnit(spellTarget))
    {
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
    {
        return false;
    }

    // check BG siege position set in BG Tactics
    PositionInfo siegePos = GetAiObjectContext()->GetValue<PositionMap&>("position")->Get()["bg siege"];
    if (!target && siegePos.isSet())
    {
        if (ServerFacade::instance().GetDistance2d(vehicleBase, siegePos.x, siegePos.y) > 120.0f)
        {
            return false;
        }
    }

    // do not cast spell on self if spell is location based
    if (!(siegePos.isSet() || spellTarget != vehicleBase) && (spellInfo->Targets & TARGET_FLAG_DEST_LOCATION) != 0)
    {
        return false;
    }

    if (seat->CanControl())
    {
        // aiObjectContext->GetValue<LastMovement&>("last movement")->Get().Set(nullptr);
        // aiObjectContext->GetValue<time_t>("stay time")->Set(0);
    }

    // bot->clearUnitState(UNIT_STAT_CHASE);
    // bot->clearUnitState(UNIT_STAT_FOLLOW);

    // ObjectGuid oldSel = bot->GetSelectionGuid();
    // bot->SetSelectionGuid(target->GetGUID());

    // turn vehicle if target is not in front
    bool failWithDelay = false;
    if (spellTarget != vehicleBase && (seat->CanControl() || (seat->m_flags & VEHICLE_SEAT_FLAG_ALLOW_TURNING)))
    {
        if (!vehicleBase->HasInArc(CAST_ANGLE_IN_FRONT, spellTarget))
        {
            vehicleBase->SetFacingToObject(spellTarget);
            failWithDelay = true;
        }
    }

    if (siegePos.isSet() && (seat->CanControl() || (seat->m_flags & VEHICLE_SEAT_FLAG_ALLOW_TURNING)))
    {
        vehicleBase->SetFacingTo(vehicleBase->GetAngle(siegePos.x, siegePos.y));
    }

    if (failWithDelay)
    {
        SetNextCheckDelay(sPlayerbotAIConfig.ReactDelay);
        return false;
    }

    Spell* spell = new Spell(vehicleBase, spellInfo, TRIGGERED_NONE);

    SpellCastTargets targets;
    if ((spellTarget != vehicleBase || siegePos.isSet()) && (spellInfo->Targets & TARGET_FLAG_DEST_LOCATION))
    {
        WorldLocation dest;
        if (spellTarget != vehicleBase)
        {
            dest = WorldLocation(spellTarget->GetMapId(), spellTarget->GetPosition());
        }
        else if (siegePos.isSet())
        {
            dest = WorldLocation(bot->GetMapId(), siegePos.x + frand(-2.0f, 2.0f), siegePos.y + frand(-2.0f, 2.0f),
                                 siegePos.z, 0.0f);
        }
        else
        {
            return false;
        }

        targets.SetDst(dest);
        targets.SetSpeed(30.0f);
        float dist = vehicleBase->GetPosition().GetExactDist(dest);
        // very much an approximation of the real projectile arc
        float elev = dist >= 110.0f ? 1.0f : pow(((dist + 10.0f) / 120.0f), 2.0f);
        targets.SetElevation(elev);
    }

    if (spellInfo->Targets & TARGET_FLAG_SOURCE_LOCATION)
    {
        targets.SetSrc(vehicleBase->GetPositionX(), vehicleBase->GetPositionY(), vehicleBase->GetPositionZ());
    }

    if (target && !(spellInfo->Targets & TARGET_FLAG_DEST_LOCATION))
    {
        targets.SetUnitTarget(spellTarget);
    }

    spell->prepare(&targets);

    if (seat->CanControl() && vehicleBase->isMoving() && spell->GetCastTime())
    {
        vehicleBase->StopMoving();
        SetNextCheckDelay(sPlayerbotAIConfig.GlobalCoolDown);
        spell->cancel();
        // delete spell;
        return false;
    }

    // WaitForSpellCast(spell);

    // aiObjectContext->GetValue<LastSpellCast&>("last spell cast")->Get().Set(spellId, target->GetGUID(), time(0));
    // aiObjectContext->GetValue<botAI::PositionMap&>("position")->Get()["random"].Reset();

    if (HasStrategy("debug spell", BOT_STATE_NON_COMBAT))
    {
        std::ostringstream out;
        out << "Casting Vehicle Spell" << ChatHelper::FormatSpell(spellInfo);
        TellMasterNoFacing(out);
    }

    return true;
}

bool PlayerbotAI::IsInVehicle(bool canControl, bool canCast, bool canAttack, bool canTurn, bool fixed)
{
    Vehicle* vehicle = bot->GetVehicle();
    if (!vehicle)
    {
        return false;
    }

    // get vehicle
    Unit* vehicleBase = vehicle->GetBase();
    if (!vehicleBase || !vehicleBase->IsAlive())
    {
        return false;
    }

    if (!vehicle->GetVehicleInfo())
    {
        return false;
    }

    // get seat
    VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(bot);
    if (!seat)
    {
        return false;
    }

    if (!(canControl || canCast || canAttack || canTurn || fixed))
    {
        return true;
    }

    if (canControl)
    {
        return seat->CanControl() && !(vehicle->GetVehicleInfo()->m_flags & VEHICLE_FLAG_FIXED_POSITION);
    }

    if (canCast)
    {
        return (seat->m_flags & VEHICLE_SEAT_FLAG_CAN_CAST) != 0;
    }

    if (canAttack)
    {
        return (seat->m_flags & VEHICLE_SEAT_FLAG_CAN_ATTACK) != 0;
    }

    if (canTurn)
    {
        return (seat->m_flags & VEHICLE_SEAT_FLAG_ALLOW_TURNING) != 0;
    }

    if (fixed)
    {
        return (vehicle->GetVehicleInfo()->m_flags & VEHICLE_FLAG_FIXED_POSITION) != 0;
    }

    return false;
}

void PlayerbotAI::WaitForSpellCast(Spell* spell)
{
    if (!spell)
    {
        return;
    }

    SpellInfo const* spellInfo = spell->GetSpellInfo();
    uint32 castTime = spell->GetCastTime();

    if (spellInfo && spellInfo->IsChanneled())
    {
        int32 duration = spellInfo->GetDuration();
        bot->ApplySpellMod(spellInfo->Id, SPELLMOD_DURATION, duration);
        if (duration > 0)
        {
            castTime += duration;
        }
    }

    SetNextCheckDelay(castTime + sPlayerbotAIConfig.ReactDelay);
}

void PlayerbotAI::RemoveAura(std::string const name)
{
    uint32 spellid = aiObjectContext->GetValue<uint32>("spell id", name)->Get();
    if (spellid && bot->HasAura(spellid))
    {
        bot->RemoveAurasDueToSpell(spellid);
    }
}

void PlayerbotAI::RequestSpellInterrupt()
{
    Spell* currentSpell = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    if (currentSpell && currentSpell->getState() == SPELL_STATE_PREPARING)
    {
        spellInterruptRequested = true;
        return;
    }

    if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
    {
        spellInterruptRequested = true;
    }
}

/// The conditions of Spell::EffectInterruptCast (cmangos Unit::IsInterruptible).
static bool CastsInterruptibleSpell(Unit* target)
{
    for (CurrentSpellTypes const type : {CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL})
    {
        Spell const* current = target->GetCurrentSpell(type);
        if (!current || (current->getState() != SPELL_STATE_CASTING &&
                         (current->getState() != SPELL_STATE_PREPARING || current->GetCastTime() <= 0)))
        {
            continue;
        }

        SpellInfo const* info = current->m_spellInfo;
        bool const canInterrupt = type == CURRENT_GENERIC_SPELL
                                      ? info->InterruptFlags & SPELL_INTERRUPT_FLAG_INTERRUPT
                                      : info->ChannelInterruptFlags & CHANNEL_INTERRUPT_FLAG_INTERRUPT;
        if (canInterrupt && info->PreventionType == SPELL_PREVENTION_TYPE_SILENCE)
        {
            return true;
        }
    }

    return false;
}

// cmangos PlayerbotAI::IsInterruptableSpellCasting. A stun interrupts too: Hammer of Justice, Repentance, Bash.
// Here also the fear of Death Coil.
bool PlayerbotAI::IsInterruptableSpellCasting(Unit* target, std::string const spell)
{
    return IsInterruptableSpellCasting(target, aiObjectContext->GetValue<uint32>("spell id", spell)->Get());
}

bool PlayerbotAI::IsInterruptableSpellCasting(Unit* target, uint32 spellId)
{
    if (!spellId || !IsValidUnit(target) || !CastsInterruptibleSpell(target))
    {
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo || target->IsImmunedToSpell(spellInfo, bot))
    {
        return false;
    }

    for (uint8 i = EFFECT_0; i <= EFFECT_2; i++)
    {
        if (target->IsImmunedToSpellEffect(spellInfo, i, bot))
        {
            return false;
        }
    }

    for (uint8 i = EFFECT_0; i <= EFFECT_2; i++)
    {
        if (spellInfo->Effects[i].Effect == SPELL_EFFECT_INTERRUPT_CAST)
        {
            return true;
        }

        if (spellInfo->Effects[i].Effect == SPELL_EFFECT_APPLY_AURA &&
            (spellInfo->Effects[i].ApplyAuraName == SPELL_AURA_MOD_SILENCE ||
             spellInfo->Effects[i].ApplyAuraName == SPELL_AURA_MOD_STUN ||
             spellInfo->Effects[i].ApplyAuraName == SPELL_AURA_MOD_FEAR))
        {
            return true;
        }
    }

    return false;
}

bool PlayerbotAI::HasAuraToDispel(Unit* target, uint32 dispelType, int32 maxDuration)
{
    if (!IsValidUnit(target) || !target->IsAlive())
    {
        return false;
    }

    if (!IsValidPlayer(bot))
    {
        return false;
    }

    bool isFriend = bot->IsFriendlyTo(target);

    Unit::VisibleAuraMap const* visibleAuras = target->GetVisibleAuras();
    if (!visibleAuras)
    {
        return false;
    }

    for (Unit::VisibleAuraMap::const_iterator itr = visibleAuras->begin(); itr != visibleAuras->end(); ++itr)
    {
        if (!itr->second)
        {
            continue;
        }

        Aura* aura = itr->second->GetBase();
        if (!aura || aura->IsPassive() || aura->IsRemoved())
        {
            continue;
        }

        if (sPlayerbotAIConfig.DispelAuraDuration && aura->GetDuration() &&
            aura->GetDuration() < (int32)sPlayerbotAIConfig.DispelAuraDuration)
        {
            continue;
        }

        if (maxDuration && (aura->GetMaxDuration() <= 0 || aura->GetMaxDuration() > maxDuration))
        {
            continue;
        }

        SpellInfo const* spellInfo = aura->GetSpellInfo();
        if (!spellInfo)
        {
            continue;
        }

        // As in cmangos the effect on this target: the same spell can be good for one and bad for another.
        bool isPositiveSpell = itr->second->IsPositive();
        if (isPositiveSpell && isFriend)
        {
            continue;
        }

        if (!isPositiveSpell && !isFriend)
        {
            continue;
        }

        if (canDispel(spellInfo, dispelType))
        {
            return true;
        }
    }

    return false;
}

#ifndef WIN32
inline int strcmpi(char const* s1, char const* s2)
{
    for (; *s1 && *s2 && (toupper(*s1) == toupper(*s2)); ++s1, ++s2)
    {
    }
    return *s1 - *s2;
}
#endif

bool PlayerbotAI::canDispel(SpellInfo const* spellInfo, uint32 dispelType)
{
    if (spellInfo->Dispel != dispelType)
    {
        return false;
    }

    if (!spellInfo->SpellName[0])
    {
        return true;
    }

    for (std::string& wl : dispel_whitelist)
    {
        if (strcmpi((char const*)spellInfo->SpellName[0], wl.c_str()) == 0)
        {
            return false;
        }
    }

    return !spellInfo->SpellName[0] || (strcmpi((char const*)spellInfo->SpellName[0], "demon skin") &&
                                        strcmpi((char const*)spellInfo->SpellName[0], "mage armor") &&
                                        strcmpi((char const*)spellInfo->SpellName[0], "frost armor") &&
                                        strcmpi((char const*)spellInfo->SpellName[0], "wavering will") &&
                                        strcmpi((char const*)spellInfo->SpellName[0], "chilled") &&
                                        strcmpi((char const*)spellInfo->SpellName[0], "ice armor"));
}

bool IsRealPlayer(Player* player)
{
    // No PlayerbotAI attached means this is not a bot of any kind, including SelfBots. This is an actual person
    // controlling their character manually through the client.
    // "player" check needed, otherwise GET_PLAYERBOT_AI(nullptr) reads as a "real player".
    return player && !GET_PLAYERBOT_AI(player);
}

bool IsSelfBot(Player* player)
{
    // SelfBot: "player" has PlayerbotAI attached, and it has a master who is itself (player).
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(player);
    return botAI && botAI->GetMaster() == player;
}

// Same source as GetTeamId(true); TeamIdForRace() logs an error for non-playable races.
bool IsAlliance(uint8 race)
{
    if (!race || race > 32 || !(sRaceMgr->GetPlayableRaceMask() & (1u << (race - 1))))
    {
        return false;
    }

    return Player::TeamIdForRace(race) == TEAM_ALLIANCE;
}

Player* PlayerbotAI::FindNewMaster()
{
    // Ideally we want to have the leader as master.
    Group* group = bot->GetGroup();
    if (!group)
    {
        return nullptr;
    }

    // A master can take the things of a bot. So only its own player can lead the character of a player.
    if (sRandomPlayerbotMgr.IsFreeAlt(bot))
    {
        for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
        {
            Player* member = gref->GetSource();
            if (IsRealPlayer(member) && member->IsInWorld() &&
                member->GetSession()->GetAccountId() == bot->GetSession()->GetAccountId())
            {
                return member;
            }
        }

        return nullptr;
    }

    // While the leader is offline, another player can lead the bots. Not in a battleground: there they need nobody.
    Player* groupLeader = GetGroupLeader();
    if (groupLeader ? IsRealPlayer(groupLeader) || IsSelfBot(groupLeader) : bot->InBattleground())
    {
        return groupLeader;
    }

    // Find the real player in group
    for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
    {
        Player* member = gref->GetSource();
        if (!member || member == bot || !member->IsInWorld() || !member->IsInSameRaidWith(bot))
        {
            continue;
        }

        PlayerbotAI* memberBotAI = GET_PLAYERBOT_AI(member);
        if ((!memberBotAI || IsSelfBot(member)) && !bot->InBattleground())
        {
            return member;
        }

        if (bot->InBattleground() && bot->GetBattleground() &&
            bot->GetBattleground()->GetBgTypeID(true) == BATTLEGROUND_AV && !GET_PLAYERBOT_AI(member) &&
            member->InBattleground() && bot->GetMapId() == member->GetMapId())
        {
            // Skip if same BG but same subgroup or lower level
            if (!group->SameSubGroup(bot, member) || member->GetLevel() < bot->GetLevel())
            {
                continue;
            }

            // Follow real player only if higher honor points
            uint32 honorpts = member->GetHonorPoints();
            if (bot->GetHonorPoints() && honorpts < bot->GetHonorPoints())
            {
                continue;
            }

            return member;
        }
    }

    // As in cmangos, a random bot follows the bot that leads its group. Not in the groups of the dungeon finder and for
    // battlegrounds and arenas: those have their own rules.
    if (groupLeader && groupLeader != bot && group->IsLeader(groupLeader->GetGUID()) && !group->isLFGGroup() &&
        !bot->InBattleground() && !bot->InBattlegroundQueue() && sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return groupLeader;
    }

    return nullptr;
}

void PlayerbotAI::LoseMaster()
{
    _lostMaster = master ? master->GetGUID() : ObjectGuid::Empty;
    SetMaster(nullptr);
}

bool PlayerbotAI::ShouldFollowAgain(Player* player) const
{
    Group const* group = bot->GetGroup();
    if (!group || !group->IsMember(player->GetGUID()))
    {
        return false;
    }

    return !master || GET_PLAYERBOT_AI(master) ||
           (player->GetGUID() == _lostMaster && !group->IsLeader(master->GetGUID()));
}

void PlayerbotAI::SetMaster(Player* newMaster)
{
    master = newMaster;
    if (!newMaster || newMaster == bot || !IsRealPlayer(newMaster) || newMaster->GetGUID() == _orderGiver)
    {
        return;
    }

    ForgetOldOrders();
    _orderGiver = newMaster->GetGUID();
}

void PlayerbotAI::ForgetOldOrders()
{
    if (!_orderGiver || !sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return;
    }

    _orderGiver.Clear();
    // Reset does nothing for a value that is a reference.
    AiObjectContext* context = aiObjectContext;
    AI_VALUE(ItemOrders&, "item orders").clear();
    AI_VALUE(std::set<uint32>&, "always loot list").clear();
    AI_VALUE(std::set<uint32>&, "skip loot list").clear();
    AI_VALUE(std::set<uint32>&, "skip object list").clear();
    AI_VALUE(PetAutocast&, "pet autocast").clear();
    SET_AI_VALUE(bool, "pet dismissed", false);
    if (hasStoredSettings)
    {
        PlayerbotRepository::instance().DeleteLists(bot->GetGUID().GetCounter());
    }
}

// To tell the two kinds apart there is RandomPlayerbotMgr::IsAddclassBot.
bool PlayerbotAI::IsAltBot()
{
    return HasGameClientMaster() && !sRandomPlayerbotMgr.IsRandomBot(bot) && !IsSelfBot(bot);
}

bool PlayerbotAI::GivesThingsTo(Player* player)
{
    bool const isBot = player && GET_PLAYERBOT_AI(player) && !IsSelfBot(player);
    return !player || player == bot || isBot || player->GetSession()->GetSecurity() >= SEC_ADMINISTRATOR ||
           !sPlayerbotAIConfig.IsInRandomAccountList(bot->GetSession()->GetAccountId());
}

// True when the bot's master is driven by a player with a game client: a regular player (no bot AI) or a SelfBot
// player.
bool PlayerbotAI::HasGameClientMaster()
{
    return IsRealPlayer(master) || IsSelfBot(master);
}

bool PlayerbotAI::HasFollowStrategy()
{
    return HasStrategy("follow", BOT_STATE_NON_COMBAT) || HasStrategy("wander", BOT_STATE_NON_COMBAT);
}

// The player of this bot is farther away than the range or on another continent, and the bot can travel there: not for
// a battleground, a dungeon or a raid.
bool PlayerbotAI::IsFarFromPlayer(float range)
{
    if (!master || master == bot || !HasGameClientMaster() || !master->IsInWorld() ||
        master->GetMovementMgr().IsBeingTeleported() || !master->IsAlive() || !bot->IsAlive() || bot->GetVehicle() ||
        bot->GetMap()->Instanceable() || GetFollowTarget() != master)
    {
        return false;
    }

    MapEntry const* map = sMapStore.LookupEntry(master->GetMapId());
    return map && !map->Instanceable() && (master->GetMapId() != bot->GetMapId() || bot->GetExactDist(master) > range);
}

Player* PlayerbotAI::GetFollowTarget()
{
    ObjectGuid const guid = aiObjectContext->GetValue<ObjectGuid>("follow target")->Get();
    Group const* group = guid ? bot->GetGroup() : nullptr;
    Player* player = group && group->IsMember(guid) ? ObjectAccessor::FindPlayer(guid) : nullptr;
    return player && IsSafe(player) ? player : master;
}

Player* PlayerbotAI::GetGroupLeader()
{
    if (!bot->InBattleground())
    {
        if (Group* group = bot->GetGroup())
        {
            if (Player* player = ObjectAccessor::FindPlayer(group->GetLeaderGUID()))
            {
                return player;
            }
        }
    }

    return master;
}

uint32 PlayerbotAI::GetFixedNumber(ObjectGuid guid, BotTypeNumber type)
{
    // A hash, so that bots with successive GUIDs get different numbers.
    uint32 number = guid.GetCounter() ^ (uint32(type) * 0x9e3779b9);
    number ^= number >> 16;
    number *= 0x7feb352d;
    number ^= number >> 15;
    number *= 0x846ca68b;
    number ^= number >> 16;
    return number % 100;
}

// The numbers and the levels are those of cmangos: of 100 bots 20 stay alone, 55 only join, 20 lead a group and 5 a
// raid.
GrouperType PlayerbotAI::GetGrouperType()
{
    constexpr uint32 FIRST_RAIDER = 95;
    uint32 grouperNumber = GetFixedNumber(bot->GetGUID(), BotTypeNumber::GROUPER_TYPE_NUMBER);
    if (!sPlayerbotAIConfig.RandomBotRaidNearby)
    {
        grouperNumber = grouperNumber * FIRST_RAIDER / 100;
    }

    if (grouperNumber < 20 && !HasGameClientMaster())
    {
        return GrouperType::SOLO;
    }

    if (grouperNumber < 75)
    {
        return GrouperType::MEMBER;
    }

    if (grouperNumber < 80 || bot->GetLevel() < 3)
    {
        return GrouperType::LEADER_2;
    }

    if (grouperNumber < 85 || bot->GetLevel() < 5)
    {
        return GrouperType::LEADER_3;
    }

    if (grouperNumber < 90 || bot->GetLevel() < 7)
    {
        return GrouperType::LEADER_4;
    }

    if (grouperNumber < FIRST_RAIDER || bot->GetLevel() < 9)
    {
        return GrouperType::LEADER_5;
    }

    return grouperNumber < 98 ? GrouperType::RAIDER_10 : GrouperType::RAIDER_MAX;
}

GuilderType PlayerbotAI::GetGuilderType()
{
    uint32 grouperNumber = GetFixedNumber(bot->GetGUID(), BotTypeNumber::GUILDER_TYPE_NUMBER);

    if (grouperNumber < 20 && !HasGameClientMaster())
    {
        return GuilderType::SOLO;
    }

    if (grouperNumber < 30)
    {
        return GuilderType::TINY;
    }

    if (grouperNumber < 40)
    {
        return GuilderType::SMALL;
    }

    if (grouperNumber < 60)
    {
        return GuilderType::MEDIUM;
    }

    if (grouperNumber < 80)
    {
        return GuilderType::LARGE;
    }

    return GuilderType::VERY_LARGE;
}

uint32 PlayerbotAI::GetMaxPreferredGuildSize()
{
    constexpr uint32 LOWEST_RANK_PERCENT = 20;
    uint32 const size = uint32(GetGuilderType());
    Guild const* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    Guild::Member const* member = guild ? guild->GetMember(bot->GetGUID()) : nullptr;
    if (!member)
    {
        return size;
    }

    // The core does not tell the number of ranks. Each rank has at least one bit in its rights.
    uint32 ranks = 1;
    while (ranks < GUILD_RANKS_MAX_COUNT && guild->GetRankRights(ranks))
    {
        ++ranks;
    }

    return size * (100 - member->GetRankId() * LOWEST_RANK_PERCENT / ranks) / 100;
}

bool PlayerbotAI::HasPlayerNearby(WorldPosition* pos, float range)
{
    float sqRange = range * range;
    for (auto& player : sRandomPlayerbotMgr.GetPlayers())
    {
        if (!player->IsGameMaster() || player->isGMVisible())
        {
            if (!player->IsInWorld() || player->FindMap() != bot->FindMap())
            {
                continue;
            }

            if (pos->sqDistance(WorldPosition(player)) < sqRange)
            {
                return true;
            }

            WorldObject* viewObj = player->GetViewpoint();
            if (viewObj && viewObj != player)
            {
                if (pos->sqDistance(WorldPosition(viewObj)) < sqRange)
                {
                    return true;
                }
            }
        }
    }

    return false;
}

bool PlayerbotAI::HasPlayerNearby(float range)
{
    WorldPosition botPos(bot);
    return HasPlayerNearby(&botPos, range);
};

bool PlayerbotAI::AllowActivity(ActivityType activityType, bool checkNow)
{
    return _activity->IsAllowed(activityType, checkNow);
}

bool PlayerbotAI::IsActivityAllowedCached() const
{
    return _activity->IsActive();
}

bool PlayerbotAI::IsNeededByPlayer() const
{
    return _activity->IsNeededByPlayer();
}

void PlayerbotAI::WakeUp()
{
    _activity->WakeUp();
}

bool PlayerbotAI::HasRested() const
{
    return _activity->HasRested();
}

bool PlayerbotAI::IsOpposing(Player* player)
{
    return IsOpposing(player->getRace(), bot->getRace());
}

bool PlayerbotAI::IsOpposing(uint8 race1, uint8 race2)
{
    return (IsAlliance(race1) && !IsAlliance(race2)) || (!IsAlliance(race1) && IsAlliance(race2));
}

void PlayerbotAI::LeaveFormFor(SpellInfo const* spellInfo)
{
    bool const canLeave = bot->IsClass(CLASS_DRUID) || bot->IsClass(CLASS_PRIEST) || bot->IsClass(CLASS_SHAMAN);
    if (canLeave && bot->GetShapeshiftForm() != FORM_NONE &&
        spellInfo->CheckShapeshift(bot->GetShapeshiftForm()) != SPELL_CAST_OK)
    {
        bot->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
    }
}

void PlayerbotAI::RemoveShapeshift()
{
    RemoveAura("bear form");
    RemoveAura("dire bear form");
    RemoveAura("moonkin form");
    RemoveAura("travel form");
    RemoveAura("cat form");
    RemoveAura("flight form");
    bot->RemoveAura(33943);  // The latter added for now as RemoveAura("flight form") currently does not work.
    RemoveAura("swift flight form");
    RemoveAura("aquatic form");
    RemoveAura("ghost wolf");
    // RemoveAura("tree of life");
}

// Mirrors Blizzard’s GetAverageItemLevel rules :
// https://wowpedia.fandom.com/wiki/API_GetAverageItemLevel
uint32 PlayerbotAI::GetEquipGearScore(Player* player)
{
    constexpr uint8 TOTAL_SLOTS = 17;  // every slot except Body & Tabard
    uint32 sumLevel = 0;

    /* ---------- 0.  Detect “ignore off-hand” situations --------- */
    Item* main = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    Item* off = player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);

    bool ignoreOffhand = false;  // true → divisor = 16
    if (main)
    {
        bool twoHand = (main->GetTemplate()->InventoryType == INVTYPE_2HWEAPON);
        if (twoHand && !player->HasAura(SPELL_TITAN_GRIP))
        {
            ignoreOffhand = true;  // classic 2-hander
        }
    }
    else if (!off)  // both hands empty
    {
        ignoreOffhand = true;
    }

    /* ---------- 1.  Sum up item-levels -------------------------- */
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        if (slot == EQUIPMENT_SLOT_BODY || slot == EQUIPMENT_SLOT_TABARD)
        {
            continue;  // Blizzard never counts these
        }

        if (ignoreOffhand && slot == EQUIPMENT_SLOT_OFFHAND)
        {
            continue;  // skip off-hand in 2-H case
        }

        if (Item* it = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            sumLevel += it->GetTemplate()->ItemLevel;  // missing items add 0
        }
    }

    /* ---------- 2.  Divide by 17 or 16 -------------------------- */
    const uint8 divisor = ignoreOffhand ? TOTAL_SLOTS - 1 : TOTAL_SLOTS;  // 16 or 17
    return sumLevel / divisor;
}

// NOTE : function rewritten as flags "withBags" and "withBank" not used, and _fillGearScoreData sometimes attribute
// one-hand/2H Weapon in wrong slots
/*uint32 PlayerbotAI::GetEquipGearScore(Player* player)
{
    // This function aims to calculate the equipped gear score

    uint32 sum = 0;
    uint8 count = EQUIPMENT_SLOT_END - 2;  // ignore body and tabard slots
    uint8 mh_type = 0;

    for (uint8 i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
    {
        Item* item =player->GetItemByPos(INVENTORY_SLOT_BAG_0, i);
        if (item && i != EQUIPMENT_SLOT_BODY && i != EQUIPMENT_SLOT_TABARD)
        {
            ItemTemplate const* proto = item->GetTemplate();
            sum += proto->ItemLevel;

            // If character is not warfury and have 2 hand weapon equipped, main hand will be counted twice
            if (i == SLOT_MAIN_HAND)
                mh_type = item->GetTemplate()->InventoryType;
            if (!player->HasAura(SPELL_TITAN_GRIP) && mh_type == INVTYPE_2HWEAPON && i == SLOT_MAIN_HAND)
                sum += item->GetTemplate()->ItemLevel;
        }
    }

    uint32 gs = uint32(sum / count);
    return gs;
}*/

/*uint32 PlayerbotAI::GetEquipGearScore(Player* player, bool withBags, bool withBank)
{
    std::vector<uint32> gearScore(EQUIPMENT_SLOT_END);
    uint32 twoHandScore = 0;

    for (uint8 i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
    {
        if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            _fillGearScoreData(player, item, &gearScore, twoHandScore);
    }

    if (withBags)
    {
        // check inventory
        for (uint8 i = INVENTORY_SLOT_ITEM_START; i < INVENTORY_SLOT_ITEM_END; ++i)
        {
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
                _fillGearScoreData(player, item, &gearScore, twoHandScore);
        }

        // check bags
        for (uint8 i = INVENTORY_SLOT_BAG_START; i < INVENTORY_SLOT_BAG_END; ++i)
        {
            if (Bag* pBag = (Bag*)player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            {
                for (uint32 j = 0; j < pBag->GetBagSize(); ++j)
                {
                    if (Item* item2 = pBag->GetItemByPos(j))
                        _fillGearScoreData(player, item2, &gearScore, twoHandScore);
                }
            }
        }
    }

    if (withBank)
    {
        for (uint8 i = BANK_SLOT_ITEM_START; i < BANK_SLOT_ITEM_END; ++i)
        {
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
                _fillGearScoreData(player, item, &gearScore, twoHandScore);
        }

        for (uint8 i = BANK_SLOT_BAG_START; i < BANK_SLOT_BAG_END; ++i)
        {
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            {
                if (item->IsBag())
                {
                    Bag* bag = (Bag*)item;
                    for (uint8 j = 0; j < bag->GetBagSize(); ++j)
                    {
                        if (Item* item2 = bag->GetItemByPos(j))
                            _fillGearScoreData(player, item2, &gearScore, twoHandScore);
                    }
                }
            }
        }
    }

    uint8 count = EQUIPMENT_SLOT_END - 2;  // ignore body and tabard slots
    uint32 sum = 0;

    // check if 2h hand is higher level than main hand + off hand
    if (gearScore[EQUIPMENT_SLOT_MAINHAND] + gearScore[EQUIPMENT_SLOT_OFFHAND] < twoHandScore * 2)
    {
        gearScore[EQUIPMENT_SLOT_OFFHAND] = 0;  // off hand is ignored in calculations if 2h weapon has higher score
        --count;
        gearScore[EQUIPMENT_SLOT_MAINHAND] = twoHandScore;
    }

    for (uint8 i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
    {
        sum += gearScore[i];
    }

    if (count)
    {
        uint32 res = uint32(sum / count);
        return res;
    }

    return 0;
}*/
uint32 PlayerbotAI::GetMixedGearScore(Player* player, bool withBags, bool withBank, uint32 topN)
{
    std::vector<uint32> gearScore(EQUIPMENT_SLOT_END);
    uint32 twoHandScore = 0;

    for (uint8 i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
    {
        if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            _fillGearScoreData(player, item, &gearScore, twoHandScore, true);
        }
    }

    if (withBags)
    {
        // check inventory
        for (uint8 i = INVENTORY_SLOT_ITEM_START; i < INVENTORY_SLOT_ITEM_END; ++i)
        {
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            {
                _fillGearScoreData(player, item, &gearScore, twoHandScore, true);
            }
        }

        // check bags
        for (uint8 i = INVENTORY_SLOT_BAG_START; i < INVENTORY_SLOT_BAG_END; ++i)
        {
            if (Bag* pBag = (Bag*)player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            {
                for (uint32 j = 0; j < pBag->GetBagSize(); ++j)
                {
                    if (Item* item2 = pBag->GetItemByPos(j))
                    {
                        _fillGearScoreData(player, item2, &gearScore, twoHandScore, true);
                    }
                }
            }
        }
    }

    if (withBank)
    {
        for (uint8 i = BANK_SLOT_ITEM_START; i < BANK_SLOT_ITEM_END; ++i)
        {
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            {
                _fillGearScoreData(player, item, &gearScore, twoHandScore, true);
            }
        }

        for (uint8 i = BANK_SLOT_BAG_START; i < BANK_SLOT_BAG_END; ++i)
        {
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
            {
                if (item->IsBag())
                {
                    Bag* bag = (Bag*)item;
                    for (uint8 j = 0; j < bag->GetBagSize(); ++j)
                    {
                        if (Item* item2 = bag->GetItemByPos(j))
                        {
                            _fillGearScoreData(player, item2, &gearScore, twoHandScore, true);
                        }
                    }
                }
            }
        }
    }
    if (!topN)
    {
        uint8 count = EQUIPMENT_SLOT_END - 2;  // ignore body and tabard slots
        uint32 sum = 0;

        // check if 2h hand is higher level than main hand + off hand
        if (gearScore[EQUIPMENT_SLOT_MAINHAND] + gearScore[EQUIPMENT_SLOT_OFFHAND] < twoHandScore * 2)
        {
            gearScore[EQUIPMENT_SLOT_OFFHAND] = 0;  // off hand is ignored in calculations if 2h weapon has higher score
            --count;
            gearScore[EQUIPMENT_SLOT_MAINHAND] = twoHandScore;
        }

        for (uint8 i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
        {
            sum += gearScore[i];
        }

        if (count)
        {
            uint32 res = uint32(sum / count);
            return res;
        }

        return 0;
    }
    // topN != 0
    if (gearScore[EQUIPMENT_SLOT_MAINHAND] + gearScore[EQUIPMENT_SLOT_OFFHAND] < twoHandScore * 2)
    {
        gearScore[EQUIPMENT_SLOT_OFFHAND] = twoHandScore;
        gearScore[EQUIPMENT_SLOT_MAINHAND] = twoHandScore;
    }
    std::vector<uint32> topGearScore;
    for (uint8 i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
    {
        topGearScore.push_back(gearScore[i]);
    }
    std::sort(topGearScore.begin(), topGearScore.end(), [&](const uint32 lhs, const uint32 rhs) { return lhs > rhs; });
    uint32 sum = 0;
    for (uint32 i = 0; i < std::min((uint32)topGearScore.size(), topN); i++)
    {
        sum += topGearScore[i];
    }
    return sum / topN;
}

void PlayerbotAI::_fillGearScoreData(Player* player, Item* item, std::vector<uint32>* gearScore, uint32& twoHandScore,
                                     bool mixed)
{
    if (!item)
    {
        return;
    }

    ItemTemplate const* proto = item->GetTemplate();
    if (player->CanUseItem(proto) != EQUIP_ERR_OK)
    {
        return;
    }

    uint8 type = proto->InventoryType;
    uint32 level = mixed ? proto->ItemLevel * PlayerbotAI::GetItemScoreMultiplier(ItemQualities(proto->Quality))
                         : proto->ItemLevel;

    switch (type)
    {
        case INVTYPE_2HWEAPON:
            twoHandScore = std::max(twoHandScore, level);
            break;
        case INVTYPE_WEAPON:
        case INVTYPE_WEAPONMAINHAND:
            (*gearScore)[SLOT_MAIN_HAND] = std::max((*gearScore)[SLOT_MAIN_HAND], level);
            break;
        case INVTYPE_SHIELD:
        case INVTYPE_HOLDABLE:
        case INVTYPE_WEAPONOFFHAND:
            (*gearScore)[EQUIPMENT_SLOT_OFFHAND] = std::max((*gearScore)[EQUIPMENT_SLOT_OFFHAND], level);
            break;
        case INVTYPE_THROWN:
        case INVTYPE_RANGEDRIGHT:
        case INVTYPE_RANGED:
        case INVTYPE_QUIVER:
        case INVTYPE_RELIC:
            (*gearScore)[EQUIPMENT_SLOT_RANGED] = std::max((*gearScore)[EQUIPMENT_SLOT_RANGED], level);
            break;
        case INVTYPE_HEAD:
            (*gearScore)[EQUIPMENT_SLOT_HEAD] = std::max((*gearScore)[EQUIPMENT_SLOT_HEAD], level);
            break;
        case INVTYPE_NECK:
            (*gearScore)[EQUIPMENT_SLOT_NECK] = std::max((*gearScore)[EQUIPMENT_SLOT_NECK], level);
            break;
        case INVTYPE_SHOULDERS:
            (*gearScore)[EQUIPMENT_SLOT_SHOULDERS] = std::max((*gearScore)[EQUIPMENT_SLOT_SHOULDERS], level);
            break;
        case INVTYPE_BODY:  // Shouldn't be considered when calculating average ilevel
            (*gearScore)[EQUIPMENT_SLOT_BODY] = std::max((*gearScore)[EQUIPMENT_SLOT_BODY], level);
            break;
        case INVTYPE_CHEST:
        case INVTYPE_ROBE:
            (*gearScore)[EQUIPMENT_SLOT_CHEST] = std::max((*gearScore)[EQUIPMENT_SLOT_CHEST], level);
            break;
        case INVTYPE_WAIST:
            (*gearScore)[EQUIPMENT_SLOT_WAIST] = std::max((*gearScore)[EQUIPMENT_SLOT_WAIST], level);
            break;
        case INVTYPE_LEGS:
            (*gearScore)[EQUIPMENT_SLOT_LEGS] = std::max((*gearScore)[EQUIPMENT_SLOT_LEGS], level);
            break;
        case INVTYPE_FEET:
            (*gearScore)[EQUIPMENT_SLOT_FEET] = std::max((*gearScore)[EQUIPMENT_SLOT_FEET], level);
            break;
        case INVTYPE_WRISTS:
            (*gearScore)[EQUIPMENT_SLOT_WRISTS] = std::max((*gearScore)[EQUIPMENT_SLOT_WRISTS], level);
            break;
        case INVTYPE_HANDS:
            (*gearScore)[EQUIPMENT_SLOT_HANDS] = std::max((*gearScore)[EQUIPMENT_SLOT_HANDS], level);
            break;
        // equipped gear score check uses both rings and trinkets for calculation, assume that for bags/banks it is the
        // same with keeping second highest score at second slot
        case INVTYPE_FINGER:
        {
            if ((*gearScore)[EQUIPMENT_SLOT_FINGER1] < level)
            {
                (*gearScore)[EQUIPMENT_SLOT_FINGER2] = (*gearScore)[EQUIPMENT_SLOT_FINGER1];
                (*gearScore)[EQUIPMENT_SLOT_FINGER1] = level;
            }
            else if ((*gearScore)[EQUIPMENT_SLOT_FINGER2] < level)
            {
                (*gearScore)[EQUIPMENT_SLOT_FINGER2] = level;
            }
            break;
        }
        case INVTYPE_TRINKET:
            if ((*gearScore)[EQUIPMENT_SLOT_TRINKET1] < level)
            {
                (*gearScore)[EQUIPMENT_SLOT_TRINKET2] = (*gearScore)[EQUIPMENT_SLOT_TRINKET1];
                (*gearScore)[EQUIPMENT_SLOT_TRINKET1] = level;
            }
            else if ((*gearScore)[EQUIPMENT_SLOT_TRINKET2] < level)
            {
                (*gearScore)[EQUIPMENT_SLOT_TRINKET2] = level;
            }
            break;
        case INVTYPE_CLOAK:
            (*gearScore)[EQUIPMENT_SLOT_BACK] = std::max((*gearScore)[EQUIPMENT_SLOT_BACK], level);
            break;
        default:
            break;
    }
}

std::string const PlayerbotAI::HandleRemoteCommand(std::string const command)
{
    if (command == "state")
    {
        switch (currentState)
        {
            case BOT_STATE_COMBAT:
                return "combat";
            case BOT_STATE_DEAD:
                return "dead";
            case BOT_STATE_NON_COMBAT:
                return "non-combat";
            default:
                return "unknown";
        }
    }
    else if (command == "position")
    {
        std::ostringstream out;
        out << bot->GetPositionX() << " " << bot->GetPositionY() << " " << bot->GetPositionZ() << " " << bot->GetMapId()
            << " " << bot->GetOrientation();

        if (AreaTableEntry const* zoneEntry = sAreaTableStore.LookupEntry(bot->GetZoneId()))
        {
            out << " |" << zoneEntry->area_name[0] << "|";
        }

        return out.str();
    }
    else if (command == "tpos")
    {
        Unit* target = *GetAiObjectContext()->GetValue<Unit*>("current target");
        if (!target)
        {
            return "";
        }

        std::ostringstream out;
        out << target->GetPositionX() << " " << target->GetPositionY() << " " << target->GetPositionZ() << " "
            << target->GetMapId() << " " << target->GetOrientation();
        return out.str();
    }
    else if (command == "movement")
    {
        LastMovement& data = *GetAiObjectContext()->GetValue<LastMovement&>("last movement");
        std::ostringstream out;
        out << data.lastMoveShort.GetPositionX() << " " << data.lastMoveShort.GetPositionY() << " "
            << data.lastMoveShort.GetPositionZ() << " " << data.lastMoveShort.GetMapId() << " "
            << data.lastMoveShort.GetOrientation();
        return out.str();
    }
    else if (command == "target")
    {
        Unit* target = *GetAiObjectContext()->GetValue<Unit*>("current target");
        if (!target)
        {
            return "";
        }

        return target->GetName();
    }
    else if (command == "hp")
    {
        uint32 pct = static_cast<uint32>(bot->GetHealthPct());
        std::ostringstream out;
        out << pct << "%";

        Unit* target = *GetAiObjectContext()->GetValue<Unit*>("current target");
        if (!target)
        {
            return out.str();
        }

        pct = static_cast<uint32>(target->GetHealthPct());
        out << " / " << pct << "%";
        return out.str();
    }
    else if (command == "strategy")
    {
        return currentEngine->ListStrategies();
    }
    else if (command == "action")
    {
        // Without the log of the engine it only knows what succeeded.
        std::string const last = currentEngine->GetLastAction();
        return last.empty() ? currentEngine->GetLastSuccess() : last;
    }
    else if (command == "values")
    {
        return GetAiObjectContext()->FormatValues();
    }
    else if (command == "budget")
    {
        std::ostringstream out;

        AiObjectContext* context = GetAiObjectContext();

        out << "Current money: " << ChatHelper::formatMoney(bot->GetMoney()) << " free to use:"
            << ChatHelper::formatMoney(AI_VALUE2(uint32, "free money for", (uint32)NeedMoneyFor::anything)) << "\n";
        out << "Purpose | Available / Needed \n";

        for (uint32 i = 1; i < (uint32)NeedMoneyFor::anything; i++)
        {
            NeedMoneyFor needMoneyFor = NeedMoneyFor(i);

            switch (needMoneyFor)
            {
                case NeedMoneyFor::none:
                    out << "nothing";
                    break;
                case NeedMoneyFor::repair:
                    out << "repair";
                    break;
                case NeedMoneyFor::ammo:
                    out << "ammo";
                    break;
                case NeedMoneyFor::spells:
                    out << "spells";
                    break;
                case NeedMoneyFor::travel:
                    out << "travel";
                    break;
                case NeedMoneyFor::consumables:
                    out << "consumables";
                    break;
                case NeedMoneyFor::gear:
                    out << "gear";
                    break;
                case NeedMoneyFor::guild:
                    out << "guild";
                    break;
                case NeedMoneyFor::skilltraining:
                    out << "profession training";
                    break;
                case NeedMoneyFor::tradeskill:
                    out << "professions";
                    break;
                case NeedMoneyFor::ah:
                    out << "auction house";
                    break;
                case NeedMoneyFor::mount:
                    out << "riding and a mount";
                    break;
                default:
                    break;
            }

            out << " | " << ChatHelper::formatMoney(AI_VALUE2(uint32, "free money for", i)) << " / "
                << ChatHelper::formatMoney(AI_VALUE2(uint32, "money needed for", i)) << "\n";
        }

        return out.str();
    }

    std::ostringstream out;
    out << "invalid command: " << command;
    return out.str();
}

bool PlayerbotAI::HasSkill(SkillType skill)
{
    return bot->HasSkill(skill) && bot->GetSkillValue(skill) > 0;
}

// Kick reaches less far than Counterspell.
bool PlayerbotAI::IsInSpellReach(std::string const& spell, Unit* target)
{
    uint32 const spellId = aiObjectContext->GetValue<uint32>("spell id", spell)->Get();
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo || !spellInfo->RangeEntry)
    {
        return bot->IsWithinCombatRange(target, GetRange("spell"));
    }

    if (spellInfo->RangeEntry->Flags & SPELL_RANGE_MELEE)
    {
        return bot->IsWithinMeleeRange(target);
    }

    // A spell around the bot, such as Shockwave, has no range of its own.
    constexpr float AREA_REACH = 8.0f;
    return bot->IsWithinCombatRange(target, std::max(spellInfo->GetMaxRange(false, bot), AREA_REACH));
}

float PlayerbotAI::GetRange(std::string type)
{
    if (type == "follow" && bot->GetGroup() && bot->GetGroup()->isRaidGroup())
    {
        type = "followraid";
    }

    float val = 0;
    if (aiObjectContext)
    {
        val = aiObjectContext->GetValue<float>("range", type)->Get();
    }

    if (abs(val) >= 0.1f)
    {
        return val;
    }

    if (type == "spell")
    {
        return sPlayerbotAIConfig.SpellDistance;
    }

    if (type == "shoot")
    {
        return sPlayerbotAIConfig.ShootDistance;
    }

    if (type == "flee")
    {
        return sPlayerbotAIConfig.FleeDistance;
    }

    if (type == "heal")
    {
        return sPlayerbotAIConfig.HealDistance;
    }

    if (type == "melee")
    {
        return sPlayerbotAIConfig.MeleeDistance;
    }

    if (type == "wandermin")
    {
        return sPlayerbotAIConfig.WanderMinDistance;
    }

    if (type == "wandermax")
    {
        return sPlayerbotAIConfig.WanderMaxDistance;
    }

    if (type == "follow")
    {
        return sPlayerbotAIConfig.FollowDistance;
    }

    if (type == "followraid")
    {
        return sPlayerbotAIConfig.RaidFollowDistance;
    }

    if (type == "guard")
    {
        return sPlayerbotAIConfig.SightDistance;
    }

    if (type == "loot")
    {
        return sPlayerbotAIConfig.LootDistance;
    }

    return 0;
}

void PlayerbotAI::Ping(float x, float y)
{
    WorldPacket data(MSG_MINIMAP_PING, (8 + 4 + 4));
    data << bot->GetGUID();
    data << x;
    data << y;

    if (bot->GetGroup())
    {
        bot->GetGroup()->BroadcastPacket(&data, true, -1, bot->GetGUID());
    }
    else
    {
        bot->GetSession()->SendPacket(&data);
    }
}

// Helper function to iterate through items in the inventory and bags
void PlayerbotAI::ForEachItemInInventory(std::function<bool(Item* item, ItemTemplate const* proto)> visit) const
{
    // List out items in the main backpack
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
    {
        if (Item* const pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ItemTemplate const* pItemProto = pItem->GetTemplate();
            if (pItemProto && bot->CanUseItem(pItemProto) == EQUIP_ERR_OK && visit(pItem, pItemProto))
            {
                return;
            }
        }
    }

    // List out items in other removable backpacks
    for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
    {
        if (Bag const* const pBag = (Bag*)bot->GetItemByPos(INVENTORY_SLOT_BAG_0, bag))
        {
            for (uint8 slot = 0; slot < pBag->GetBagSize(); ++slot)
            {
                if (Item* const pItem = bot->GetItemByPos(bag, slot))
                {
                    ItemTemplate const* pItemProto = pItem->GetTemplate();
                    if (pItemProto && bot->CanUseItem(pItemProto) == EQUIP_ERR_OK && visit(pItem, pItemProto))
                    {
                        return;
                    }
                }
            }
        }
    }
}

Item* PlayerbotAI::FindItemInInventory(std::function<bool(ItemTemplate const*)> checkItem) const
{
    Item* found = nullptr;
    ForEachItemInInventory(
        [&](Item* item, ItemTemplate const* proto) -> bool
        {
            if (!checkItem(proto))
            {
                return false;
            }
            found = item;
            return true;
        });
    return found;
}

// Find Poison
Item* PlayerbotAI::FindPoison() const
{
    return FindItemInInventory([](ItemTemplate const* pItemProto) -> bool
                               { return pItemProto->Class == ITEM_CLASS_CONSUMABLE && pItemProto->SubClass == 6; });
}

bool PlayerbotAI::HasUsableAmmo() const
{
    Item const* weapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED);
    if (!weapon)
    {
        return false;
    }

    uint32 neededAmmo;
    switch (weapon->GetTemplate()->SubClass)
    {
        case ITEM_SUBCLASS_WEAPON_BOW:
        case ITEM_SUBCLASS_WEAPON_CROSSBOW:
            neededAmmo = ITEM_SUBCLASS_ARROW;
            break;
        case ITEM_SUBCLASS_WEAPON_GUN:
            neededAmmo = ITEM_SUBCLASS_BULLET;
            break;
        default:
            return true;  // thrown weapons and wands use no ammo
    }

    constexpr uint32 SPELL_REQUIRES_NO_AMMO = 46699;
    if (bot->HasAura(SPELL_REQUIRES_NO_AMMO))
    {
        return true;
    }

    uint32 const ammoId = bot->GetUInt32Value(PLAYER_AMMO_ID);
    ItemTemplate const* ammo = ammoId ? sObjectMgr->GetItemTemplate(ammoId) : nullptr;
    return ammo && ammo->Class == ITEM_CLASS_PROJECTILE && ammo->SubClass == neededAmmo && bot->HasItemCount(ammoId, 1);
}

// Find Consumable
Item* PlayerbotAI::FindConsumable(uint32 itemId) const
{
    return FindItemInInventory(
        [itemId](ItemTemplate const* pItemProto) -> bool
        {
            return (pItemProto->Class == ITEM_CLASS_CONSUMABLE || pItemProto->Class == ITEM_CLASS_TRADE_GOODS) &&
                   pItemProto->ItemId == itemId;
        });
}

Item* PlayerbotAI::FindHighestRankPoison(bool deadly) const
{
    static std::vector<uint32> const deadlyPoisonIds = {DEADLY_POISON_IX,  DEADLY_POISON_VIII, DEADLY_POISON_VII,
                                                        DEADLY_POISON_VI,  DEADLY_POISON_V,    DEADLY_POISON_IV,
                                                        DEADLY_POISON_III, DEADLY_POISON_II,   DEADLY_POISON};
    static std::vector<uint32> const instantPoisonIds = {INSTANT_POISON_IX,  INSTANT_POISON_VIII, INSTANT_POISON_VII,
                                                         INSTANT_POISON_VI,  INSTANT_POISON_V,    INSTANT_POISON_IV,
                                                         INSTANT_POISON_III, INSTANT_POISON_II,   INSTANT_POISON};

    std::vector<uint32> const& ids = deadly ? deadlyPoisonIds : instantPoisonIds;
    Item* best = nullptr;
    std::size_t bestRank = ids.size();

    ForEachItemInInventory(
        [&](Item* item, ItemTemplate const* proto) -> bool
        {
            for (std::size_t rank = 0; rank < ids.size(); ++rank)
            {
                if (proto->ItemId == ids[rank] && rank < bestRank)
                {
                    best = item;
                    bestRank = rank;
                    break;
                }
            }
            return false;
        });

    return best;
}

Item* PlayerbotAI::FindOpenableItem() const
{
    return FindItemInInventory(
        [this](ItemTemplate const* itemTemplate) -> bool
        {
            return itemTemplate->HasFlag(ITEM_FLAG_HAS_LOOT) &&
                   (itemTemplate->LockID == 0 || !this->bot->GetItemByEntry(itemTemplate->ItemId)->IsLocked());
        });
}

namespace
{
/// Items like clams loot via an on-use SPELL_EFFECT_CREATE_RANDOM_ITEM spell, not ITEM_FLAG_HAS_LOOT.
bool IsCreateRandomItemSpell(uint32 spellId)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo || spellInfo->Effects[0].Effect != SPELL_EFFECT_CREATE_RANDOM_ITEM)
    {
        return false;
    }

    return spellInfo->TargetCreatureType == 0 && spellInfo->RequiresSpellFocus == 0 &&
           spellInfo->CasterAuraState == 0 && spellInfo->TargetAuraState == 0 && spellInfo->MaxLevel == 0 &&
           spellInfo->BaseLevel == 0;
}
}

Item* PlayerbotAI::FindOpenJunkItem() const
{
    return FindItemInInventory(
        [](ItemTemplate const* itemTemplate) -> bool
        {
            // Misc/Junk is accepted for custom content; stock data only matches clams.
            bool const openJunkClass =
                (itemTemplate->Class == ITEM_CLASS_TRADE_GOODS &&
                 itemTemplate->SubClass == ITEM_SUBCLASS_TRADE_GOODS_OTHER) ||
                (itemTemplate->Class == ITEM_CLASS_MISC && itemTemplate->SubClass == ITEM_SUBCLASS_JUNK);
            // UseItemAuto would accept a StartQuest item's quest instead of casting its loot spell.
            if (!openJunkClass || !itemTemplate->HasFlag(ITEM_FLAG_PLAYERCAST) || itemTemplate->StartQuest != 0)
            {
                return false;
            }

            return itemTemplate->Spells[0].SpellId != 0 &&
                   itemTemplate->Spells[0].SpellTrigger == ITEM_SPELLTRIGGER_ON_USE &&
                   IsCreateRandomItemSpell(itemTemplate->Spells[0].SpellId);
        });
}

Item* PlayerbotAI::FindLockedItem() const
{
    return FindItemInInventory(
        [this](ItemTemplate const* itemTemplate) -> bool
        {
            if (!this->bot->HasSkill(SKILL_LOCKPICKING))  // Ensure bot has Lockpicking skill
            {
                return false;
            }

            if (itemTemplate->LockID == 0)  // Ensure the item is actually locked
            {
                return false;
            }

            Item* item = this->bot->GetItemByEntry(itemTemplate->ItemId);
            if (!item || !item->IsLocked())  // Ensure item instance is locked
            {
                return false;
            }

            // Check if bot has enough Lockpicking skill
            LockEntry const* lockInfo = sLockStore.LookupEntry(itemTemplate->LockID);
            if (!lockInfo)
            {
                return false;
            }

            for (uint8 j = 0; j < 8; ++j)
            {
                if (lockInfo->Type[j] == LOCK_KEY_SKILL)
                {
                    uint32 skillId = SkillByLockType(LockType(lockInfo->Index[j]));
                    if (skillId == SKILL_LOCKPICKING)
                    {
                        uint32 requiredSkill = lockInfo->Skill[j];
                        uint32 botSkill = this->bot->GetSkillValue(SKILL_LOCKPICKING);
                        return botSkill >= requiredSkill;
                    }
                }
            }

            return false;
        });
}

Item* PlayerbotAI::FindStoneFor(Item* weapon) const
{
    if (!weapon)
    {
        return nullptr;
    }

    ItemTemplate const* item_template = weapon->GetTemplate();
    if (!item_template)
    {
        return nullptr;
    }

    // Weapons only: a shield's SHIELD (6) collides with POLEARM (6).
    if (item_template->Class != ITEM_CLASS_WEAPON)
    {
        return nullptr;
    }

    // The use spell's weapon mask decides fit; list is best-first.
    static const std::vector<uint32_t> uPrioritizedStoneIds = {
        ADAMANTITE_SHARPENING_STONE, ADAMANTITE_WEIGHTSTONE, FEL_SHARPENING_STONE, FEL_WEIGHTSTONE,
        ELEMENTAL_SHARPENING_STONE,  DENSE_SHARPENING_STONE, DENSE_WEIGHTSTONE,    SOLID_SHARPENING_STONE,
        SOLID_WEIGHTSTONE,           HEAVY_SHARPENING_STONE, HEAVY_WEIGHTSTONE,    COARSE_SHARPENING_STONE,
        COARSE_WEIGHTSTONE,          ROUGH_SHARPENING_STONE, ROUGH_WEIGHTSTONE};

    uint32 const subclassBit = 1u << item_template->SubClass;
    for (uint32_t stoneId : uPrioritizedStoneIds)
    {
        Item* stone = FindConsumable(stoneId);
        if (!stone)
        {
            continue;
        }

        ItemTemplate const* stoneProto = stone->GetTemplate();
        bool fits = false;
        for (uint8 i = 0; i < MAX_ITEM_PROTO_SPELLS && !fits; ++i)
        {
            uint32 const spellId = stoneProto->Spells[i].SpellId;
            if (!spellId)
            {
                continue;
            }

            SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
            if (!spellInfo)
            {
                continue;
            }

            if (spellInfo->EquippedItemClass != -1 && spellInfo->EquippedItemClass != ITEM_CLASS_WEAPON)
            {
                continue;
            }

            fits = spellInfo->EquippedItemSubClassMask == 0 || (spellInfo->EquippedItemSubClassMask & subclassBit) != 0;
        }

        if (fits)
        {
            return stone;
        }
    }

    return nullptr;
}

Item* PlayerbotAI::FindOilFor(Item* weapon) const
{
    if (!weapon)
    {
        return nullptr;
    }

    ItemTemplate const* item_template = weapon->GetTemplate();
    if (!item_template)
    {
        return nullptr;
    }

    if (item_template->Class != ITEM_CLASS_WEAPON || item_template->SubClass == ITEM_SUBCLASS_WEAPON_FISHING_POLE)
    {
        return nullptr;
    }

    static const std::vector<uint32_t> uPrioritizedWizardOilIds = {
        BRILLIANT_WIZARD_OIL, SUPERIOR_WIZARD_OIL, WIZARD_OIL,      LESSER_WIZARD_OIL, MINOR_WIZARD_OIL,
        BRILLIANT_MANA_OIL,   SUPERIOR_MANA_OIL,   LESSER_MANA_OIL, MINOR_MANA_OIL};

    static const std::vector<uint32_t> uPrioritizedManaOilIds = {
        BRILLIANT_MANA_OIL,  SUPERIOR_MANA_OIL, LESSER_MANA_OIL,   MINOR_MANA_OIL,  BRILLIANT_WIZARD_OIL,
        SUPERIOR_WIZARD_OIL, WIZARD_OIL,        LESSER_WIZARD_OIL, MINOR_WIZARD_OIL};

    Item* oil = nullptr;
    int botClass = bot->getClass();
    int specTab = AiFactory::GetPlayerSpecTab(bot);

    std::vector<uint32_t> const* prioritizedOils = nullptr;
    switch (botClass)
    {
        case CLASS_PRIEST:
            prioritizedOils = (specTab == 2) ? &uPrioritizedWizardOilIds : &uPrioritizedManaOilIds;
            break;
        case CLASS_MAGE:
            prioritizedOils = &uPrioritizedWizardOilIds;
            break;
        case CLASS_DRUID:
            if (specTab == 0)  // Balance
            {
                prioritizedOils = &uPrioritizedWizardOilIds;
            }
            else if (specTab == 1)  // Feral
            {
                prioritizedOils = nullptr;
            }
            else  // Restoration (specTab == 2) or any other/unspecified spec
            {
                prioritizedOils = &uPrioritizedManaOilIds;
            }
            break;
        case CLASS_HUNTER:
            prioritizedOils = &uPrioritizedManaOilIds;
            break;
        case CLASS_PALADIN:
            if (specTab == 1)  // Protection
            {
                prioritizedOils = &uPrioritizedWizardOilIds;
            }
            else if (specTab == 2)  // Retribution
            {
                prioritizedOils = nullptr;
            }
            else  // Holy (specTab == 0) or any other/unspecified spec
            {
                prioritizedOils = &uPrioritizedManaOilIds;
            }
            break;
        default:
            prioritizedOils = &uPrioritizedManaOilIds;
            break;
    }

    if (prioritizedOils)
    {
        for (auto const& id : *prioritizedOils)
        {
            oil = FindConsumable(id);
            if (oil)
            {
                return oil;
            }
        }
    }

    return oil;
}

std::vector<Item*> PlayerbotAI::GetInventoryAndEquippedItems()
{
    std::vector<Item*> items;

    for (int i = INVENTORY_SLOT_BAG_START; i < INVENTORY_SLOT_BAG_END; ++i)
    {
        if (Bag* pBag = (Bag*)bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            for (uint32 j = 0; j < pBag->GetBagSize(); ++j)
            {
                if (Item* pItem = pBag->GetItemByPos(j))
                {
                    items.push_back(pItem);
                }
            }
        }
    }

    for (int i = INVENTORY_SLOT_ITEM_START; i < INVENTORY_SLOT_ITEM_END; ++i)
    {
        if (Item* pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            items.push_back(pItem);
        }
    }

    for (int i = KEYRING_SLOT_START; i < KEYRING_SLOT_END; ++i)
    {
        if (Item* pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            items.push_back(pItem);
        }
    }

    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; slot++)
    {
        if (Item* pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            items.push_back(pItem);
        }
    }

    return items;
}

std::vector<Item*> PlayerbotAI::GetInventoryItems()
{
    std::vector<Item*> items;

    for (int i = INVENTORY_SLOT_BAG_START; i < INVENTORY_SLOT_BAG_END; ++i)
    {
        if (Bag* pBag = (Bag*)bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            for (uint32 j = 0; j < pBag->GetBagSize(); ++j)
            {
                if (Item* pItem = pBag->GetItemByPos(j))
                {
                    items.push_back(pItem);
                }
            }
        }
    }

    for (int i = INVENTORY_SLOT_ITEM_START; i < INVENTORY_SLOT_ITEM_END; ++i)
    {
        if (Item* pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            items.push_back(pItem);
        }
    }

    for (int i = KEYRING_SLOT_START; i < KEYRING_SLOT_END; ++i)
    {
        if (Item* pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            items.push_back(pItem);
        }
    }

    return items;
}

uint32 PlayerbotAI::GetInventoryItemsCountWithId(uint32 itemId)
{
    uint32 count = 0;

    for (int i = INVENTORY_SLOT_BAG_START; i < INVENTORY_SLOT_BAG_END; ++i)
    {
        if (Bag* pBag = (Bag*)bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            for (uint32 j = 0; j < pBag->GetBagSize(); ++j)
            {
                if (Item* pItem = pBag->GetItemByPos(j))
                {
                    if (pItem->GetTemplate()->ItemId == itemId)
                    {
                        count += pItem->GetCount();
                    }
                }
            }
        }
    }

    for (int i = INVENTORY_SLOT_ITEM_START; i < INVENTORY_SLOT_ITEM_END; ++i)
    {
        if (Item* pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            if (pItem->GetTemplate()->ItemId == itemId)
            {
                count += pItem->GetCount();
            }
        }
    }

    for (int i = KEYRING_SLOT_START; i < KEYRING_SLOT_END; ++i)
    {
        if (Item* pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            if (pItem->GetTemplate()->ItemId == itemId)
            {
                count += pItem->GetCount();
            }
        }
    }

    return count;
}

void PlayerbotAI::ConsolidateItems()
{
    if (!bot || !bot->IsAlive())
    {
        return;
    }

    // Only entries with two or more stacks in the bags can be consolidated.
    std::map<uint32, uint32> entryCounts;
    for (Item* item : GetInventoryItems())
    {
        if (item && item->GetCount() > 0)
        {
            ++entryCounts[item->GetEntry()];
        }
    }

    for (auto const& [entry, stackCount] : entryCounts)
    {
        if (stackCount < 2)
        {
            continue;
        }

        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(entry);
        if (!proto || proto->GetMaxStackSize() <= 1)
        {
            continue;
        }

        // Merge into the fullest partial stack through the core's drag-to-stack path, one move
        // per pass. Each successful move removes one partial stack (a target fills or a source
        // empties), so the initial stack count bounds the passes.
        for (uint32 pass = 0; pass < stackCount; ++pass)
        {
            std::vector<Item*> stacks;
            for (Item* item : GetInventoryItems())
            {
                if (item && item->GetEntry() == entry && item->GetCount() > 0)
                {
                    stacks.push_back(item);
                }
            }

            if (stacks.size() < 2)
            {
                break;
            }

            // Target: the fullest stack that still has space.
            Item* target = nullptr;
            for (Item* item : stacks)
            {
                if (item->GetCount() < proto->GetMaxStackSize() && (!target || item->GetCount() > target->GetCount()))
                {
                    target = item;
                }
            }
            if (!target)
            {
                break;  // all stacks are full
            }

            // Source: the largest other partial stack. A full stack must never be a source.
            Item* source = nullptr;
            for (Item* item : stacks)
            {
                if (item != target && item->GetCount() < proto->GetMaxStackSize() &&
                    (!source || item->GetCount() > source->GetCount()))
                {
                    source = item;
                }
            }
            if (!source)
            {
                break;
            }

            std::vector<uint32> before;
            before.reserve(stacks.size());
            for (Item* item : stacks)
            {
                before.push_back(item->GetCount());
            }
            std::sort(before.begin(), before.end());

            // The core merges as much as fits and leaves any remainder in the source slot.
            bot->SwapItem(source->GetPos(), target->GetPos());

            // SwapItem can refuse (dead, busy) or move without merging; stop instead of retrying
            // the same pair for the rest of the pass budget.
            std::vector<uint32> after;
            for (Item* item : GetInventoryItems())
            {
                if (item && item->GetEntry() == entry && item->GetCount() > 0)
                {
                    after.push_back(item->GetCount());
                }
            }
            std::sort(after.begin(), after.end());
            if (after == before)
            {
                break;
            }
        }
    }
}

bool PlayerbotAI::HasItemInInventory(uint32 itemId)
{
    for (int i = INVENTORY_SLOT_BAG_START; i < INVENTORY_SLOT_BAG_END; ++i)
    {
        if (Bag* pBag = (Bag*)bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            for (uint32 j = 0; j < pBag->GetBagSize(); ++j)
            {
                if (Item* pItem = pBag->GetItemByPos(j))
                {
                    if (pItem->GetTemplate()->ItemId == itemId)
                    {
                        return true;
                    }
                }
            }
        }
    }

    for (int i = INVENTORY_SLOT_ITEM_START; i < INVENTORY_SLOT_ITEM_END; ++i)
    {
        if (Item* pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            if (pItem->GetTemplate()->ItemId == itemId)
            {
                return true;
            }
        }
    }

    for (int i = KEYRING_SLOT_START; i < KEYRING_SLOT_END; ++i)
    {
        if (Item* pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
        {
            if (pItem->GetTemplate()->ItemId == itemId)
            {
                return true;
            }
        }
    }

    return false;
}

std::vector<std::pair<Quest const*, uint32>> PlayerbotAI::GetCurrentQuestsRequiringItemId(uint32 itemId)
{
    std::vector<std::pair<Quest const*, uint32>> result;

    if (!itemId)
    {
        return result;
    }

    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
        {
            continue;
        }

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
        {
            continue;
        }

        for (uint8 i = 0; i < std::size(quest->RequiredItemId); ++i)
        {
            if (quest->RequiredItemId[i] == itemId)
            {
                result.push_back(std::pair(quest, quest->RequiredItemCount[i]));
                break;
            }
        }
    }

    return result;
}

//  on self
void PlayerbotAI::ImbueItem(Item* item)
{
    ImbueItem(item, TARGET_FLAG_NONE, ObjectGuid::Empty);
}

//  item on unit
void PlayerbotAI::ImbueItem(Item* item, Unit* target)
{
    if (!IsValidUnit(target))
    {
        return;
    }

    ImbueItem(item, TARGET_FLAG_UNIT, target->GetGUID());
}

//  item on equipped item
void PlayerbotAI::ImbueItem(Item* item, uint8 targetInventorySlot)
{
    if (targetInventorySlot >= EQUIPMENT_SLOT_END)
    {
        return;
    }

    Item* const targetItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, targetInventorySlot);
    if (!targetItem)
    {
        return;
    }

    ImbueItem(item, TARGET_FLAG_ITEM, targetItem->GetGUID());
}

// generic item use method
void PlayerbotAI::ImbueItem(Item* item, uint32 targetFlag, ObjectGuid targetGUID)
{
    if (!item)
    {
        return;
    }

    uint32 glyphIndex = 0;
    uint8 castFlags = 0;
    uint8 bagIndex = item->GetBagSlot();
    uint8 slot = item->GetSlot();
    uint8 cast_count = 0;
    ObjectGuid item_guid = item->GetGUID();

    uint32 spellId = 0;
    for (uint8 i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
    {
        if (item->GetTemplate()->Spells[i].SpellId > 0)
        {
            spellId = item->GetTemplate()->Spells[i].SpellId;
            break;
        }
    }

    WorldPacket* packet = new WorldPacket(CMSG_USE_ITEM);
    *packet << bagIndex;
    *packet << slot;
    *packet << cast_count;
    *packet << spellId;
    *packet << item_guid;
    *packet << glyphIndex;
    *packet << castFlags;
    *packet << targetFlag;

    if (targetFlag & (TARGET_FLAG_UNIT | TARGET_FLAG_ITEM | TARGET_FLAG_GAMEOBJECT))
    {
        *packet << targetGUID.WriteAsPacked();
    }

    bot->GetSession()->QueuePacket(packet);
}

int32 PlayerbotAI::GetNearGroupMemberCount(float dis)
{
    int count = 1;  // yourself
    if (Group* group = bot->GetGroup())
    {
        for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
        {
            Player* member = gref->GetSource();
            if (member == bot)  // calculated
            {
                continue;
            }

            if (!IsSafe(member) || !member->IsInWorld())
            {
                continue;
            }

            if (member->GetExactDist(bot) > dis)
            {
                continue;
            }

            count++;
        }
    }
    return count;
}

bool PlayerbotAI::IsAirborne(float height) const
{
    if (!bot->IsFreeFlying())
    {
        return false;
    }

    float const ground = bot->GetMapWaterOrGroundLevel(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    return ground <= INVALID_HEIGHT || bot->GetPositionZ() > ground + height;
}

bool PlayerbotAI::TouchesWater() const
{
    return bot->GetLiquidData().Status & MAP_LIQUID_STATUS_IN_CONTACT;
}

bool PlayerbotAI::LandMount()
{
    constexpr float WALKABLE_RANGE = 50.0f;

    float floor = INVALID_HEIGHT;
    float const ground = BotMovementFlags::GetSurfaceBelow(bot, &floor);
    if (ground <= INVALID_HEIGHT)
    {
        return false;
    }

    // It is on its way down.
    MotionMaster* motionMaster = bot->GetMotionMaster();
    if (bot->isMoving() && motionMaster->GetCurrentMovementGeneratorType() == POINT_MOTION_TYPE)
    {
        return true;
    }

    // Below the islands of Outland the map has a floor, 500 yards down, but nobody can walk there.
    WorldPosition landing(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), ground);
    if (ground <= floor && !landing.ClosestCorrectPoint(WALKABLE_RANGE, WALKABLE_RANGE))
    {
        return false;
    }

    motionMaster->Clear();
    motionMaster->MovePoint(0, bot->GetPositionX(), bot->GetPositionY(), ground, FORCED_MOVEMENT_RUN,
                            bot->GetSpeed(MOVE_FLIGHT), 0.0f, false, false);
    return true;
}

bool PlayerbotAI::StartTaxi(std::vector<uint32> const& nodes, Creature* flightMaster, uint32 spell)
{
    if (bot->IsInFlight())
    {
        return false;
    }

    // Nobody gets on a flight from a mount. Unit::Dismount clears only the look of it, so the aura must go.
    bot->RemoveAurasByType(SPELL_AURA_MOUNTED);

    // The bot can still be on the last yards of its way. The core puts the flight on top of that move, and after the
    // landing the bot would go on with it: in a straight line through the air, back to where the flight began.
    bot->GetMotionMaster()->Clear();

    // With the cheat a flight is free. The core takes the money for each part of the way when that part begins.
    uint32 const money = bot->GetMoney();
    bool const isFree = HasCheat(BotCheatMask::taxi) || HasCheat(BotCheatMask::gold);
    if (isFree)
    {
        float const discount = flightMaster ? bot->GetReputationPriceDiscount(flightMaster) : 1.0f;
        uint32 price = 0;
        for (std::size_t i = 1; i < nodes.size(); ++i)
        {
            uint32 path = 0;
            uint32 cost = 0;
            sObjectMgr->GetTaxiPath(nodes[i - 1], nodes[i], path, cost);
            price += uint32(std::ceil(cost * discount));
        }

        bot->SetMoney(money + price);
    }

    bool const isFlying = bot->ActivateTaxiPathTo(nodes, flightMaster, spell);
    if (isFree && !isFlying)
    {
        bot->SetMoney(money);
    }

    return isFlying;
}

uint32 PlayerbotAI::GetMoveTimeLeft() const
{
    // Despite its name, timeElapsed gives the time that is left.
    return bot->movespline->Finalized() ? 0 : uint32(std::max(0, bot->movespline->timeElapsed()));
}

bool PlayerbotAI::CanMove()
{
    // Most common checks: confused, stunned, fleeing, jumping, charging. All these
    // states are set when handling certain aura effects. We don't check against
    // UNIT_STATE_ROOT here, because this state is used by vehicles.
    if (bot->HasUnitState(UNIT_STATE_LOST_CONTROL))
    {
        return false;
    }

    // Death state (w/o spirit release) and Spirit of Redemption aura (priest)
    if ((bot->isDead() && !bot->HasPlayerFlag(PLAYER_FLAGS_GHOST)) || bot->HasSpiritOfRedemptionAura())
    {
        return false;
    }

    // Common CC effects, ordered by frequency: rooted > charmed > frozen > polymorphed.
    // NOTE: Can't find proper way to check if bot is rooted or charmed w/o additional
    // vehicle check -- when a passenger is added, they become rooted and charmed.
    if (!bot->GetVehicle() && (bot->IsRooted() || bot->IsCharmed()))
    {
        return false;
    }
    if (bot->isFrozen() || bot->IsPolymorphed())
    {
        return false;
    }

    // A step would end the bandage or the meal. A hit does that by itself.
    constexpr uint32 SPELL_CANNIBALIZE_CHANNEL = 20578;
    if (Spell const* channel = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        channel && (channel->GetSpellInfo()->Mechanic == MECHANIC_BANDAGE ||
                    channel->GetSpellInfo()->Id == SPELL_CANNIBALIZE_CHANNEL))
    {
        return false;
    }

    // Check for the MM controlled slot types: feared, confused, fleeing, etc.
    if (bot->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED) != NULL_MOTION_TYPE)
    {
        return false;
    }

    // Traveling state: taxi flight and being teleported (relatively rare)
    if (bot->IsInFlight() || bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == FLIGHT_MOTION_TYPE ||
        bot->GetMovementMgr().IsBeingTeleported())
    {
        return false;
    }

    // Vehicle state: is in the vehicle and can control it (rare, content-specific)
    if ((bot->GetVehicle() && !IsInVehicle(true)))
    {
        return false;
    }

    return true;
}

bool PlayerbotAI::IsInRealGuild()
{
    if (!bot->GetGuildId())
    {
        return false;
    }

    return PlayerbotGuildMgr::instance().IsRealGuild(bot->GetGuildId());
}

bool PlayerbotAI::EqualLowercaseName(std::string s1, std::string s2)
{
    if (s1.length() != s2.length())
    {
        return false;
    }
    for (std::string::size_type i = 0; i < s1.length(); i++)
    {
        if (tolower(s1[i]) != tolower(s2[i]))
        {
            return false;
        }
    }
    return true;
}

std::unique_ptr<Item> PlayerbotAI::CreateTrialItem(uint32 itemId, Player* owner)
{
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
    if (!proto)
    {
        return nullptr;
    }

    std::unique_ptr<Item> item(NewItemOrBag(proto));
    return item->Create(0, itemId, owner) ? std::move(item) : nullptr;
}

// A custom CanEquipItem (remove AutoUnequipOffhand in FindEquipSlot to prevent unequip on `item usage` calculation)
InventoryResult PlayerbotAI::CanEquipItem(uint8 slot, uint16& dest, Item* pItem, bool swap, bool not_loading) const
{
    dest = 0;
    if (pItem)
    {
        LOG_DEBUG("entities.player.items", "STORAGE: CanEquipItem slot = {}, item = {}, count = {}", slot,
                  pItem->GetEntry(), pItem->GetCount());
        ItemTemplate const* pProto = pItem->GetTemplate();
        if (pProto)
        {
            if (!sScriptMgr->OnPlayerCanEquipItem(bot, slot, dest, pItem, swap, not_loading))
            {
                return EQUIP_ERR_CANT_DO_RIGHT_NOW;
            }

            // item used
            if (pItem->m_lootGenerated)
            {
                return EQUIP_ERR_ALREADY_LOOTED;
            }

            if (pItem->IsBindedNotWith(bot))
            {
                return EQUIP_ERR_DONT_OWN_THAT_ITEM;
            }

            InventoryResult res = bot->CanTakeMoreSimilarItems(pItem);
            if (res != EQUIP_ERR_OK)
            {
                return res;
            }

            ScalingStatDistributionEntry const* ssd =
                pProto->ScalingStatDistribution
                    ? sScalingStatDistributionStore.LookupEntry(pProto->ScalingStatDistribution)
                    : 0;
            // check allowed level (extend range to upper values if MaxLevel more or equal max player level, this let GM
            // set high level with 1...max range items)
            if (ssd && ssd->MaxLevel < DEFAULT_MAX_LEVEL && ssd->MaxLevel < bot->GetLevel())
            {
                return EQUIP_ERR_ITEM_CANT_BE_EQUIPPED;
            }

            uint8 eslot = FindEquipSlot(pProto, slot, swap);
            if (eslot == NULL_SLOT)
            {
                return EQUIP_ERR_ITEM_CANT_BE_EQUIPPED;
            }

            // Xinef: dont allow to equip items on disarmed slot
            if (!bot->CanUseAttackType(bot->GetAttackBySlot(eslot)))
            {
                return EQUIP_ERR_NOT_WHILE_DISARMED;
            }

            res = bot->CanUseItem(pItem, not_loading);
            if (res != EQUIP_ERR_OK)
            {
                return res;
            }

            if (!swap && bot->GetItemByPos(INVENTORY_SLOT_BAG_0, eslot))
            {
                return EQUIP_ERR_NO_EQUIPMENT_SLOT_AVAILABLE;
            }

            // if we are swapping 2 equiped items, CanEquipUniqueItem check
            // should ignore the item we are trying to swap, and not the
            // destination item. CanEquipUniqueItem should ignore destination
            // item only when we are swapping weapon from bag
            uint8 ignore = uint8(NULL_SLOT);
            switch (eslot)
            {
                case EQUIPMENT_SLOT_MAINHAND:
                    ignore = EQUIPMENT_SLOT_OFFHAND;
                    break;
                case EQUIPMENT_SLOT_OFFHAND:
                    ignore = EQUIPMENT_SLOT_MAINHAND;
                    break;
                case EQUIPMENT_SLOT_FINGER1:
                    ignore = EQUIPMENT_SLOT_FINGER2;
                    break;
                case EQUIPMENT_SLOT_FINGER2:
                    ignore = EQUIPMENT_SLOT_FINGER1;
                    break;
                case EQUIPMENT_SLOT_TRINKET1:
                    ignore = EQUIPMENT_SLOT_TRINKET2;
                    break;
                case EQUIPMENT_SLOT_TRINKET2:
                    ignore = EQUIPMENT_SLOT_TRINKET1;
                    break;
            }

            if (ignore == uint8(NULL_SLOT) || pItem != bot->GetItemByPos(INVENTORY_SLOT_BAG_0, ignore))
            {
                ignore = eslot;
            }

            InventoryResult res2 = bot->CanEquipUniqueItem(pItem, swap ? ignore : uint8(NULL_SLOT));
            if (res2 != EQUIP_ERR_OK)
            {
                return res2;
            }

            // check unique-equipped special item classes
            if (pProto->Class == ITEM_CLASS_QUIVER)
            {
                for (uint8 i = INVENTORY_SLOT_BAG_START; i < INVENTORY_SLOT_BAG_END; ++i)
                {
                    if (Item* pBag = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i))
                    {
                        if (pBag != pItem)
                        {
                            if (ItemTemplate const* pBagProto = pBag->GetTemplate())
                            {
                                if (pBagProto->Class == pProto->Class && (!swap || pBag->GetSlot() != eslot))
                                {
                                    return (pBagProto->SubClass == ITEM_SUBCLASS_AMMO_POUCH)
                                               ? EQUIP_ERR_CAN_EQUIP_ONLY1_AMMOPOUCH
                                               : EQUIP_ERR_CAN_EQUIP_ONLY1_QUIVER;
                                }
                            }
                        }
                    }
                }
            }

            uint32 type = pProto->InventoryType;

            if (eslot == EQUIPMENT_SLOT_OFFHAND)
            {
                // Do not allow polearm to be equipped in the offhand (rare case for the only 1h polearm 41750)
                // xinef: same for fishing poles
                if (type == INVTYPE_WEAPON && (pProto->SubClass == ITEM_SUBCLASS_WEAPON_POLEARM ||
                                               pProto->SubClass == ITEM_SUBCLASS_WEAPON_FISHING_POLE))
                {
                    return EQUIP_ERR_ITEM_DOESNT_GO_TO_SLOT;
                }

                else if (type == INVTYPE_WEAPON || type == INVTYPE_WEAPONOFFHAND)
                {
                    if (!bot->CanDualWield())
                    {
                        return EQUIP_ERR_CANT_DUAL_WIELD;
                    }
                }
                else if (type == INVTYPE_2HWEAPON)
                {
                    if (!bot->CanDualWield() || !bot->CanTitanGrip())
                    {
                        return EQUIP_ERR_CANT_DUAL_WIELD;
                    }
                }

                if (bot->IsTwoHandUsed())
                {
                    return EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED;
                }
            }

            // equip two-hand weapon case (with possible unequip 2 items)
            if (type == INVTYPE_2HWEAPON)
            {
                if (eslot == EQUIPMENT_SLOT_OFFHAND)
                {
                    if (!bot->CanTitanGrip())
                    {
                        return EQUIP_ERR_ITEM_CANT_BE_EQUIPPED;
                    }
                }
                else if (eslot != EQUIPMENT_SLOT_MAINHAND)
                {
                    return EQUIP_ERR_ITEM_CANT_BE_EQUIPPED;
                }

                if (!bot->CanTitanGrip())
                {
                    // offhand item must can be stored in inventory for offhand item and it also must be unequipped
                    Item* offItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
                    ItemPosCountVec off_dest;
                    if (offItem && (!not_loading ||
                                    bot->CanUnequipItem(uint16(INVENTORY_SLOT_BAG_0) << 8 | EQUIPMENT_SLOT_OFFHAND,
                                                        false) != EQUIP_ERR_OK ||
                                    bot->CanStoreItem(NULL_BAG, NULL_SLOT, off_dest, offItem, false) != EQUIP_ERR_OK))
                    {
                        return swap ? EQUIP_ERR_ITEMS_CANT_BE_SWAPPED : EQUIP_ERR_INVENTORY_FULL;
                    }
                }
            }
            dest = ((INVENTORY_SLOT_BAG_0 << 8) | eslot);
            return EQUIP_ERR_OK;
        }
    }

    return !swap ? EQUIP_ERR_ITEM_NOT_FOUND : EQUIP_ERR_ITEMS_CANT_BE_SWAPPED;
}

uint8 PlayerbotAI::FindEquipSlot(ItemTemplate const* proto, uint32 slot, bool swap) const
{
    uint8 slots[4];
    slots[0] = NULL_SLOT;
    slots[1] = NULL_SLOT;
    slots[2] = NULL_SLOT;
    slots[3] = NULL_SLOT;
    switch (proto->InventoryType)
    {
        case INVTYPE_HEAD:
            slots[0] = EQUIPMENT_SLOT_HEAD;
            break;
        case INVTYPE_NECK:
            slots[0] = EQUIPMENT_SLOT_NECK;
            break;
        case INVTYPE_SHOULDERS:
            slots[0] = EQUIPMENT_SLOT_SHOULDERS;
            break;
        case INVTYPE_BODY:
            slots[0] = EQUIPMENT_SLOT_BODY;
            break;
        case INVTYPE_CHEST:
        case INVTYPE_ROBE:
            slots[0] = EQUIPMENT_SLOT_CHEST;
            break;
        case INVTYPE_WAIST:
            slots[0] = EQUIPMENT_SLOT_WAIST;
            break;
        case INVTYPE_LEGS:
            slots[0] = EQUIPMENT_SLOT_LEGS;
            break;
        case INVTYPE_FEET:
            slots[0] = EQUIPMENT_SLOT_FEET;
            break;
        case INVTYPE_WRISTS:
            slots[0] = EQUIPMENT_SLOT_WRISTS;
            break;
        case INVTYPE_HANDS:
            slots[0] = EQUIPMENT_SLOT_HANDS;
            break;
        case INVTYPE_FINGER:
            slots[0] = EQUIPMENT_SLOT_FINGER1;
            slots[1] = EQUIPMENT_SLOT_FINGER2;
            break;
        case INVTYPE_TRINKET:
            slots[0] = EQUIPMENT_SLOT_TRINKET1;
            slots[1] = EQUIPMENT_SLOT_TRINKET2;
            break;
        case INVTYPE_CLOAK:
            slots[0] = EQUIPMENT_SLOT_BACK;
            break;
        case INVTYPE_WEAPON:
        {
            slots[0] = EQUIPMENT_SLOT_MAINHAND;

            // suggest offhand slot only if know dual wielding
            // (this will be replace mainhand weapon at auto equip instead unwonted "you don't known dual wielding" ...
            if (bot->CanDualWield())
            {
                slots[1] = EQUIPMENT_SLOT_OFFHAND;
            }
            break;
        }
        case INVTYPE_SHIELD:
        case INVTYPE_WEAPONOFFHAND:
        case INVTYPE_HOLDABLE:
            slots[0] = EQUIPMENT_SLOT_OFFHAND;
            break;
        case INVTYPE_RANGED:
        case INVTYPE_RANGEDRIGHT:
        case INVTYPE_THROWN:
            slots[0] = EQUIPMENT_SLOT_RANGED;
            break;
        case INVTYPE_2HWEAPON:
            slots[0] = EQUIPMENT_SLOT_MAINHAND;
            if (Item* mhWeapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND))
            {
                if (ItemTemplate const* mhWeaponProto = mhWeapon->GetTemplate())
                {
                    if (mhWeaponProto->SubClass == ITEM_SUBCLASS_WEAPON_POLEARM ||
                        mhWeaponProto->SubClass == ITEM_SUBCLASS_WEAPON_STAFF)
                    {
                        bot->AutoUnequipOffhandIfNeed(true);
                        break;
                    }
                }
            }

            if (bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND))
            {
                if (proto->SubClass == ITEM_SUBCLASS_WEAPON_POLEARM || proto->SubClass == ITEM_SUBCLASS_WEAPON_STAFF)
                {
                    break;
                }
            }
            if (bot->CanDualWield() && bot->CanTitanGrip() && proto->SubClass != ITEM_SUBCLASS_WEAPON_POLEARM &&
                proto->SubClass != ITEM_SUBCLASS_WEAPON_STAFF && proto->SubClass != ITEM_SUBCLASS_WEAPON_FISHING_POLE)
            {
                slots[1] = EQUIPMENT_SLOT_OFFHAND;
            }
            break;
        case INVTYPE_TABARD:
            slots[0] = EQUIPMENT_SLOT_TABARD;
            break;
        case INVTYPE_WEAPONMAINHAND:
            slots[0] = EQUIPMENT_SLOT_MAINHAND;
            break;
        case INVTYPE_BAG:
            slots[0] = INVENTORY_SLOT_BAG_START + 0;
            slots[1] = INVENTORY_SLOT_BAG_START + 1;
            slots[2] = INVENTORY_SLOT_BAG_START + 2;
            slots[3] = INVENTORY_SLOT_BAG_START + 3;
            break;
        case INVTYPE_RELIC:
        {
            switch (proto->SubClass)
            {
                case ITEM_SUBCLASS_ARMOR_LIBRAM:
                    if (bot->IsClass(CLASS_PALADIN, CLASS_CONTEXT_EQUIP_RELIC))
                    {
                        slots[0] = EQUIPMENT_SLOT_RANGED;
                    }
                    break;
                case ITEM_SUBCLASS_ARMOR_IDOL:
                    if (bot->IsClass(CLASS_DRUID, CLASS_CONTEXT_EQUIP_RELIC))
                    {
                        slots[0] = EQUIPMENT_SLOT_RANGED;
                    }
                    break;
                case ITEM_SUBCLASS_ARMOR_TOTEM:
                    if (bot->IsClass(CLASS_SHAMAN, CLASS_CONTEXT_EQUIP_RELIC))
                    {
                        slots[0] = EQUIPMENT_SLOT_RANGED;
                    }
                    break;
                case ITEM_SUBCLASS_ARMOR_MISC:
                    if (bot->IsClass(CLASS_WARLOCK, CLASS_CONTEXT_EQUIP_RELIC))
                    {
                        slots[0] = EQUIPMENT_SLOT_RANGED;
                    }
                    break;
                case ITEM_SUBCLASS_ARMOR_SIGIL:
                    if (bot->IsClass(CLASS_DEATH_KNIGHT, CLASS_CONTEXT_EQUIP_RELIC))
                    {
                        slots[0] = EQUIPMENT_SLOT_RANGED;
                    }
                    break;
            }
            break;
        }
        default:
            return NULL_SLOT;
    }

    if (slot != NULL_SLOT)
    {
        if (swap || !bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            for (uint8 i = 0; i < 4; ++i)
            {
                if (slots[i] == slot)
                {
                    return slot;
                }
            }
        }
    }
    else
    {
        // search free slot at first
        for (uint8 i = 0; i < 4; ++i)
        {
            if (slots[i] != NULL_SLOT && !bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slots[i]))
            {
                // in case 2hand equipped weapon (without titan grip) offhand slot empty but not free
                if (slots[i] != EQUIPMENT_SLOT_OFFHAND || !bot->IsTwoHandUsed())
                {
                    return slots[i];
                }
            }
        }

        // if not found free and can swap return first appropriate from used
        for (uint8 i = 0; i < 4; ++i)
        {
            if (slots[i] != NULL_SLOT && swap)
            {
                return slots[i];
            }
        }
    }

    // no free position
    return NULL_SLOT;
}

bool PlayerbotAI::IsSafe(Player* player)
{
    return player && player->GetMapId() == bot->GetMapId() && player->GetInstanceId() == bot->GetInstanceId() &&
           !player->GetMovementMgr().IsBeingTeleported();
}
bool PlayerbotAI::IsSafe(WorldObject* obj)
{
    return obj && obj->GetMapId() == bot->GetMapId() && obj->GetInstanceId() == bot->GetInstanceId() &&
           (!obj->IsPlayer() || !((Player*)obj)->GetMovementMgr().IsBeingTeleported());
}
/// The number of a channel that the game has, from its name in any language, or 0. The list of all channels belongs to
/// the world thread.
static uint32 GetBuiltInChannelId(std::string const& name)
{
    constexpr std::string_view ZONE = "%s";
    for (ChatChannelsEntry const* channel : sChatChannelsStore)
    {
        for (char const* const text : channel->pattern)
        {
            std::string_view const pattern = text ? text : "";
            std::size_t const zone = pattern.find(ZONE);
            if (zone == std::string_view::npos)
            {
                if (!pattern.empty() && pattern == name)
                {
                    return channel->ChannelID;
                }

                continue;
            }

            std::string_view const start = pattern.substr(0, zone);
            std::string_view const end = pattern.substr(zone + ZONE.size());
            if (start.size() + end.size() > 0 && name.size() > start.size() + end.size() && name.starts_with(start) &&
                name.ends_with(end))
            {
                return channel->ChannelID;
            }
        }
    }

    return 0;
}

ChatChannelSource PlayerbotAI::GetChatChannelSource(uint32 type, std::string const& channelName)
{
    switch (type)
    {
        case CHAT_MSG_CHANNEL:
            break;
        case CHAT_MSG_WHISPER:
            return SRC_WHISPER;
        case CHAT_MSG_SAY:
            return SRC_SAY;
        case CHAT_MSG_YELL:
            return SRC_YELL;
        case CHAT_MSG_GUILD:
            return SRC_GUILD;
        case CHAT_MSG_PARTY:
        case CHAT_MSG_PARTY_LEADER:
            return SRC_PARTY;
        case CHAT_MSG_RAID:
        case CHAT_MSG_RAID_LEADER:
            return SRC_RAID;
        case CHAT_MSG_EMOTE:
            return SRC_EMOTE;
        case CHAT_MSG_TEXT_EMOTE:
            return SRC_TEXT_EMOTE;
        default:
            return SRC_UNDEFINED;
    }

    if (channelName == "World")
    {
        return SRC_WORLD;
    }

    switch (GetBuiltInChannelId(channelName))
    {
        case ChatChannelId::GENERAL:
            return SRC_GENERAL;
        case ChatChannelId::TRADE:
            return SRC_TRADE;
        case ChatChannelId::LOCAL_DEFENSE:
            return SRC_LOCAL_DEFENSE;
        case ChatChannelId::WORLD_DEFENSE:
            return SRC_WORLD_DEFENSE;
        case ChatChannelId::LOOKING_FOR_GROUP:
            return SRC_LOOKING_FOR_GROUP;
        case ChatChannelId::GUILD_RECRUITMENT:
            return SRC_GUILD_RECRUITMENT;
        default:
            return SRC_UNDEFINED;
    }
}

bool PlayerbotAI::StarterLevelDistanceCheck(Player* player, WorldLocation const& loc, bool fromStartUp)
{
    if (player->GetLevel() > 16)
    {
        return true;
    }

    float dis = 0.0f;
    if (fromStartUp)
    {
        PlayerInfo const* pInfo = sObjectMgr->GetPlayerInfo(player->getRace(true), player->getClass());
        if (loc.GetMapId() != pInfo->mapId)
        {
            return false;
        }
        dis = loc.GetExactDist(pInfo->positionX, pInfo->positionY, pInfo->positionZ);
    }
    else
    {
        if (loc.GetMapId() != player->GetMapId())
        {
            return false;
        }
        dis = loc.GetExactDist(player);
    }

    float bound = 10000.0f;
    if (player->GetLevel() <= 4)
    {
        bound = 500.0f;
    }
    else if (player->GetLevel() <= 10)
    {
        bound = 2500.0f;
    }

    return dis <= bound;
}

std::vector<Quest const*> PlayerbotAI::GetCurrentIncompleteQuests()
{
    std::vector<Quest const*> result;

    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
        {
            continue;
        }

        QuestStatus status = bot->GetQuestStatus(questId);
        if (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_NONE)
        {
            result.push_back(sObjectMgr->GetQuestTemplate(questId));
        }
    }

    return result;
}

std::set<uint32> PlayerbotAI::GetAllCurrentQuestIds()
{
    std::set<uint32> result;

    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
        {
            continue;
        }

        result.insert(questId);
    }

    return result;
}

void PlayerbotAI::RecordQuestAccepted(uint32 questId)
{
    sBotEventCounter.Add(bot, BotEvent::QUEST_ACCEPTED);
    ++rpgStatistic.questAccepted;
    if (sPlayerbotAIConfig.CollectDetailedQuestStats)
    {
        ++rpgStatistic.byQuest[questId].accepted;
    }
}

void PlayerbotAI::RecordQuestCompleted(uint32 questId)
{
    // Each completion counts once per bot and quest, until the quest is rewarded or dropped.
    if (!countedQuestCompletions.insert(questId).second)
    {
        return;
    }

    ++rpgStatistic.questCompleted;
    if (sPlayerbotAIConfig.CollectDetailedQuestStats)
    {
        ++rpgStatistic.byQuest[questId].completed;
    }
}

void PlayerbotAI::RecordQuestRewarded(uint32 questId)
{
    sBotEventCounter.Add(bot, BotEvent::QUEST_HANDED_IN);
    RecordQuestCompleted(questId);
    countedQuestCompletions.erase(questId);
    ++rpgStatistic.questRewarded;
    if (sPlayerbotAIConfig.CollectDetailedQuestStats)
    {
        ++rpgStatistic.byQuest[questId].rewarded;
    }
}

void PlayerbotAI::RecordQuestDropped(uint32 questId, QuestDropReason reason)
{
    countedQuestCompletions.erase(questId);
    ++rpgStatistic.questDropped;
    if (sPlayerbotAIConfig.CollectDetailedQuestStats)
    {
        ++rpgStatistic.byQuest[questId].dropped[static_cast<size_t>(reason)];
    }
}

void PlayerbotAI::RecordQuestAbandoned(uint32 questId, QuestAbandonReason reason)
{
    sBotEventCounter.Add(bot, BotEvent::QUEST_GIVEN_UP);
    ++rpgStatistic.questAbandoned;
    if (sPlayerbotAIConfig.CollectDetailedQuestStats)
    {
        ++rpgStatistic.byQuest[questId].abandoned[static_cast<size_t>(reason)];
    }
}

void PlayerbotAI::BlockQuest(uint32 questId, uint32 seconds)
{
    _blockedQuests[questId] = time(nullptr) + seconds;
}

bool PlayerbotAI::IsQuestBlocked(uint32 questId) const
{
    auto const itr = _blockedQuests.find(questId);
    return itr != _blockedQuests.end() && itr->second > time(nullptr);
}

void PlayerbotAI::BlockQuestGiver(WorldPosition const& pos, uint32 seconds)
{
    time_t const now = time(nullptr);
    std::erase_if(_blockedQuestGivers, [&](auto const& block) { return block.second <= now || block.first == pos; });
    _blockedQuestGivers.emplace_back(pos, now + seconds);
}

bool PlayerbotAI::IsQuestGiverBlocked(WorldPosition const& pos) const
{
    time_t const now = time(nullptr);
    return std::any_of(_blockedQuestGivers.begin(), _blockedQuestGivers.end(),
                       [&](auto const& block) { return block.second > now && block.first == pos; });
}

void PlayerbotAI::MarkFreed(std::string const& trigger)
{
    _freedAt[trigger] = time(nullptr);
}

bool PlayerbotAI::WasFreedWithin(std::string const& trigger, time_t seconds) const
{
    auto const itr = _freedAt.find(trigger);
    return itr != _freedAt.end() && time(nullptr) - itr->second < seconds;
}

void PlayerbotAI::SetStuckDroppedTarget(ObjectGuid guid)
{
    _stuckDroppedTarget = guid;
    _stuckDroppedTime = getMSTime();
}

bool PlayerbotAI::IsStuckDroppedTarget(ObjectGuid guid) const
{
    return guid && guid == _stuckDroppedTarget && GetMSTimeDiffToNow(_stuckDroppedTime) < MINUTE * IN_MILLISECONDS;
}

uint32 PlayerbotAI::GetReactDelay()
{
    if (HasGameClientMaster())
    {
        return sPlayerbotAIConfig.ReactDelay;
    }

    // A dungeon, a raid, a battleground or an arena. A bot that was just sent to another map has none for a moment.
    if (Map const* map = bot->FindMap(); map && map->Instanceable())
    {
        return sPlayerbotAIConfig.ReactDelayWhenBotInInstance;
    }

    if (bot->IsInCombat())
    {
        return sPlayerbotAIConfig.ReactDelayWhenBotInCombat;
    }

    return sPlayerbotAIConfig.ReactDelayWhenBotActive;
}

void PlayerbotAI::PetFollow()
{
    Pet* pet = bot->GetPet();
    if (!pet)
    {
        return;
    }
    pet->AttackStop();
    pet->CastStop();
    pet->ClearInPetCombat();
    pet->GetMotionMaster()->MoveFollow(bot, PET_FOLLOW_DIST, pet->GetFollowAngle());
    if (pet->ToPet())
    {
        pet->ToPet()->ClearCastWhenWillAvailable();
    }
    CharmInfo* charmInfo = pet->GetCharmInfo();
    if (!charmInfo)
    {
        return;
    }
    charmInfo->SetCommandState(COMMAND_FOLLOW);

    charmInfo->SetIsCommandAttack(false);
    charmInfo->SetIsAtStay(false);
    charmInfo->SetIsReturning(true);
    charmInfo->SetIsCommandFollow(true);
    charmInfo->SetIsFollowing(false);
    charmInfo->RemoveStayPosition();
    charmInfo->SetForcedSpell(0);
    charmInfo->SetForcedTargetGUID();
}

float PlayerbotAI::GetItemScoreMultiplier(ItemQualities quality)
{
    switch (quality)
    {
        // each quality increase 1.1x
        case ITEM_QUALITY_POOR:
            return 1.0f;
            break;
        case ITEM_QUALITY_NORMAL:
            return 1.1f;
            break;
        case ITEM_QUALITY_UNCOMMON:
            return 1.21f;
            break;
        case ITEM_QUALITY_RARE:
            return 1.331f;
            break;
        case ITEM_QUALITY_EPIC:
            return 1.4641f;
            break;
        case ITEM_QUALITY_LEGENDARY:
            return 1.61051f;
            break;
        default:
            break;
    }
    return 1.0f;
}

bool PlayerbotAI::IsHealingSpell(uint32 spellFamilyName, flag96 spellFamilyFlags)
{
    if (!spellFamilyName)
    {
        return false;
    }
    flag96 healingFlags;
    switch (spellFamilyName)
    {
        case SPELLFAMILY_DRUID:
        {
            uint32 healingFlagsA = 0x10 | 0x40 | 0x20 | 0x80;  // rejuvenation | regrowth | healing touch | tranquility
            uint32 healingFlagsB = 0x4000000 | 0x2000000 | 0x2 | 0x10;  // wild growth | nourish | swiftmend | lifebloom
            uint32 healingFlagsC = 0x0;
            healingFlags = {healingFlagsA, healingFlagsB, healingFlagsC};
            break;
        }
        case SPELLFAMILY_PALADIN:
        {
            uint32 healingFlagsA = 0x80000000 | 0x40000000 | 0x8000 |
                                   0x80000;  // holy light | flash of light | lay on hands | judgement of light
            uint32 healingFlagsB = 0x10000;  // holy shock
            uint32 healingFlagsC = 0x0;
            healingFlags = {healingFlagsA, healingFlagsB, healingFlagsC};
            break;
        }
        case SPELLFAMILY_SHAMAN:
        {
            uint32 healingFlagsA = 0x80 | 0x40 | 0x100;  // lesser healing wave | healing wave | chain heal
            uint32 healingFlagsB = 0x400;                // earth shield
            uint32 healingFlagsC = 0x10;                 // riptide
            healingFlags = {healingFlagsA, healingFlagsB, healingFlagsC};
            break;
        }
        case SPELLFAMILY_PRIEST:
        {
            uint32 healingFlagsA = 0x40 | 0x200 | 0x40000 | 0x1000 | 0x800 | 0x400 |
                                   0x10000000;  // renew | prayer of healing | lesser heal | greater heal | flash heal |
                                                // heal | circle of healing
            uint32 healingFlagsB = 0x800000 | 0x20 | 0x4;  // penance | prayer of mending | binding heal
            uint32 healingFlagsC = 0x0;
            healingFlags = {healingFlagsA, healingFlagsB, healingFlagsC};
            break;
        }
        default:
            break;
    }
    return spellFamilyFlags & healingFlags;
}

SpellFamilyNames PlayerbotAI::Class2SpellFamilyName(uint8 cls)
{
    switch (cls)
    {
        case CLASS_WARRIOR:
            return SPELLFAMILY_WARRIOR;
        case CLASS_PALADIN:
            return SPELLFAMILY_PALADIN;
        case CLASS_HUNTER:
            return SPELLFAMILY_HUNTER;
        case CLASS_ROGUE:
            return SPELLFAMILY_ROGUE;
        case CLASS_PRIEST:
            return SPELLFAMILY_PRIEST;
        case CLASS_DEATH_KNIGHT:
            return SPELLFAMILY_DEATHKNIGHT;
        case CLASS_SHAMAN:
            return SPELLFAMILY_SHAMAN;
        case CLASS_MAGE:
            return SPELLFAMILY_MAGE;
        case CLASS_WARLOCK:
            return SPELLFAMILY_WARLOCK;
        case CLASS_DRUID:
            return SPELLFAMILY_DRUID;
        default:
            break;
    }
    return SPELLFAMILY_GENERIC;
}

void PlayerbotAI::AddTimedEvent(std::function<void()> callback, uint32 delayMs)
{
    class LambdaEvent final : public BasicEvent
    {
        std::function<void()> _cb;
        std::weak_ptr<bool const> _lifetime;

    public:
        LambdaEvent(std::function<void()> cb, std::weak_ptr<bool const> lifetime)
            : _cb(std::move(cb)), _lifetime(std::move(lifetime))
        {
        }

        bool Execute(uint64 /*execTime*/, uint32 /*diff*/) override
        {
            if (!_lifetime.expired())
            {
                _cb();
            }

            return true;  // remove after execution
        }
    };

    // Every Player already owns an EventMap called m_Events
    bot->m_Events.AddEvent(new LambdaEvent(std::move(callback), lifetime), bot->m_Events.CalculateTime(delayMs));
}

void PlayerbotAI::EvaluateHealerDpsStrategy()
{
    if (!IsHeal(bot, true))
    {
        return;
    }

    if (sPlayerbotAIConfig.IsRestrictedHealerDPSMap(bot->GetMapId()))
    {
        ChangeStrategy("-healer dps", BOT_STATE_COMBAT);
    }
    else
    {
        ChangeStrategy("+healer dps", BOT_STATE_COMBAT);
    }
}
