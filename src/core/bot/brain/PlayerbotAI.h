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

bool IsRealPlayer(Player* player);
bool IsSelfBot(Player* player);
bool IsAlliance(uint8 race);

/// Reads links in the chat: a quest, a spell, an item.
class PlayerbotChatHandler : protected ChatHandler
{
public:
    explicit PlayerbotChatHandler(Player* pMasterPlayer);
    // The functions of ChatHandler for links use strtok. That is not safe here: the bots of different maps update in
    // different threads.
    uint32 extractQuestId(std::string const& str);
    uint32 extractSpellId(std::string const& str);
};

/// Remembers which of many things has the lowest number.
class MinValueCalculator
{
public:
    MinValueCalculator(float def = 0.0f) : param(nullptr), minValue(def) {}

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
    explicit PacketHandlingHelper(PacketHandlers const& handlers) : handlers(handlers) {}

    void Handle(ExternalEventHelper& helper);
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
    ChatCommandHolder(std::string const command, ObjectGuid owner, PlayerbotSecurityLevel requiredLevel,
                      uint32 type = CHAT_MSG_WHISPER, time_t time = 0)
        : command(command), owner(owner), requiredLevel(requiredLevel), type(type), time(time)
    {
    }
    ChatCommandHolder(ChatCommandHolder const& other)
        : command(other.command),
          owner(other.owner),
          requiredLevel(other.requiredLevel),
          type(other.type),
          time(other.time)
    {
    }

    std::string const& GetCommand() { return command; }
    ObjectGuid GetOwnerGuid() { return owner; }
    PlayerbotSecurityLevel GetRequiredLevel() { return requiredLevel; }
    uint32& GetType() { return type; }
    time_t& GetTime() { return time; }

    // For another order with the same name. Not longer than `maxTime`, in milliseconds.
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
    PlayerbotAI();
    PlayerbotAI(Player* bot);
    virtual ~PlayerbotAI();

    void UpdateAI(uint32 elapsed, bool minimal = false) override;
    void UpdateAIInternal(uint32 elapsed, bool minimal = false) override;
    bool UpdateAIReaction(uint32 elapsed, bool minimal, bool canControlSelf);
    Engine* GetCurrentEngine() const { return currentEngine; }
    void SetActionDuration(Action const* action);
    using PlayerbotAIBase::SetActionDuration;

    std::string const HandleRemoteCommand(std::string const command);
    void HandleCommand(uint32 type, std::string const text, Player* fromPlayer);
    // From and to the player of the bot, and to the bot itself. All bots handle the same packets.
    static PacketHandlers const MASTER_INCOMING_PACKETS;
    static PacketHandlers const MASTER_OUTGOING_PACKETS;
    static PacketHandlers const BOT_OUTGOING_PACKETS;

    void HandleBotOutgoingPacket(WorldPacket const& packet);
    void HandleMasterIncomingPacket(WorldPacket const& packet);
    void HandleMasterOutgoingPacket(WorldPacket const& packet);
    // Runs `function` in the world thread (see WorldThread.h): at once when the bot is there already, or else after
    // this update of the maps, when the bot is still in the world. So it may not keep pointers.
    void RunInWorldThread(std::function<void(Player*)> function);
    // For the start of an action. False: the bot is in the world thread and the action goes on. True: the action runs
    // there later, with the same event.
    bool RunActionInWorldThread(std::string const& name, Event const& event);
    // For an order in the chat. The chat code of the core still uses the bot and its group.
    void DoActionLater(std::string const& name);
    // Puts an order at the end of the list, as if the player gave it again: for one that has to wait.
    void OrderAgain(std::string const& order, Player* player);

    void HandleTeleportAck();
    void UpdateBattlegroundStrategies();
    void TeleportTo(WorldLocation loc, bool resetAI = false);
    void ChangeEngine(BotState type);
    void ChangeEngineOnCombat();
    void ChangeEngineOnNonCombat();
    void DoNextAction(bool minimal = false);
    virtual bool DoSpecificAction(std::string const name, Event event = Event(), bool silent = false,
                                  std::string const qualifier = "");
    void ChangeStrategy(std::string const name, BotState type);
    void ClearStrategies(BotState type);
    void SelectiveResetStrategies(BotState type);
    std::vector<std::string> GetStrategies(BotState type);
    Strategy* GetStrategy(std::string const name, BotState type);
    void ApplyInstanceStrategies(uint32 mapId, bool tellMaster = false);
    // Whether this dungeon or raid has a strategy of its own.
    [[nodiscard]] bool HasInstanceScript() const { return _hasInstanceScript; }
    bool IsInNonRaidDungeon() const;
    bool HasTargetExclusions() const;
    void EvaluateHealerDpsStrategy();
    bool ContainsStrategy(StrategyType type);
    bool HasStrategy(std::string const name, BotState type);
    BotState GetState() { return currentState; };
    // `load`: put the changes of its player on top again.
    void ResetStrategies(bool load = false);
    void ReInitCurrentEngine();
    // `keepsOrders`: what a player said a moment ago still counts, such as "summon" and then "stay".
    void Reset(bool full = false, bool keepsOrders = false);
    void LeaveOrDisbandGroup();
    static bool IsTank(Player* player, bool bySpec = false);
    // Of a dungeon, a raid or the world.
    static bool IsBoss(Unit const* unit);
    static bool IsHeal(Player* player, bool bySpec = false);
    // Whether a character of a player is in this group. Also one who is away: two minutes after that the core gives the
    // lead to a bot.
    static bool HasPlayer(Group const* group);
    static bool IsDps(Player* player, bool bySpec = false);
    static bool IsRanged(Player* player, bool bySpec = false);
    static bool IsMelee(Player* player, bool bySpec = false);
    static bool IsCaster(Player* player, bool bySpec = false);
    static bool IsRangedDps(Player* player, bool bySpec = false);
    // STRATEGY_TYPE_TANK, HEAL, DPS and RANGED, from the talents and auras. Only in the thread of the player.
    static uint32 GetRolesByBuild(Player* player);
    static bool IsCombo(Player* player);
    // With `player`: a member on another map only counts when it has the role in the raid frame.
    static ObjectGuid GetMainTankGuid(Group* group, Player const* player = nullptr);
    static bool IsMainTank(Player* player);
    static bool IsExplicitMainTank(Player* player);
    static bool IsBotMainTank(Player* player);
    static uint32 GetGroupTankNum(Player* player);
    static bool IsAssistTank(Player* player);
    static bool IsAssistTankOfIndex(Player* player, uint8 index, bool indexLivingOnly = false);
    static bool IsAssistHealOfIndex(Player* player, uint8 index, bool indexLivingOnly = false);
    static bool IsAssistRangedDpsOfIndex(Player* player, uint8 index, bool indexLivingOnly = false);
    bool HasAggro(Unit* unit);
    bool IsMovementImpaired(Unit* unit);
    static int32 GetAssistTankIndex(Player* player);
    int32 GetGroupSlotIndex(Player* player);
    int32 GetRangedIndex(Player* player);
    int32 GetClassIndex(Player* player, uint8 cls);
    int32 GetRangedDpsIndex(Player* player);

    Creature* GetCreature(ObjectGuid guid);
    Unit* GetUnit(ObjectGuid guid);
    Player* GetPlayer(ObjectGuid guid);
    static Unit* GetUnit(CreatureData const* creatureData);
    GameObject* GetGameObject(ObjectGuid guid);
    // static GameObject* GetGameObject(GameObjectData const* gameObjectData);
    WorldObject* GetWorldObject(ObjectGuid guid);
    std::vector<Player*> GetAllPlayersInGroup();
    std::vector<Player*> GetRealPlayersInGroup();
    AreaTableEntry const* GetCurrentArea();
    AreaTableEntry const* GetCurrentZone();
    static std::string GetLocalizedAreaName(AreaTableEntry const* entry);
    static std::string GetLocalizedCreatureName(uint32 entry);
    static std::string GetLocalizedGameObjectName(uint32 entry);
    static constexpr size_t MAX_CHAT_MESSAGE_BYTES = 255;
    bool TellMaster(std::ostringstream& stream, PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    bool TellMaster(std::string const text, PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    bool TellMasterNoFacing(std::ostringstream& stream,
                            PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    bool TellMasterNoFacing(std::string const text,
                            PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    bool TellError(std::string const text, PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    // likePlayer: with the packet that a client sends, so that the other bots hear it too (from cmangos).
    bool SayToGuild(std::string const& msg, bool likePlayer = false);
    bool SayToWorld(std::string const& msg);
    bool SayToChannel(std::string const& msg, ChatChannelId const& chanId);
    bool SayToParty(std::string const& msg, bool likePlayer = false);
    bool SayToRaid(std::string const& msg);
    bool Yell(std::string const& msg, bool likePlayer = false);
    bool Say(std::string const& msg, bool likePlayer = false);
    bool Whisper(std::string const& msg, std::string const& receiverName);
    Language GetLanguage() const;
    // The world thread handles it as it does for a player. The target is the player of a whisper or the channel.
    void SendChatPacket(ChatMsg type, std::string msg, std::string const& target = "");
    AiChat& GetAiChat();
    [[nodiscard]] bool IsTalkingToCreature() const;

    void SpellInterrupted(uint32 spellid);
    void RequestSpellInterrupt();
    void RemoveAura(std::string const name);
    void RemoveShapeshift();
    // Only when the form does not allow the spell. A stance of a warrior stays.
    void LeaveFormFor(SpellInfo const* spellInfo);
    void WaitForSpellCast(Spell* spell);
    bool PlaySound(uint32 emote);
    bool PlayEmote(uint32 emote);
    void Ping(float x, float y);
    Item* FindPoison() const;
    // Whether the ammunition in use fits the weapon. False without a ranged weapon.
    bool HasUsableAmmo() const;
    Item* FindOpenableItem() const;
    Item* FindOpenJunkItem() const;
    Item* FindLockedItem() const;
    Item* FindConsumable(uint32 itemId) const;
    Item* FindStoneFor(Item* weapon) const;
    Item* FindOilFor(Item* weapon) const;
    Item* FindDeadlyPoison() const { return FindHighestRankPoison(true); }
    Item* FindInstantPoison() const { return FindHighestRankPoison(false); }
    void ImbueItem(Item* item, uint32 targetFlag, ObjectGuid targetGUID);
    void ImbueItem(Item* item, uint8 targetInventorySlot);
    void ImbueItem(Item* item, Unit* target);
    void ImbueItem(Item* item);
    int32 GetNearGroupMemberCount(float dis = sPlayerbotAIConfig.SightDistance);

    virtual bool CanCastSpell(std::string const name, Unit* target, Item* itemTarget = nullptr);
    // How far a spell of the bot reaches, with its talents and its weapon, or 0 for one without a range or in melee. A
    // player can make it shorter ("range spell", and "range heal" for one on a friend).
    float GetSpellReach(std::string const& name, Unit* target);
    // Whether the bot is on its walk to this target for a spell. It can end that walk and cast, once in range.
    bool IsWalkToCastAt(Unit* target);
    virtual bool CastSpell(std::string const name, Unit* target, Item* itemTarget = nullptr);
    virtual bool HasSpell(std::string const spellName) const;
    virtual bool HasAura(std::string const spellName, Unit* player, bool maxStack = false, bool checkIsOwner = false,
                         int maxAmount = -1, bool checkDuration = false);
    virtual bool HasAnyAuraOf(Unit* player, ...);

    virtual bool IsInterruptableSpellCasting(Unit* player, std::string const spell);
    bool IsInterruptableSpellCasting(Unit* target, uint32 spellId);
    // With a maximum: only auras that never last longer than this many milliseconds.
    virtual bool HasAuraToDispel(Unit* player, uint32 dispelType, int32 maxDuration = 0);
    bool CanCastSpell(uint32 spellid, Unit* target, bool checkHasSpell = true, Item* itemTarget = nullptr,
                      Item* castItem = nullptr);
    bool CanCastSpell(uint32 spellid, GameObject* goTarget, bool checkHasSpell = true, Item* castItem = nullptr);
    bool CanCastSpell(uint32 spellid, float x, float y, float z, bool checkHasSpell = true, Item* itemTarget = nullptr);

    Aura* GetAura(std::string const spellName, Unit* unit, bool checkIsOwner = false, bool checkDuration = false,
                  int checkStack = -1);
    bool CastSpell(uint32 spellId, Unit* target, Item* itemTarget = nullptr);
    bool CastSpell(uint32 spellId, float x, float y, float z, Item* itemTarget = nullptr);
    bool canDispel(SpellInfo const* spellInfo, uint32 dispelType);

    bool CanCastVehicleSpell(uint32 spellid, Unit* target);
    bool CastVehicleSpell(uint32 spellId, Unit* target);
    bool CastVehicleSpell(uint32 spellId, float x, float y, float z);
    bool IsInVehicle(bool canControl = false, bool canCast = false, bool canAttack = false, bool canTurn = false,
                     bool fixed = false);

    uint32 GetEquipGearScore(Player* player);
    // uint32 GetEquipGearScore(Player* player, bool withBags, bool withBank);
    static uint32 GetMixedGearScore(Player* player, bool withBags, bool withBank, uint32 topN = 0);
    bool HasSkill(SkillType skill);
    // What somebody may say who is not the master. For the character of a player only questions.
    bool IsAllowedCommand(std::string const text, Player* from = nullptr);
    float GetRange(std::string type);
    bool IsInSpellReach(std::string const& spell, Unit* target);

    Player* GetBot() { return bot; }
    Player* GetMaster() { return master; }
    Player* FindNewMaster();

    // The bot of a player who is online: an altbot or an addclass bot.
    bool IsAltBot();
    // Whether an order of this player can cost the bot its things, its guild or its rank. The bots of the server only
    // do that for an admin.
    bool GivesThingsTo(Player* player);
    bool HasGameClientMaster();
    // A dead or a paused bot does not move, a battleground or a flight takes its time, and a fisher stands at water.
    bool HasReasonToStandStill();
    // "follow" or "wander".
    bool HasFollowStrategy();
    bool IsFarFromPlayer(float range);
    Player* GetGroupLeader();
    // Whom the bot walks behind: its master, or another member of the group ("follow target").
    Player* GetFollowTarget();
    // A number from 0 to 99 that always stays the same for a bot, with another one for each purpose.
    static uint32 GetFixedNumber(ObjectGuid guid, BotTypeNumber type);
    GrouperType GetGrouperType();
    GuilderType GetGuilderType();
    // Members with a low rank leave a smaller guild already (cmangos).
    uint32 GetMaxPreferredGuildSize();
    bool HasPlayerNearby(WorldPosition* pos, float range = sPlayerbotAIConfig.ReactDistance);
    bool HasPlayerNearby(float range = sPlayerbotAIConfig.ReactDistance);
    // See BotActivity.
    bool AllowActivity(ActivityType activityType = ALL_ACTIVITY, bool checkNow = false);
    bool IsActivityAllowedCached() const;
    void WakeUp();
    bool HasRested() const;

    // Check if player is safe to use.
    bool IsSafe(Player* player);
    bool IsSafe(WorldObject* obj);
    static ChatChannelSource GetChatChannelSource(uint32 type, std::string const& channelName);

    bool StarterLevelDistanceCheck(Player* player, WorldLocation const& loc, bool fromStartUp = false);

    bool HasCheat(BotCheatMask mask);
    BotCheatMask GetCheat() { return cheatMask; }
    void SetCheat(BotCheatMask mask) { cheatMask = mask; }

    // "wait": also the begin of a fight does not end it (from cmangos).
    void Wait(uint32 time)
    {
        _isWaiting = true;
        SetNextCheckDelay(time);
    }
    void SetMaster(Player* newMaster);
    AiObjectContext* GetAiObjectContext() { return aiObjectContext; }
    ChatHelper* GetChatHelper() { return &chatHelper; }
    bool IsOpposing(Player* player);
    static bool IsOpposing(uint8 race1, uint8 race2);
    PlayerbotSecurity* GetSecurity() { return &security; }

    bool CanMove();
    // Every flight with a flight master starts here.
    bool StartTaxi(std::vector<uint32> const& nodes, Creature* flightMaster, uint32 spell = 0);
    // The time in ms until the bot is at the end of its move, 0 when it does not move.
    uint32 GetMoveTimeLeft() const;
    // This long (in ms) before the end of a part of its way a bot looks for the next part. So it does not stand still
    // between the two.
    static constexpr uint32 NEXT_PART_TIME = 400;
    // The target that the bot could not reach. It does not help against it again for a minute.
    void SetStuckDroppedTarget(ObjectGuid guid);
    bool IsStuckDroppedTarget(ObjectGuid guid) const;
    // On a flying mount, more than this above the ground. In the air, cmangos (10 yards) does not attack or dismount.
    bool IsAirborne(float height = 10.0f) const;
    // Straight down to the ground. The mount stays. False when there is no ground.
    bool LandMount();
    // Also with only its feet in the water. Unit::isSwimming tells whether the bot swims.
    bool TouchesWater() const;
    bool IsInRealGuild();
    static std::vector<std::string> dispel_whitelist;
    bool EqualLowercaseName(std::string s1, std::string s2);
    InventoryResult CanEquipItem(uint8 slot, uint16& dest, Item* pItem, bool swap, bool not_loading = true) const;
    // An item to try on, that nobody gets. It has no number (cmangos CreateTempItem): the counter of the core for the
    // numbers of items has no lock, and bots on all maps try on thousands of items.
    static std::unique_ptr<Item> CreateTrialItem(uint32 itemId, Player* owner);
    uint8 FindEquipSlot(ItemTemplate const* proto, uint32 slot, bool swap) const;
    std::vector<Item*> GetInventoryAndEquippedItems();
    std::vector<Item*> GetInventoryItems();
    uint32 GetInventoryItemsCountWithId(uint32 itemId);

    /**
     * Consolidate all stackable items in the bot's bags: merge partial stacks of the same
     * entry into the fullest stacks until at most one partial stack remains per entry
     * (the client's "Consolidate" button; WotLK has no server-side equivalent). Uses the
     * core's SwapItem merge path, so no quest/progress hooks fire for moved stacks.
     */
    void ConsolidateItems();
    bool HasItemInInventory(uint32 itemId);
    std::vector<std::pair<Quest const*, uint32>> GetCurrentQuestsRequiringItemId(uint32 itemId);
    uint32 GetReactDelay();

    std::vector<Quest const*> GetCurrentIncompleteQuests();
    std::set<uint32> GetAllCurrentQuestIds();
    void PetFollow();
    static float GetItemScoreMultiplier(ItemQualities quality);
    static bool IsHealingSpell(uint32 spellFamilyName, flag96 spellFamilyFlags);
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
    // Write a line to the log when the bot has not moved for some minutes. An action that succeeds without an effect
    // can hold a bot in its place, and nothing else shows which one it is.
    void LogStandingStill();
    WorldLocation stillPosition;
    uint32 stillSince{0};
    NewRpgStatistic rpgStatistic;
    std::unordered_set<uint32> countedQuestCompletions;
    void RecordQuestAccepted(uint32 questId);
    void RecordQuestCompleted(uint32 questId);
    void RecordQuestRewarded(uint32 questId);
    void RecordQuestDropped(uint32 questId, QuestDropReason reason);
    void RecordQuestAbandoned(uint32 questId, QuestAbandonReason reason);
    // A quest that failed is left alone for some time, like a travel target of cmangos in cooldown.
    // The quests in the log, and when CleanQuestLog saw each for the first time.
    std::unordered_map<uint32, time_t> questsSince;
    void BlockQuest(uint32 questId, uint32 seconds);
    bool IsQuestBlocked(uint32 questId) const;
    void BlockQuestGiver(WorldPosition const& pos, uint32 seconds);
    bool IsQuestGiverBlocked(WorldPosition const& pos) const;
    // When a stuck trigger freed the bot for the last time, by the name of the trigger.
    void MarkFreed(std::string const& trigger);
    bool WasFreedWithin(std::string const& trigger, time_t seconds) const;
    uint32 progressKills = 0;      // kills with credit, for the "progress" value
    uint32 creatureDeathTime = 0;  // getMSTime of the last death by a creature, for `rndbot stats`
    time_t bgReleaseAttemptTime = 0;
    ForceRebuffState forceRebuff;
    bool _hasInstanceScript = false;
    // False when the database has no settings of this bot, so a reset has nothing to remove (PlayerbotRepository).
    bool hasStoredSettings = true;

    // Schedules a callback to run once after <delayMs> milliseconds, unless this AI is gone by then: a player can turn
    // its own bot AI off, and the callback may use an action of it.
    void AddTimedEvent(std::function<void()> callback, uint32 delayMs);

private:
    static void _fillGearScoreData(Player* player, Item* item, std::vector<uint32>* gearScore, uint32& twoHandScore,
                                   bool mixed = false);
    bool IsTellAllowed(PlayerbotSecurityLevel securityLevel = PLAYERBOT_SECURITY_ALLOW_ALL);
    void UpdateAIGroupMaster();
    Item* FindItemInInventory(std::function<bool(ItemTemplate const*)> checkItem) const;
    void ForEachItemInInventory(std::function<bool(Item* item, ItemTemplate const* proto)> visit) const;
    Item* FindHighestRankPoison(bool deadly) const;
    void HandleCommands();
    // Whether the bot did not do an earlier order of this trigger yet.
    bool IsOrderWaiting(Trigger* trigger);
    void HandleHeardChat();
    void ThinkOfAnswer(WorldPacket& packet);
    bool WantsToAnswer(std::string const& message, uint32 type, bool isBot, bool isMentioned, bool isPaused,
                       ObjectGuid speaker);
    void HandleCommand(uint32 type, std::string const& text, Player& fromPlayer, const uint32 lang = LANG_UNIVERSAL);
    inline bool IsValidUnit(Unit const* unit) const
    {
        return unit && unit->IsInWorld() && !unit->IsDuringRemoveFromWorld();
    }
    inline bool IsValidPlayer(Player const* player) const
    {
        return player && player->GetSession() && player->IsInWorld() && !player->IsDuringRemoveFromWorld() &&
               !player->IsBeingTeleported();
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
    // A random bot forgets the orders of a player who is no longer in its group: what it may sell, take and wear, and
    // about its pet.
    void ForgetOldOrders();

    bool _isWaiting{false};
    // The last player that was its master.
    ObjectGuid _orderGiver;
    // The steps of UpdateAI.
    void ApplyCheats();
    void UpdateCombatState();
    bool UpdateCurrentSpell();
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
