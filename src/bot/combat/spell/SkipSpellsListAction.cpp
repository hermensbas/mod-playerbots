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
            {
                continue;
            }

            if (first)
            {
                first = false;
            }
            else
            {
                out << ", ";
            }

            out << chat->FormatSpell(spellInfo);
        }

        botAI->TellMaster(out);
    }
    else
    {
        // From cmangos: several at once, "ss fireball, -frostbolt".
        bool isChanged = false;
        for (std::string part : split(cmd, ','))
        {
            trim(part);
            isChanged |= !part.empty() && Change(part);
        }

        // Once for all parts: the map waits for the database.
        if (isChanged)
        {
            PlayerbotRepository::instance().Save(botAI);
        }

        return isChanged;
    }

    return false;
}

// "+fireball" or "fireball" puts it on the list, "-fireball" takes it off.
bool SkipSpellsListAction::Change(std::string spell)
{
    bool const remove = spell.starts_with('-');
    if (remove || spell.starts_with('+'))
    {
        spell = trim(spell.erase(0, 1));
    }

    // A link, a name, or a number: "+2825".
    uint32 spellId = chat->parseSpell(spell);
    if (!spellId)
    {
        spellId = AI_VALUE2(uint32, "spell id", spell);
    }

    if (!spellId && spell.find_first_not_of("0123456789") == std::string::npos)
    {
        spellId = std::strtoul(spell.c_str(), nullptr, 10);
    }

    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId) : nullptr;
    if (!spellInfo)
    {
        botAI->TellError("Unknown spell");
        return false;
    }

    std::set<uint32>& skipSpells = AI_VALUE(std::set<uint32>&, "skip spells list");
    std::string const name = chat->FormatSpell(spellInfo);
    bool const isChanged = remove ? skipSpells.erase(spellId) > 0 : skipSpells.insert(spellId).second;
    if (!isChanged)
    {
        botAI->TellMaster(name + (remove ? " is not in the ignored spells" : " is in the ignored spells already"));
        return false;
    }

    botAI->TellMaster(name + (remove ? " removed from ignored spells" : " added to ignored spells"));
    return true;
}

SpellIds SkipSpellsListAction::parseIds(std::string const text)
{
    SpellIds spellIds;
    for (std::string idText : split(text, ','))
    {
        trim(idText);
        if (idText.empty())
        {
            continue;
        }

        if (idText.find_first_not_of("0123456789") != std::string::npos)
        {
            return {};
        }

        if (uint32 const id = std::strtoul(idText.c_str(), nullptr, 10))
        {
            spellIds.insert(id);
        }
    }

    return spellIds;
}
