/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AutoMaintenanceOnLevelupAction.h"
#include "BroadcastHelper.h"
#include "PaladinHelper.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotFactory.h"
#include "RandomPlayerbotMgr.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

bool AutoMaintenanceOnLevelupAction::Execute(Event /*event*/)
{
    AutoPickTalents();
    AutoLearnSpell();
    AutoTeleportForLevel();
    AutoUpgradeEquip();

    return true;
}

void AutoMaintenanceOnLevelupAction::AutoTeleportForLevel()
{
    if (!sPlayerbotAIConfig.AutoTeleportForLevel || !sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return;
    }

    if (botAI->HasGameClientMaster())
    {
        return;
    }

    // Not from a ship or a zeppelin that a player put the bot on.
    if (bot->GetTransport())
    {
        return;
    }

    sRandomPlayerbotMgr.RandomTeleportForLevel(bot);
    return;
}

void AutoMaintenanceOnLevelupAction::AutoPickTalents()
{
    bool const isRandomBot = sRandomPlayerbotMgr.IsRandomBot(bot);
    if (!(isRandomBot ? sPlayerbotAIConfig.AutoPickTalents : sPlayerbotAIConfig.AutoPickTalentsForPlayerControlledBots))
    {
        return;
    }

    if (bot->GetFreeTalentPoints() <= 0)
    {
        return;
    }

    PlayerbotFactory factory(bot, bot->GetLevel());
    // Not the healer of a player's group.
    bool const choosesNewBuild = !botAI->HasGameClientMaster() && factory.ChoosesNewBuildAfterLeveling();
    factory.InitPetTalents();  // first: the new talents of a hunter load its pet again, and that takes a moment
    factory.InitTalentsTree(!choosesNewBuild, true, isRandomBot);
    // Without Titan's Grip for a moment, the second weapon of a warrior went into its bags.
    if (isRandomBot && bot->getClass() == CLASS_WARRIOR)
    {
        botAI->DoSpecificAction("equip upgrades packet action", Event(), true);
    }

    // Without the cheat the bot buys the glyphs that it misses (GlyphHelpers).
    if (isRandomBot && botAI->HasCheat(BotCheatMask::glyph))
    {
        factory.InitGlyphs(/*increment*/ !choosesNewBuild);  // only the slots that this level opens, or all
    }

    // The first talents, and some later ones, change how a bot fights. In the group of a player that is their choice.
    if (isRandomBot && !botAI->HasGameClientMaster())
    {
        botAI->ResetStrategies(false);
        ai::paladin::DropRighteousFury(bot);
    }
}

void AutoMaintenanceOnLevelupAction::AutoLearnSpell()
{
    std::ostringstream out;
    LearnSpells(&out);

    if (!out.str().empty())
    {
        std::string const temp = out.str();
        out.seekp(0);
        out << "Learned spells: ";
        out << temp;
        out.seekp(-2, out.cur);
        out << ".";
        botAI->TellMaster(out);
    }
    return;
}

void AutoMaintenanceOnLevelupAction::LearnSpells(std::ostringstream* out)
{
    BroadcastHelper::BroadcastLevelup(botAI, bot);
    if (!sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return;
    }

    PlayerbotFactory factory(bot, bot->GetLevel());
    // Not in cmangos: the skill of the professions grows with the level. Else a bot cannot take the herbs, the ore, the
    // skins and the fish of the place where it is.
    if (sPlayerbotAIConfig.AutoLearnTrainerSpells)
    {
        factory.InitSkills();
    }
    else
    {
        factory.InitTradeSkills();
        // The better rod of an enchanter and so on.
        factory.InitInventorySkill();
    }

    // What a new character has, or what a class gets from a quest: no trainer has it.
    factory.InitClassSpells();
    if (sPlayerbotAIConfig.AutoLearnTrainerSpells)
    {
        factory.InitAvailableSpells();
    }

    factory.InitSpecialSpells();
    factory.InitPet();
    if (sPlayerbotAIConfig.AutoLearnQuestSpells)
    {
        LearnQuestSpells(out);
    }
}

void AutoMaintenanceOnLevelupAction::LearnQuestSpells(std::ostringstream* out)
{
    ObjectMgr::QuestMap const& questTemplates = sObjectMgr->GetQuestTemplates();
    for (ObjectMgr::QuestMap::const_iterator i = questTemplates.begin(); i != questTemplates.end(); ++i)
    {
        Quest const* quest = i->second;

        if (!quest->GetRequiredClasses() || quest->IsRepeatable() || quest->GetMinLevel() < 10 ||
            quest->GetMinLevel() > bot->GetLevel())
        {
            continue;
        }

        if (!bot->SatisfyQuestClass(quest, false) || !bot->SatisfyQuestRace(quest, false) ||
            !bot->SatisfyQuestSkill(quest, false))
        {
            continue;
        }

        int32 spellId = quest->GetRewSpellCast();
        if (!spellId)
        {
            continue;
        }

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo)
        {
            continue;
        }

        bool found = false;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (spellInfo->Effects[i].Effect == SPELL_EFFECT_LEARN_SPELL && spellInfo->Effects[i].TriggerSpell &&
                !bot->HasSpell(spellInfo->Effects[i].TriggerSpell))
            {
                if (SpellInfo const* triggeredInfo = sSpellMgr->GetSpellInfo(spellInfo->Effects[i].TriggerSpell))
                {
                    if (triggeredInfo->Effects[0].Effect == SPELL_EFFECT_TRADE_SKILL)
                    {
                        break;
                    }
                }

                found = true;
                break;
            }
        }

        if (!found)
        {
            continue;
        }

        bot->CastSpell(bot, spellId, true);

        uint32 rewSpellId = quest->GetRewSpell();
        if (rewSpellId)
        {
            if (SpellInfo const* rewSpellInfo = sSpellMgr->GetSpellInfo(rewSpellId))
            {
                *out << FormatSpell(rewSpellInfo) << ", ";
                continue;
            }
        }

        *out << FormatSpell(spellInfo) << ", ";
    }
}

std::string const AutoMaintenanceOnLevelupAction::FormatSpell(SpellInfo const* sInfo)
{
    std::ostringstream out;
    std::string const rank = sInfo->Rank[0];

    if (rank.empty())
    {
        out << "|cffffffff|Hspell:" << sInfo->Id << "|h[" << sInfo->SpellName[LOCALE_enUS] << "]|h|r";
    }
    else
    {
        out << "|cffffffff|Hspell:" << sInfo->Id << "|h[" << sInfo->SpellName[LOCALE_enUS] << " " << rank << "]|h|r";
    }

    return out.str();
}

void AutoMaintenanceOnLevelupAction::AutoUpgradeEquip()
{
    if (!sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return;
    }

    PlayerbotFactory factory(bot, bot->GetLevel());

    // Not what a player gave it.
    if (!botAI->HasGameClientMaster())
    {
        factory.CleanupConsumables();
    }

    factory.InitAmmo();
    factory.InitReagents();
    factory.InitFood();
    factory.InitConsumables();
    factory.InitPotions();

    if (sPlayerbotAIConfig.AutoUpgradeEquip)
    {
        factory.InitEquipment(true);
    }
}
