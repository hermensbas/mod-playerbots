/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WarlockTriggers.h"
#include "EstimatedLifetimeValue.h"
#include "GenericTriggers.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "TargetValue.h"
#include "WarlockActions.h"

static const uint32 SOUL_SHARD_ITEM_ID = 6265;

/// How many soul shards the bot has.
uint32 GetSoulShardCount(Player* bot)
{
    return bot->GetItemCount(SOUL_SHARD_ITEM_ID, false);  // false = only bags
}

// List of all Soulstone item IDs
static const std::vector<uint32> soulstoneItemIds = {
    5232,   // Minor Soulstone
    16892,  // Lesser Soulstone
    16893,  // Soulstone
    16895,  // Greater Soulstone
    16896,  // Major Soulstone
    22116,  // Master Soulstone
    36895   // Demonic Soulstone
};

/// How many soulstones the bot has.
uint32 GetSoulstoneCount(Player* bot)
{
    uint32 count = 0;
    for (uint32 id : soulstoneItemIds)
    {
        count += bot->GetItemCount(id, false);  // false = only bags
    }
    return count;
}

/// The stones of the warlock go on the weapon for one hour, so there is no aura to look for.
static bool HasWeaponWithoutStone(Player* bot)
{
    Item* weapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    return weapon && !weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT);
}

/// Has the bot a soul shard, and not this stone yet?
static bool CanCreateStone(PlayerbotAI* botAI, std::string const& name)
{
    AiObjectContext* context = botAI->GetAiObjectContext();
    return !UseWeaponStoneAction::FindStone(botAI, name) && AI_VALUE2(uint32, "item count", "soul shard") > 0;
}

bool SpellstoneTrigger::IsActive()
{
    return HasWeaponWithoutStone(bot) && UseWeaponStoneAction::FindStone(botAI, "spellstone");
}

bool FirestoneTrigger::IsActive()
{
    return HasWeaponWithoutStone(bot) && UseWeaponStoneAction::FindStone(botAI, "firestone");
}

bool HasSpellstoneTrigger::IsActive()
{
    return CanCreateStone(botAI, "spellstone");
}

bool HasFirestoneTrigger::IsActive()
{
    return CanCreateStone(botAI, "firestone");
}

bool WarlockConjuredItemTrigger::IsActive()
{
    return ItemCountTrigger::IsActive() && AI_VALUE2(uint32, "item count", "soul shard") > 0;
}

bool OutOfSoulShardsTrigger::IsActive()
{
    return GetSoulShardCount(botAI->GetBot()) == 0;
}

// The warlock of a player keeps what it has.
bool TooManySoulShardsTrigger::IsActive()
{
    constexpr uint32 MAX_SHARDS = 25;
    return GetSoulShardCount(bot) > MAX_SHARDS &&
           sPlayerbotAIConfig.IsInRandomAccountList(bot->GetSession()->GetAccountId());
}

bool SoulstoneTrigger::IsActive()
{
    for (Item* stone : AI_VALUE2(std::vector<Item*>, "inventory items", "soulstone"))
    {
        uint32 const spellId = stone->GetTemplate()->Spells[0].SpellId;
        if (spellId && !bot->GetSpellHistory()->HasCooldown(spellId, stone->GetEntry()))
        {
            return true;
        }
    }

    return false;
}

bool OutOfSoulstoneTrigger::IsActive()
{
    return !GetSoulstoneCount(bot) && GetSoulShardCount(bot);
}

bool DeathCoilInterruptTrigger::IsActive()
{
    return InterruptSpellTrigger::IsActive() && (GetTarget()->IsPlayer() || !bot->GetMap()->IsDungeon());
}

bool DemonArmorTrigger::IsActive()
{
    Unit* target = GetTarget();
    return !botAI->HasAura("demon skin", target) && !botAI->HasAura("demon armor", target) &&
           !botAI->HasAura("fel armor", target);
}

bool SoulLinkTrigger::IsActive()
{
    Unit* target = GetTarget();
    return !botAI->HasAura("soul link", target);
}

bool UnendingBreathTrigger::IsActive()
{
    return BuffTrigger::IsActive() && AI_VALUE2(bool, "swimming", "self target");
}

bool UnendingBreathOnPartyTrigger::IsActive()
{
    return BuffOnPartyTrigger::IsActive() && AI_VALUE2(bool, "swimming", "self target");
}

bool DemonicEmpowermentTrigger::IsActive()
{
    Pet* pet = bot->GetPet();
    if (!pet)
    {
        return false;
    }
    return !botAI->HasAura("demonic empowerment", pet);
}

bool DecimationTrigger::IsActive()
{
    Aura* aura = botAI->GetAura(getName(), GetTarget(), false, true);
    return aura && aura->GetDuration() > 3000;
}

// Checks if the bot's mana is below 85% and health is above a low health threshold
bool DarkPactTrigger::IsActive()
{
    // The same mana as for Life Tap. Alone the pet is the tank and needs its own mana longer.
    constexpr uint8 MAX_MANA = 85;
    return botAI->HasSpell("dark pact") &&
           AI_VALUE2(uint8, "mana", "self target") < (bot->GetGroup() ? MAX_MANA : sPlayerbotAIConfig.MediumMana);
}

bool InfernoTrigger::IsActive()
{
    constexpr uint32 SPELL_INFERNO = 1122;
    constexpr uint32 ITEM_INFERNAL_STONE = 5565;
    constexpr uint32 NPC_FELGUARD = 17252;
    if (!bot->HasSpell(SPELL_INFERNO) || bot->GetSpellHistory()->HasCooldown(SPELL_INFERNO) ||
        !bot->HasItemCount(ITEM_INFERNAL_STONE))
    {
        return false;
    }

    // The Felguard is the better demon.
    Pet* pet = bot->GetPet();
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target || (pet && pet->GetEntry() == NPC_FELGUARD))
    {
        return false;
    }

    constexpr float RANGE = 10.0f;
    constexpr uint32 MIN_ENEMIES = 4;
    constexpr float BOSS_HEALTH = 35.0f;
    return (PlayerbotAI::IsBoss(target) && target->GetHealthPct() < BOSS_HEALTH) ||
           (HasEnoughAoeTargets(botAI, target->GetPosition(), RANGE, MIN_ENEMIES) &&
            !IsSleeperNear(botAI, target->GetPosition(), RANGE));
}

bool LifeTapTrigger::IsActive()
{
    // Without a group, and mostly in a battleground too, nobody heals the bot. It taps only when it runs out of mana in
    // a fight, as in cmangos.
    if ((!bot->GetGroup() || bot->InBattleground()) &&
        (!bot->IsInCombat() || AI_VALUE2(uint8, "mana", "self target") > sPlayerbotAIConfig.LowMana))
    {
        return false;
    }

    if (AI_VALUE2(uint8, "health", "self target") <= sPlayerbotAIConfig.LowHealth)
    {
        return false;
    }

    if (!AI_VALUE2(bool, "has mana", "self target"))
    {
        return false;
    }
    if (AI_VALUE2(uint8, "mana", "self target") >= 85)
    {
        return false;
    }

    return true;
}

// Checks if the Life Tap Glyph buff is active
bool LifeTapGlyphBuffTrigger::IsActive()
{
    // The buff is not worth the health of a bot without a healer.
    if ((!bot->GetGroup() || bot->InBattleground()) &&
        AI_VALUE2(uint8, "health", "self target") < sPlayerbotAIConfig.AlmostFullHealth)
    {
        return false;
    }

    constexpr uint32 SPELL_LIFE_TAP_GLYPH = 63320;
    return bot->HasAura(SPELL_LIFE_TAP_GLYPH) && BuffTrigger::IsActive();
}

namespace
{
/// Whether the target has Curse of the Elements, or a debuff that does the same.
bool HasMoreMagicDamage(Unit const* target)
{
    // List of all spell IDs for Ebon Plague, Earth and Moon, and Curse of the Elements
    static const uint32 CurseOfTheElementsExclusiveDebuffs[] = {// Ebon Plague
                                                                51735, 51734, 51726,
                                                                // Earth and Moon (on the enemy, not the talent)
                                                                60431, 60432, 60433,
                                                                // Curse of the Elements
                                                                1490, 11721, 11722, 27228, 47865};

    return std::ranges::any_of(CurseOfTheElementsExclusiveDebuffs,
                               [target](uint32 spellId) { return target->HasAura(spellId); });
}
}  // namespace

bool OtherCurseTrigger::IsActive()
{
    Unit* target = GetTarget();
    return target && target->IsAlive() && HasMoreMagicDamage(target) &&
           !botAI->HasAura("curse of the elements", target, false, /*checkIsOwner*/ true) &&
           CurseOfAgonyTrigger::IsActive() && LivesLongEnough(botAI, target, 15.0f);
}

bool CurseOfTheElementsTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target || !target->IsAlive() || !target->IsInWorld() || HasMoreMagicDamage(target))
    {
        return false;
    }

    // It costs a turn, so not on an enemy that dies soon.
    return BuffTrigger::IsActive() && LivesLongEnough(botAI, target, 15.0f);
}

// Checks if the target has a conflicting debuff that is equal to Curse of Weakness
bool CurseOfWeaknessTrigger::IsActive()
{
    Unit* target = GetTarget();
    if (!target || !target->IsAlive() || !target->IsInWorld())
    {
        return false;
    }
    // List of all spell IDs for Curse of Weakness, Demoralizing Roar, Demoralizing Shout, and Vindication
    static const uint32 CurseOfWeaknessExclusiveDebuffs[] = {// Curse of Weakness
                                                             702, 1108, 6205, 7646, 11707, 11708, 27224, 30909, 50511,
                                                             // Demoralizing Roar
                                                             99, 1735, 9490, 9747, 9898, 26998, 48559, 48560,
                                                             // Demoralizing Shout
                                                             1160, 6190, 11554, 11555, 11556, 25202, 25203, 47437,
                                                             // Vindication
                                                             67, 26017};

    // Check if target has any of the exclusive debuffs
    for (uint32 spellId : CurseOfWeaknessExclusiveDebuffs)
    {
        if (target->HasAura(spellId))
        {
            return false;
        }
    }
    // Use default BuffTrigger logic for the rest (only trigger if debuff is missing or expiring)
    return BuffTrigger::IsActive();
}

/// A demon: its strategy, its spell and its creature.
struct WarlockPetDef
{
    char const* strategy;  // The strategy string as recognized by the AI (e.g., "imp", "voidwalker", etc.)
    uint32 spellId;        // The spell ID required to summon this pet
    uint32 npcEntry;       // The NPC entry ID for the summoned pet creature
};

// Static array with all relevant Warlock pets and their data
static const WarlockPetDef pets[] = {{"imp", 688, 416},
                                     {"voidwalker", 697, 1860},
                                     {"succubus", 712, 1863},
                                     {"felhunter", 691, 417},
                                     {"felguard", 30146, 17252}};

bool WrongPetTrigger::IsActive()
{
    // Retrieve the bot player and its current pet (if any)
    Player* bot = botAI->GetBot();
    Pet* pet = bot->GetPet();

    // Step 1: Count how many pet strategies are currently enabled for this bot.
    //         While doing so, also remember which pet strategy is the only enabled one (if that's the case).
    int enabledCount = 0;
    WarlockPetDef const* enabledPet =
        nullptr;  // Pointer to the pet definition of the enabled strategy, if only one is enabled
    for (WarlockPetDef const& pd : pets)
    {
        if (botAI->HasStrategy(pd.strategy, BOT_STATE_NON_COMBAT))
        {
            enabledCount++;
            enabledPet = &pd;  // Save the pointer to last enabled pet
        }
    }

    // Step 2: If not exactly one pet strategy is enabled, we should not trigger.
    //         This prevents ambiguous or conflicting situations.
    if (enabledCount != 1)
    {
        return false;
    }

    // Step 3: If there is no pet, do not trigger.
    if (!pet)
    {
        return false;
    }

    // Step 4: At this point, we know only one pet strategy is enabled.
    //         We check if the currently summoned pet matches the enabled strategy.
    bool correctPet = false;
    if (pet)
    {
        CreatureTemplate const* ct = pet->GetCreatureTemplate();
        // Check if the pet's NPC entry matches the expected one for the enabled strategy
        if (ct && ct->Entry == enabledPet->npcEntry)
        {
            correctPet = true;
        }
    }

    // Step 5: If the correct pet is already summoned, the trigger should not activate.
    if (correctPet)
    {
        return false;
    }

    // Step 6: Finally, check if the bot actually knows the spell to summon the desired pet.
    //         If so, the trigger is active (bot should summon the correct pet).
    if (bot->HasSpell(enabledPet->spellId))
    {
        return true;
    }

    // Step 7: If we get here, the bot doesn't know the spell required to support the active pet strategy
    return false;
}

const std::set<uint32> RainOfFireChannelCheckTrigger::RAIN_OF_FIRE_SPELL_IDS = {
    5740,   // Rain of Fire Rank 1
    6219,   // Rain of Fire Rank 2
    11677,  // Rain of Fire Rank 3
    11678,  // Rain of Fire Rank 4
    27212,  // Rain of Fire Rank 5
    47819,  // Rain of Fire Rank 6
    47820   // Rain of Fire Rank 7
};

bool RainOfFireChannelCheckTrigger::IsActive()
{
    Player* bot = botAI->GetBot();

    // Check if the bot is channeling a spell
    if (Spell* spell = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
    {
        // Only trigger if the spell being channeled is Rain of Fire
        if (RAIN_OF_FIRE_SPELL_IDS.count(spell->m_spellInfo->Id))
        {
            return !HasEnoughAoeTargets(botAI, bot->GetPosition(), sPlayerbotAIConfig.SightDistance, minEnemies);
        }
    }

    // Not channeling Rain of Fire
    return false;
}

// From cmangos, which waits for low health. Against a melee class that is too late.
bool FearPvpTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target || !target->IsPlayer() || target->GetTarget() != bot->GetGUID() ||
        !target->IsWithinCombatRange(bot, 10.0f) || target->GetDiminishing(DIMINISHING_FEAR) >= DIMINISHING_LEVEL_3)
    {
        return false;
    }

    if (AI_VALUE2(uint8, "health", "self target") > sPlayerbotAIConfig.LowHealth &&
        PlayerbotAI::IsRanged(target->ToPlayer()))
    {
        return false;
    }

    // The warlock can hold only one enemy in fear.
    for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
    {
        if (Unit* attacker = botAI->GetUnit(guid); attacker && botAI->HasAura("fear", attacker, false, true))
        {
            return false;
        }
    }

    return true;
}

bool HealthFunnelTrigger::IsActive()
{
    Pet* pet = bot->GetPet();
    return pet && pet->IsAlive() && !bot->GetGroup() && !pet->getAttackers().empty() && bot->getAttackers().empty() &&
           pet->GetHealthPct() < sPlayerbotAIConfig.LowHealth && bot->GetHealthPct() > sPlayerbotAIConfig.MediumHealth;
}

bool DrainSoulForShardTrigger::IsActive()
{
    constexpr uint32 ENOUGH = 5;
    constexpr float NEARLY_DEAD = 15.0f;
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && target->IsCreature() && target->GetHealthPct() < NEARLY_DEAD &&
           !botAI->HasCheat(BotCheatMask::item) && GetSoulShardCount(bot) < ENOUGH && bot->isHonorOrXPTarget(target);
}
