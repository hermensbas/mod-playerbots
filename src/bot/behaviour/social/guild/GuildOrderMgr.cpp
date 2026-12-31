/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GuildOrderMgr.h"

#include <algorithm>
#include <mutex>
#include <optional>

#include "AiFactory.h"
#include "CharacterCache.h"
#include "Containers.h"
#include "CraftValue.h"
#include "DatabaseEnv.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ItemSourceMgr.h"
#include "ItemUsageValue.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Playerbots.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Timer.h"
#include "Tokenize.h"
#include "Util.h"

namespace
{
constexpr uint32 PLAN_INTERVAL = 10 * IN_MILLISECONDS;
constexpr uint32 COUNT_INTERVAL = 30 * IN_MILLISECONDS;
constexpr uint32 DATABASE_INTERVAL = 5 * MINUTE * IN_MILLISECONDS;
constexpr uint32 MINUTES_OF_DAY = 24 * 60;

/// What stands behind `prefix`, for example " Copper Ore 40" for "Farm:". In any case, and anywhere in the text.
std::optional<std::string> GetTextBehind(std::string const& text, std::string const& prefix)
{
    auto const itr = std::search(text.begin(), text.end(), prefix.begin(), prefix.end(),
                                 [](char a, char b) { return std::tolower(uint8(a)) == std::tolower(uint8(b)); });
    if (itr == text.end())
    {
        return {};
    }

    return std::string(itr + prefix.size(), text.end());
}

/// Cuts the number from the end of "Copper Ore 40".
std::optional<uint32> CutAmount(std::string& text)
{
    size_t const space = text.rfind(' ');
    if (space == std::string::npos)
    {
        return {};
    }

    Optional<uint32> const amount = Acore::StringTo<uint32>(text.substr(space + 1));
    if (!amount)
    {
        return {};
    }

    text = Acore::String::Trim(text.substr(0, space));
    return *amount;
}

/// "20:00", "8:00PM" or "8:00 PM", as the minute of the day. Takes the words from the end of the list.
std::optional<uint32> CutTime(std::vector<std::string>& words)
{
    if (words.empty())
    {
        return {};
    }

    std::string word = words.back();
    words.pop_back();
    if ((StringEqualI(word, "am") || StringEqualI(word, "pm")) && !words.empty())
    {
        word = words.back() + word;
        words.pop_back();
    }

    bool const isMorning = word.size() > 2 && StringEqualI(word.substr(word.size() - 2), "am");
    bool const isEvening = word.size() > 2 && StringEqualI(word.substr(word.size() - 2), "pm");
    if (isMorning || isEvening)
    {
        word.resize(word.size() - 2);
    }

    size_t const colon = word.find(':');
    if (colon == std::string::npos)
    {
        return {};
    }

    Optional<uint32> const hour = Acore::StringTo<uint32>(word.substr(0, colon));
    Optional<uint32> const minute = Acore::StringTo<uint32>(word.substr(colon + 1));
    if (!hour || !minute || *hour > 23 || *minute > 59)
    {
        return {};
    }

    uint32 const hourOfDay = isMorning && *hour == 12 ? 0 : isEvening && *hour < 12 ? *hour + 12 : *hour;
    return hourOfDay * 60 + *minute;
}

/// The creature in the middle of the area with the most of them, so that all bots meet at one place. In cmangos each
/// bot takes a place of its own in the area.
WorldPosition FindMeetingPlace(std::string const& name)
{
    std::vector<WorldPosition> places;
    for (uint32 const areaId : sTravelMgr.FindAreas(name))
    {
        if (std::vector<WorldPosition> const others = sTravelMgr.GetCreaturePlaces(areaId);
            others.size() > places.size())
        {
            places = others;
        }
    }

    if (places.empty())
    {
        return {};
    }

    float x = 0.0f;
    float y = 0.0f;
    for (WorldPosition const& place : places)
    {
        x += place.GetPositionX() / float(places.size());
        y += place.GetPositionY() / float(places.size());
    }

    return *std::min_element(places.begin(), places.end(), [x, y](WorldPosition const& a, WorldPosition const& b)
                             { return a.GetExactDist2dSq(x, y) < b.GetExactDist2dSq(x, y); });
}

/// Enough for each bot to find one that is not far away.
std::vector<WorldPosition> FindPlacesToExplore(std::string const& name)
{
    constexpr size_t MAX_PLACES = 100;
    std::vector<WorldPosition> places;
    for (uint32 const areaId : sTravelMgr.FindAreas(name))
    {
        for (WorldPosition const& place : sTravelMgr.GetCreaturePlaces(areaId))
        {
            places.push_back(place);
        }
    }

    Acore::Containers::RandomResize(places, MAX_PLACES);
    return places;
}

/// The filter of a line of the share list, or nothing for an unknown word.
std::optional<GuildShareEntry> ReadFilter(std::string word)
{
    if (!word.empty() && word.back() == ':')
    {
        word.pop_back();
    }

    static std::pair<char const*, GuildShareFilter> const filters[] = {
        {"all", GuildShareFilter::All},   {"melee", GuildShareFilter::Melee}, {"ranged", GuildShareFilter::Ranged},
        {"tank", GuildShareFilter::Tank}, {"dps", GuildShareFilter::Dps},     {"heal", GuildShareFilter::Heal}};
    static std::pair<char const*, uint8> const classes[] = {
        {"warrior", CLASS_WARRIOR}, {"paladin", CLASS_PALADIN},         {"hunter", CLASS_HUNTER},
        {"rogue", CLASS_ROGUE},     {"priest", CLASS_PRIEST},           {"shaman", CLASS_SHAMAN},
        {"mage", CLASS_MAGE},       {"warlock", CLASS_WARLOCK},         {"druid", CLASS_DRUID},
        {"dk", CLASS_DEATH_KNIGHT}, {"deathknight", CLASS_DEATH_KNIGHT}};

    for (auto const& [name, filter] : filters)
    {
        if (StringEqualI(word, name))
        {
            return GuildShareEntry{filter};
        }
    }

    for (auto const& [name, playerClass] : classes)
    {
        if (StringEqualI(word, name))
        {
            return GuildShareEntry{GuildShareFilter::Class, playerClass};
        }
    }

    return {};
}
}  // namespace

// By the build of a bot: a healer that is alone fights with a damage strategy. Nobody knows the role of a player, so a
// role is for every player, as in cmangos.
bool GuildShareEntry::IsFor(Player* player) const
{
    if (filter == GuildShareFilter::All)
    {
        return true;
    }

    if (filter == GuildShareFilter::Class)
    {
        return player->getClass() == playerClass;
    }

    if (!GET_PLAYERBOT_AI(player))
    {
        return true;
    }

    switch (filter)
    {
        case GuildShareFilter::Melee:
            return !PlayerbotAI::IsRanged(player, true);
        case GuildShareFilter::Ranged:
            return PlayerbotAI::IsRanged(player, true);
        case GuildShareFilter::Tank:
            return PlayerbotAI::IsTank(player, true);
        case GuildShareFilter::Dps:
            return !PlayerbotAI::IsTank(player, true) && !PlayerbotAI::IsHeal(player, true);
        case GuildShareFilter::Heal:
            return PlayerbotAI::IsHeal(player, true);
        default:
            return false;
    }
}

void GuildOrderMgr::Update(uint32 diff)
{
    _queries.ProcessReadyCallbacks();

    if (_databaseTimer <= diff)
    {
        _databaseTimer = DATABASE_INTERVAL;
        ReadBankTabs();
        ReadRankNames();
    }
    else
    {
        _databaseTimer -= diff;
    }

    if (_planTimer <= diff)
    {
        _planTimer = PLAN_INTERVAL;
        UpdatePlans();
    }
    else
    {
        _planTimer -= diff;
    }
}

void GuildOrderMgr::UpdatePlans()
{
    std::unordered_map<uint32, Members> guilds;
    {
        std::shared_lock<std::shared_mutex> lock(*HashMapHolder<Player>::GetLock());
        for (auto const& [guid, player] : ObjectAccessor::GetPlayers())
        {
            if (player->GetGuildId() && player->IsInWorld())
            {
                guilds[player->GetGuildId()].push_back(player);
            }
        }
    }

    std::unordered_map<uint32, GuildPlanPtr> plans;
    for (auto const& [guildId, members] : guilds)
    {
        if (std::none_of(members.begin(), members.end(), [](Player* member) { return GET_PLAYERBOT_AI(member); }))
        {
            continue;
        }

        Guild* guild = sGuildMgr->GetGuildById(guildId);
        if (guild)
        {
            UpdateBankRights(guild, members);
        }

        if (GuildPlanPtr plan = guild ? MakePlan(guild, members) : nullptr)
        {
            plans.emplace(guildId, std::move(plan));
        }
    }

    _hasPlans = !plans.empty();
    std::unique_lock<std::shared_mutex> lock(_lock);
    _plans.swap(plans);
}

GuildPlanPtr GuildOrderMgr::MakePlan(Guild* guild, Members const& members)
{
    ReadMeeting(guild);
    ReadShareList(guild);

    std::shared_ptr<GuildPlan> plan = std::make_shared<GuildPlan>();
    Meeting const& meeting = _meetings[guild->GetId()];
    if (meeting.place != WorldPosition() && IsMeetingNow(meeting))
    {
        plan->isMeeting = true;
        plan->meetingPlace = meeting.place;
    }

    ShareList& shareList = _shareLists[guild->GetId()];
    if (!shareList.entries.empty())
    {
        CountDeficits(shareList, members);
        plan->shareList = shareList.entries;
        plan->sharedGoods = shareList.goods;
        plan->deficits = shareList.deficits;
    }

    for (Player* player : members)
    {
        Guild::Member const* member = GET_PLAYERBOT_AI(player) ? guild->GetMember(player->GetGUID()) : nullptr;
        if (!member)
        {
            continue;
        }

        if (sPlayerbotAIConfig.TalentsInPublicNote)
        {
            WriteTalents(guild, player);
        }

        ReadNote(player->GetGUID(), member->GetOfficerNote());
        if (auto const note = _notes.find(player->GetGUID()); note != _notes.end() && note->second.isOrder)
        {
            plan->orders.emplace(player->GetGUID(), note->second.order);
        }
    }

    return plan->isMeeting || !plan->orders.empty() || !plan->shareList.empty() ? plan : nullptr;
}

void GuildOrderMgr::ReadMeeting(Guild const* guild)
{
    Meeting& meeting = _meetings[guild->GetId()];
    if (meeting.text == guild->GetMOTD())
    {
        return;
    }

    meeting = {};
    meeting.text = guild->GetMOTD();
    std::optional<std::string> const text = GetTextBehind(meeting.text, "Meeting:");
    if (!text)
    {
        return;
    }

    std::vector<std::string> words;
    for (std::string_view const word : Acore::Tokenize(*text, ' ', false))
    {
        words.push_back(Acore::String::Trim(std::string(word)));
    }

    std::optional<uint32> const end = CutTime(words);
    std::optional<uint32> const start = CutTime(words);
    std::string name;
    for (std::string const& word : words)
    {
        name += (name.empty() ? "" : " ") + word;
    }

    if (!start || !end || name.empty())
    {
        return;
    }

    meeting.start = *start;
    meeting.end = *end;
    meeting.place = FindMeetingPlace(name);
    LOG_DEBUG("playerbots",
              "[Guild] {}: a meeting from {:02}:{:02} to {:02}:{:02} at {}: map {} ({:.0f},{:.0f},{:.0f})",
              guild->GetName(), meeting.start / 60, meeting.start % 60, meeting.end / 60, meeting.end % 60, name,
              meeting.place.GetMapId(), meeting.place.GetPositionX(), meeting.place.GetPositionY(),
              meeting.place.GetPositionZ());
}

bool GuildOrderMgr::IsMeetingNow(Meeting const& meeting)
{
    constexpr uint32 TIME_TO_COME = 30;
    std::tm const now = Acore::Time::TimeBreakdown(time(nullptr));
    uint32 const minute = now.tm_hour * 60 + now.tm_min;
    // It can go on after midnight.
    uint32 const duration = (meeting.end + MINUTES_OF_DAY - meeting.start) % MINUTES_OF_DAY;
    uint32 const passed = (minute + MINUTES_OF_DAY + TIME_TO_COME - meeting.start) % MINUTES_OF_DAY;
    return passed <= duration + TIME_TO_COME;
}

void GuildOrderMgr::ReadShareList(Guild const* guild)
{
    ShareList& list = _shareLists[guild->GetId()];
    if (list.text == guild->GetInfo())
    {
        return;
    }

    list = {};
    list.text = guild->GetInfo();
    std::optional<std::string> const text = GetTextBehind(list.text, "Share:");
    if (!text)
    {
        return;
    }

    for (std::string_view const part : Acore::Tokenize(*text, '\n', false))
    {
        std::string const line = Acore::String::Trim(std::string(part));
        size_t const space = line.find(' ');
        if (space == std::string::npos)
        {
            continue;
        }

        // Another text can stand below the list.
        std::optional<GuildShareEntry> entry = ReadFilter(line.substr(0, space));
        if (!entry)
        {
            break;
        }

        for (std::string_view const item : Acore::Tokenize(std::string_view(line).substr(space + 1), ',', false))
        {
            std::string name = Acore::String::Trim(std::string(item));
            std::optional<uint32> const amount = CutAmount(name);
            entry->itemId = amount && *amount ? sItemSourceMgr.FindItem(name) : 0;
            if (!entry->itemId)
            {
                LOG_DEBUG("playerbots", "[Guild] {}: nobody knows what \"{}\" in the share list is", guild->GetName(),
                          item);
                continue;
            }

            entry->amount = *amount;
            list.entries.push_back(*entry);
            list.goods.insert(entry->itemId);
            if (ItemRecipe const* recipe = sItemSourceMgr.GetRecipe(entry->itemId))
            {
                for (auto const& [material, count] : recipe->materials)
                {
                    list.goods.insert(material);
                }
            }
        }
    }
}

void GuildOrderMgr::CountDeficits(ShareList& list, Members const& members)
{
    if (list.countTime && GetMSTimeDiffToNow(list.countTime) < COUNT_INTERVAL)
    {
        return;
    }

    list.countTime = getMSTime();
    list.deficits.clear();
    for (Player* member : members)
    {
        // Two lines can be for the same member: the larger amount counts.
        std::unordered_map<uint32, uint32> needed;
        for (GuildShareEntry const& entry : list.entries)
        {
            if (entry.IsFor(member))
            {
                needed[entry.itemId] = std::max(needed[entry.itemId], entry.amount);
            }
        }

        for (auto const& [itemId, amount] : needed)
        {
            uint32 const count = member->GetItemCount(itemId, /*inBankAlso*/ !GET_PLAYERBOT_AI(member));
            if (count < amount)
            {
                list.deficits[itemId] += amount - count;
            }
        }
    }
}

void GuildOrderMgr::ReadNote(ObjectGuid bot, std::string const& text)
{
    if (text.empty())
    {
        _notes.erase(bot);
        return;
    }

    Note& note = _notes[bot];
    if (note.text == text)
    {
        return;
    }

    note = {};
    note.text = text;
    if (StringEqualI(Acore::String::Trim(text), "skip order"))
    {
        note.isOrder = true;
        return;
    }

    static std::pair<char const*, GuildOrderType> const types[] = {{"Craft:", GuildOrderType::Craft},
                                                                   {"Farm:", GuildOrderType::Farm},
                                                                   {"Kill:", GuildOrderType::Kill},
                                                                   {"Explore:", GuildOrderType::Explore}};
    for (auto const& [prefix, type] : types)
    {
        std::optional<std::string> const target = GetTextBehind(text, prefix);
        if (!target)
        {
            continue;
        }

        std::shared_ptr<GuildOrder> order = std::make_shared<GuildOrder>();
        order->type = type;
        order->target = Acore::String::Trim(*target);
        if (type == GuildOrderType::Craft || type == GuildOrderType::Farm)
        {
            order->amount = CutAmount(order->target).value_or(type == GuildOrderType::Craft ? 1 : 0);
            order->itemId = order->target.empty() ? 0 : sItemSourceMgr.FindItem(order->target);
            // As in cmangos also the name of a creature.
            if (!order->itemId && !order->target.empty() && type == GuildOrderType::Farm)
            {
                order->type = GuildOrderType::Kill;
                order->creatures = TravelMgr::FindCreatures(order->target);
            }
        }
        else if (!order->target.empty() && type == GuildOrderType::Kill)
        {
            order->creatures = TravelMgr::FindCreatures(order->target);
        }
        else if (!order->target.empty())
        {
            order->places = FindPlacesToExplore(order->target);
        }

        note.isOrder = order->itemId || !order->creatures.empty() || !order->places.empty();
        if (note.isOrder)
        {
            note.order = std::move(order);
        }

        LOG_DEBUG("playerbots", "[Guild] The order \"{}\" for {} {}", text, bot.ToString(),
                  note.isOrder ? "is clear" : "has an unknown name");
        return;
    }
}

void GuildOrderMgr::WriteTalents(Guild* guild, Player* bot)
{
    std::map<uint8, uint32> points = AiFactory::GetPlayerSpecTabs(bot);
    std::string const text =
        Acore::StringFormat("{} ({}/{}/{})", AiFactory::GetPlayerSpecName(bot), points[0], points[1], points[2]);
    std::string& last = _talents[bot->GetGUID()];
    if (last == text || !guild->HasRankRight(bot, GR_RIGHT_EPNOTE))
    {
        return;
    }

    // From cmangos: only when the talents change. After a start of the server the bot does not know what it wrote, and
    // a note that is there already can be from the leader of the guild.
    bool const isFirst = last.empty();
    last = text;
    Guild::Member const* member = guild->GetMember(bot->GetGUID());
    if (isFirst && member && !member->GetPublicNote().empty())
    {
        return;
    }

    guild->HandleSetMemberNote(bot->GetSession(), bot->GetName(), text, /*isPublic*/ true);
}

GuildPlanPtr GuildOrderMgr::GetPlan(uint32 guildId) const
{
    if (!guildId || !_hasPlans)
    {
        return nullptr;
    }

    std::shared_lock<std::shared_mutex> lock(_lock);
    auto const itr = _plans.find(guildId);
    return itr != _plans.end() ? itr->second : nullptr;
}

GuildPlanPtr GuildOrderMgr::GetWorkPlan(Player const* bot) const
{
    GuildPlanPtr plan = GetPlan(bot->GetGuildId());
    if (!plan)
    {
        return nullptr;
    }

    auto const order = plan->orders.find(bot->GetGUID());
    return order != plan->orders.end() && !order->second ? nullptr : plan;
}

bool GuildOrderMgr::MayUseBank(uint32 guildId)
{
    constexpr uint32 NEVER = 0;
    constexpr uint32 ONLY_BOTS = 1;
    if (!guildId || sPlayerbotAIConfig.GuildBank == NEVER)
    {
        return false;
    }

    if (sPlayerbotAIConfig.GuildBank != ONLY_BOTS)
    {
        return true;
    }

    Guild const* guild = sGuildMgr->GetGuildById(guildId);
    return guild && sPlayerbotAIConfig.IsInRandomAccountList(
                        sCharacterCache->GetCharacterAccountIdByGuid(guild->GetLeaderGUID()));
}

bool GuildOrderMgr::HasBankTab(uint32 guildId) const
{
    std::shared_lock<std::shared_mutex> lock(_lock);
    return _guildsWithTab.contains(guildId);
}

// The core does not tell others how many tabs a guild has.
void GuildOrderMgr::ReadBankTabs()
{
    if (!sPlayerbotAIConfig.GuildBank)
    {
        return;
    }

    _queries.AddCallback(CharacterDatabase.AsyncQuery("SELECT DISTINCT guildid FROM guild_bank_tab")
                             .WithCallback(
                                 [this](QueryResult result)
                                 {
                                     std::unordered_set<uint32> guilds;
                                     if (result)
                                     {
                                         do
                                         {
                                             guilds.insert((*result)[0].Get<uint32>());
                                         } while (result->NextRow());
                                     }

                                     std::unique_lock<std::shared_mutex> lock(_lock);
                                     _guildsWithTab.swap(guilds);
                                 }));
}

std::string GuildOrderMgr::GetRankName(uint32 guildId, uint8 rank) const
{
    std::shared_lock<std::shared_mutex> lock(_lock);
    auto const names = _rankNames.find(guildId);
    return names != _rankNames.end() && rank < names->second.size() ? names->second[rank] : "";
}

// The core does not tell others the names of the ranks.
void GuildOrderMgr::ReadRankNames()
{
    _queries.AddCallback(CharacterDatabase.AsyncQuery("SELECT guildid, rid, rname FROM guild_rank")
                             .WithCallback(
                                 [this](QueryResult result)
                                 {
                                     std::unordered_map<uint32, std::vector<std::string>> rankNames;
                                     if (result)
                                     {
                                         do
                                         {
                                             std::vector<std::string>& names = rankNames[(*result)[0].Get<uint32>()];
                                             std::size_t const rank = (*result)[1].Get<uint8>();
                                             if (names.size() <= rank)
                                             {
                                                 names.resize(rank + 1);
                                             }
                                             names[rank] = (*result)[2].Get<std::string>();
                                         } while (result->NextRow());
                                     }

                                     std::unique_lock<std::shared_mutex> lock(_lock);
                                     _rankNames.swap(rankNames);
                                 }));
}

void GuildOrderMgr::BuyBankTab(Player* leader)
{
    Guild* guild = sGuildMgr->GetGuildById(leader->GetGuildId());
    if (!guild || guild->GetLeaderGUID() != leader->GetGUID() || leader->GetMoney() < BANK_TAB_PRICE)
    {
        return;
    }

    uint32 const money = leader->GetMoney();
    guild->HandleBuyBankTab(leader->GetSession(), 0);
    // Without a new one there was a tab already.
    if (leader->GetMoney() < money)
    {
        LOG_DEBUG("playerbots", "[Guild] {} buys a tab in the bank of {}", leader->GetName(), guild->GetName());
        SetBankRights(leader);
    }

    std::unique_lock<std::shared_mutex> lock(_lock);
    _guildsWithTab.insert(guild->GetId());
}

// A guild that has its tab already gets the rights too, once after each start of the server.
void GuildOrderMgr::UpdateBankRights(Guild const* guild, Members const& members)
{
    if (_guildsWithRights.contains(guild->GetId()) || !HasBankTab(guild->GetId()))
    {
        return;
    }

    auto const leader = std::ranges::find_if(
        members, [guild](Player const* member) { return member->GetGUID() == guild->GetLeaderGUID(); });
    if (leader == members.end() || !sRandomPlayerbotMgr.IsRandomBot(*leader))
    {
        return;
    }

    _guildsWithRights.insert(guild->GetId());
    SetBankRights(*leader);
}

// Everything for the officers. In cmangos the others can take some items each day; here not the lowest rank, because
// everybody can join a guild of bots.
void GuildOrderMgr::SetBankRights(Player* leader)
{
    _queries.AddCallback(
        CharacterDatabase
            .AsyncQuery(Acore::StringFormat("SELECT rid, rname, BankMoneyPerDay FROM guild_rank WHERE guildid = {}",
                                            leader->GetGuildId()))
            .WithCallback(
                [guid = leader->GetGUID()](QueryResult result)
                {
                    Player* leader = ObjectAccessor::FindPlayer(guid);
                    Guild* guild = leader ? sGuildMgr->GetGuildById(leader->GetGuildId()) : nullptr;
                    if (!result || !guild)
                    {
                        return;
                    }

                    constexpr uint8 OFFICER = 1;
                    uint8 const lowestRank = uint8(result->GetRowCount() - 1);
                    auto const GetWithdrawSlots = [lowestRank](uint8 rank) -> uint32
                    {
                        constexpr uint8 VETERAN = 2;
                        if (rank >= lowestRank)
                        {
                            return 0;
                        }

                        return rank == VETERAN ? 10 : 5;
                    };
                    do
                    {
                        uint8 const rank = (*result)[0].Get<uint8>();
                        if (rank == GR_GUILDMASTER)
                        {
                            continue;
                        }

                        std::array<GuildBankRightsAndSlots, GUILD_BANK_MAX_TABS> rights;
                        rights[0] = rank == OFFICER ? GuildBankRightsAndSlots(0, GUILD_BANK_RIGHT_FULL,
                                                                              uint32(GUILD_WITHDRAW_SLOT_UNLIMITED))
                                                    : GuildBankRightsAndSlots(0, GUILD_BANK_RIGHT_DEPOSIT_ITEM,
                                                                              GetWithdrawSlots(rank));
                        guild->HandleSetRankInfo(leader->GetSession(), rank, (*result)[1].Get<std::string>(),
                                                 guild->GetRankRights(rank), (*result)[2].Get<uint32>(), rights);
                    } while (result->NextRow());
                }));
}

void GuildOrderMgr::OnBankItemMove(uint32 guildId)
{
    _bankMoves[guildId] = getMSTime();
}

void GuildOrderMgr::VisitBank(Player* bot)
{
    uint32 const guildId = bot->GetGuildId();
    if (!MayUseBank(guildId) || !HasBankTab(guildId))
    {
        return;
    }

    // The core does not show others what is in a bank. It saves each change at once.
    _queries.AddCallback(
        CharacterDatabase
            .AsyncQuery(Acore::StringFormat("SELECT b.TabId, b.SlotId, i.itemEntry, i.randomPropertyId "
                                            "FROM guild_bank_item b JOIN item_instance i ON i.guid = b.item_guid "
                                            "WHERE b.guildid = {}",
                                            guildId))
            .WithCallback(
                [this, guildId, guid = bot->GetGUID(), start = getMSTime()](QueryResult result)
                {
                    Player* bot = ObjectAccessor::FindPlayer(guid);
                    if (!bot || !bot->IsInWorld() || bot->GetGuildId() != guildId || !GET_PLAYERBOT_AI(bot))
                    {
                        return;
                    }

                    // Something else can lie in a slot now when a member just moved an item.
                    constexpr uint32 SAVE_TIME = 5 * IN_MILLISECONDS;
                    auto const move = _bankMoves.find(guildId);
                    bool const isOld = move != _bankMoves.end() &&
                                       GetMSTimeDiffToNow(move->second) <= GetMSTimeDiffToNow(start) + SAVE_TIME;
                    std::vector<BankItem> items;
                    if (result && !isOld)
                    {
                        do
                        {
                            items.push_back({(*result)[0].Get<uint8>(), (*result)[1].Get<uint8>(),
                                             (*result)[2].Get<uint32>(), (*result)[3].Get<int16>()});
                        } while (result->NextRow());
                    }

                    TakeFromBank(bot, items);
                    PutInBank(bot);
                }));
}

// cmangos GuildBankAction::AutoWithdraw.
void GuildOrderMgr::TakeFromBank(Player* bot, std::vector<BankItem> const& items)
{
    constexpr uint8 FULL_BAGS = 80;
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    AiObjectContext* context = botAI->GetAiObjectContext();
    Guild* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    if (!guild)
    {
        return;
    }

    bool hasGear = false;
    for (BankItem const& item : items)
    {
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item.itemId);
        if (!proto || !guild->MemberHasTabRights(bot->GetGUID(), item.tabId, GUILD_BANK_RIGHT_VIEW_TAB))
        {
            continue;
        }

        RESET_AI_VALUE(uint8, "bag space");
        if (AI_VALUE(uint8, "bag space") > FULL_BAGS)
        {
            break;
        }

        std::string const qualifier = std::to_string(item.itemId) + "," + std::to_string(item.randomPropertyId);
        RESET_AI_VALUE2(ItemUsage, "item usage", qualifier);
        ItemUsage const usage = AI_VALUE2(ItemUsage, "item usage", qualifier);
        bool const isGear = proto->InventoryType != INVTYPE_NON_EQUIP && bot->CanUseItem(proto) == EQUIP_ERR_OK &&
                            (usage == ITEM_USAGE_EQUIP || usage == ITEM_USAGE_REPLACE);
        bool const isMaterial =
            (proto->Class == ITEM_CLASS_TRADE_GOODS || proto->Class == ITEM_CLASS_REAGENT) && usage == ITEM_USAGE_SKILL;
        if (!isGear && !isMaterial)
        {
            continue;
        }

        LOG_DEBUG("playerbots", "[Guild] {} takes {} from the guild bank", bot->GetName(), proto->Name1);
        guild->SwapItemsWithInventory(bot, /*toChar*/ true, item.tabId, item.slotId, NULL_BAG, NULL_SLOT, 0);
        hasGear = hasGear || isGear;
    }

    if (hasGear)
    {
        botAI->DoSpecificAction("equip upgrades packet action", Event(), true);
    }
}

// cmangos GuildBankAction::AutoDeposit: trade goods that the bot would sell.
void GuildOrderMgr::PutInBank(Player* bot)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    AiObjectContext* context = botAI->GetAiObjectContext();
    Guild* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    if (!guild || !guild->MemberHasTabRights(bot->GetGUID(), 0, GUILD_BANK_RIGHT_DEPOSIT_ITEM))
    {
        return;
    }

    // Not in cmangos: a player can be in a guild of bots too, and must not get what a bot makes without materials. Such
    // a bot only puts in what nobody can make, such as ore, herbs and cloth, and no dust from something it made.
    bool const isFreeCrafter = SpellToCraftValue::IsFreeCrafter(botAI);
    for (Item* item : botAI->GetInventoryItems())
    {
        ItemTemplate const* proto = item->GetTemplate();
        if ((proto->Class != ITEM_CLASS_TRADE_GOODS && proto->Class != ITEM_CLASS_REAGENT) ||
            proto->Quality < ITEM_QUALITY_NORMAL || proto->Bonding == BIND_WHEN_PICKED_UP || !item->CanBeTraded())
        {
            continue;
        }

        if (isFreeCrafter && (proto->SubClass == ITEM_SUBCLASS_ENCHANTING || sItemSourceMgr.GetRecipe(proto->ItemId)))
        {
            continue;
        }

        ItemUsage const usage = AI_VALUE2(ItemUsage, "item usage", std::to_string(proto->ItemId));
        if (usage != ITEM_USAGE_VENDOR && usage != ITEM_USAGE_AH)
        {
            continue;
        }

        LOG_DEBUG("playerbots", "[Guild] {} puts {} {} in the guild bank", bot->GetName(), item->GetCount(),
                  proto->Name1);
        guild->SwapItemsWithInventory(bot, /*toChar*/ false, 0, NULL_SLOT, item->GetBagSlot(), item->GetSlot(), 0);
    }
}
