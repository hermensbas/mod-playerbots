/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTAI_H
#define PLAYERBOTS_PLAYERBOTAI_H

#include "Chat.h"
#include "ChatFilter.h"
#include "ChatHelper.h"
#include "CreatureData.h"
#include "Event.h"
#include "ForceRebuff.h"
#include "Item.h"
#include "NewRpgInfo.h"
#include "NewRpgStrategy.h"
#include "ObjectGuid.h"
#include "PlayerbotAIBase.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotSecurity.h"
#include "PlayerbotTextMgr.h"
#include "PlayerMovementMgr.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "Timer.h"
#include "Util.h"
#include "WorldPacket.h"
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Action;
class AiChat;
class AiObjectContext;
class BotActivity;
class Creature;
class Engine;
class ExternalEventHelper;
class Group;
class ReactionEngine;
class Gameobject;
class Item;
class Player;
class PlayerbotMgr;
class Spell;
class SpellInfo;
class Unit;
class WorldObject;
class WorldPosition;

struct CreatureData;
struct GameObjectData;

enum StrategyType : uint32;

enum HealingItemId
{
    HEALTHSTONE = 5512,
    MAJOR_HEALING_POTION = 13446,
    WHIPPER_ROOT_TUBER = 11951,
    NIGHT_DRAGON_BREATH = 11952,
    LIMITED_INVULNERABILITY_POTION = 3387,
    GREATER_DREAMLESS_SLEEP_POTION = 22886,
    SUPERIOR_HEALING_POTION = 3928,
    CRYSTAL_RESTORE = 11564,
    DREAMLESS_SLEEP_POTION = 12190,
    GREATER_HEALING_POTION = 1710,
    HEALING_POTION = 929,
    LESSER_HEALING_POTION = 858,
    DISCOLORED_HEALING_POTION = 3391,
    MINOR_HEALING_POTION = 118,
    VOLATILE_HEALING_POTION = 28100,
    SUPER_HEALING_POTION = 22829,
    CRYSTAL_HEALING_POTION = 13462,
    FEL_REGENERATION_POTION = 28101,
    MAJOR_DREAMLESS_SLEEP_POTION = 20002
};

enum BotState
{
    BOT_STATE_COMBAT = 0,
    BOT_STATE_NON_COMBAT = 1,
    BOT_STATE_DEAD = 2,
    BOT_STATE_REACTION = 3,

    BOT_STATE_MAX
};

/// Is this a real player, without any AI?
bool IsRealPlayer(Player* player);
/// Is this a player whose own character plays by itself (`bot self`)?
bool IsSelfBot(Player* player);
/// Is this a race of the Alliance?
bool IsAlliance(uint8 race);

/// Reads links in the chat: a quest, a spell, an item.
class PlayerbotChatHandler : protected ChatHandler
{
public:
    /// Reads for this player.
    explicit PlayerbotChatHandler(Player* pMasterPlayer);
    /// The functions of ChatHandler for links use strtok. That is not safe here: the bots of different maps update in
    /// different threads.
    uint32 extractQuestId(std::string const& str);
    /// The spell in a link of a spell, a recipe or a glyph, or the number itself.
    uint32 extractSpellId(std::string const& str);
};

/// Remembers which of many things has the lowest number.
class MinValueCalculator
{
public:
    /// `def`: the number as long as nothing was added.
    MinValueCalculator(float def = 0.0f) : param(nullptr), minValue(def) {}

    /// Remembers this one, when its number is lower.
    void probe(float value, void* p)
    {
        if (!param || minValue >= value)
        {
            minValue = value;
            param = p;
        }
    }

    void* param;
    float minValue;
};
enum ChatChannelSource
{
    SRC_GUILD,
    SRC_WORLD,
    SRC_GENERAL,
    SRC_TRADE,
    SRC_LOOKING_FOR_GROUP,
    SRC_LOCAL_DEFENSE,
    SRC_WORLD_DEFENSE,
    SRC_GUILD_RECRUITMENT,

    SRC_SAY,
    SRC_WHISPER,
    SRC_EMOTE,
    SRC_TEXT_EMOTE,
    SRC_YELL,

    SRC_PARTY,
    SRC_RAID,

    SRC_UNDEFINED
};
static std::map<ChatChannelSource, std::string> ChatChannelSourceStr = {
    {SRC_GUILD, "SRC_GUILD"},
    {SRC_WORLD, "SRC_WORLD"},
    {SRC_GENERAL, "SRC_GENERAL"},
    {SRC_TRADE, "SRC_TRADE"},
    {SRC_LOOKING_FOR_GROUP, "SRC_LOOKING_FOR_GROUP"},
    {SRC_LOCAL_DEFENSE, "SRC_LOCAL_DEFENSE"},
    {SRC_WORLD_DEFENSE, "SRC_WORLD_DEFENSE"},
    {SRC_GUILD_RECRUITMENT, "SRC_GUILD_RECRUITMENT"},

    {SRC_SAY, "SRC_SAY"},
    {SRC_WHISPER, "SRC_WHISPER"},
    {SRC_EMOTE, "SRC_EMOTE"},
    {SRC_TEXT_EMOTE, "SRC_TEXT_EMOTE"},
    {SRC_YELL, "SRC_YELL"},

    {SRC_PARTY, "SRC_PARTY"},
    {SRC_RAID, "SRC_RAID"},

    {SRC_UNDEFINED, "SRC_UNDEFINED"}};

enum ChatChannelId
{
    GENERAL = 1,
    TRADE = 2,
    LOCAL_DEFENSE = 22,
    WORLD_DEFENSE = 23,
    LOOKING_FOR_GROUP = 26,
    GUILD_RECRUITMENT = 25,
};

enum RoguePoisonId
{
    INSTANT_POISON = 6947,
    INSTANT_POISON_II = 6949,
    INSTANT_POISON_III = 6950,
    INSTANT_POISON_IV = 8926,
    INSTANT_POISON_V = 8927,
    INSTANT_POISON_VI = 8928,
    INSTANT_POISON_VII = 21927,
    INSTANT_POISON_VIII = 43230,
    INSTANT_POISON_IX = 43231,
    DEADLY_POISON = 2892,
    DEADLY_POISON_II = 2893,
    DEADLY_POISON_III = 8984,
    DEADLY_POISON_IV = 8985,
    DEADLY_POISON_V = 20844,
    DEADLY_POISON_VI = 22053,
    DEADLY_POISON_VII = 22054,
    DEADLY_POISON_VIII = 43232,
    DEADLY_POISON_IX = 43233,
    CRIPPLING_POISON = 3775
};

enum SharpeningStoneId
{
    ROUGH_SHARPENING_STONE = 2862,
    COARSE_SHARPENING_STONE = 2863,
    HEAVY_SHARPENING_STONE = 2871,
    SOLID_SHARPENING_STONE = 7964,
    DENSE_SHARPENING_STONE = 12404,
    ELEMENTAL_SHARPENING_STONE = 18262,
    FEL_SHARPENING_STONE = 23528,
    ADAMANTITE_SHARPENING_STONE = 23529
};

enum WeightstoneId
{
    ROUGH_WEIGHTSTONE = 3239,
    COARSE_WEIGHTSTONE = 3240,
    HEAVY_WEIGHTSTONE = 3241,
    SOLID_WEIGHTSTONE = 7965,
    DENSE_WEIGHTSTONE = 12643,
    FEL_WEIGHTSTONE = 28420,
    ADAMANTITE_WEIGHTSTONE = 28421
};

enum WizardOilId
{
    MINOR_WIZARD_OIL = 20744,
    LESSER_WIZARD_OIL = 20746,
    WIZARD_OIL = 20750,
    BRILLIANT_WIZARD_OIL = 20749,
    SUPERIOR_WIZARD_OIL = 22522
};

enum ManaOilId
{
    MINOR_MANA_OIL = 20745,
    LESSER_MANA_OIL = 20747,
    BRILLIANT_MANA_OIL = 20748,
    SUPERIOR_MANA_OIL = 22521
};

enum class BotTypeNumber : uint8
{
    ACTIVITY_TYPE_NUMBER = 1,
    GROUPER_TYPE_NUMBER = 2,
    GUILDER_TYPE_NUMBER = 3,
    TURN_TYPE_NUMBER = 4,
};

enum class GrouperType : uint8
{
    SOLO = 0,
    MEMBER = 1,
    LEADER_2 = 2,
    LEADER_3 = 3,
    LEADER_4 = 4,
    LEADER_5 = 5,
    RAIDER_10 = 10,
    RAIDER_MAX = 25
};

enum class GuilderType : uint8
{
    SOLO = 0,
    TINY = 30,
    SMALL = 50,
    MEDIUM = 70,
    LARGE = 120,
    VERY_LARGE = 250
};

enum ActivityType
{
    GRIND_ACTIVITY = 1,
    RPG_ACTIVITY = 2,
    TRAVEL_ACTIVITY = 3,
    OUT_OF_PARTY_ACTIVITY = 4,
    PACKET_ACTIVITY = 5,
    DETAILED_MOVE_ACTIVITY = 6,
    PARTY_ACTIVITY = 7,
    REACT_ACTIVITY = 8,
    ALL_ACTIVITY = 9,

    MAX_ACTIVITY_TYPE
};

enum BotRoles : uint8
{
    BOT_ROLE_NONE = 0x00,
    BOT_ROLE_TANK = 0x01,
    BOT_ROLE_HEALER = 0x02,
    BOT_ROLE_DPS = 0x04
};

enum HUNTER_TABS
{
    HUNTER_TAB_BEAST_MASTERY,
    HUNTER_TAB_MARKSMANSHIP,
    HUNTER_TAB_SURVIVAL,
};

enum ROGUE_TABS
{
    ROGUE_TAB_ASSASSINATION,
    ROGUE_TAB_COMBAT,
    ROGUE_TAB_SUBTLETY,
};

enum PRIEST_TABS
{
    PRIEST_TAB_DISCIPLINE,
    PRIEST_TAB_HOLY,
    PRIEST_TAB_SHADOW,
};

enum DEATH_KNIGHT_TABS
{
    DEATH_KNIGHT_TAB_BLOOD,
    DEATH_KNIGHT_TAB_FROST,
    DEATH_KNIGHT_TAB_UNHOLY,
};

enum DRUID_TABS
{
    DRUID_TAB_BALANCE,
    DRUID_TAB_FERAL,
    DRUID_TAB_RESTORATION,
};

enum MAGE_TABS
{
    MAGE_TAB_ARCANE,
    MAGE_TAB_FIRE,
    MAGE_TAB_FROST,
};

enum SHAMAN_TABS
{
    SHAMAN_TAB_ELEMENTAL,
    SHAMAN_TAB_ENHANCEMENT,
    SHAMAN_TAB_RESTORATION,
};

enum PALADIN_TABS
{
    PALADIN_TAB_HOLY,
    PALADIN_TAB_PROTECTION,
    PALADIN_TAB_RETRIBUTION,
};

enum WARLOCK_TABS
{
    WARLOCK_TAB_AFFLICTION,
    WARLOCK_TAB_DEMONOLOGY,
    WARLOCK_TAB_DESTRUCTION,
};

enum WARRIOR_TABS
{
    WARRIOR_TAB_ARMS,
    WARRIOR_TAB_FURY,
    WARRIOR_TAB_PROTECTION,
};

/// The name of the trigger for each opcode.
struct PacketHandler
{
    /// `canWait`: the packet can stay until the bot has time for it.
    PacketHandler(char const* trigger, bool canWait = false) : trigger(trigger), canWait(canWait) {}

    std::string trigger;
    // Each packet of this kind counts, not only the newest one.
    bool canWait;
};

using PacketHandlers = std::unordered_map<uint16, PacketHandler>;

/// Keeps the packets for a bot until its turn, and then gives them to the triggers.
class PacketHandlingHelper
{
public:
    /// Only for the opcodes in this list.
    explicit PacketHandlingHelper(PacketHandlers const& handlers) : handlers(handlers) {}

    /// Gives the packets to the triggers. What has no time now stays for the next turn.
    void Handle(ExternalEventHelper& helper);
    /// Keeps a packet, when there is a trigger for it. Safe from every thread.
    void AddPacket(WorldPacket const& packet);

private:
    PacketHandlers const& handlers;
    std::vector<WorldPacket> queue;
    // The player of a bot can be on another map, and its thread adds the packets of that player.
    std::mutex queueLock;
};

/// An order in the chat that waits for the turn of the bot.
class ChatCommandHolder
{
public:
    /// An order of this player. `time`: not before this time.
    ChatCommandHolder(std::string const command, ObjectGuid owner, PlayerbotSecurityLevel requiredLevel,
                      uint32 type = CHAT_MSG_WHISPER, time_t time = 0)
        : command(command), owner(owner), requiredLevel(requiredLevel), type(type), time(time)
    {
    }
    /// A copy of an order.
    ChatCommandHolder(ChatCommandHolder const& other)
        : command(other.command),
          owner(other.owner),
          requiredLevel(other.requiredLevel),
          type(other.type),
          time(other.time)
    {
    }

    /// The text of the order.
    std::string const& GetCommand() { return command; }
    /// Who gave it.
    ObjectGuid GetOwnerGuid() { return owner; }
    /// What that player must be allowed to do.
    PlayerbotSecurityLevel GetRequiredLevel() { return requiredLevel; }
    /// In which kind of chat it came.
    uint32& GetType() { return type; }
    /// Not before this time.
    time_t& GetTime() { return time; }

    /// For another order with the same name. Not longer than `maxTime`, in milliseconds.
    bool CanStillWait(uint32 maxTime)
    {
        if (!waitsSince)
        {
            waitsSince = getMSTime();
        }

        return GetMSTimeDiffToNow(waitsSince) < maxTime;
    }

private:
    std::string const command;
    ObjectGuid owner;
    PlayerbotSecurityLevel requiredLevel;  // what the sender needed when the command was accepted
    uint32 type;
    time_t time;
    uint32 waitsSince{0};
};

/// The AI of one bot: its turn, its state, casting spells, and talking with its player.
class PlayerbotAI : public PlayerbotAIBase
{
    // Consumes queued chat commands from FindReaction(); needs HandleCommands().
    friend class ReactionEngine;

public:
    /// Without a bot. Only for classes that build on it.
    PlayerbotAI();
    /// Makes the engines and all values of this bot.
    PlayerbotAI(Player* bot);
    /// Frees the engines and the values.
    virtual ~PlayerbotAI();

    /// The turn of the bot. `elapsed`: milliseconds since the last update. `minimal`: only the most important things.
    void UpdateAI(uint32 elapsed, bool minimal = false) override;
    /// What the bot does in its turn: orders, packets, and then one action.
    void UpdateAIInternal(uint32 elapsed, bool minimal = false) override;
    /// What cannot wait for the turn.
    /// @return true while the bot is busy with it
    bool UpdateAIReaction(uint32 elapsed, bool minimal, bool canControlSelf);
    /// The engine of its state: fight, no fight, or dead.
    Engine* GetCurrentEngine() const { return currentEngine; }
    /// The bot does nothing else during the time of this action.
    void SetActionDuration(Action const* action);
    using PlayerbotAIBase::SetActionDuration;

    /// Answers another program or the console: state, position, target, health and so on.
    std::string const HandleRemoteCommand(std::string const command);
    /// An order in the chat, for the turn of the bot.
    void HandleCommand(uint32 type, std::string const text, Player* fromPlayer);
    // From and to the player of the bot, and to the bot itself. All bots handle the same packets.
    static PacketHandlers const MASTER_INCOMING_PACKETS;
    static PacketHandlers const MASTER_OUTGOING_PACKETS;
    static PacketHandlers const BOT_OUTGOING_PACKETS;

    /// Looks at a packet that the client of the bot would get. Most wait for its turn.
    void HandleBotOutgoingPacket(WorldPacket const& packet);
    /// A packet that the client of its player sent.
    void HandleMasterIncomingPacket(WorldPacket const& packet);
    /// A packet that the client of its player gets.
    void HandleMasterOutgoingPacket(WorldPacket const& packet);
    /// Runs `function` in the world thread (see WorldThread.h): at once when the bot is there already, or else after
    /// this update of the maps, when the bot is still in the world. So it may not keep pointers.
    void RunInWorldThread(std::function<void(Player*)> function);
    /// For the start of an action. False: the bot is in the world thread and the action goes on. True: the action runs
    /// there later, with the same event.
    bool RunActionInWorldThread(std::string const& name, Event const& event);
    /// For an order in the chat. The chat code of the core still uses the bot and its group.
    void DoActionLater(std::string const& name);
    /// Puts an order at the end of the list, as if the player gave it again: for one that has to wait.
    void OrderAgain(std::string const& order, Player* player);

    /// Ends a teleport, as the client of a player does after the loading screen.
    void HandleTeleportAck();
    /// Takes other strategies when the bot has come into a battleground, or out of it.
    void UpdateBattlegroundStrategies();
    /// Teleports the bot. `resetAI`: it forgets what it was busy with.
    void TeleportTo(WorldLocation loc, bool resetAI = false);
    /// Changes to the engine of this state.
    void ChangeEngine(BotState type);
    /// Changes to the engine for fights, and remembers when the fight began.
    void ChangeEngineOnCombat();
    /// Changes to the engine for the time after a fight.
    void ChangeEngineOnNonCombat();
    /// Chooses the engine, and lets it do one action.
    void DoNextAction(bool minimal = false);
    /// Does this action now, whatever the triggers say. `silent`: it does not tell when it fails.
    virtual bool DoSpecificAction(std::string const name, Event event = Event(), bool silent = false,
                                  std::string const qualifier = "");
    /// Adds or removes strategies, such as "+aoe,-pull".
    void ChangeStrategy(std::string const name, BotState type);
    /// Takes all strategies of this engine away.
    void ClearStrategies(BotState type);
    /// Gives this engine the strategies that it had at the beginning.
    void SelectiveResetStrategies(BotState type);
    /// The names of the strategies that are on.
    std::vector<std::string> GetStrategies(BotState type);
    /// The strategy with this name, or nullptr when it is off.
    Strategy* GetStrategy(std::string const name, BotState type);
    /// Adds the strategy for this dungeon or raid, and takes the one of the last away.
    void ApplyInstanceStrategies(uint32 mapId, bool tellMaster = false);
    /// Whether this dungeon or raid has a strategy of its own.
    [[nodiscard]] bool HasInstanceScript() const { return _hasInstanceScript; }
    /// Is the bot in a dungeon for five?
    bool IsInNonRaidDungeon() const;
    /// Has a strategy targets that the bot must leave alone?
    bool HasTargetExclusions() const;
    /// Lets a healer make damage too, but not on the maps that the settings forbid.
    void EvaluateHealerDpsStrategy();
    /// Has one of the engines a strategy of this kind?
    bool ContainsStrategy(StrategyType type);
    /// Is this strategy on in the engine of this state?
    bool HasStrategy(std::string const name, BotState type);
    /// Fight, no fight, or dead.
    BotState GetState() { return currentState; };
    /// `load`: put the changes of its player on top again.
    void ResetStrategies(bool load = false);
    /// Makes the lists of triggers and actions of the engine in use again.
    void ReInitCurrentEngine();
    /// `keepsOrders`: what a player said a moment ago still counts, such as "summon" and then "stay".
    void Reset(bool full = false, bool keepsOrders = false);
    /// Leaves the group.
    void LeaveOrDisbandGroup();
    /// Is this player a tank? `bySpec`: look only at the talents, not at the strategies of a bot.
    static bool IsTank(Player* player, bool bySpec = false);
    /// Of a dungeon, a raid or the world.
    static bool IsBoss(Unit const* unit);
    /// Is this player a healer? `bySpec`: look only at the talents.
    static bool IsHeal(Player* player, bool bySpec = false);
    /// Whether a character of a player is in this group. Also one who is away: two minutes after that the core gives
    /// the lead to a bot.
    static bool HasPlayer(Group const* group);
    /// Does this player make damage, and not tank or heal? `bySpec`: look only at the talents.
    static bool IsDps(Player* player, bool bySpec = false);
    /// Does this player fight from a distance? `bySpec`: look only at the talents.
    static bool IsRanged(Player* player, bool bySpec = false);
    /// Does this player fight next to the enemy? `bySpec`: look only at the talents.
    static bool IsMelee(Player* player, bool bySpec = false);
    /// Does this player fight from a distance, and with spells?
    static bool IsCaster(Player* player, bool bySpec = false);
    /// Does this player make damage from a distance?
    static bool IsRangedDps(Player* player, bool bySpec = false);
    /// STRATEGY_TYPE_TANK, HEAL, DPS and RANGED, from the talents and auras. Only in the thread of the player.
    static uint32 GetRolesByBuild(Player* player);
    /// Does this player use combo points now: a rogue, or a druid in cat form?
    static bool IsCombo(Player* player);
    /// With `player`: a member on another map only counts when it has the role in the raid frame.
    static ObjectGuid GetMainTankGuid(Group* group, Player const* player = nullptr);
    /// Is this the main tank of its group? Without a group: is it a tank?
    static bool IsMainTank(Player* player);
    /// Did somebody mark this player as the main tank of its group?
    static bool IsExplicitMainTank(Player* player);
    /// Is this the first tank among the bots of the group?
    static bool IsBotMainTank(Player* player);
    /// How many tanks its group has.
    static uint32 GetGroupTankNum(Player* player);
    /// Is this a tank, but not the main tank?
    static bool IsAssistTank(Player* player);
    /// Is this the tank with this number, the main tank not counted? Assistants of the raid come first.
    static bool IsAssistTankOfIndex(Player* player, uint8 index, bool indexLivingOnly = false);
    /// Is this the healer with this number? Assistants of the raid come first.
    static bool IsAssistHealOfIndex(Player* player, uint8 index, bool indexLivingOnly = false);
    /// Is this the damage dealer from a distance with this number? Assistants of the raid come first.
    static bool IsAssistRangedDpsOfIndex(Player* player, uint8 index, bool indexLivingOnly = false);
    /// Does this creature attack the bot, or a tank of its group?
    bool HasAggro(Unit* unit);
    /// Does something slow this unit, or hold it at its place?
    bool IsMovementImpaired(Unit* unit);
    /// The number of this tank among the assistants of the raid, -1 when it is none.
    static int32 GetAssistTankIndex(Player* player);
    /// The number of this player in the group of the bot, or -1.
    int32 GetGroupSlotIndex(Player* player);
    /// The number of this player among those who fight from a distance, or -1.
    int32 GetRangedIndex(Player* player);
    /// The number of this player among those of its class, or -1.
    int32 GetClassIndex(Player* player, uint8 cls);
    /// The number of this player among the damage dealers from a distance, or -1.
    int32 GetRangedDpsIndex(Player* player);

    /// This creature on the map of the bot, or nullptr.
    Creature* GetCreature(ObjectGuid guid);
    /// This unit on the map of the bot, or nullptr.
    Unit* GetUnit(ObjectGuid guid);
    /// This player on the map of the bot, or nullptr.
    Player* GetPlayer(ObjectGuid guid);
    /// The living creature of this place in the database, or nullptr.
    static Unit* GetUnit(CreatureData const* creatureData);
    /// This object on the map of the bot, or nullptr.
    GameObject* GetGameObject(ObjectGuid guid);
    // static GameObject* GetGameObject(GameObjectData const* gameObjectData);
    /// This creature, object or player on the map of the bot, or nullptr.
    WorldObject* GetWorldObject(ObjectGuid guid);
    /// Everybody in the group: players and bots.
    std::vector<Player*> GetAllPlayersInGroup();
    /// Only the players in the group, not the bots.
    std::vector<Player*> GetRealPlayersInGroup();
    /// The area in which the bot is.
    AreaTableEntry const* GetCurrentArea();
    /// The zone in which the bot is.
    AreaTableEntry const* GetCurrentZone();
    /// The name of this area in the language of the server.
    static std::string GetLocalizedAreaName(AreaTableEntry const* entry);
    /// The name of this creature in the language of the server.
    static std::string GetLocalizedCreatureName(uint32 entry);
    /// The name of this object in the language of the server.
    static std::string GetLocalizedGameObjectName(uint32 entry);
    static constexpr size_t MAX_CHAT_MESSAGE_BYTES = 255;
    /// Tells its player a text, and looks at them.
    bool TellMaster(std::ostringstream& stream, PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    /// Tells its player a text, and looks at them.
    bool TellMaster(std::string const text, PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    /// Tells its player a text.
    bool TellMasterNoFacing(std::ostringstream& stream,
                            PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    /// Tells its player a text.
    bool TellMasterNoFacing(std::string const text,
                            PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    /// Tells its player that something went wrong. Not with the strategy "silent".
    bool TellError(std::string const text, PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    /// likePlayer: with the packet that a client sends, so that the other bots hear it too (from cmangos).
    bool SayToGuild(std::string const& msg, bool likePlayer = false);
    /// Says something in the channel "World".
    bool SayToWorld(std::string const& msg);
    /// Says something in this channel.
    bool SayToChannel(std::string const& msg, ChatChannelId const& chanId);
    /// Says something to its group. `likePlayer`: with the packet that a client sends.
    bool SayToParty(std::string const& msg, bool likePlayer = false);
    /// Says something to its raid.
    bool SayToRaid(std::string const& msg);
    /// Shouts. `likePlayer`: with the packet that a client sends.
    bool Yell(std::string const& msg, bool likePlayer = false);
    /// Says something to those around it. `likePlayer`: with the packet that a client sends.
    bool Say(std::string const& msg, bool likePlayer = false);
    /// Whispers to this player.
    bool Whisper(std::string const& msg, std::string const& receiverName);
    /// The language of its side.
    Language GetLanguage() const;
    /// The world thread handles it as it does for a player. The target is the player of a whisper or the channel.
    void SendChatPacket(ChatMsg type, std::string msg, std::string const& target = "");
    /// The part that talks through an AI service.
    AiChat& GetAiChat();
    /// Does the bot talk with a creature through the AI service now?
    [[nodiscard]] bool IsTalkingToCreature() const;

    /// A cast of the bot stopped too early: sets the waiting time that belongs to it.
    void SpellInterrupted(uint32 spellid);
    /// Asks to stop the cast in the next turn.
    void RequestSpellInterrupt();
    /// Ends an effect on the bot, by the name of its spell.
    void RemoveAura(std::string const name);
    /// Goes back to its own shape.
    void RemoveShapeshift();
    /// Only when the form does not allow the spell. A stance of a warrior stays.
    void LeaveFormFor(SpellInfo const* spellInfo);
    /// Waits until this spell is ready, or its channel is over.
    void WaitForSpellCast(Spell* spell);
    /// Makes the sound of an emote.
    bool PlaySound(uint32 emote);
    /// Does an emote, now and then towards its player.
    bool PlayEmote(uint32 emote);
    /// Shows a place on the small map of the group.
    void Ping(float x, float y);
    /// A poison in its bags that it can use.
    Item* FindPoison() const;
    /// Whether the ammunition in use fits the weapon. False without a ranged weapon.
    bool HasUsableAmmo() const;
    /// A box in its bags that it can open.
    Item* FindOpenableItem() const;
    /// Something like a clam in its bags, that it can open.
    Item* FindOpenJunkItem() const;
    /// A locked box in its bags for which its lockpicking is good enough.
    Item* FindLockedItem() const;
    /// This consumable in its bags, or nullptr.
    Item* FindConsumable(uint32 itemId) const;
    /// The best sharpening stone or weight in its bags for this weapon.
    Item* FindStoneFor(Item* weapon) const;
    /// The best oil in its bags for this weapon.
    Item* FindOilFor(Item* weapon) const;
    /// The best deadly poison in its bags.
    Item* FindDeadlyPoison() const { return FindHighestRankPoison(true); }
    /// The best instant poison in its bags.
    Item* FindInstantPoison() const { return FindHighestRankPoison(false); }
    /// Uses an item on a target of any kind.
    void ImbueItem(Item* item, uint32 targetFlag, ObjectGuid targetGUID);
    /// Uses an item on another one that the bot wears.
    void ImbueItem(Item* item, uint8 targetInventorySlot);
    /// Uses an item on somebody.
    void ImbueItem(Item* item, Unit* target);
    /// Uses an item on the bot itself.
    void ImbueItem(Item* item);
    /// How many of its group are near, itself included.
    int32 GetNearGroupMemberCount(float dis = sPlayerbotAIConfig.SightDistance);

    /// Can the bot cast this spell on the target now?
    virtual bool CanCastSpell(std::string const name, Unit* target, Item* itemTarget = nullptr);
    /// How far a spell of the bot reaches, with its talents and its weapon, or 0 for one without a range or in melee. A
    /// player can make it shorter ("range spell", and "range heal" for one on a friend).
    float GetSpellReach(std::string const& name, Unit* target);
    /// Whether the bot is on its walk to this target for a spell. It can end that walk and cast, once in range.
    bool IsWalkToCastAt(Unit* target);
    /// Casts this spell on the target.
    virtual bool CastSpell(std::string const name, Unit* target, Item* itemTarget = nullptr);
    /// Does the bot know this spell?
    virtual bool HasSpell(std::string const spellName) const;
    /// Has this unit an aura with this name? `checkIsOwner`: only one of the bot. `maxAmount`: with this many charges
    /// or stacks.
    virtual bool HasAura(std::string const spellName, Unit* player, bool maxStack = false, bool checkIsOwner = false,
                         int maxAmount = -1, bool checkDuration = false);
    /// Has this unit one of these auras? The list of names ends with nullptr.
    virtual bool HasAnyAuraOf(Unit* player, ...);

    /// Does this unit cast something that this spell can interrupt?
    virtual bool IsInterruptableSpellCasting(Unit* player, std::string const spell);
    /// Does this unit cast something that this spell can interrupt?
    bool IsInterruptableSpellCasting(Unit* target, uint32 spellId);
    /// With a maximum: only auras that never last longer than this many milliseconds.
    virtual bool HasAuraToDispel(Unit* player, uint32 dispelType, int32 maxDuration = 0);
    /// Can the bot cast this spell on the target now?
    bool CanCastSpell(uint32 spellid, Unit* target, bool checkHasSpell = true, Item* itemTarget = nullptr,
                      Item* castItem = nullptr);
    /// Can the bot cast this spell on this object now?
    bool CanCastSpell(uint32 spellid, GameObject* goTarget, bool checkHasSpell = true, Item* castItem = nullptr);
    /// Can the bot cast this spell on this place now?
    bool CanCastSpell(uint32 spellid, float x, float y, float z, bool checkHasSpell = true, Item* itemTarget = nullptr);

    /// The aura with this name on the unit, or nullptr. `checkIsOwner`: only one of the bot.
    Aura* GetAura(std::string const spellName, Unit* unit, bool checkIsOwner = false, bool checkDuration = false,
                  int checkStack = -1);
    /// Casts this spell on the target.
    bool CastSpell(uint32 spellId, Unit* target, Item* itemTarget = nullptr);
    /// Casts this spell on a place.
    bool CastSpell(uint32 spellId, float x, float y, float z, Item* itemTarget = nullptr);
    /// Can this effect be taken away with this kind of dispel, and is it worth it?
    bool canDispel(SpellInfo const* spellInfo, uint32 dispelType);

    /// Can the vehicle of the bot cast this spell on the target now?
    bool CanCastVehicleSpell(uint32 spellid, Unit* target);
    /// Lets the vehicle of the bot cast this spell on the target.
    bool CastVehicleSpell(uint32 spellId, Unit* target);
    /// Lets the vehicle of the bot cast this spell on a place.
    bool CastVehicleSpell(uint32 spellId, float x, float y, float z);
    /// Is the bot in a vehicle, and may it do there what is asked for: steer, cast, attack or turn?
    bool IsInVehicle(bool canControl = false, bool canCast = false, bool canAttack = false, bool canTurn = false,
                     bool fixed = false);

    /// The average level of the items that this player wears.
    uint32 GetEquipGearScore(Player* player);
    // uint32 GetEquipGearScore(Player* player, bool withBags, bool withBank);
    /// One number for the level and the quality of all that this player wears. `topN`: only the best ones, 0 = all.
    static uint32 GetMixedGearScore(Player* player, bool withBags, bool withBank, uint32 topN = 0);
    /// Has the bot learned this skill?
    bool HasSkill(SkillType skill);
    /// What somebody may say who is not the master. For the character of a player only questions.
    bool IsAllowedCommand(std::string const text, Player* from = nullptr);
    /// The distance of this kind, such as "follow" or "spell": as its player ordered, or from the settings.
    float GetRange(std::string type);
    /// Is the target near enough for this spell? For a spell around the bot: within its area.
    bool IsInSpellReach(std::string const& spell, Unit* target);

    /// The character that this AI plays.
    Player* GetBot() { return bot; }
    /// The player or bot that this bot follows, or nullptr.
    Player* GetMaster() { return master; }
    /// Somebody in the group whom the bot should follow, or nullptr.
    Player* FindNewMaster();

    /// The bot of a player who is online: an altbot or an addclass bot.
    bool IsAltBot();
    /// Whether an order of this player can cost the bot its things, its guild or its rank. The bots of the server only
    /// do that for an admin.
    bool GivesThingsTo(Player* player);
    /// Is its master a person with a game client?
    bool HasGameClientMaster();
    /// A dead or a paused bot does not move, a battleground or a flight takes its time, and a fisher stands at water.
    bool HasReasonToStandStill();
    /// "follow" or "wander".
    bool HasFollowStrategy();
    /// Is its player further away than this, or on another map of the open world?
    bool IsFarFromPlayer(float range);
    /// The leader of its group, or its master.
    Player* GetGroupLeader();
    /// Whom the bot walks behind: its master, or another member of the group ("follow target").
    Player* GetFollowTarget();
    /// A number from 0 to 99 that always stays the same for a bot, with another one for each purpose.
    static uint32 GetFixedNumber(ObjectGuid guid, BotTypeNumber type);
    /// With how many the bot likes to play. Each bot has its own fixed answer.
    GrouperType GetGrouperType();
    /// How big a guild the bot likes. Each bot has its own fixed answer.
    GuilderType GetGuilderType();
    /// Members with a low rank leave a smaller guild already (cmangos).
    uint32 GetMaxPreferredGuildSize();
    /// Is a player within this range of the place?
    bool HasPlayerNearby(WorldPosition* pos, float range = sPlayerbotAIConfig.ReactDistance);
    /// Is a player within this range of the bot?
    bool HasPlayerNearby(float range = sPlayerbotAIConfig.ReactDistance);
    /// See BotActivity.
    bool AllowActivity(ActivityType activityType = ALL_ACTIVITY, bool checkNow = false);
    /// Is the bot active now, or paused?
    bool IsActivityAllowedCached() const;
    /// Is a player near, in its zone, its group or its battleground? See BotActivity.
    bool IsNeededByPlayer() const;
    /// Makes a paused bot active at once.
    void WakeUp();
    /// Is the bot active for long enough after its pause?
    bool HasRested() const;

    /// Check if player is safe to use.
    bool IsSafe(Player* player);
    /// Is this object there, and on the same map as the bot?
    bool IsSafe(WorldObject* obj);
    /// In which kind of chat this message came.
    static ChatChannelSource GetChatChannelSource(uint32 type, std::string const& channelName);

    /// Is this place near enough for a player of a low level?
    bool StarterLevelDistanceCheck(Player* player, WorldLocation const& loc, bool fromStartUp = false);

    /// May the bot do this without paying for it? By the settings, or by an order.
    bool HasCheat(BotCheatMask mask);
    /// What only this bot may do without paying for it.
    BotCheatMask GetCheat() { return cheatMask; }
    /// Sets what only this bot may do without paying for it.
    void SetCheat(BotCheatMask mask) { cheatMask = mask; }

    /// "wait": also the begin of a fight does not end it (from cmangos).
    void Wait(uint32 time)
    {
        _isWaiting = true;
        SetNextCheckDelay(time);
    }
    /// Gives the bot another master. A new player starts without the orders of the last one.
    void SetMaster(Player* newMaster);
    /// The player whom it follows logs out. Until they are back it can follow another one.
    void LoseMaster();
    /// A player of its group logs in. Is it the one to follow now: because the bot has nobody, or because it lost this
    /// one only by their logout? Not when it follows the leader of the group by now.
    bool ShouldFollowAgain(Player* player) const;
    /// All values, triggers and actions of this bot.
    AiObjectContext* GetAiObjectContext() { return aiObjectContext; }
    /// Turns texts and links of the chat into items, spells and so on.
    ChatHelper* GetChatHelper() { return &chatHelper; }
    /// Is this player of the other side?
    bool IsOpposing(Player* player);
    /// Are these two races of different sides?
    static bool IsOpposing(uint8 race1, uint8 race2);
    /// Decides who may give orders to this bot.
    PlayerbotSecurity* GetSecurity() { return &security; }

    /// Can the bot walk now: not stunned, afraid, dead or on a flight?
    bool CanMove();
    /// Every flight with a flight master starts here.
    bool StartTaxi(std::vector<uint32> const& nodes, Creature* flightMaster, uint32 spell = 0);
    /// The time in ms until the bot is at the end of its move, 0 when it does not move.
    uint32 GetMoveTimeLeft() const;
    // This long (in ms) before the end of a part of its way a bot looks for the next part. So it does not stand still
    // between the two.
    static constexpr uint32 NEXT_PART_TIME = 400;
    /// The target that the bot could not reach. It does not help against it again for a minute.
    void SetStuckDroppedTarget(ObjectGuid guid);
    /// Did the bot give up this target a short while ago, because it could not reach it?
    bool IsStuckDroppedTarget(ObjectGuid guid) const;
    /// On a flying mount, more than this above the ground. In the air, cmangos (10 yards) does not attack or dismount.
    bool IsAirborne(float height = 10.0f) const;
    /// Straight down to the ground. The mount stays. False when there is no ground.
    bool LandMount();
    /// Also with only its feet in the water. Unit::isSwimming tells whether the bot swims.
    bool TouchesWater() const;
    /// Is there a real player in its guild?
    bool IsInRealGuild();
    static std::vector<std::string> dispel_whitelist;
    /// Are these names the same, in any case?
    bool EqualLowercaseName(std::string s1, std::string s2);
    /// Can the bot put this item on this slot? As in the core, but with all levels allowed that the settings give.
    InventoryResult CanEquipItem(uint8 slot, uint16& dest, Item* pItem, bool swap, bool not_loading = true) const;
    /// An item to try on, that nobody gets. It has no number (cmangos CreateTempItem): the counter of the core for the
    /// numbers of items has no lock, and bots on all maps try on thousands of items.
    static std::unique_ptr<Item> CreateTrialItem(uint32 itemId, Player* owner);
    /// The slot for this item, or NULL_SLOT. `swap`: also one with something in it.
    uint8 FindEquipSlot(ItemTemplate const* proto, uint32 slot, bool swap) const;
    /// All that the bot wears and has in its bags.
    std::vector<Item*> GetInventoryAndEquippedItems();
    /// All that the bot has in its bags.
    std::vector<Item*> GetInventoryItems();
    /// How many of this item the bot has in its bags.
    uint32 GetInventoryItemsCountWithId(uint32 itemId);

    /**
     * Consolidate all stackable items in the bot's bags: merge partial stacks of the same
     * entry into the fullest stacks until at most one partial stack remains per entry
     * (the client's "Consolidate" button; WotLK has no server-side equivalent). Uses the
     * core's SwapItem merge path, so no quest/progress hooks fire for moved stacks.
     */
    void ConsolidateItems();
    /// Has the bot this item in its bags?
    bool HasItemInInventory(uint32 itemId);
    /// The quests in its log that need this item, and how many of it.
    std::vector<std::pair<Quest const*, uint32>> GetCurrentQuestsRequiringItemId(uint32 itemId);
    /// The time between two turns, in milliseconds: shorter with a player, in a dungeon and in a fight.
    uint32 GetReactDelay();

    /// The quests in its log that are not done yet.
    std::vector<Quest const*> GetCurrentIncompleteQuests();
    /// The numbers of all quests in its log.
    std::set<uint32> GetAllCurrentQuestIds();
    /// Calls the pet back.
    void PetFollow();
    /// How much more an item of this quality counts.
    static float GetItemScoreMultiplier(ItemQualities quality);
    /// Is this a spell that heals?
    static bool IsHealingSpell(uint32 spellFamilyName, flag96 spellFamilyFlags);
    /// The family of the spells of this class.
    static SpellFamilyNames Class2SpellFamilyName(uint8 cls);
    NewRpgInfo rpgInfo;
    /// How the last fight began, for the log line of a death.
    struct FightStart
    {
        uint32 health{0};  // percent
        uint32 mana{0};    // percent, 0 without mana
        uint32 kills{0};   // progressKills at that time
    };
    FightStart fightStart;
    /// Write a line to the log when the bot has not moved for some minutes. An action that succeeds without an effect
    /// can hold a bot in its place, and nothing else shows which one it is.
    void LogStandingStill();
    WorldLocation stillPosition;
    uint32 stillSince{0};
    NewRpgStatistic rpgStatistic;
    std::unordered_set<uint32> countedQuestCompletions;
    /// Counts a new quest for the statistics.
    void RecordQuestAccepted(uint32 questId);
    /// Counts a quest that is done, for the statistics.
    void RecordQuestCompleted(uint32 questId);
    /// Counts a quest that was handed in, for the statistics.
    void RecordQuestRewarded(uint32 questId);
    /// Counts a quest that left the log, for the statistics.
    void RecordQuestDropped(uint32 questId, QuestDropReason reason);
    /// Counts a quest that the bot gave up, for the statistics.
    void RecordQuestAbandoned(uint32 questId, QuestAbandonReason reason);
    // A quest that failed is left alone for some time, like a travel target of cmangos in cooldown.
    // The quests in the log, and when CleanQuestLog saw each for the first time.
    std::unordered_map<uint32, time_t> questsSince;
    /// Leaves this quest alone for some seconds.
    void BlockQuest(uint32 questId, uint32 seconds);
    /// Does the bot leave this quest alone now?
    bool IsQuestBlocked(uint32 questId) const;
    /// Leaves the quest giver at this place alone for some seconds.
    void BlockQuestGiver(WorldPosition const& pos, uint32 seconds);
    /// Does the bot leave the quest giver at this place alone now?
    bool IsQuestGiverBlocked(WorldPosition const& pos) const;
    /// When a stuck trigger freed the bot for the last time, by the name of the trigger.
    void MarkFreed(std::string const& trigger);
    /// Did this trigger free the bot less than so many seconds ago?
    bool WasFreedWithin(std::string const& trigger, time_t seconds) const;
    uint32 progressKills = 0;      // kills with credit, for the "progress" value
    uint32 creatureDeathTime = 0;  // getMSTime of the last death by a creature, for `rndbot stats`
    time_t bgReleaseAttemptTime = 0;
    ForceRebuffState forceRebuff;
    bool _hasInstanceScript = false;
    // False when the database has no settings of this bot, so a reset has nothing to remove (PlayerbotRepository).
    bool hasStoredSettings = true;

    /// Schedules a callback to run once after <delayMs> milliseconds, unless this AI is gone by then: a player can turn
    /// its own bot AI off, and the callback may use an action of it.
    void AddTimedEvent(std::function<void()> callback, uint32 delayMs);

private:
    /// Notes the level of an item for the slot to which it belongs.
    static void _fillGearScoreData(Player* player, Item* item, std::vector<uint32>* gearScore, uint32& twoHandScore,
                                   bool mixed = false);
    /// May the bot say something to its master now?
    bool IsTellAllowed(PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    /// Looks for another master when the old one is gone, and follows them.
    void UpdateAIGroupMaster();
    /// The first item in its bags for which the check says yes.
    Item* FindItemInInventory(std::function<bool(ItemTemplate const*)> checkItem) const;
    /// Shows each item in its bags to `visit`, until that says true.
    void ForEachItemInInventory(std::function<bool(Item* item, ItemTemplate const* proto)> visit) const;
    /// The best deadly or instant poison in its bags.
    Item* FindHighestRankPoison(bool deadly) const;
    /// Does the orders that wait in the queue.
    void HandleCommands();
    /// Whether the bot did not do an earlier order of this trigger yet.
    bool IsOrderWaiting(Trigger* trigger);
    /// Listens to what others said since the last turn.
    void HandleHeardChat();
    /// Decides whether to answer this message, and when.
    void ThinkOfAnswer(WorldPacket& packet);
    /// Does the bot want to answer? Nearly always to its name, seldom to other bots.
    bool WantsToAnswer(std::string const& message, uint32 type, bool isBot, bool isMentioned, bool isPaused,
                       ObjectGuid speaker);
    /// Takes an order from the chat, when this player may give it.
    void HandleCommand(uint32 type, std::string const& text, Player& fromPlayer, const uint32 lang = LANG_UNIVERSAL);
    /// Is this unit there, and in the world?
    inline bool IsValidUnit(Unit const* unit) const
    {
        return unit && unit->IsInWorld() && !unit->IsDuringRemoveFromWorld();
    }
    /// Is this player there, in the world, and not on its way to another map?
    inline bool IsValidPlayer(Player const* player) const
    {
        return player && player->GetSession() && player->IsInWorld() && !player->IsDuringRemoveFromWorld() &&
               !player->GetMovementMgr().IsBeingTeleported();
    }

protected:
    Player* bot;
    Player* master;
    uint32 accountId;
    AiObjectContext* aiObjectContext;
    Engine* currentEngine;
    Engine* engines[BOT_STATE_MAX];
    BotState currentState;
    ChatHelper chatHelper;
    std::list<ChatCommandHolder> chatCommands;
    std::list<ChatQueuedReply> chatReplies;
    // What others said near the bot or in its channels, and that it did not read yet.
    std::vector<WorldPacket> heardChat;
    std::mutex heardChatLock;
    // Whether the bot answers at all. Who speaks reads it in another thread.
    std::atomic<bool> listensToChat{false};
    PacketHandlingHelper botOutgoingPacketHandlers{BOT_OUTGOING_PACKETS};
    PacketHandlingHelper masterIncomingPacketHandlers{MASTER_INCOMING_PACKETS};
    PacketHandlingHelper masterOutgoingPacketHandlers{MASTER_OUTGOING_PACKETS};
    CompositeChatFilter chatFilter;
    PlayerbotSecurity security;
    std::map<std::string, time_t> whispers;
    std::pair<ChatMsg, time_t> currentChat;
    static std::set<std::string> unsecuredCommands;
    ReactionEngine* reactionEngine = nullptr;
    bool inCombat = false;
    BotCheatMask cheatMask = BotCheatMask::none;
    uint32 nextTransportCheck = 0;
    uint32 nextMovementFlagsCheck = 0;
    bool spellInterruptRequested = false;
    // Ends with this AI. A delayed function looks at it first (AddTimedEvent).
    std::shared_ptr<bool const> lifetime = std::make_shared<bool const>(true);
    // The battleground that the strategies are made for, or 0 for the world.
    uint32 strategiesBattlegroundId = 0;

private:
    /// A random bot forgets the orders of a player who is no longer in its group: what it may sell, take and wear, and
    /// about its pet.
    void ForgetOldOrders();

    bool _isWaiting{false};
    // The last player that was its master.
    ObjectGuid _orderGiver;
    // Its player who logged out.
    ObjectGuid _lostMaster;
    /// The steps of UpdateAI.
    void ApplyCheats();
    /// Remembers when a fight begins and ends, and wakes the bot up for it.
    void UpdateCombatState();
    /// Looks after the cast that is going on.
    /// @return true when the bot has to wait for it
    bool UpdateCurrentSpell();
    /// Walks, sits and stands like its master, when the master is near.
    void TakeOverPosture(Player* master);
    /// Gets on a ship or a lift when the bot stands on it, and off it again.
    void UpdateTransport(uint32 elapsed);

    std::unique_ptr<BotActivity> _activity;
    std::unique_ptr<AiChat> _aiChat;                                    // only for a bot that uses it
    std::unordered_map<uint32, time_t> _blockedQuests;                  // quest id and the end time of the block
    std::vector<std::pair<WorldPosition, time_t>> _blockedQuestGivers;  // place and the end time of the block
    std::unordered_map<std::string, time_t> _freedAt;                   // name of the stuck trigger and the last time
    ObjectGuid _stuckDroppedTarget;
    uint32 _stuckDroppedTime = 0;
};

#endif
