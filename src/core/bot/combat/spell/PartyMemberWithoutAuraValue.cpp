/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PartyMemberWithoutAuraValue.h"

#include "GenericBuffUtils.h"
#include "Playerbots.h"

extern std::vector<std::string> split(std::string const s, char delim);

/// Is this a member that does not have the buff, and can get it?
class PlayerWithoutAuraPredicate : public FindPlayerPredicate, public PlayerbotAIAware
{
public:
    /// `aura`: the names of the buff, with a comma between them. Each of them counts.
    PlayerWithoutAuraPredicate(PlayerbotAI* botAI, std::string const aura)
        : FindPlayerPredicate(), PlayerbotAIAware(botAI), auras(split(aura, ','))
    {
        if (!auras.empty() && !ai::buff::GroupVariantFor(auras.front()).empty())
        {
            uint32 const spellId = botAI->GetAiObjectContext()->GetValue<uint32>("spell id", auras.front())->Get();
            buffSpellInfo = sSpellMgr->GetSpellInfo(spellId);
        }
    }

public:
    /// Is it one? Not when the member has too low a level for it.
    bool Check(Unit* unit) override
    {
        if (!unit->IsAlive() || (buffSpellInfo && !buffSpellInfo->GetAuraRankForLevel(unit->GetLevel())))
        {
            return false;
        }

        // Only a member that swims, or one who stands on the bank keeps the shaman from the others. Not one that dives.
        if (!auras.empty() && auras.front() == "water walking" && (!unit->isSwimming() || unit->IsUnderWater()))
        {
            return false;
        }

        for (std::vector<std::string>::iterator i = auras.begin(); i != auras.end(); ++i)
        {
            if (!ai::buff::BuffBelowRefreshTarget(botAI, botAI->GetAura(*i, unit), 0))
            {
                return false;
            }
        }

        return true;
    }

private:
    std::vector<std::string> auras;
    SpellInfo const* buffSpellInfo = nullptr;
};

Unit* PartyMemberWithoutAuraValue::Calculate()
{
    PlayerWithoutAuraPredicate predicate(botAI, qualifier);
    if (Unit* target = FindPartyMember(predicate))
    {
        return target;
    }

    // From cmangos ("friendly unit without aura"): the buffs of a class are for others in a town too.
    std::string const spell = qualifier.substr(0, qualifier.find(','));
    if (ai::buff::GroupVariantFor(spell).empty() ||
        AI_VALUE2(uint8, "mana", "self target") < sPlayerbotAIConfig.MediumMana)
    {
        return nullptr;
    }

    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "players to buff"))
    {
        Player* player = ObjectAccessor::GetPlayer(*bot, guid);
        if (player && predicate.Check(player) && Check(player))
        {
            return player;
        }
    }

    return nullptr;
}
