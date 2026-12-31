/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SkipSpellsListAction.h"
#include "Event.h"
#include "Helpers.h"
#include "LootAction.h"
#include "PlayerbotRepository.h"
#include "Playerbots.h"
#include "SkipSpellsListValue.h"
#include <cstdlib>

bool SkipSpellsListAction::Execute(Event event)
{
    std::string cmd = event.getParam();
    std::set<uint32>& skipSpells = AI_VALUE(std::set<uint32>&, "skip spells list");

    SpellIds spellIds = parseIds(cmd);
    if (!spellIds.empty())
    {
        skipSpells.clear();
        for (uint32 spellId : spellIds)
        {
            skipSpells.insert(spellId);
        }

        PlayerbotRepository::instance().Save(botAI);
        cmd = "?";
    }

    if (cmd == "reset")
    {
        skipSpells.clear();
        PlayerbotRepository::instance().Save(botAI);
        botAI->TellMaster("Ignored spell list is empty");
        return true;
    }

    if (cmd.empty() || cmd == "?")
    {
        std::ostringstream out;
        if (skipSpells.empty())
        {
            botAI->TellMaster("Ignored spell list is empty");
            return true;
        }

        out << "Ignored spell list: ";

        bool first = true;
        for (uint32 spellId : skipSpells)
        {
            SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
            if (!spellInfo)
                continue;

            if (first)
                first = false;
            else
                out << ", ";

            out << chat->FormatSpell(spellInfo);
        }

        botAI->TellMaster(out);
    }
    else
    {
        // From cmangos: several at once, "ss fireball, -frostbolt".
        if (cmd.find(',') != std::string::npos)
        {
            bool isChanged = false;
            for (std::string part : split(cmd, ','))
            {
                trim(part);
                isChanged |= !part.empty() && Execute(Event("ss", part, event.getOwner()));
            }

            return isChanged;
        }

        bool const remove = cmd.starts_with('-');
        if (remove || cmd.starts_with('+'))
            cmd = trim(cmd.erase(0, 1));

        uint32 spellId = chat->parseSpell(cmd);
        if (!spellId)
            spellId = AI_VALUE2(uint32, "spell id", cmd);

        if (!spellId)
        {
            botAI->TellError("Unknown spell");
            return false;
        }

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo)
            return false;

        std::string const name = chat->FormatSpell(spellInfo);
        bool const isChanged = remove ? skipSpells.erase(spellId) > 0 : skipSpells.insert(spellId).second;
        if (!isChanged)
        {
            botAI->TellMaster(name + (remove ? " is not in the ignored spells" : " is in the ignored spells already"));
            return false;
        }

        PlayerbotRepository::instance().Save(botAI);
        botAI->TellMaster(name + (remove ? " removed from ignored spells" : " added to ignored spells"));
        return true;
    }

    return false;
}

SpellIds SkipSpellsListAction::parseIds(std::string const text)
{
    SpellIds spellIds;
    for (std::string idText : split(text, ','))
    {
        trim(idText);
        if (idText.empty())
            continue;

        if (idText.find_first_not_of("0123456789") != std::string::npos)
            return {};

        if (uint32 const id = std::strtoul(idText.c_str(), nullptr, 10))
            spellIds.insert(id);
    }

    return spellIds;
}
