/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ChangeTalentsAction.h"
#include "AiFactory.h"
#include "AiObjectContext.h"
#include "ChatHelper.h"
#include "Event.h"
#include "Log.h"
#include "PaladinHelper.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotFactory.h"
#include "PlayerbotRepository.h"
#include "RandomPlayerbotMgr.h"
#include "World.h"
#include "WorldConfig.h"

void ChangeTalentsAction::ResetForNewBuild()
{
    // Else those of the old build come back with the next leader, duel or battleground.
    PlayerbotRepository::instance().DeleteStrategies(botAI);
    botAI->ResetStrategies();
    ai::paladin::DropRighteousFury(bot);
}

bool ChangeTalentsAction::Execute(Event event)
{
    auto* flag = botAI->GetAiObjectContext()->GetValue<bool>("custom_glyphs");  // Added for custom Glyphs

    if (flag->Get())  // Added for custom Glyphs
    {
        flag->Set(false);
        LOG_INFO("playerbots", "Custom Glyph Flag set to OFF");
    }
    std::string param = event.getParam();

    std::ostringstream out;

    if (!param.empty())
    {
        if (param.find("help") != std::string::npos)
        {
            out << TalentsHelp();
        }
        else if (param.find("switch") != std::string::npos)
        {
            // Without a number the other one.
            uint8 const other = bot->GetActiveSpec() == 0 ? 1 : 0;
            uint8 const spec = param.find("switch 1") != std::string::npos   ? 0
                               : param.find("switch 2") != std::string::npos ? 1
                                                                             : other;
            if (spec == 1 && bot->GetSpecsCount() == 1 &&
                bot->GetLevel() >= sWorld->getIntConfig(CONFIG_MIN_DUALSPEC_LEVEL))
            {
                bot->CastSpell(bot, 63680, true, nullptr, nullptr, bot->GetGUID());
                bot->CastSpell(bot, 63624, true, nullptr, nullptr, bot->GetGUID());
            }

            bot->ActivateSpec(spec);
            if (bot->GetActiveSpec() == spec)
            {
                out << (spec == 0 ? "Active first talent" : "Active second talent");
                ResetForNewBuild();
            }
            else
            {
                out << "I cannot switch my talents now";
            }
        }
        else if (param.find("autopick") != std::string::npos)
        {
            PlayerbotFactory factory(bot, bot->GetLevel());
            factory.InitTalentsTree(true);
            out << "Auto pick talents";
            ResetForNewBuild();
        }
        else if (param == "reset")
        {
            // From cmangos.
            bot->resetTalents(true);
            bot->SendTalentsInfoData(false);
            sRandomPlayerbotMgr.SetValue(bot, "specNo", 0);
            sRandomPlayerbotMgr.SetValue(bot, "specLink", 0);
            out << "I forgot my talents";
            ResetForNewBuild();
        }
        else if (param.find("spec list") != std::string::npos)
        {
            out << SpecList();
        }
        else if (param.find("spec ") != std::string::npos)
        {
            param = param.substr(5);
            out << SpecPick(param);
        }
        else if (param.find("apply ") != std::string::npos)
        {
            param = param.substr(6);
            out << SpecApply(param);
        }
        else
        {
            out << "Unknown command.";
        }
    }
    else
    {
        uint32 tab = AiFactory::GetPlayerSpecTab(bot);
        out << "My current talent spec is: "
            << "|h|cffffffff";
        out << chat->FormatClass(bot, tab) << "\n";
        out << TalentsHelp();
    }

    botAI->TellMaster(out);

    return true;
}

std::string ChangeTalentsAction::TalentsHelp()
{
    std::ostringstream out;
    out << "Talents usage: talents switch <1/2>, talents autopick, talents reset, talents spec list, "
           "talents spec <specName>, talents apply <link>.";
    return out.str();
}

std::string ChangeTalentsAction::SpecList()
{
    int cls = bot->getClass();
    int specFound = 0;
    std::ostringstream out;
    for (int specNo = 0; specNo < MAX_SPECNO; ++specNo)
    {
        if (sPlayerbotAIConfig.PremadeSpecName[cls][specNo].size() == 0)
        {
            break;
        }
        specFound++;
        std::ostringstream out;
        std::vector<std::vector<uint32>> parsed = sPlayerbotAIConfig.ParsedSpecLinkOrder[cls][specNo][80];
        std::unordered_map<int, int> tabCount;
        tabCount[0] = tabCount[1] = tabCount[2] = 0;
        for (auto& item : parsed)
        {
            tabCount[item[0]] += item[3];
        }
        out << specFound << ". " << sPlayerbotAIConfig.PremadeSpecName[cls][specNo] << " (";
        out << tabCount[0] << "-" << tabCount[1] << "-" << tabCount[2] << ")";
        botAI->TellMasterNoFacing(out.str());
    }
    out << "Total " << specFound << " specs found";
    return out.str();
}

std::string ChangeTalentsAction::SpecPick(std::string param)
{
    int cls = bot->getClass();
    // int specFound = 0; //not used, line marked for removal.
    for (int specNo = 0; specNo < MAX_SPECNO; ++specNo)
    {
        if (sPlayerbotAIConfig.PremadeSpecName[cls][specNo].size() == 0)
        {
            break;
        }
        if (sPlayerbotAIConfig.PremadeSpecName[cls][specNo] == param)
        {
            PlayerbotFactory::InitTalentsBySpecNo(bot, specNo, true);

            PlayerbotFactory factory(bot, bot->GetLevel());
            factory.InitGlyphs(false);
            ResetForNewBuild();

            std::ostringstream out;
            out << "Picking " << sPlayerbotAIConfig.PremadeSpecName[cls][specNo];
            return out.str();
        }
    }
    std::ostringstream out;
    out << "Spec " << param << " not found";
    return out.str();
}

std::string ChangeTalentsAction::SpecApply(std::string param)
{
    int cls = bot->getClass();
    std::ostringstream out;
    std::vector<std::vector<uint32>> parsedSpecLink = PlayerbotAIConfig::ParseTempTalentsOrder(cls, param);
    if (parsedSpecLink.size() == 0)
    {
        out << "Invalid link " << param;
        return out.str();
    }
    PlayerbotFactory::InitTalentsByParsedSpecLink(bot, parsedSpecLink, true);
    // The link replaces the build, so the druid is no cat by that one any more.
    if (AiFactory::IsCatWithoutCatForm(bot))
    {
        sRandomPlayerbotMgr.SetValue(bot, "specNo", 0);
    }

    ResetForNewBuild();
    out << "Applying " << param;
    return out.str();
}
