/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SaveAiAction.h"

#include "Event.h"
#include "PlayerbotRepository.h"
#include "Playerbots.h"

bool SaveAiAction::Execute(Event event)
{
    PlayerbotRepository& repository = PlayerbotRepository::instance();
    std::string const preset = event.getParam();
    if (getName() == "list ai")
    {
        std::string names;
        for (std::string const& name : repository.GetPresets(botAI))
        {
            names += (names.empty() ? "" : ", ") + name;
        }

        botAI->TellMaster(names.empty() ? "I have saved nothing under a name" : "I have saved: " + names);
        return true;
    }

    if (!preset.empty() && !PlayerbotRepository::IsPresetName(preset))
    {
        botAI->TellError("A name has only letters and numbers, 20 at most");
        return false;
    }

    if (getName() == "save ai")
    {
        if (preset.empty())
        {
            repository.Save(botAI);
        }
        else
        {
            repository.SavePreset(botAI, preset);
        }

        botAI->TellMaster("My strategies are saved");
        return true;
    }

    if (bot->InBattleground())
    {
        botAI->TellError("In a battleground I have strategies of my own. Say it again after it");
        return false;
    }

    if (preset.empty())
    {
        repository.Load(botAI);
    }

    if (preset.empty() ? !botAI->hasStoredSettings : !repository.LoadPreset(botAI, preset))
    {
        botAI->TellError("I have saved nothing" + (preset.empty() ? "" : " with the name " + preset));
        return false;
    }

    // The list has none for this place, or those of another dungeon.
    if (sPlayerbotAIConfig.ApplyInstanceStrategies)
    {
        botAI->ApplyInstanceStrategies(bot->GetMapId());
    }

    botAI->TellMaster("My strategies are back");
    return true;
}
