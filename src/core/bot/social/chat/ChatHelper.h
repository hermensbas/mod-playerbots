/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHATHELPER_H
#define PLAYERBOTS_CHATHELPER_H

#include "Common.h"
#include "ObjectGuid.h"
#include "PlayerbotAIAware.h"
#include "SharedDefines.h"
#include <map>
#include <vector>

class GameObject;
class Item;
class Quest;
class Player;
class PlayerbotAI;
class SpellInfo;
class WorldObject;

struct ItemTemplate;

typedef std::set<uint32> ItemIds;
typedef std::set<uint32> SpellIds;

/// An item in a chat link, and its suffix such as "of the Bear".
struct ItemWithRandomProperty
{
    uint32 itemId{0};
    int32 randomPropertyId{0};
};

/// Reads and writes chat text: links, money, names of classes and more.
class ChatHelper : public PlayerbotAIAware
{
public:
    /// For one bot.
    ChatHelper(PlayerbotAI* botAI);

    /// An amount of money as text, such as "2g 5s".
    static std::string const formatMoney(uint32 copper);
    /// Reads "2g5s10c". 0 when it is no money.
    static uint32 parseMoney(std::string const text);
    /// All items in the links of a text.
    static ItemIds parseItems(std::string const text);
    /// The item in the link, with its "of the ...".
    static ItemWithRandomProperty parseItemWithRandomProperty(std::string const text);
    /// The spell in the link, or 0.
    uint32 parseSpell(std::string const text);
    /// The text behind "Hvalue:<type>:" in a link.
    static std::string parseValue(std::string const& type, std::string const& text);

    /// The link of a quest.
    static std::string const FormatQuest(Quest const* quest);
    /// The link of an item, with "x5" behind it. `total`: how many the bot has.
    static std::string const FormatItem(ItemTemplate const* proto, uint32 count = 0, uint32 total = 0);
    /// The link of an item with its enchantments and gems, and "x5" behind it.
    static std::string const FormatItem(Item const* item, uint32 count = 0, uint32 total = 0);
    /// The link of an item by its number.
    static std::string const FormatQItem(uint32 itemId);
    /// The link of a spell.
    static std::string const FormatSpell(SpellInfo const* spellInfo);
    /// The link that shows the recipes of this player. Empty without the profession.
    static std::string const FormatProfessionLink(Player* player, uint32 skill);
    /// The link of an object, for orders about it.
    static std::string const FormatGameobject(GameObject* go);
    /// The link of a creature or object, for orders about it.
    static std::string const FormatWorldobject(WorldObject* wo);
    /// How far a part of a quest is, in green when it is done.
    static std::string const FormatQuestObjective(std::string const name, uint32 available, uint32 required);
    /// All objects in the links of a text.
    static GuidVector parseGameobjects(std::string const text);

    /// The kind of chat with this name.
    static ChatMsg parseChat(std::string const text);
    /// The name of a kind of chat.
    static std::string const FormatChat(ChatMsg chat);

    /// The class and the talents of a player as text.
    static std::string const FormatClass(Player* player, int8 spec);
    /// The name of a class.
    static std::string const FormatClass(uint8 cls);
    /// The name of a race.
    static std::string const FormatRace(uint8 race);
    /// The name of a skill.
    static std::string const FormatSkill(uint32 skill);
    /// ON in green or OFF in yellow.
    static std::string const FormatBoolean(bool flag);

    /// The quality with this name, or MAX_ITEM_QUALITY.
    static uint32 parseItemQuality(std::string const text);
    /// The name of a quality.
    static std::string const FormatItemQuality(uint32 quality);
    /// Reads the name of a kind of items.
    /// @return false when there is none
    static bool parseItemClass(std::string const text, uint32* itemClass, uint32* itemSubClass);
    /// The slot with this name, or EQUIPMENT_SLOT_END.
    static uint32 parseSlot(std::string const text);
    /// The skill with this name, or SKILL_NONE.
    uint32 parseSkill(std::string const text);

    /// Could this text mean an item: a link, a kind, a quality and so on?
    static bool parseableItem(std::string const text);

    /// Takes a text out of another one, everywhere.
    void eraseAllSubStr(std::string& mainStr, std::string const toErase);

    /// All quests in the links of a text.
    static std::set<uint32> ExtractAllQuestIds(std::string const& text);
    /// All items in the links of a text.
    static std::set<uint32> ExtractAllItemIds(std::string const& text);

private:
    /// The name of an item in the language of the server, with its "of the ...".
    static std::string const GetItemName(ItemTemplate const* proto, int32 randomPropertyId = 0);
    /// Writes known recipes in the way that a link needs them.
    static std::string EncodeRecipeBits(std::vector<bool> const& known);

    static std::map<std::string, uint32> consumableSubClasses;
    static std::map<std::string, uint32> tradeSubClasses;
    static std::map<std::string, uint32> itemQualities;
    static std::map<std::string, uint32> projectileSubClasses;
    static std::map<std::string, uint32> slots;
    static std::map<std::string, uint32> skills;
    static std::map<std::string, ChatMsg> chats;
    static std::map<uint8, std::string> classes;
    static std::map<uint8, std::string> races;
    static std::map<uint8, std::map<uint8, std::string>> specs;
};

#endif
