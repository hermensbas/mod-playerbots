/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SpellTargetsActions.h"

#include <algorithm>

#include "CharacterCache.h"
#include "Event.h"
#include "Group.h"
#include "Playerbots.h"
#include "SpellHistory.h"
#include "SpellTargetsValue.h"
#include "Tokenize.h"

namespace
{
/// A spell that a player can give to chosen members, and who needs it.
struct ChosenSpell
{
    uint8 playerClass;
    char const* targets;
    char const* name;
    /// Does this member need the spell now?
    bool (*isNeeded)(Player* member);
};

/// Has this member little mana?
bool HasLittleMana(Player* member)
{
    return member->IsAlive() && member->GetMaxPower(POWER_MANA) &&
           member->GetPowerPct(POWER_MANA) < sPlayerbotAIConfig.LowMana;
}

/// Is this member dead, and does nobody bring it back yet?
bool IsToRevive(Player* member)
{
    return member->getDeathState() == DeathState::Corpse && !member->isResurrectRequested();
}

/// Is this member in a fight?
bool IsFighting(Player* member)
{
    return member->IsAlive() && member->IsInCombat();
}

/// Is this member alive?
bool IsAlive(Player* member)
{
    return member->IsAlive();
}

/// The bot leaves its form for the spell, so everything else must be right before.
bool HasPriceOf(Player* bot, SpellInfo const* spellInfo)
{
    for (std::size_t i = 0; i < MAX_SPELL_REAGENTS; ++i)
    {
        if (spellInfo->Reagent[i] > 0 && !bot->HasItemCount(spellInfo->Reagent[i], spellInfo->ReagentCount[i]))
        {
            return false;
        }
    }

    return bot->GetPower(Powers(spellInfo->PowerType)) >=
           uint32(std::max(0, spellInfo->CalcPowerCost(bot, spellInfo->GetSchoolMask())));
}

// From cmangos.
constexpr ChosenSpell SPELLS[] = {{CLASS_DRUID, "boost target", "innervate", HasLittleMana},
                                  {CLASS_DRUID, "revive target", "rebirth", IsToRevive},
                                  {CLASS_PRIEST, "boost target", "power infusion", IsFighting},
                                  {CLASS_PRIEST, "buff target", "fear ward", IsAlive}};
}  // namespace

bool SetSpellTargetsAction::Execute(Event event)
{
    std::string const text = event.getParam();
    GuidVector members = AI_VALUE(GuidVector, getName());
    if (text.empty())
    {
        botAI->TellError("Say: " + getName() + " +<name>, -<name>, ? or none");
        return false;
    }

    if (text == "none" || text == "clear" || text == "unset")
    {
        members.clear();
    }
    else if (text != "?")
    {
        Group const* group = bot->GetGroup();
        for (std::string_view const word : Acore::Tokenize(text, ',', false))
        {
            std::string name = Acore::String::Trim(std::string(word));
            bool const isToRemove = name.starts_with('-');
            if (isToRemove || name.starts_with('+'))
            {
                name.erase(0, 1);
            }

            ObjectGuid const guid =
                normalizePlayerName(name) ? sCharacterCache->GetCharacterGuidByName(name) : ObjectGuid();
            if (!guid || (!isToRemove && (!group || !group->IsMember(guid))))
            {
                botAI->TellError(name + " is not in my group");
                continue;
            }

            std::erase(members, guid);
            if (!isToRemove)
            {
                members.push_back(guid);
            }
        }
    }

    SET_AI_VALUE(GuidVector, getName(), members);
    std::string names;
    for (ObjectGuid const guid : members)
    {
        if (std::string name; sCharacterCache->GetCharacterNameByGuid(guid, name))
        {
            names += (names.empty() ? "" : ", ") + name;
        }
    }

    botAI->TellMaster(getName() + ": " + (names.empty() ? "nobody" : names));
    return true;
}

CastOnChosenMemberAction::Choice CastOnChosenMemberAction::FindSpell(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    for (ChosenSpell const& spell : SPELLS)
    {
        if (!bot->IsClass(Classes(spell.playerClass)))
        {
            continue;
        }

        std::vector<Player*> const members = SpellTargetsValue::GetNear(botAI, spell.targets);
        uint32 const spellId = members.empty() ? 0 : AI_VALUE2(uint32, "spell id", spell.name);
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo || bot->GetSpellHistory()->HasCooldown(spellId) || !HasPriceOf(bot, spellInfo))
        {
            continue;
        }

        for (Player* member : members)
        {
            if (spell.isNeeded(member) && !member->HasAura(spellId) && bot->IsWithinLOSInMap(member))
            {
                return {spellId, member};
            }
        }
    }

    return {};
}

bool CastOnChosenMemberAction::Execute(Event /*event*/)
{
    auto const [spellId, target] = FindSpell(botAI);
    if (!target)
    {
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (bot->isMoving() && spellInfo->CalcCastTime(bot))
    {
        bot->StopMoving();
    }

    botAI->LeaveFormFor(spellInfo);
    return botAI->CanCastSpell(spellId, target) && botAI->CastSpell(spellId, target);
}
