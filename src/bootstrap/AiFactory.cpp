/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AiFactory.h"
#include "BattlegroundMgr.h"
#include "DBCStores.h"
#include "DKAiObjectContext.h"
#include "DruidAiObjectContext.h"
#include "Engine.h"
#include "Group.h"
#include "HunterAiObjectContext.h"
#include "Item.h"
#include "LFGMgr.h"
#include "MageAiObjectContext.h"
#include "Map.h"
#include "PaladinAiObjectContext.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "PriestAiObjectContext.h"
#include "ReactionEngine.h"
#include "RogueAiObjectContext.h"
#include "ShamanAiObjectContext.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WarlockAiObjectContext.h"
#include "WarriorAiObjectContext.h"

namespace
{
constexpr uint32 SPELL_FROSTFIRE_BOLT = 44614;
constexpr uint32 SPELL_ICE_SHARDS = 15047;
constexpr uint32 SPELL_WHIRLWIND = 1680;
constexpr uint32 SPELL_CAT_FORM = 768;
constexpr uint32 SPELL_HEMORRHAGE = 16511;
constexpr uint32 SPELL_DRUID_THICK_HIDE = 16931;
constexpr uint32 SPELL_SUMMON_FELGUARD = 30146;

/// Nobody heals this bot, and nobody keeps the enemies away from it.
bool IsAlone(Player* player)
{
    return !player->GetGroup() && !player->InBattleground() && !player->InArena();
}

/// As in cmangos, not next to a player and not in a battleground, unless the configuration allows it.
bool CanJumpRandomly(Player* player, PlayerbotAI* facade)
{
    if (player->InBattleground())
    {
        return sPlayerbotAIConfig.JumpInBg;
    }

    return !facade->HasGameClientMaster() || sPlayerbotAIConfig.JumpWithPlayer;
}

/// The core ignores every request while its dungeon finder is off.
bool CanUseDungeonFinder()
{
    return sPlayerbotAIConfig.RandomBotJoinLfg &&
           sLFGMgr->isOptionEnabled(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER | lfg::LFG_OPTION_ENABLE_RAID_BROWSER |
                                    lfg::LFG_OPTION_ENABLE_SEASONAL_BOSSES);
}
}

AiObjectContext* AiFactory::createAiObjectContext(Player* player, PlayerbotAI* botAI)
{
    switch (player->getClass())
    {
        case CLASS_PRIEST:
            return new PriestAiObjectContext(botAI);
        case CLASS_MAGE:
            return new MageAiObjectContext(botAI);
        case CLASS_WARLOCK:
            return new WarlockAiObjectContext(botAI);
        case CLASS_WARRIOR:
            return new WarriorAiObjectContext(botAI);
        case CLASS_SHAMAN:
            return new ShamanAiObjectContext(botAI);
        case CLASS_PALADIN:
            return new PaladinAiObjectContext(botAI);
        case CLASS_DRUID:
            return new DruidAiObjectContext(botAI);
        case CLASS_HUNTER:
            return new HunterAiObjectContext(botAI);
        case CLASS_ROGUE:
            return new RogueAiObjectContext(botAI);
        case CLASS_DEATH_KNIGHT:
            return new DKAiObjectContext(botAI);
    }

    return new AiObjectContext(botAI);
}

uint8 AiFactory::GetPlayerSpecTab(Player* bot)
{
    std::map<uint8, uint32> tabs = GetPlayerSpecTabs(bot);

    if (bot->GetLevel() >= 10 && ((tabs[0] + tabs[1] + tabs[2]) > 0))
    {
        int8 tab = -1;
        uint32 max = 0;
        for (uint32 i = 0; i < uint32(3); i++)
        {
            if (tab == -1 || max < tabs[i])
            {
                tab = i;
                max = tabs[i];
            }
        }
        return tab;
    }
    else
    {
        uint8 tab = 0;

        switch (bot->getClass())
        {
            case CLASS_MAGE:
                tab = MAGE_TAB_FROST;
                break;
            case CLASS_PALADIN:
                tab = PALADIN_TAB_RETRIBUTION;
                break;
            case CLASS_PRIEST:
                tab = PRIEST_TAB_HOLY;
                break;
            case CLASS_WARLOCK:
                tab = WARLOCK_TAB_DEMONOLOGY;
                break;
        }

        return tab;
    }
}

std::map<uint8, uint32> AiFactory::GetPlayerSpecTabs(Player* bot)
{
    std::map<uint8, uint32> tabs = {{0, 0}, {0, 0}, {0, 0}};
    PlayerTalentMap const& talentMap = bot->GetTalentMap();
    for (PlayerTalentMap::const_iterator i = talentMap.begin(); i != talentMap.end(); ++i)
    {
        uint32 spellId = i->first;
        if ((bot->GetActiveSpecMask() & i->second->specMask) == 0)
        {
            continue;
        }
        TalentSpellPos const* talentPos = GetTalentSpellPos(spellId);
        if (!talentPos)
        {
            continue;
        }
        TalentEntry const* talentInfo = sTalentStore.LookupEntry(talentPos->talent_id);
        if (!talentInfo)
        {
            continue;
        }

        uint32 const* talentTabIds = GetTalentTabPages(bot->getClass());

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        int rank = spellInfo ? spellInfo->GetRank() : 1;
        if (talentInfo->TalentTab == talentTabIds[0])
        {
            tabs[0] += rank;
        }
        if (talentInfo->TalentTab == talentTabIds[1])
        {
            tabs[1] += rank;
        }
        if (talentInfo->TalentTab == talentTabIds[2])
        {
            tabs[2] += rank;
        }
    }
    return tabs;
}

std::string AiFactory::GetPlayerSpecName(Player* player)
{
    std::string specName;
    int tab = GetPlayerSpecTab(player);
    switch (player->getClass())
    {
        case CLASS_PRIEST:
            if (tab == PRIEST_TAB_SHADOW)
            {
                specName = "shadow";
            }
            else if (tab == PRIEST_TAB_HOLY)
            {
                specName = "holy";
            }
            else
            {
                specName = "disc";
            }
            break;
        case CLASS_SHAMAN:
            if (tab == SHAMAN_TAB_RESTORATION)
            {
                specName = "resto";
            }
            else if (tab == SHAMAN_TAB_ENHANCEMENT)
            {
                specName = "enhance";
            }
            else
            {
                specName = "elem";
            }
            break;
        case CLASS_WARRIOR:
            if (tab == WARRIOR_TAB_PROTECTION)
            {
                specName = "prot";
            }
            else if (tab == WARRIOR_TAB_FURY)
            {
                specName = "fury";
            }
            else
            {
                specName = "arms";
            }
            break;
        case CLASS_PALADIN:
            if (tab == PALADIN_TAB_HOLY)
            {
                specName = "holy";
            }
            else if (tab == PALADIN_TAB_PROTECTION)
            {
                specName = "prot";
            }
            else if (tab == PALADIN_TAB_RETRIBUTION)
            {
                specName = "retrib";
            }
            break;
        case CLASS_DRUID:
            if (tab == DRUID_TAB_BALANCE)
            {
                specName = "balance";
            }
            else if (tab == DRUID_TAB_FERAL)
            {
                specName = "feraldps";
            }
            else if (tab == DRUID_TAB_RESTORATION)
            {
                specName = "resto";
            }
            break;
        case CLASS_ROGUE:
            if (tab == ROGUE_TAB_ASSASSINATION)
            {
                specName = "assas";
            }
            else if (tab == ROGUE_TAB_COMBAT)
            {
                specName = "combat";
            }
            else if (tab == ROGUE_TAB_SUBTLETY)
            {
                specName = "subtle";
            }
            break;
        case CLASS_HUNTER:
            if (tab == HUNTER_TAB_BEAST_MASTERY)
            {
                specName = "beast";
            }
            else if (tab == HUNTER_TAB_MARKSMANSHIP)
            {
                specName = "marks";
            }
            else if (tab == HUNTER_TAB_SURVIVAL)
            {
                specName = "surv";
            }
            break;
        case CLASS_DEATH_KNIGHT:
            if (tab == DEATH_KNIGHT_TAB_BLOOD)
            {
                specName = "blooddps";
            }
            else if (tab == DEATH_KNIGHT_TAB_FROST)
            {
                specName = "frostdps";
            }
            else if (tab == DEATH_KNIGHT_TAB_UNHOLY)
            {
                specName = "unholydps";
            }
            break;
        case CLASS_MAGE:
            if (tab == MAGE_TAB_ARCANE)
            {
                specName = "arcane";
            }
            else if (tab == MAGE_TAB_FIRE)
            {
                specName = "fire";
            }
            else if (tab == MAGE_TAB_FROST)
            {
                specName = "frost";
            }
            break;
        case CLASS_WARLOCK:
            if (tab == WARLOCK_TAB_AFFLICTION)
            {
                specName = "afflic";
            }
            else if (tab == WARLOCK_TAB_DEMONOLOGY)
            {
                specName = "demo";
            }
            else if (tab == WARLOCK_TAB_DESTRUCTION)
            {
                specName = "destro";
            }
            break;
        default:
            break;
    }

    return specName;
}

// Without Cat Form the talents of a cat and a bear can be equal, so only the chosen build tells them apart.
bool AiFactory::IsCatWithoutCatForm(Player* player)
{
    // The session also knows a bot that has no AI yet. The character of somebody who plays it does not count.
    return player->getClass() == CLASS_DRUID && player->GetSession()->IsHeadless() &&
           !player->HasSpell(SPELL_CAT_FORM) && sRandomPlayerbotMgr.IsSpecCat(player->GetGUID().GetCounter());
}

// From the original mod-playerbots.
bool AiFactory::FollowsMasterInBattleground(Player* player, PlayerbotAI* botAI)
{
    return sPlayerbotAIConfig.BattlegroundBotsFollowMaster && player->InBattleground() && !player->InArena() && botAI &&
           botAI->IsAltBot();
}

void AiFactory::AddDefaultCombatStrategies(Player* player, PlayerbotAI* const facade, Engine* engine)
{
    uint8 tab = GetPlayerSpecTab(player);

    if (!player->InBattleground())
    {
        engine->addStrategiesNoInit("racials", "chat", "default", "cast time", "potions", "duel", "boost", "avoid mobs",
                                    nullptr);
    }

    // As in cmangos also without a player, but not in a dungeon (PlayerbotAI::HandleTeleportAck).
    Map const* map = player->FindMap();
    if (sPlayerbotAIConfig.AutoAvoidAoe && (facade->HasGameClientMaster() || !map || !map->IsDungeon()))
    {
        engine->addStrategy("avoid aoe", false);
    }

    // As in cmangos: "pvp" also in a fight. The bot leaves a creature for the player that attacks it.
    engine->addStrategiesNoInit("formation", "fish", "pvp", nullptr);
    if (player->HasSkill(SKILL_ENGINEERING))
    {
        engine->addStrategy("explosives", false);
    }

    switch (player->getClass())
    {
        case CLASS_PRIEST:
            if (tab == PRIEST_TAB_SHADOW)
            {
                engine->addStrategiesNoInit("shadow", "shadow debuff", "shadow aoe", nullptr);
            }
            else if (tab == PRIEST_TAB_DISCIPLINE)
            {
                engine->addStrategy("disc", false);
            }
            else  // if (tab == PRIEST_TAB_HOLY)
            {
                engine->addStrategy("holy heal", false);
            }
            engine->addStrategiesNoInit("dps assist", "cure", "cc", nullptr);
            break;

        case CLASS_MAGE:
            if (tab == MAGE_TAB_ARCANE)
            {
                engine->addStrategiesNoInit("arcane", "bdps", nullptr);
            }
            else if (tab == MAGE_TAB_FIRE)
            {
                if (player->HasSpell(SPELL_FROSTFIRE_BOLT) && player->HasAura(SPELL_ICE_SHARDS))
                {
                    engine->addStrategiesNoInit("frostfire", "bdps", nullptr);
                }
                else
                {
                    engine->addStrategiesNoInit("fire", "bdps", nullptr);
                }
            }
            else  // if (tab == MAGE_TAB_FROST)
            {
                engine->addStrategiesNoInit("frost", "bmana", nullptr);
            }
            engine->addStrategiesNoInit("dps assist", "cure", "cc", "aoe", nullptr);
            break;

        case CLASS_WARRIOR:
            if (tab == WARRIOR_TAB_PROTECTION)
            {
                engine->addStrategiesNoInit("prot", "tank assist", "pull", "pull back", "aoe", nullptr);
            }
            else if (tab == WARRIOR_TAB_ARMS || !player->HasSpell(SPELL_WHIRLWIND))
            {
                engine->addStrategiesNoInit("arms", "aoe", "dps assist", nullptr);
            }
            else  // if (tab == WARRIOR_TAB_FURY)
            {
                engine->addStrategiesNoInit("fury", "aoe", "dps assist", nullptr);
            }
            break;

        case CLASS_SHAMAN:
            if (tab == SHAMAN_TAB_ELEMENTAL)
            {
                engine->addStrategiesNoInit("ele", "stoneskin", "wrath", "mana spring", "wrath of air", nullptr);
            }
            else if (tab == SHAMAN_TAB_RESTORATION)
            {
                engine->addStrategiesNoInit("resto", "stoneskin", "flametongue", "mana spring", "wrath of air",
                                            nullptr);
            }
            else  // if (tab == SHAMAN_TAB_ENHANCEMENT)
            {
                // Magma Totem costs 27% of the base mana for 20 seconds, Searing Totem 7%. Alone the shaman needs that
                // mana to heal itself.
                engine->addStrategiesNoInit("enh", "strength of earth", IsAlone(player) ? "searing" : "magma",
                                            "healing stream", "windfury", nullptr);
            }
            engine->addStrategiesNoInit("dps assist", "cure", "aoe", nullptr);
            // Hex. The healer of a group has no time for it.
            if (tab != SHAMAN_TAB_RESTORATION)
            {
                engine->addStrategy("cc", false);
            }
            break;

        case CLASS_PALADIN:
            if (tab == PALADIN_TAB_PROTECTION)
            {
                engine->addStrategiesNoInit("prot", "tank assist", "pull", "pull back", "bthreat", "barmor", "cure",
                                            nullptr);
            }
            else if (tab == PALADIN_TAB_HOLY)
            {
                engine->addStrategiesNoInit("holy", "dps assist", "cure", "bcast", nullptr);
            }
            else  // if (tab == PALADIN_TAB_RETRIBUTION)
            {
                engine->addStrategiesNoInit("ret", "dps assist", "cure", "baoe", nullptr);
            }
            break;

        case CLASS_DRUID:
            if (tab == DRUID_TAB_BALANCE)
            {
                engine->addStrategiesNoInit("balance", "cure", "aoe", "cc", "dps assist", nullptr);
            }
            else if (tab == DRUID_TAB_RESTORATION)
            {
                engine->addStrategiesNoInit("resto", "cure", "dps assist", "tranquility", nullptr);
            }
            else
            {
                if ((player->HasSpell(SPELL_CAT_FORM) && !player->HasAura(SPELL_DRUID_THICK_HIDE)) ||
                    IsCatWithoutCatForm(player))
                {
                    engine->addStrategiesNoInit("cat", "aoe", "cc", "dps assist", "feral charge", nullptr);
                }
                else
                {
                    engine->addStrategiesNoInit("bear", "tank assist", "pull", "pull back", "feral charge", nullptr);
                }
            }
            break;

        case CLASS_HUNTER:
            if (tab == HUNTER_TAB_BEAST_MASTERY)
            {
                engine->addStrategy("bm", false);
            }
            else if (tab == HUNTER_TAB_MARKSMANSHIP)
            {
                engine->addStrategy("mm", false);
            }
            else  // if (tab == HUNTER_TAB_SURVIVAL)
            {
                engine->addStrategy("surv", false);
            }
            engine->addStrategiesNoInit("cc", "dps assist", "aoe", "bdps", nullptr);
            break;

        case CLASS_ROGUE:
            if (tab == ROGUE_TAB_COMBAT)
            {
                engine->addStrategiesNoInit("combat", nullptr);
            }
            else if (tab == ROGUE_TAB_SUBTLETY && player->HasSpell(SPELL_HEMORRHAGE))
            {
                engine->addStrategiesNoInit("subtlety", nullptr);
            }
            else  // if (tab == ROGUE_TAB_ASSASSINATION)
            {
                engine->addStrategiesNoInit("assassin", nullptr);
            }
            engine->addStrategiesNoInit("dps assist", "aoe", nullptr);
            break;

        case CLASS_WARLOCK:
            if (tab == WARLOCK_TAB_AFFLICTION)
            {
                engine->addStrategiesNoInit("affli", "curse of agony", nullptr);
            }
            else if (tab == WARLOCK_TAB_DEMONOLOGY)
            {
                engine->addStrategiesNoInit("demo", "curse of agony", "meta melee", nullptr);
            }
            else  // if (tab == WARLOCK_TAB_DESTRUCTION)
            {
                engine->addStrategiesNoInit(
                    "destro", player->GetGroup() && !player->InBattleground() ? "curse of elements" : "curse of agony",
                    nullptr);
            }
            engine->addStrategiesNoInit("cc", "dps assist", "aoe", nullptr);
            break;

        case CLASS_DEATH_KNIGHT:
            if (tab == DEATH_KNIGHT_TAB_BLOOD)
            {
                engine->addStrategiesNoInit("blood", "tank assist", "pull", "pull back", nullptr);
            }
            else if (tab == DEATH_KNIGHT_TAB_FROST)
            {
                engine->addStrategiesNoInit("frost", "frost aoe", "dps assist", nullptr);
            }
            else  // if (tab == DEATH_KNIGHT_TAB_UNHOLY)
            {
                engine->addStrategiesNoInit("unholy", "unholy aoe", "dps assist", nullptr);
            }
            break;
    }

    if (PlayerbotAI::IsTank(player, true))
    {
        engine->addStrategy("tank face", false);
    }

    if (PlayerbotAI::IsMelee(player, true) && PlayerbotAI::IsDps(player, true))
    {
        engine->addStrategy("behind", false);
    }

    if (PlayerbotAI::IsHeal(player, true))
    {
        if (sPlayerbotAIConfig.AutoSaveMana)
        {
            engine->addStrategy("save mana", false);
        }
        if (!sPlayerbotAIConfig.IsRestrictedHealerDPSMap(player->GetMapId()))
        {
            engine->addStrategy("healer dps", false);
        }
    }

    if (IsSelfBot(player) || sRandomPlayerbotMgr.IsRandomBot(player) || sRandomPlayerbotMgr.IsFreeAlt(player))
    {
        if (!player->GetGroup())
        {
            // change for heal spec
            engine->addStrategy("flee", false);
            engine->addStrategy("survive", false);
            engine->addStrategy("boost", false);
            engine->addStrategy("dps assist", false);
            engine->removeStrategy("threat", false);

            switch (player->getClass())
            {
                case CLASS_PRIEST:
                {
                    if (tab != PRIEST_TAB_SHADOW)
                    {
                        engine->addStrategiesNoInit("holy dps", "shadow debuff", "shadow aoe", nullptr);
                    }
                    break;
                }
                case CLASS_DRUID:
                {
                    if (tab == DRUID_TAB_RESTORATION)
                    {
                        engine->addStrategiesNoInit("aoe", "cc", nullptr);
                    }
                    break;
                }
                case CLASS_SHAMAN:
                {
                    if (tab == SHAMAN_TAB_RESTORATION)
                    {
                        engine->addStrategiesNoInit("ele", "aoe", "cc", nullptr);
                    }
                    break;
                }
                case CLASS_PALADIN:
                {
                    // The aura stays the one of its spec. With another one it changed it before and after each fight.
                    if (tab == PALADIN_TAB_HOLY)
                    {
                        engine->addStrategiesNoInit("ret", nullptr);
                    }
                    break;
                }
                default:
                    break;
            }
        }
    }
    if (player->GetGroup() && PlayerbotAI::IsDps(player, true))
    {
        engine->addStrategy("self heal", false);
    }

    if (sPlayerbotAIConfig.RandomBotTalk && sRandomPlayerbotMgr.IsRandomBot(player) && !player->InBattleground())
    {
        engine->addStrategy("call for help", false);
    }

    // From cmangos: a caster in a group runs to its tank (FindFleeTarget).
    if (player->GetGroup() && player->getClass() != CLASS_HUNTER && PlayerbotAI::IsRanged(player, true))
    {
        engine->addStrategy("flee", false);
    }

    if (sRandomPlayerbotMgr.IsRandomBot(player))
    {
        engine->ChangeStrategy(sPlayerbotAIConfig.RandomBotCombatStrategies);
    }
    else
    {
        engine->ChangeStrategy(sPlayerbotAIConfig.CombatStrategies);
    }

    // Battleground switch
    if (player->InBattleground() && player->GetBattleground())
    {
        if (!FollowsMasterInBattleground(player, facade))
        {
            BattlegroundTypeId bgType = player->GetBattlegroundTypeId();
            if (bgType == BATTLEGROUND_RB)
            {
                bgType = player->GetBattleground()->GetBgTypeID(true);
            }

            if (bgType == BATTLEGROUND_WS)
            {
                engine->addStrategy("warsong", false);
            }

            if (bgType == BATTLEGROUND_AB)
            {
                engine->addStrategy("arathi", false);
            }

            if (bgType == BATTLEGROUND_AV)
            {
                engine->addStrategy("alterac", false);
            }

            if (bgType == BATTLEGROUND_EY)
            {
                engine->addStrategy("eye", false);
            }

            if (bgType == BATTLEGROUND_IC)
            {
                engine->addStrategy("isle", false);
            }
        }

        if (player->InArena())
        {
            engine->addStrategy("arena", false);
            engine->addStrategiesNoInit("boost", "racials", "chat", "default", "aoe", "cast time", "dps assist",
                                        nullptr);
        }
        else
        {
            engine->addStrategiesNoInit("boost", "racials", "chat", "default", "aoe", "potions", "cast time",
                                        "dps assist", nullptr);
        }

        engine->removeStrategy("custom::say", false);
        engine->removeStrategy("flee", false);
        engine->removeStrategy("threat", false);
        engine->removeStrategy("save mana", false);
        engine->addStrategy("boost", false);
    }

    if (engine->HasStrategy("close") && CanJumpRandomly(player, facade) &&
        frand(0.0f, 1.0f) < sPlayerbotAIConfig.JumpMeleeInCombatChance)
    {
        engine->addStrategy("rpg jump", false);
    }
}

Engine* AiFactory::createCombatEngine(Player* player, PlayerbotAI* const facade, AiObjectContext* aiObjectContext)
{
    Engine* engine = new Engine(facade, aiObjectContext);
    AddDefaultCombatStrategies(player, facade, engine);
    engine->Init();
    return engine;
}

void AiFactory::AddDefaultNonCombatStrategies(Player* player, PlayerbotAI* const facade, Engine* nonCombatEngine)
{
    uint8 tab = GetPlayerSpecTab(player);

    switch (player->getClass())
    {
        case CLASS_PRIEST:
            nonCombatEngine->addStrategiesNoInit("dps assist", "cure", "rshadow", nullptr);
            break;
        case CLASS_PALADIN:
            if (tab == PALADIN_TAB_PROTECTION)
            {
                nonCombatEngine->addStrategiesNoInit("bthreat", "tank assist", "pull", "barmor", nullptr);
            }
            else if (tab == PALADIN_TAB_HOLY)
            {
                nonCombatEngine->addStrategiesNoInit("dps assist", "bcast", nullptr);
            }
            else
            {
                nonCombatEngine->addStrategiesNoInit("dps assist", "baoe", nullptr);
            }

            nonCombatEngine->addStrategiesNoInit("cure", nullptr);
            break;
        case CLASS_HUNTER:
            nonCombatEngine->addStrategiesNoInit("bdps", "dps assist", "pet", nullptr);
            break;
        case CLASS_SHAMAN:
            nonCombatEngine->addStrategiesNoInit("dps assist", "cure", nullptr);
            break;
        case CLASS_MAGE:
            if (tab == MAGE_TAB_ARCANE || tab == MAGE_TAB_FIRE)
            {
                nonCombatEngine->addStrategy("bdps", false);
            }
            else
            {
                nonCombatEngine->addStrategy("bmana", false);
            }

            nonCombatEngine->addStrategiesNoInit("dps assist", "cure", nullptr);
            break;
        case CLASS_DRUID:
            if (tab == DRUID_TAB_FERAL)
            {
                if ((player->GetLevel() >= 20 && !player->HasAura(SPELL_DRUID_THICK_HIDE)) ||
                    IsCatWithoutCatForm(player))
                {
                    nonCombatEngine->addStrategy("dps assist", false);
                }
                else
                {
                    nonCombatEngine->addStrategiesNoInit("tank assist", "pull", nullptr);
                }
            }
            else
            {
                nonCombatEngine->addStrategiesNoInit("dps assist", "cure", nullptr);
            }
            break;
        case CLASS_WARRIOR:
            if (tab == WARRIOR_TAB_PROTECTION)
            {
                nonCombatEngine->addStrategiesNoInit("tank assist", "pull", nullptr);
            }
            else
            {
                nonCombatEngine->addStrategy("dps assist", false);
            }
            break;
        case CLASS_WARLOCK:
        {
            // Alone the warlock needs a pet that holds the enemy (cmangos WarlockPetPveStrategy). The imp and the
            // felhunter are for a group.
            bool const isAlone = IsAlone(player);
            if (tab == WARLOCK_TAB_DEMONOLOGY)
            {
                nonCombatEngine->addStrategiesNoInit(
                    isAlone && !player->HasSpell(SPELL_SUMMON_FELGUARD) ? "voidwalker" : "felguard", "spellstone",
                    nullptr);
            }
            else if (tab == WARLOCK_TAB_AFFLICTION)
            {
                nonCombatEngine->addStrategiesNoInit(isAlone ? "voidwalker" : "felhunter", "spellstone", nullptr);
            }
            else if (tab == WARLOCK_TAB_DESTRUCTION)
            {
                nonCombatEngine->addStrategiesNoInit(isAlone ? "voidwalker" : "imp", "firestone", nullptr);
            }

            // As in cmangos: in a group for a healer or a tank.
            nonCombatEngine->addStrategiesNoInit("dps assist", isAlone ? "ss self" : "ss healer", nullptr);
            break;
        }
        case CLASS_DEATH_KNIGHT:
            if (tab == DEATH_KNIGHT_TAB_BLOOD)
            {
                nonCombatEngine->addStrategiesNoInit("tank assist", "pull", nullptr);
            }
            else
            {
                nonCombatEngine->addStrategy("dps assist", false);
            }
            break;
        default:
            nonCombatEngine->addStrategy("dps assist", false);
            break;
    }

    if (!player->InBattleground())
    {
        nonCombatEngine->addStrategiesNoInit("nc", "food", "chat", sPlayerbotAIConfig.GetFollowStrategy(), "default",
                                             "force rebuff", "quest", "loot", "gather", "duel", "pvp", "buff", "mount",
                                             "emote", "avoid mobs", nullptr);
    }

    // Also in a battleground: a bot that comes from the water puts its fishing pole away.
    nonCombatEngine->addStrategy("fish", false);

    if (sPlayerbotAIConfig.AutoSaveMana && PlayerbotAI::IsHeal(player, true))
    {
        nonCombatEngine->addStrategy("save mana", false);
    }

    if ((sRandomPlayerbotMgr.IsRandomBot(player)) && !player->InBattleground())
    {
        Player* master = facade->GetMaster();

        // let 25% of free bots start duels.
        if (!urand(0, 3))
        {
            nonCombatEngine->addStrategy("start duel", false);
        }

        // Steps aside when it stands in another bot and a player can see it (cmangos).
        nonCombatEngine->addStrategy("collision", false);

        if (CanUseDungeonFinder())
        {
            nonCombatEngine->addStrategy("lfg", false);
        }

        if (!player->GetGroup() || player->GetGroup()->GetLeaderGUID() == player->GetGUID())
        {
            // let 25% of random not grouped (or grp leader) bots help other players
            // if (!urand(0, 3))
            //     nonCombatEngine->addStrategy("attack tagged");

            // nonCombatEngine->addStrategy("pvp", false);
            // nonCombatEngine->addStrategy("collision");
            nonCombatEngine->addStrategy("group", false);
            nonCombatEngine->addStrategy("grind", false);

            // As in cmangos also while a player leads it: it makes things for its guild, but does not travel for it.
            nonCombatEngine->addStrategy("guild", false);
            nonCombatEngine->addStrategy("rpg", false);

            if (sPlayerbotAIConfig.RandomBotJoinBG)
            {
                nonCombatEngine->addStrategy("bg", false);
            }

            if (!master || GET_PLAYERBOT_AI(master))
            {
                nonCombatEngine->addStrategy("maintenance", false);
            }

            nonCombatEngine->ChangeStrategy(sPlayerbotAIConfig.RandomBotNonCombatStrategies);
        }
        else
        {
            if (facade)
            {
                if (master)
                {
                    PlayerbotAI* masterBotAI = GET_PLAYERBOT_AI(master);
                    if (masterBotAI || sRandomPlayerbotMgr.IsRandomBot(player))
                    {
                        // nonCombatEngine->addStrategy("pvp", false);
                        // nonCombatEngine->addStrategy("collision");
                        bool const isLedByBot = masterBotAI && !IsSelfBot(master);
                        nonCombatEngine->addStrategy("guild", false);
                        if (masterBotAI)
                        {
                            nonCombatEngine->addStrategy("maintenance", false);
                        }

                        if (isLedByBot)
                        {
                            nonCombatEngine->addStrategy("group", false);
                            nonCombatEngine->addStrategy("grind", false);
                        }

                        // It has no goals of its own then, and only visits the NPCs around the one that leads it
                        // (cmangos).
                        if ((!masterBotAI || isLedByBot) && sPlayerbotAIConfig.UseWanderAsDefaultFollowStrategy)
                        {
                            nonCombatEngine->addStrategy("rpg", false);
                        }

                        nonCombatEngine->ChangeStrategy(sPlayerbotAIConfig.RandomBotNonCombatStrategies);
                    }
                    else
                    {
                        // nonCombatEngine->addStrategy("pvp", false);
                        nonCombatEngine->ChangeStrategy(sPlayerbotAIConfig.NonCombatStrategies);
                    }
                }
            }
        }
    }
    else
    {
        // The character of a player quests and fights on its own. Without "maintenance" and "guild": those use up or
        // give away what it has.
        if (sRandomPlayerbotMgr.IsFreeAlt(player) && !facade->HasGameClientMaster() && !player->InBattleground())
        {
            nonCombatEngine->addStrategy("collision", false);
            nonCombatEngine->addStrategy("grind", false);
            nonCombatEngine->addStrategy("rpg", false);
        }

        nonCombatEngine->ChangeStrategy(sPlayerbotAIConfig.NonCombatStrategies);
    }

    // Battleground switch
    if (player->InBattleground() && player->GetBattleground())
    {
        nonCombatEngine->addStrategiesNoInit("nc", "chat", "default", "force rebuff", "buff", "food", "mount", "pvp",
                                             "collision", "dps assist", "attack tagged", "emote", nullptr);
        nonCombatEngine->removeStrategy("custom::say", false);
        // NonCombatStrategies in the configuration can bring these in.
        nonCombatEngine->removeStrategy("rpg", false);
        nonCombatEngine->removeStrategy("grind", false);
        nonCombatEngine->removeStrategy("loot", false);

        if (FollowsMasterInBattleground(player, facade))
        {
            nonCombatEngine->addStrategy("follow", false);
        }
        else
        {
            BattlegroundTypeId bgType = player->GetBattlegroundTypeId();
            if (bgType == BATTLEGROUND_RB)
            {
                bgType = player->GetBattleground()->GetBgTypeID(true);
            }

            if ((bgType <= BATTLEGROUND_EY || bgType == BATTLEGROUND_IC) &&
                !player->InArena())  // do not add for not supported bg or arena
            {
                nonCombatEngine->addStrategy("battleground", false);
            }

            if (bgType == BATTLEGROUND_WS)
            {
                nonCombatEngine->addStrategy("warsong", false);
            }

            if (bgType == BATTLEGROUND_AV)
            {
                nonCombatEngine->addStrategy("alterac", false);
            }

            if (bgType == BATTLEGROUND_AB)
            {
                nonCombatEngine->addStrategy("arathi", false);
            }

            if (bgType == BATTLEGROUND_EY)
            {
                nonCombatEngine->addStrategy("eye", false);
            }

            if (bgType == BATTLEGROUND_IC)
            {
                nonCombatEngine->addStrategy("isle", false);
            }
        }

        if (player->InArena())
        {
            nonCombatEngine->addStrategy("arena", false);
            nonCombatEngine->removeStrategy("mount", false);
        }
    }

    if (CanJumpRandomly(player, facade) && frand(0.0f, 1.0f) < sPlayerbotAIConfig.JumpNoCombatChance)
    {
        nonCombatEngine->addStrategy("rpg jump", false);
    }

    if (sPlayerbotAIConfig.Llm.mode == LlmMode::STRATEGY_FOR_ALL)
    {
        nonCombatEngine->addStrategy("ai chat", false);
    }
}

Engine* AiFactory::createNonCombatEngine(Player* player, PlayerbotAI* const facade, AiObjectContext* aiObjectContext)
{
    Engine* nonCombatEngine = new Engine(facade, aiObjectContext);

    AddDefaultNonCombatStrategies(player, facade, nonCombatEngine);
    nonCombatEngine->Init();
    return nonCombatEngine;
}

void AiFactory::AddDefaultDeadStrategies(Player* player, PlayerbotAI* const facade, Engine* deadEngine)
{
    (void)facade;  // unused and remove warning
    deadEngine->addStrategiesNoInit("dead", "stay", "chat", "default", "follow", nullptr);

    if (sRandomPlayerbotMgr.IsRandomBot(player))
    {
        // It leaves a bad group also when it is dead.
        deadEngine->addStrategy("group", false);
        if (!player->GetGroup())
        {
            deadEngine->removeStrategy("follow", false);
        }
    }
}

Engine* AiFactory::createDeadEngine(Player* player, PlayerbotAI* const facade, AiObjectContext* AiObjectContext)
{
    Engine* deadEngine = new Engine(facade, AiObjectContext);
    AddDefaultDeadStrategies(player, facade, deadEngine);
    deadEngine->Init();
    return deadEngine;
}

void AiFactory::AddDefaultReactionStrategies(Player* player, PlayerbotAI* const /*facade*/,
                                             ReactionEngine* reactionEngine)
{
    reactionEngine->addStrategies("react", "chat", nullptr);

    if (sRandomPlayerbotMgr.IsRandomBot(player))
    {
        reactionEngine->ChangeStrategy(sPlayerbotAIConfig.RandomBotReactStrategies);
    }
    else
    {
        reactionEngine->ChangeStrategy(sPlayerbotAIConfig.ReactStrategies);
    }
}

ReactionEngine* AiFactory::createReactionEngine(Player* player, PlayerbotAI* const facade,
                                                AiObjectContext* aiObjectContext)
{
    ReactionEngine* reactionEngine = new ReactionEngine(facade, aiObjectContext);
    AddDefaultReactionStrategies(player, facade, reactionEngine);
    reactionEngine->Init();
    return reactionEngine;
}
