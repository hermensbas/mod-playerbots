/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTAICONFIG_H
#define PLAYERBOTS_PLAYERBOTAICONFIG_H

#include "DBCEnums.h"
#include "LlmSettings.h"
#include "SharedDefines.h"
#include <algorithm>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

enum class BotCheatMask : uint32
{
    none = 0,
    taxi = 1,
    gold = 2,
    health = 4,
    mana = 8,
    power = 16,
    raid = 32,
    food = 64,
    item = 128,
    glyph = 256,
    breath = 512,
    maxMask = 1024
};

enum class HealingManaEfficiency : uint8
{
    VERY_LOW = 1,
    LOW = 2,
    MEDIUM = 4,
    HIGH = 8,
    VERY_HIGH = 16,
    SUPERIOR = 32
};

enum class ShowHideCosmetic : uint8
{
    ALWAYS_HIDE = 0,
    ALWAYS_SHOW = 1,
    RANDOMIZE = 2
};

enum class AutoPartyBuffMode : uint8
{
    DISABLED = 0,
    RAID_ONLY = 1,
    GROUP_OR_RAID = 2
};

enum NewRpgStatus : int
{
    // Initial Status
    RPG_IDLE = 0,
    RPG_GO_GRIND = 1,
    RPG_GO_INN_OR_VILLAGE = 2,
    // Exploring nearby
    RPG_DO_GRIND_NEAR = 3,
    RPG_DO_WANDER_NPC = 4,
    // Do Quest (based on quest status)
    RPG_DO_QUEST = 5,
    // Travel

    RPG_GO_TRAVEL_FLIGHT = 6,
    // Taking a break
    RPG_DO_REST = 7,
    RPG_GO_OUTDOOR_PVP = 8,
    // Roam the current zone harvesting herb/ore nodes
    RPG_DO_GATHER = 9,
    // A visit to a city: bank, mailbox, auctioneer, trainers
    RPG_GO_CITY = 10,
    // Fish at a lake, a river or the sea
    RPG_GO_FISH = 11,
    // At the place that the leader of the guild wrote in the message of the day
    RPG_GUILD_MEETING = 12,
    // Farm, hunt or explore for the guild
    RPG_GUILD_ORDER = 13,
    // Discover an area where the bot has never been
    RPG_GO_EXPLORE = 14,
    RPG_STATUS_END = 15
};

#define MAX_SPECNO 20

/// One level range/bucket used by the random bot level brackets sub-feature (see RandomBotLevelMgr).
struct LevelBracketConfig
{
    uint8 Lower = 1;
    uint8 Upper = 80;
    uint8 Pct = 0;
};

/// How far the search of a bot for a way goes, in one kind of map (BotPathGenerator.Search).
struct PathSearchLimits
{
    // How many polys one search looks at, at most: normally, and once more before a bot gives up its journey (0 = no
    // such search). BotPathGenerator reads them when a map gets its first search.
    int32 MaxNodes;
    int32 LastTryMaxNodes = 0;
    // The longest way that one search gives, in yards.
    int32 MaxYards;
    // How many searches in a row.
    int32 MaxSearches;
};

/// What a yard of each kind of ground costs for the ways between the travel nodes. A yard of road costs 1.
struct TravelNodePrices
{
    float Ground;
    float RoadWithEnemies;
    float Enemies;
    float Water;
};

/// All settings of playerbots.conf, read once.
class PlayerbotAIConfig
{
public:
    /// The only one, for the whole server.
    static PlayerbotAIConfig& Instance()
    {
        static PlayerbotAIConfig instance;

        return instance;
    }

    /// Reads all settings of playerbots.conf. False when the module is switched off.
    bool Initialize();
    /// Reads the settings of the level brackets, and corrects what does not fit.
    void LoadRandomBotLevelConfig();
    /// Reads how often each class and race may come (Playerbots.ClassRaceProb). Without any number all are equal.
    void LoadClassRaceProb();
    /// Reads how far the searches for a way go (BotPathGenerator.Search, TravelNodePathGenerator.Search).
    void LoadPathSearch();
    /// Is this the account of a random bot?
    bool IsInRandomAccountList(uint32 id);
    /// Is this an item that random bots may take for a quest?
    bool IsInRandomQuestItemList(uint32 id);
    /// Is this a place where bots do not fight players?
    bool IsPvpProhibited(uint32 zoneId, uint32 areaId);
    /// Is this zone on the list where bots do not fight players?
    bool IsInPvpProhibitedZone(uint32 id);
    /// Is this area on the list where bots do not fight players?
    bool IsInPvpProhibitedArea(uint32 id);

    bool Enabled;
    bool wasOn{false};  // since the start of the server
    bool DisabledWithoutRealPlayer;
    bool EnableICCBuffs;
    bool AllowAccountBots, AllowGuildBots, AllowTrustedAccountBots;
    bool RandomBotGuildForm, RandomBotGuildNearby, RandomBotInvitePlayer, InviteChat;
    uint32 GlobalCoolDown, ReactDelay, MaxWaitForMove, ExpireActionTime, DispelAuraDuration, RepeatDelay, ErrorDelay,
        SitDelay, ReturnDelay, LootDelay;
    uint32 ReactDelayWhenBotInInstance, ReactDelayWhenBotInCombat, ReactDelayWhenBotActive, ReactDelayWhenBotInactive;
    float SightDistance, EnemyPlayerSearchDistance, LootDistance, FleeDistance, FollowDistance, WhisperDistance,
        AggroDistance, WalkDistance, WanderMaxDistance, ProximityDistance, RaidFollowDistance, EatDrinkMinDistance,
        WanderMinDistance;
    // Distances (yards) that are no settings: they follow from the rules of the game, or the code counts on them. The
    // names are those of cmangos.
    // To its target: the range of a spell comes from the spell itself, SpellDistance is for all other uses and for
    // raids.
    static constexpr float SpellDistance = 28.5f;
    static constexpr float ShootDistance = 30.0f;
    static constexpr float HealDistance = 38.5f;
    static constexpr float HealSearchDistance = 125.0f;
    static constexpr float MeleeDistance = 1.5f;
    static constexpr float ContactDistance = 0.5f;
    static constexpr float TooCloseDistance = 5.0f;
    static constexpr float AoeRadius = 5.0f;
    // Around the bot, and on its way.
    static constexpr float ReactDistance = 150.0f;
    static constexpr float FarDistance = 20.0f;
    static constexpr float TargetPosRecalcDistance = 0.1f;
    // Loot and gathering: the most that a player can order, and as the settings for loot below.
    static constexpr float LootDistanceMax = 50.0f;
    static constexpr float GatheringDistance = 15.0f;
    static constexpr float GroupMemberGatheringDistance = 10.0f;
    static constexpr float GroupMemberGatheringDistanceWithActiveMaster = 5.0f;
    // How a bot follows when nobody told it: "wander" or "follow".
    bool UseWanderAsDefaultFollowStrategy;
    /// How bots go with a player by default: "wander" or "follow".
    char const* GetFollowStrategy() const { return UseWanderAsDefaultFollowStrategy ? "wander" : "follow"; }
    // Loot (from cmangos): LootDistance alone or as the leader, these in a group and in the group of a player.
    float GroupMemberLootDistance, GroupMemberLootDistanceWithActiveMaster;
    uint32 TransportTeleportType;
    uint32 CriticalHealth, LowHealth, MediumHealth, AlmostFullHealth;
    uint32 LowMana, MediumMana, HighMana;
    bool AutoSaveMana;
    uint32 SaveManaThreshold;
    AutoPartyBuffMode AutoGreaterBlessings;
    uint32 BlessingRefreshThresholdSeconds;
    AutoPartyBuffMode AutoPartyBuffs;
    bool TellWhenMissingBuffReagents;
    uint32 MissingBuffReagentMessageCooldown;
    bool ForceRebuffOnReadyCheck;
    uint32 ForceRebuffMarginSecs;
    bool AutoAvoidAoe;
    float MaxAoeAvoidRadius;
    std::set<uint32> AoeAvoidSpellWhitelist;
    bool TellWhenAvoidAoe;
    bool AvoidRingSpells;
    std::set<uint32> DisallowedGameObjects;
    // The id of the creature, and how many yards bots stay away from it
    std::map<uint32, float> NoFlyZoneCreatures;
    std::set<uint32> AttunementQuests;
    std::set<uint32> UnobtainableItems;
    // What a bot always brings to the auction house, and never.
    std::set<uint32> AlwaysAuctionItemIds;
    std::set<uint32> OnlyVendorItemIds;

    uint32 OpenGoSpell;
    bool RandomBotAutologin;
    bool BotAutologin;
    std::vector<uint32> RandomBotQuestItems;
    std::unordered_set<uint32> RandomBotAccounts;
    std::vector<uint32> RandomBotSpellIds;
    std::vector<uint32> RandomBotQuestIds;
    float RandomGearLoweringChance;
    int32 RandomGearQualityLimit;
    int32 RandomGearScoreLimit;
    float RandomGearTabardChance;
    bool RandomGearTabardReplaceGuild;
    bool PreferClassArmorType;
    bool PreferredSpecWeapons;
    float InitMinLevelChance, InitMaxLevelChance;
    uint32 MinRandomBots, MaxRandomBots;
    uint32 RandomBotCountMode;
    uint32 RandomBotUpdateInterval, RandomBotCountChangeMinInterval, RandomBotCountChangeMaxInterval;
    uint32 RandomBotCountMinTime, RandomBotCountMaxTime;
    uint32 MinRandomBotReviveTime, MaxRandomBotReviveTime;
    uint32 MinRandomBotTeleportInterval, MaxRandomBotTeleportInterval;
    uint32 MinRandomBotPvpTime, MaxRandomBotPvpTime;
    uint32 RandomBotsPerInterval, RandomBotMaxLoginsPerSecond;
    uint32 RandomBotPrintStatsInterval;
    uint32 MinRandomBotsPriceChangeInterval, MaxRandomBotsPriceChangeInterval;
    uint32 DisabledWithoutRealPlayerLoginDelay, DisabledWithoutRealPlayerLogoutDelay;
    bool RandomBotJoinLfg;
    bool RandomBotJoinLfgOutleveledExpansion;

    // Professions
    bool EnableFishingWithMaster;
    uint32 ClassMatchingProfessionChance;

    // chat
    bool RandomBotTalk;
    std::string DefaultFormation;
    bool SyncAltLevelToMaster;
    bool RandomBotEmote;
    bool RandomBotSuggestDungeons;
    bool EnableBroadcasts;
    bool EnableGreet;
    uint32 GreetChance;
    bool RandomBotSayWithoutMaster;
    bool AnnounceConsumableUse;

    uint32 BroadcastChanceMaxValue;

    uint32 BroadcastToGuildGlobalChance;
    uint32 BroadcastToWorldGlobalChance;
    uint32 BroadcastToGeneralGlobalChance;
    uint32 BroadcastToTradeGlobalChance;
    uint32 BroadcastToLFGGlobalChance;
    uint32 BroadcastToLocalDefenseGlobalChance;
    uint32 BroadcastToWorldDefenseGlobalChance;
    uint32 BroadcastToGuildRecruitmentGlobalChance;
    uint32 BroadcastToSayGlobalChance;
    uint32 BroadcastToYellGlobalChance;

    uint32 BroadcastChanceLootingItemPoor;
    uint32 BroadcastChanceLootingItemNormal;
    uint32 BroadcastChanceLootingItemUncommon;
    uint32 BroadcastChanceLootingItemRare;
    uint32 BroadcastChanceLootingItemEpic;
    uint32 BroadcastChanceLootingItemLegendary;
    uint32 BroadcastChanceLootingItemArtifact;

    uint32 BroadcastChanceQuestAccepted;
    uint32 BroadcastChanceQuestUpdateObjectiveCompleted;
    uint32 BroadcastChanceQuestUpdateObjectiveProgress;
    uint32 BroadcastChanceQuestUpdateFailedTimer;
    uint32 BroadcastChanceQuestUpdateComplete;
    uint32 BroadcastChanceQuestTurnedIn;

    uint32 BroadcastChanceKillNormal;
    uint32 BroadcastChanceKillElite;
    uint32 BroadcastChanceKillRareelite;
    uint32 BroadcastChanceKillWorldboss;
    uint32 BroadcastChanceKillRare;
    uint32 BroadcastChanceKillUnknown;
    uint32 BroadcastChanceKillPet;
    uint32 BroadcastChanceKillPlayer;

    uint32 BroadcastChanceLevelupGeneric;
    uint32 BroadcastChanceLevelupTenX;
    uint32 BroadcastChanceLevelupMaxLevel;

    uint32 BroadcastChanceSuggestInstance;
    uint32 BroadcastChanceSuggestQuest;
    uint32 BroadcastChanceSuggestGrindMaterials;
    uint32 BroadcastChanceSuggestGrindReputation;
    uint32 BroadcastChanceSuggestSell;
    uint32 BroadcastChanceSuggestSomething;

    uint32 BroadcastChanceSuggestSomethingToxic;

    uint32 BroadcastChanceSuggestToxicLinks;
    std::string ToxicLinksPrefix;
    uint32 ToxicLinksRepliesChance;

    uint32 BroadcastChanceSuggestThunderfury;
    uint32 ThunderfuryRepliesChance;

    uint32 BroadcastChanceGuildManagement;

    uint32 GuildRepliesRate;
    LlmSettings Llm;

    bool RandomBotJoinBG;
    bool RandomBotAutoJoinBG;

    std::string RandomBotAutoJoinICBrackets;
    std::string RandomBotAutoJoinEYBrackets;
    std::string RandomBotAutoJoinAVBrackets;
    std::string RandomBotAutoJoinABBrackets;
    std::string RandomBotAutoJoinWSBrackets;

    uint32 RandomBotAutoJoinBGICCount;
    uint32 RandomBotAutoJoinBGEYCount;
    uint32 RandomBotAutoJoinBGAVCount;
    uint32 RandomBotAutoJoinBGABCount;
    uint32 RandomBotAutoJoinBGWSCount;

    uint32 RandomBotAutoJoinArenaBracket;

    uint32 RandomBotAutoJoinBGRatedArena2v2Count;
    uint32 RandomBotAutoJoinBGRatedArena3v3Count;
    uint32 RandomBotAutoJoinBGRatedArena5v5Count;

    std::map<uint32, std::pair<uint32, uint32>> ZoneBrackets;
    bool LogInGroupOnly, LogValuesPerTick;
    std::string CombatStrategies, NonCombatStrategies;
    std::string RandomBotCombatStrategies, RandomBotNonCombatStrategies;
    std::string ReactStrategies, RandomBotReactStrategies;
    bool ApplyInstanceStrategies;
    uint32 RandomBotMinLevel, RandomBotMaxLevel;
    float RandomChangeMultiplier;

    // std::string premadeLevelSpec[MAX_CLASSES][10][91]; //lvl 10 - 100

    std::string PremadeSpecName[MAX_CLASSES][MAX_SPECNO];
    std::string PremadeSpecGlyph[MAX_CLASSES][MAX_SPECNO];
    std::vector<uint32> ParsedSpecGlyph[MAX_CLASSES][MAX_SPECNO];
    std::string PremadeSpecLink[MAX_CLASSES][MAX_SPECNO][MAX_LEVEL];
    std::string PremadeHunterPetLink[3][21];
    std::vector<std::vector<uint32>> ParsedSpecLinkOrder[MAX_CLASSES][MAX_SPECNO][MAX_LEVEL];
    std::vector<std::vector<uint32>> ParsedHunterPetLinkOrder[3][21];
    uint32 RandomClassSpecProb[MAX_CLASSES][MAX_SPECNO];
    int32 LevelingHealers;
    uint32 RandomClassSpecIndex[MAX_CLASSES][MAX_SPECNO];

    std::string CommandPrefix, CommandSeparator;
    /// Whether this line of chat has several commands. An empty separator means: never.
    bool HasSeveralCommands(std::string const& text) const
    {
        return !CommandSeparator.empty() && text.find(CommandSeparator) != std::string::npos;
    }
    std::string RandomBotAccountPrefix;
    uint32 RandomBotAccountCount;
    bool RandomBotRandomPassword;
    bool DeleteRandomBotAccounts;
    uint32 RandomBotGuildCount, RandomBotGuildSizeMax;
    bool DeleteRandomBotGuilds;
    uint32 GuildBank;
    bool TalentsInPublicNote;
    std::vector<uint32> PvpProhibitedZoneIds;
    std::vector<uint32> PvpProhibitedAreaIds;

    uint32 MinEnchantingBotLevel;
    uint32 LimitEnchantExpansion;
    uint32 LimitGearExpansion;
    uint32 InitStartingLevel;
    bool GearScoreCheck;
    bool RandomBotPreQuests;
    bool BotSendMailEnabled;

    uint32 IterationsPerTick;

    std::mutex LogMutex;
    bool EnableAutoTradeOnItemMention;
    std::vector<std::string> TradeActionExcludedPrefixes;
    std::vector<std::string> AllowedLogFiles;
    std::unordered_map<std::string, std::pair<FILE*, bool>> LogFiles;

    // The cheats that are on for all bots (Playerbots.Cheat), see the enum BotCheatMask.
    uint32 BotCheatMask = 0;

    /// A buff from the settings, and the bots that get it.
    struct WorldBuff
    {
        uint32 SpellId;
        uint32 FactionId;
        uint32 ClassId;
        uint32 SpecId;
        uint32 MinLevel;
        uint32 MaxLevel;
    };

    std::vector<WorldBuff> WorldBuffs;

    uint32 CommandServerPort;
    bool PerfMonEnabled;
    /// The limits of the search of a bot on this map: the open world, a dungeon, a raid, or a battleground with the
    /// arenas.
    [[nodiscard]] PathSearchLimits const& GetPathSearch(uint32 mapId) const;
    PathSearchLimits PathSearchWorld;
    PathSearchLimits PathSearchDungeon;
    PathSearchLimits PathSearchRaid;
    PathSearchLimits PathSearchBattleground;
    int32 PathSearchTravelNodeMaxNodes;
    int32 PathSearchTravelNodeMaxYards;
    int32 PathSearchTravelNodeMaxSearches;
    // 0: no limit
    int32 PathSearchTravelNodeMaxDistance;
    TravelNodePrices PathSearchTravelNodePrices;
    bool SummonWhenGroup;
    ShowHideCosmetic RandomBotShowHelmet;
    ShowHideCosmetic RandomBotShowCloak;
    bool RandomBotFixedLevel;
    bool InitDisableRandomLevels;
    float RandomBotXPRate;
    uint32 RandomBotAllianceRatio;
    uint32 RandomBotHordeRatio;
    bool DisableDeathKnightLogin;
    // How many bots there are of a class and race, compared with the others of their side. Empty = no such setting.
    std::map<std::pair<uint8, uint8>, uint32> ClassRaceProb;
    /// 0 in ClassRaceProb = never.
    bool IsClassRaceAllowed(uint8 cls, uint8 race) const;
    bool LimitTalentsExpansion;
    uint32 BotActiveAlone;
    uint32 BotActiveAloneMinDurationSeconds;
    uint32 BotActiveAloneMaxDurationSeconds;
    uint32 BotActiveAloneForceWhenInRadius;
    bool BotActiveAloneForceWhenInZone;
    bool BotActiveAloneForceWhenInMap;
    bool BotActiveAloneForceWhenIsFriend;
    bool BotActiveAloneForceWhenInGuild;
    bool BotActiveAloneForceWhenGuildOrder;
    bool BotActiveAloneSmartScale;
    uint32 BotActiveAloneSmartScaleStartAtMean;
    uint32 BotActiveAloneSmartScaleFullAtMean;
    bool EnableMinimalMove;

    bool FreeMethodLoot;
    int32 LootNeedRollLevel;
    bool LootGreedRollLevel;
    bool LootRollRecipe;
    bool LootRollDisenchant;
    bool LootRollWaitForPlayer;
    std::string AutoPickReward;
    bool AutoEquipUpgradeLoot;
    float EquipUpgradeThreshold;
    bool TwoRoundsGearInit;
    bool SyncQuestWithPlayer;
    bool SyncQuestForPlayer;
    bool DropObsoleteQuests;
    bool AllowLearnTrainerSpells;
    bool AutoPickTalents;
    bool AutoPickTalentsForPlayerControlledBots;
    bool AutoUpgradeEquip;
    int32 HunterWolfPet;
    int32 DefaultPetStance;
    int32 PetChatCommandDebug;
    bool AutoLearnTrainerSpells;
    float RpgTargetSearchDistance;
    bool CollectDetailedQuestStats;
    std::unordered_map<NewRpgStatus, uint32> RpgStatusProbWeight;
    // What a bot does in a city (RPG_GO_CITY).
    uint32 RpgCityWeightRandomNpc;
    uint32 RpgCityWeightMail;
    uint32 RpgCityWeightBank;
    uint32 RpgCityWeightAh;
    uint32 RpgCityWeightIdle;
    uint32 RpgCityWeightCraft;
    // How much a bot likes each city, by zone.
    std::unordered_map<uint32, uint32> RpgCityWeights;
    // The chance in percent that a bot stops there on its way.
    uint32 RpgPassByChanceVendor;
    uint32 RpgPassByChanceMailbox;
    uint32 RpgPassByChanceTrainer;
    // And at an inn (RPG_GO_INN_OR_VILLAGE).
    uint32 RpgCampWeightRandomNpc;
    uint32 RpgCampWeightMail;
    uint32 RpgCampWeightIdle;
    uint32 RpgCampWeightCraft;
    std::unordered_map<NewRpgStatus, float> RpgStatusMinMinutes;
    std::unordered_map<NewRpgStatus, float> RpgStatusMaxMinutes;
    uint32 RouteProbWeightShort, RouteProbWeightMiddle, RouteProbWeightLong, RouteProbWeightFlight;
    float RouteMinDistance;
    float ExploreMaxDistance;
    bool AutoTeleportForLevel;
    // The creatures that a bot grinds, against its own level.
    uint32 GrindMaxLevelsAbove;
    uint32 GrindMaxLevelsBelow;

    // jumping
    float JumpNoCombatChance, JumpMeleeInCombatChance, JumpRandomChance, JumpInPlaceChance, JumpBackwardChance;
    float JumpHeightLimit;
    bool JumpWithPlayer, JumpInBg, JumpFollow, JumpChase;
    bool InitSyncLevelWithPlayers;
    bool AutoLearnQuestSpells;
    bool RandomBotGroupNearby;
    bool RandomBotRaidNearby;
    int32 EnableRandomBotTrading;

    uint32 RandomBotArenaTeamMaxRating;
    uint32 RandomBotArenaTeamMinRating;
    uint32 RandomBotArenaTeam2v2Count;
    uint32 RandomBotArenaTeam3v3Count;
    uint32 RandomBotArenaTeam5v5Count;
    bool DeleteRandomBotArenaTeams;

    bool AlwaysOnlineAlts;
    std::vector<std::string> AlwaysOnlineAltsAccounts;
    std::vector<std::string> AlwaysOnlineAltsCharacters;
    bool EquipAndSpecPersistence;
    int32 EquipAndSpecPersistenceLevel;
    int32 GroupInvitationPermission;
    bool AllowBattlegroundCommands;
    bool BattlegroundBotsFollowMaster;
    bool KeepAltsInGroup = false;
    bool AllowSummonInCombat;
    bool AllowSummonWhenMasterIsDead;
    bool AllowSummonWhenBotIsDead;
    int ReviveBotWhenSummoned;
    bool BotRepairWhenSummon;
    bool AutoInitOnly;
    bool ResetInstanceIdForAltBots;
    float AutoInitEquipLevelLimitRatio;
    int32 MaxAddedBots;
    int32 AddClassCommand;
    int32 AddClassAccountPoolSize;
    bool AddClassRandomCharacter;
    int32 MaintenanceCommand;
    bool AltMaintenanceAttunementQs, AltMaintenanceBags, AltMaintenanceAmmo, AltMaintenanceReagents,
        AltMaintenanceConsumables, AltMaintenancePotions, AltMaintenanceTalentTree, AltMaintenancePet,
        AltMaintenancePetTalents, AltMaintenanceClassSpells, AltMaintenanceAvailableSpells, AltMaintenanceSkills,
        AltMaintenanceReputation, AltMaintenanceSpecialSpells, AltMaintenanceMounts, AltMaintenanceGlyphs,
        AltMaintenanceKeyring, AltMaintenanceGemsEnchants;
    int32 AutoGearCommand, AutoGearCommandAltBots, AutoGearQualityLimit, AutoGearScoreLimit;
    int32 AutoGearBisCommand;

    uint32 UseGroundMountAtMinLevel;
    uint32 UseFastGroundMountAtMinLevel;
    uint32 UseFlyMountAtMinLevel;
    uint32 UseFastFlyMountAtMinLevel;

    // stagger flightpath takeoff
    uint32 BotTaxiDelayMin;
    uint32 BotTaxiDelayMax;
    uint32 BotTaxiGapMs;
    uint32 BotTaxiGapJitterMs;

    /// The time now as a text, for the name of a file: YYYY-MM-DD HH-MM-SS.
    std::string const GetTimestampStr();
    /// May this log file be written (Playerbots.AllowedLogFiles)?
    bool HasLog(std::string const fileName)
    {
        return std::find(AllowedLogFiles.begin(), AllowedLogFiles.end(), fileName) != AllowedLogFiles.end();
    };
    /// Opens a log file. False when it is not allowed, or cannot be opened.
    bool OpenLog(std::string const fileName, char const* mode = "a");
    /// Is this log file open?
    bool IsLogOpen(std::string const fileName)
    {
        auto it = LogFiles.find(fileName);
        return it != LogFiles.end() && it->second.second;
    }
    /// Writes a line to a log file, as printf. It opens the file when that is needed.
    void Log(std::string const fileName, char const* str, ...);

    /// Reads which buffs of the world bots get (Playerbots.WorldBuffMatrix).
    void LoadWorldBuff();

    /// Reads a talent link of the settings into the talents of each tree, in the order in which a bot learns them.
    static std::vector<std::vector<uint32>> ParseTempTalentsOrder(uint32 cls, std::string temp_talents_order);
    /// Reads a talent link for a pet of a hunter into its talents, in the order in which it learns them.
    static std::vector<std::vector<uint32>> ParseTempPetTalentsOrder(uint32 spec, std::string temp_talents_order);

    bool RestrictHealerDPS = false;
    std::vector<uint32> RestrictedHealerDPSMaps;
    /// May healers not do damage on this map?
    bool IsRestrictedHealerDPSMap(uint32 mapId) const;

    std::vector<uint32> ExcludedHunterPetFamilies;

    // Random bot level brackets (periodic redistribution across per-faction level ranges). See
    // RandomBotLevelMgr; percentages here are the as-configured values, not the runtime working copy.
    bool LevelBracketsEnabled;
    uint32 LevelBracketsCheckFrequency;
    uint32 LevelBracketsFlaggedCheckFrequency;
    uint32 LevelBracketsFlaggedProcessLimit;
    bool LevelBracketsIgnoreGuildWithRealPlayers;
    bool LevelBracketsIgnoreArenaTeamBots;
    bool LevelBracketsIgnoreFriendListed;
    std::vector<std::string> LevelBracketsExcludeNames;
    uint8 LevelBracketsNumRanges;
    std::vector<LevelBracketConfig> LevelBracketsAlliance;
    std::vector<LevelBracketConfig> LevelBracketsHorde;
    bool LevelBracketsDynamicDistribution;
    float LevelBracketsRealPlayerWeight;
    bool LevelBracketsSyncFactions;

private:
    /// Begins empty.
    PlayerbotAIConfig() = default;
    /// Nothing to clean up.
    ~PlayerbotAIConfig() = default;

    /// It cannot be copied.
    PlayerbotAIConfig(PlayerbotAIConfig const&) = delete;
    /// It cannot be assigned.
    PlayerbotAIConfig& operator=(PlayerbotAIConfig const&) = delete;

    /// It cannot be moved.
    PlayerbotAIConfig(PlayerbotAIConfig&&) = delete;
    /// It cannot be moved.
    PlayerbotAIConfig& operator=(PlayerbotAIConfig&&) = delete;
};

#define sPlayerbotAIConfig PlayerbotAIConfig::Instance()

#endif
