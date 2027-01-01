/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICBUFFUTILS_H
#define PLAYERBOTS_GENERICBUFFUTILS_H

#include "Common.h"
#include <string>
#include <unordered_map>

class Aura;
class Group;
class Player;
class PlayerbotAI;
class SpellInfo;
class Unit;
enum class AutoPartyBuffMode : uint8;

namespace ai::buff
{

typedef std::unordered_map<std::string, uint32> MissingBuffReagentNoticeMap;

/// Does this setting allow it for this group?
bool IsGroupEligibleForBuffMode(Group const* group, AutoPartyBuffMode mode);

/// True when the buff should be (re)cast: topped off toward full duration during an
/// out-of-combat force-rebuff, below baseBeforeDuration ms remaining otherwise.
bool BuffBelowRefreshTarget(PlayerbotAI* botAI, Aura* aura, uint32 baseBeforeDuration);

/// Has this buff a version for the group, and may the bot use it?
bool IsGroupVariantEnabled(Player* bot, std::string const& name);

/// The buff and its version for the group, with a comma between them. Each of them counts.
std::string MakeAuraQualifierForBuff(std::string const& name);

/// The version of this buff for the whole group, or an empty text.
std::string GroupVariantFor(std::string const& name);

/// Is this a buff that comes back a moment after somebody logs in?
bool NeedsPostLoginBuffGrace(std::string const& name);

/// Did this player come into the world less than some seconds ago?
bool IsWithinPostLoginBuffGrace(Player* player);

/// Should the bot wait a moment, because the buffs of somebody are not loaded yet?
bool ShouldDeferPartyBuffEvaluationForRecentLogin(Player* bot, Unit* target, std::string const& spell);

/// Has the bot all that this spell uses up?
bool HasRequiredReagents(Player* bot, uint32 spellId);

/// Whether the target has a stronger buff of the same kind from another spell (Battle Shout and Blessing of Might). The
/// core refuses the new one then, but for an area spell it says so only after the cast.
bool IsOutranked(Unit* caster, Unit* target, SpellInfo const* spell);

/// Is the level of the target too low for this buff? The core refuses it then, but it says so only after the cast.
/// Bestial Wrath of level 40 on a pet of level 3: the bot would try it again without an end.
bool IsTooLowFor(Unit const* target, SpellInfo const* spell);

/// From now on it may tell again that something for this buff is missing.
void ClearMissingBuffReagentNotice(PlayerbotAI* botAI, std::string const& groupName);

/// Tells that something for this buff is missing, but not too often.
bool TryAnnounceMissingBuffReagents(PlayerbotAI* botAI, std::string const& baseName, std::string const& groupName);

/// The version for the group when it is better and possible, else the buff itself.
std::string UpgradeToGroupIfAppropriate(Player* bot, PlayerbotAI* botAI, std::string const& baseName,
                                        std::string* outMissingReagentGroupName = nullptr);

}

namespace ai::spell
{
/// Is this spell not ready, by itself or by its group of spells?
bool HasSpellOrCategoryCooldown(Player* bot, uint32 spellId);
}

#endif
