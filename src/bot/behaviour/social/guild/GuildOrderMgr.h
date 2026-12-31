/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDORDERMGR_H
#define PLAYERBOTS_GUILDORDERMGR_H

#include <atomic>
#include <memory>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "AsyncCallbackProcessor.h"
#include "DatabaseEnvFwd.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "QueryCallback.h"
#include "SharedDefines.h"
#include "TravelMgr.h"

class Guild;
class Player;

enum class GuildOrderType : uint8
{
    None,
    Farm,
    Kill,
    Explore,
    Craft,
    AuctionHouse,
    QuestReward
};

/// What a bot does for its guild.
struct GuildOrder
{
    GuildOrderType type{GuildOrderType::None};
    // The name in the officer note.
    std::string target;
    uint32 itemId{0};
    // The bot stops when it has this many. 0: it goes on.
    uint32 amount{0};
    uint32 questId{0};
    // Kill: the creatures with this name.
    std::vector<uint32> creatures;
    // Explore: some places in the areas with this name.
    std::vector<WorldPosition> places;
};
// nullptr: no order.
using GuildOrderPtr = std::shared_ptr<GuildOrder const>;

enum class GuildShareFilter : uint8
{
    Class,
    All,
    Melee,
    Ranged,
    Tank,
    Dps,
    Heal
};

/// What each member should have: how many of which item.
struct GuildShareEntry
{
    GuildShareFilter filter{GuildShareFilter::All};
    uint8 playerClass{0};
    uint32 itemId{0};
    uint32 amount{0};

    /// Is this line of the list for this player?
    bool IsFor(Player* player) const;
};

/// What the leader of a guild wrote for its bots. It never changes: each update makes a new one.
struct GuildPlan
{
    // Between half an hour before its start and its end.
    bool isMeeting{false};
    WorldPosition meetingPlace;
    // By the officer note. nullptr for a bot that takes no part ("skip order").
    std::unordered_map<ObjectGuid, GuildOrderPtr> orders;
    std::vector<GuildShareEntry> shareList;
    // The items of the share list and their materials.
    std::unordered_set<uint32> sharedGoods;
    // How many of each item of the share list the members that are online still need.
    std::unordered_map<uint32, uint32> deficits;
};
using GuildPlanPtr = std::shared_ptr<GuildPlan const>;

/// Reads what the leader of a guild wants from the bots (from cmangos GuildValues and GuildMeetingTrigger):
///  - message of the day: "Meeting: <place> <start> <end>"
///  - guild information: "Share:" and below it lines like "tank Greater Stoneshield Potion 5, Flask of the Titans 1"
///  - officer note of a bot: "Farm: Copper Ore 40", "Craft: ...", "Kill: ...", "Explore: ..." or "skip order"
/// In cmangos each bot reads the texts and the bags of all members itself. Here the world thread does it for the whole
/// guild, while no map updates, and the bots only read the result.
class GuildOrderMgr
{
public:
    // Of the first tab.
    static constexpr uint32 BANK_TAB_PRICE = 100 * GOLD;

    /// The only one, for the whole server.
    static GuildOrderMgr& instance()
    {
        static GuildOrderMgr instance;
        return instance;
    }

    /// World thread only.
    void Update(uint32 diff);

    /// From any thread. nullptr when the leader wants nothing.
    [[nodiscard]] GuildPlanPtr GetPlan(uint32 guildId) const;
    /// The same, but nullptr for a bot that takes no part in the work.
    [[nodiscard]] GuildPlanPtr GetWorkPlan(Player const* bot) const;

    /// Whether the bots use the bank of this guild on their own (Playerbots.GuildBank).
    [[nodiscard]] static bool MayUseBank(uint32 guildId);
    /// Whether the guild has bought a tab. It can take some minutes until the one of a player counts.
    [[nodiscard]] bool HasBankTab(uint32 guildId) const;
    /// From any thread. Empty when it is not known yet: a new name can take some minutes too.
    [[nodiscard]] std::string GetRankName(uint32 guildId, uint8 rank) const;

    /// World thread only. The leader buys the first tab, and gives the ranks their rights.
    void BuyBankTab(Player* leader);
    /// World thread only. The bot stands at the vault: it takes what it needs, and puts in what it has too much of.
    void VisitBank(Player* bot);
    /// World thread only.
    void OnBankItemMove(uint32 guildId);

private:
    /// A meeting of a guild, out of the message of the day.
    struct Meeting
    {
        std::string text;
        WorldPosition place;
        // Minutes of the day.
        uint32 start{0};
        uint32 end{0};
    };
    /// What the members share, out of the text of a guild.
    struct ShareList
    {
        std::string text;
        std::vector<GuildShareEntry> entries;
        std::unordered_set<uint32> goods;
        std::unordered_map<uint32, uint32> deficits;
        uint32 countTime{0};
    };
    /// The note of a member, and the order in it.
    struct Note
    {
        std::string text;
        GuildOrderPtr order;
        bool isOrder{false};
    };
    /// One place in the bank of a guild.
    struct BankItem
    {
        uint8 tabId;
        uint8 slotId;
        uint32 itemId;
        int32 randomPropertyId;
    };
    using Members = std::vector<Player*>;

    /// Begins empty.
    GuildOrderMgr() = default;

    /// Makes a new plan for each guild with bots.
    void UpdatePlans();
    /// Puts the plan of one guild together. nullptr when there is nothing to do.
    [[nodiscard]] GuildPlanPtr MakePlan(Guild* guild, Members const& members);
    /// Reads the meeting out of the message of the day.
    void ReadMeeting(Guild const* guild);
    /// Reads the share list out of the guild information.
    void ReadShareList(Guild const* guild);
    /// Reads the order in the officer note of one bot.
    void ReadNote(ObjectGuid bot, std::string const& text);
    /// The build of the bot in its public note, when it is new (Playerbots.TalentsInPublicNote).
    void WriteTalents(Guild* guild, Player* bot);
    /// Counts what the members have, and what is missing.
    static void CountDeficits(ShareList& list, Members const& members);
    /// Is it time for the meeting, or half an hour before it?
    [[nodiscard]] static bool IsMeetingNow(Meeting const& meeting);
    /// Allows the ranks of a guild of bots to use the first tab of the bank.
    void SetBankRights(Player* leader);
    /// Sets the rights once, when the leader is online.
    void UpdateBankRights(Guild const* guild, Members const& members);
    /// Lets the bot take from the bank what it needs.
    static void TakeFromBank(Player* bot, std::vector<BankItem> const& items);
    /// Lets the bot put into the bank what others need.
    static void PutInBank(Player* bot);
    /// Finds out which guilds have a tab in their bank.
    void ReadBankTabs();
    /// Reads the names of the ranks, for orders to a rank.
    void ReadRankNames();

    // Bots read these from other threads.
    mutable std::shared_mutex _lock;
    std::unordered_map<uint32, GuildPlanPtr> _plans;
    std::unordered_set<uint32> _guildsWithTab;
    std::unordered_set<uint32> _guildsWithRights;
    // By guild, in the order of the ranks.
    std::unordered_map<uint32, std::vector<std::string>> _rankNames;
    // Without any plan nobody has to look for one.
    std::atomic<bool> _hasPlans{false};

    // Only the world thread uses the rest.
    std::unordered_map<uint32, Meeting> _meetings;
    std::unordered_map<uint32, ShareList> _shareLists;
    std::unordered_map<ObjectGuid, Note> _notes;
    std::unordered_map<ObjectGuid, std::string> _talents;
    // When something last moved in a bank.
    std::unordered_map<uint32, uint32> _bankMoves;
    QueryCallbackProcessor _queries;
    uint32 _planTimer{0};
    uint32 _databaseTimer{0};
};

#define sGuildOrderMgr GuildOrderMgr::instance()

#endif
