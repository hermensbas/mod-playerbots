/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTFACTORY_H
#define PLAYERBOTS_PLAYERBOTFACTORY_H

#include "InventoryAction.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include <optional>
#include <string>
#include <utility>

class Item;

namespace Trainer
{
class Trainer;
struct Spell;
}

struct ItemTemplate;

// TODO: more spec/role
/* classid+talenttree
enum spec : uint8
{
    WARRIOR ARMS = 10,
    WARRIOR FURY = 11,
    WARRIOR PROT = 12,
    ROLE_HEALER = 1,
    ROLE_MDPS = 2,
    ROLE_CDPS = 3,
};
*/

/*enum roles : uint8
{
    ROLE_TANK   = 0,
    ROLE_HEALER = 1,
    ROLE_MDPS   = 2,
    ROLE_CDPS   = 3
};*/

/// Gives a bot all that belongs to its level: talents, spells, gear, professions, supplies.
class PlayerbotFactory
{
public:
    /// `itemQuality`: the best quality of its gear. `gearScoreLimit`: the best gear. 0 = as in the settings.
    PlayerbotFactory(Player* bot, uint32 level, uint32 itemQuality = 0, uint32 gearScoreLimit = 0);

    /// A random character of the random bots.
    static ObjectGuid GetRandomBot();
    /// Builds the lists that all bots share: quests, enchantments, gems, trinkets.
    static void Init();
    /// Gives the bot what it has used up, and repairs all.
    void Refresh();
    /// Makes a new bot of this level. `incremental`: keeps what it has.
    void Randomize(bool incremental);
    static std::list<uint32> classQuestIds;
    /// Takes everything away: levels, items, spells and quests.
    void ClearEverything();
    /// Sets the skills for weapons and armor to its level.
    void InitSkills();
    /// The professions of a random bot, with the skill of its level.
    /// True when the bot learned a new profession.
    bool InitTradeSkills();
    /// Riding, with the levels of Playerbots.UseGroundMountAtMinLevel and so on.
    void InitRiding();
    /// The hammer of a smith and so on, that the bot does not have.
    static std::vector<uint32> GetProfessionTools(Player* bot);
    /// Gives it the tools for its professions.
    void InitInventorySkill();
    /// Gives it a shirt at random.
    void InitShirt();

    static uint32 tradeSkills[];
    /// Gives it talents for a build. `use_template`: one from the settings.
    /// @return the number of the build
    uint32 InitTalentsTree(bool incremental = false, bool use_template = true, bool reset = false);
    /// Few bots level with a healer build, see Playerbots.LevelingHealers.
    [[nodiscard]] bool ChoosesNewBuildAfterLeveling() const;
    /// Gives it the talents of this build from the settings.
    static void InitTalentsBySpecNo(Player* bot, int specNo, bool reset);
    /// Gives it the talents of a link.
    static void InitTalentsByParsedSpecLink(Player* bot, std::vector<std::vector<uint32>> parsedSpecLink, bool reset);
    /// Teaches it all that the trainers know for its level.
    void InitAvailableSpells();
    /// The trainers of the class of the bot, and those of the trade skills.
    static std::vector<uint32> const& GetTrainerIds(Player* bot);
    /// The same trainers in groups: those of a group teach the same.
    static std::vector<std::vector<uint32>> const& GetTrainerGroups(Player* bot);
    /// Can this trainer teach the bot this now?
    static bool CanLearnFrom(Player* bot, Trainer::Trainer const* trainer, Trainer::Spell const& spell);
    /// World bots and the bots of "addclass". For its own character a player chooses.
    static bool HasGivenProfessions(Player* bot);
    /// May the bot learn this one? Only recipes for its own professions.
    static bool IsTrainerSpellAllowedForBot(Player* bot, Trainer::Trainer const* trainer,
                                            Trainer::Spell const* trainerSpell);
    /// Teaches it spells that players get from quests, such as the forms of a druid.
    void InitClassSpells();
    /// Teaches it the spells from the settings.
    void InitSpecialSpells();
    /// Gives it gear. `incremental`: only what is better. `second_chance`: looks once more for empty slots.
    void InitEquipment(bool incremental, bool second_chance = false);
    /// Gives a hunter a pet, and sets the level and spells of each pet.
    void InitPet();
    /// The pet leaves. A bot of the server begins again, so its old one is forgotten and InitPet gives it another.
    void PutPetAway();
    /// Is there a pet that is only put away, and that it shall keep? The hunter of a player keeps every one. A bot of
    /// the server gets another one when it cannot call this one any more: an exotic one after other talents.
    bool KeepsPetPutAway() const;
    /// New talents put the pet of a hunter away. This takes it out again, else InitPet makes another one.
    void TakePetBack();
    /// `destroysOld`: also makes room for it, but never in the bags of a player's own character.
    void InitAmmo(bool destroysOld = true);
    /// One number for the level and the quality of gear.
    static uint32 CalcMixedGearScore(uint32 gs, uint32 quality);
    /// Destroys all that the bot wears, but not its tabard and shirt.
    static void DestroyEquippedGear(Player* bot);
    // The place on the body, and the item that was there.
    using OldGear = std::vector<std::pair<uint8, ObjectGuid>>;
    /// Before new gear for every place. The old gear of a player's own character goes to its bags and into `oldGear`,
    /// that of all others is destroyed. False: it cannot take everything off, so nothing has changed.
    static bool RemoveGear(Player* bot, OldGear& oldGear);
    /// The places without new gear get their old item back.
    static void PutBackGear(Player* bot, OldGear const& oldGear);
    /// Gives a bot gear up to this quality and level. `applyFinishers`: also gems and enchantments.
    static void AutoGear(Player* bot, uint32 itemQuality, uint32 ilvl, bool incremental, bool secondChance = false,
                         bool applyFinishers = true);
    /// Chooses the talents of the pet.
    void InitPetTalents();
    /// Destroys old food, potions and reagents.
    void CleanupConsumables();
    /// Gives it what its spells use up.
    void InitReagents();
    /// Gives it oil, stones, flasks and food with a buff.
    void InitConsumables();
    /// Gives it potions for health and mana.
    void InitPotions();
    /// Puts glyphs in. `increment`: only in empty slots.
    void InitGlyphs(bool increment = false);
    /// The list of glyphs in the settings for the build of the bot (ParsedSpecGlyph).
    static uint8 GetGlyphTab(Player* bot);
    /// Gives it food and drinks. Not with the cheat "food".
    void InitFood();
    /// Teaches it the mounts for its level.
    void InitMounts();
    /// Gives it four big bags.
    void InitBags(bool destroyOld = true);
    /// Puts gems and enchantments on what it wears. `destroyOld`: in place of others.
    void ApplyEnchantAndGemsNew(bool destroyOld = true);
    /// Gives it quests that players do before they go to a dungeon.
    void InitInstanceQuests();
    /// For a bot of the server the quests of Playerbots.RandomBotQuestIds count as done, without a reward. Else a death
    /// knight gets into no dungeon, and nobody into the Pit of Saron.
    void InitAccessQuests();
    /// Takes all its saves of dungeons away.
    void UnbindInstance();
    /// Gives it the keys to dungeons, from level 70 on.
    void InitKeyring();
    /// Gives it the reputation for heroic dungeons, from level 70 on.
    void InitReputation();
    /// Does the quests that open a dungeon or a raid.
    void InitAttunementQuests();
    /// Puts it in a guild, and gives it a tabard.
    void InitGuild();
    /// Gives it a tabard, now and then, as the settings say.
    void InitTabard();

private:
    enum class ProfessionSpecializationSpell : uint32
    {
        Weapon = 9787,
        Armor = 9788,
        Hammer = 17040,
        Axe = 17041,
        Sword = 17039,

        LearnWeapon = 9789,
        LearnArmor = 9790,
        LearnHammer = 39099,
        LearnAxe = 39098,
        LearnSword = 39097,

        Dragon = 10656,
        Elemental = 10658,
        Tribal = 10660,

        LearnDragon = 10657,
        LearnElemental = 10659,
        LearnTribal = 10661,

        Spellfire = 26797,
        Mooncloth = 26798,
        Shadoweave = 26801,

        Goblin = 20222,
        Gnomish = 20219,

        LearnGoblin = 20221,
        LearnGnomish = 20220,

        LearnSpellfire = 26796,
        LearnMooncloth = 26799,
        LearnShadoweave = 26800,

        Transmute = 28672,
        Elixir = 28677,
        Potion = 28675,

        LearnTransmute = 28674,
        LearnElixir = 28678,
        LearnPotion = 28676
    };

    enum class ProfessionRollType : uint32
    {
        Random = 1,
        Class = 2
    };

    /// Two professions that fit together, and how often a bot gets them.
    struct WeightedProfessionPair
    {
        uint16 firstSkill;
        uint16 secondSkill;
        uint32 weight;
    };

    /// Makes it ready for changes: alive, out of the fight and off its mount.
    void Prepare();
    // void InitSecondEquipmentSet();
    // void InitEquipmentNew(bool incremental);
    /// Can the bot wear this item: its level, class and race, and is it no item of a quest?
    bool CanEquipItem(ItemTemplate const* proto);
    /// Can the bot wear an item that it does not have?
    bool CanEquipUnseenItem(uint8 slot, uint16& dest, uint32 item);
    /// Is this one of the two main professions?
    static bool IsPrimaryTradeSkill(uint16 skillId);
    /// Is this cooking, first aid or fishing?
    static bool IsSecondaryTradeSkill(uint16 skillId);
    /// The profession that this spell of a trainer belongs to, or 0.
    static uint16 GetTrainerSpellTradeSkill(Trainer::Spell const* trainerSpell);
    /// Is this herbalism, mining or skinning?
    static bool IsGatheringTradeSkill(uint16 skillId);
    /// Is this a main profession that makes things?
    static bool IsCraftingTradeSkill(uint16 skillId);
    /// The spell with which this profession begins, or 0.
    static uint32 GetProfessionStarterSpell(uint16 skillId);
    /// The pairs of professions that fit to the class of the bot, and how often each comes.
    static std::vector<WeightedProfessionPair> GetClassProfessionPairs(Player* bot);
    /// Pairs of professions for any class, and how often each comes.
    static std::vector<WeightedProfessionPair> GetRandomProfessionPairs();
    /// Chooses a pair by chance.
    static std::pair<uint16, uint16> ChooseProfessionPair(std::vector<WeightedProfessionPair> const& professionPairs);
    /// Chooses a second profession that fits to the one that the bot has.
    static uint16 ChooseComplementaryProfession(std::vector<WeightedProfessionPair> const& professionPairs,
                                                uint16 existingSkill);
    /// Chooses only one profession, by chance.
    static uint16 ChooseSingleProfession(std::vector<WeightedProfessionPair> const& professionPairs);
    /// The number that the bot got the first time, or a new one between these limits.
    static uint32 GetStoredOrRandomValue(Player* bot, std::string const& key, uint32 minValue, uint32 maxValue);
    /// Knows the bot one of these spells?
    static bool HasAnySpell(Player* bot, std::vector<uint32> const& spells);
    /// Lets the bot learn a specialization.
    /// @return true when it knows it afterwards
    static bool LearnProfessionSpecialization(Player* bot, ProfessionSpecializationSpell knownSpell,
                                              ProfessionSpecializationSpell learnSpell);
    /// Chooses a specialization for each profession that has them.
    void InitTradeSpecializations();
    /// Transmutation, elixirs or potions, from a skill of 325 on.
    bool InitAlchemySpecialization();
    /// Goblin or gnomish, from a skill of 200 on.
    bool InitEngineeringSpecialization();
    /// Dragonscale, elemental or tribal, from a skill of 225 on.
    bool InitLeatherworkingSpecialization();
    /// Spellfire, mooncloth or shadoweave, from a skill of 350 on.
    bool InitTailoringSpecialization();
    /// Armor or weapons, and then a kind of weapon, from a skill of 225 on.
    bool InitBlacksmithingSpecialization();
    /// Sets a skill to a number that fits the level, a bit by chance.
    void SetRandomSkill(uint16 id);
    /// Takes all spells away.
    void ClearSpells();
    /// Takes all skills away.
    void ClearSkills();
    /// Teaches the spells of its talents again, after all spells were taken away.
    void RestoreTalents();
    /// Spends the free points in this tree by chance.
    void InitTalents(uint32 specNo);
    /// The level from which on a bot counts as grown up.
    [[nodiscard]] static uint32 GetFirstLevelAfterLeveling();
    /// Chooses a build by the chances of the settings. More healers when there are few.
    [[nodiscard]] uint32 ChooseSpec() const;
    /// The build against players for this tree, when the bot has such a build now.
    [[nodiscard]] std::optional<uint32> GetPvpSpecOfTab(uint8 tab) const;
    /// Spends the free points as the settings say for this build.
    void InitTalentsByTemplate(uint32 specNo);
    /// Does these quests for the bot. `withRewardItem`: it keeps the items that they give.
    void InitQuests(std::list<uint32>& questMap, bool withRewardItem = true);
    /// Destroys what is in the bags. `keepQuestItems`: not what its quests need.
    void ClearInventory(bool keepQuestItems = false);
    /// Destroys what is in the bags, on the body and in the bank.
    void ClearAllItems();
    /// Forgets all quests, also those that are done.
    void ResetQuests();

    /// How many gems of each colour the bot wears.
    std::vector<uint32> GetCurrentGemsCount();
    /// Has the bot learned to wear this kind of armor?
    bool CanEquipArmor(ItemTemplate const* proto);
    /// Is this a weapon for the class of the bot?
    bool CanEquipWeapon(ItemTemplate const* proto);
    /// Finds the trinkets that end a stun. Once, at the start.
    static void BuildCcBreakTrinketCache();
    /// Finds the tabards that somebody sells. Once, at the start.
    static void BuildTabardCache();
    /// The heaviest armor that this class wears at this level.
    uint8 GetPreferredArmorType(uint8 cls);
    /// Takes all auras away.
    void CancelAuras();
    /// Puts new items in the backpack. nullptr when there is no room.
    Item* StoreItem(uint32 itemId, uint32 count);
    /// Adds the quests that come before this one, the first at the front.
    static void AddPrevQuests(uint32 questId, std::list<uint32>& questIds);
    /// The kinds of gear that go into this slot.
    std::vector<InventoryType> GetPossibleInventoryTypeListBySlot(EquipmentSlots slot);
    /// Shows each item to the visitor. `mask`: in the bags, on the body, in the bank.
    void IterateItems(IterateItemsVisitor* visitor, IterateItemsMask mask = ITERATE_ITEMS_IN_BAGS);
    /// Shows each item in the bags to the visitor, until it says no.
    void IterateItemsInBags(IterateItemsVisitor* visitor);
    /// Shows each item on the body to the visitor, until it says no.
    void IterateItemsInEquip(IterateItemsVisitor* visitor);
    /// Shows each item in the bank to the visitor, until it says no.
    void IterateItemsInBank(IterateItemsVisitor* visitor);
    uint32 level;
    uint32 itemQuality;
    uint32 gearScoreLimit;
    static std::list<uint32> specialQuestIds;
    static std::vector<uint32> enchantSpellIdCache;
    static std::vector<uint32> enchantGemIdCache;
    static std::vector<uint32> ccBreakTrinketCache;
    static std::vector<uint32> tabardCache;

protected:
    Player* bot;
    PlayerbotAI* botAI;
};

#endif
