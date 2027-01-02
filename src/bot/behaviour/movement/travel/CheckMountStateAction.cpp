/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CheckMountStateAction.h"
#include "MoveSpline.h"
#include "PlayerbotsDatabase.h"
#include "AreaDefines.h"
#include "BattleGroundTactics.h"
#include "BattlegroundEY.h"
#include "BattlegroundWS.h"
#include "BotMovementFlags.h"
#include "DBCStores.h"
#include "Event.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotSpellRepository.h"
#include "Playerbots.h"
#include "PositionValue.h"
#include "ServerFacade.h"
#include "SpellAuraEffects.h"

static constexpr uint32 SPELL_COLD_WEATHER_FLYING = 54197;

// The longest range of a spell or shot, with talents. A bot that casts can stop there, and cannot do it on its mount.
static constexpr float LONGEST_SPELL_RANGE = 41.0f;

// The bot is not that far below the ground by rounding: it is under it.
static constexpr float MAX_ROUNDING = 2.0f;

// Preferred mounts per bot, loaded once at startup by LoadPreferredMounts()
std::unordered_map<uint32, PreferredMountCache> CheckMountStateAction::mountCache;

/// A bot often stands a little below the ground, by rounding. Below the floor of a tunnel the core says that it is
/// outdoors (Warsong Gulch, Alterac Valley), so ask again for the floor itself. False in the water, as in cmangos.
static bool IsOutdoorsAboveGround(Player const* bot)
{
    float const x = bot->GetPositionX();
    float const y = bot->GetPositionY();
    float const z = bot->GetPositionZ();
    float ground = INVALID_HEIGHT;
    float const surface = bot->GetMapWaterOrGroundLevel(x, y, z, &ground);
    if (z >= surface)
    {
        return true;
    }

    if (surface > ground || surface > z + MAX_ROUNDING)
    {
        return false;
    }

    PositionFullTerrainStatus floor;
    bot->GetMap()->GetFullTerrainStatusForPosition(bot->GetPhaseMask(), x, y, surface, bot->GetCollisionHeight(),
                                                   floor);
    return floor.outdoors;
}

/// All mounts that the bot knows, sorted by ground and air and by speed.
MountData CollectMountData(Player const* bot)
{
    MountData data;
    uint32 const ridingSkill = bot->GetPureSkillValue(SKILL_RIDING);
    for (auto& entry : bot->GetSpellMap())
    {
        uint32 spellId = entry.first;
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo || spellInfo->Effects[0].ApplyAuraName != SPELL_AURA_MOUNTED)
        {
            continue;
        }

        if (entry.second->State == PLAYERSPELL_REMOVED || !entry.second->Active || spellInfo->IsPassive())
        {
            continue;
        }

        // The core casts a known mount without checking Riding.
        if (PlayerbotSpellRepository::Instance().GetRequiredRidingSkill(spellInfo) > ridingSkill)
        {
            continue;
        }

        int32 effect1 = spellInfo->Effects[1].BasePoints;
        int32 effect2 = spellInfo->Effects[2].BasePoints;

        int32 speed = std::max(effect1, effect2);

        // Update max speed if appropriate.
        if (speed > data.maxSpeed)
        {
            data.maxSpeed = speed;  // In BG, clamp max speed to 99 later; here we just store the maximum found.
        }

        // Determine index: flight if either effect has flight aura or specific mount ID.
        uint32 index = (spellInfo->Effects[1].ApplyAuraName == SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED ||
                        spellInfo->Effects[2].ApplyAuraName == SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED ||
                        // Winged Steed of the Ebon Blade
                        // This mount is meant to autoscale from a 150% flyer
                        // up to a 280% as you train your flying skill up.
                        // This incorrectly gets categorised as a ground mount, force this to flyer only.
                        // TODO: Add other scaling mounts here if they have the same issue, or adjust above
                        // checks so that they are all correctly detected.
                        spellInfo->Id == 54729)
                           ? 1
                           : 0;
        data.allSpells[index][speed].push_back(spellId);
    }
    return data;
}

/// Can the bot fly here: skill, level, zone and cold weather?
static bool BotCanUseFlyingMount(Player const* bot)
{
    if (bot->GetPureSkillValue(SKILL_RIDING) < 225)
    {
        return false;
    }

    AreaTableEntry const* area = sAreaTableStore.LookupEntry(bot->GetAreaId());
    if (!area || !area->IsFlyable())
    {
        return false;
    }
    if (area->flags & AREA_FLAG_NO_FLY_ZONE)
    {
        return false;
    }

    uint32 const vmap = GetVirtualMapForMapAndZone(bot->GetMapId(), bot->GetZoneId());
    if (vmap == MAP_NORTHREND && !bot->HasSpell(SPELL_COLD_WEATHER_FLYING))
    {
        return false;
    }

    return true;
}

/// The mount that the player sits on, or gets on now. Nullptr when they walk.
static SpellInfo const* GetMountSpell(Player const* player)
{
    if (auto const& auras = player->GetAuraEffectsByType(SPELL_AURA_MOUNTED); !auras.empty())
    {
        return auras.front()->GetSpellInfo();
    }

    Spell const* cast = player->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    return cast && cast->GetSpellInfo()->HasAura(SPELL_AURA_MOUNTED) ? cast->GetSpellInfo() : nullptr;
}

bool CheckMountStateAction::IsLootTargetInRange()
{
    return AI_VALUE(bool, "can loot");
}

bool CheckMountStateAction::Execute(Event /*event*/)
{
    // Determine if there are no attackers
    bool noAttackers = !AI_VALUE2(bool, "combat", "self target") || !AI_VALUE(uint8, "attacker count");
    bool enemy = AI_VALUE(Unit*, "enemy player target");
    bool dps = AI_VALUE(Unit*, "dps target");
    bool shouldDismount = false;
    bool shouldMount = false;

    Unit* currentTarget = AI_VALUE(Unit*, "current target");
    if (currentTarget)
    {
        float dismountDistance = CalculateDismountDistance();
        float mountDistance = CalculateMountDistance();
        float combatReach = bot->GetCombatReach() + currentTarget->GetCombatReach();
        float distanceToTarget = bot->GetExactDist(currentTarget);

        shouldDismount = (distanceToTarget <= dismountDistance + combatReach);
        shouldMount = (distanceToTarget > mountDistance + combatReach);
    }
    else
    {
        shouldMount = true;
    }

    // If should dismount, or master (if any) is no longer in travel form, yet bot still is, remove the shapeshifts
    if (shouldDismount ||
        (masterInShapeshiftForm != FORM_TRAVEL && botInShapeshiftForm == FORM_TRAVEL && !CanRunInForm()) ||
        (masterInShapeshiftForm != FORM_FLIGHT && botInShapeshiftForm == FORM_FLIGHT && master &&
         !master->IsMounted()) ||
        (masterInShapeshiftForm != FORM_FLIGHT_EPIC && botInShapeshiftForm == FORM_FLIGHT_EPIC && master &&
         !master->IsMounted()))
    {
        // Without the form it would fall.
        if (botAI->IsAirborne())
        {
            return botAI->LandMount();
        }

        botAI->RemoveShapeshift();
    }

    if (shouldDismount && bot->IsMounted())
    {
        Dismount();
        return true;
    }

    // On its own trip a druid keeps the form until it is there.
    if (CanRunInForm() && bot->GetShapeshiftForm() == FORM_TRAVEL)
    {
        if (!currentTarget && !IsAtGoal())
        {
            return false;
        }

        botAI->RemoveShapeshift();
        return true;
    }

    // From cmangos: from the horse to a flying mount, when the player flies.
    if (master && master != bot && bot->IsMounted() && !bot->IsFlying() && master->IsMounted() &&
        GetMountType(master) == 1 && GetMountType(bot) == 0 && !bot->IsInCombat() && BotCanUseFlyingMount(bot))
    {
        if (MountData const data = CollectMountData(bot); data.allSpells.contains(1) && !data.allSpells.at(1).empty())
        {
            Dismount();
            return true;
        }
    }

    bool inBattleground = bot->InBattleground();
    bool const noRealMaster = (!master || master == bot);
    // Dismounting sends SMSG_FORCE_RUN_SPEED_CHANGE, which re-runs this action; don't remount over in-range loot or
    // where the bot fishes.
    bool const isBusyOnFoot = IsLootTargetInRange() || AI_VALUE(WorldPosition, "fish spot");

    // From cmangos: only a bot that follows mounts with its player. One that stays or guards gets off at its place, and
    // rides back when it is far away.
    if (!noRealMaster && !inBattleground && !botAI->HasFollowStrategy())
    {
        for (char const* order : {"stay", "guard"})
        {
            if (botAI->HasStrategy(order, BOT_STATE_NON_COMBAT))
            {
                constexpr float RIDE_BACK_DISTANCE = 40.0f;
                PositionInfo const place = AI_VALUE(PositionMap&, "position")[order];
                bool const isFar = place.isSet() && place.mapId == bot->GetMapId() &&
                                   bot->GetExactDist2d(place.x, place.y) > RIDE_BACK_DISTANCE;
                if (isFar)
                {
                    return !bot->IsMounted() && noAttackers && !bot->IsInCombat() && !isBusyOnFoot && Mount();
                }

                if (!bot->IsMounted())
                {
                    return false;
                }

                Dismount();
                return true;
            }
        }
    }

    // If there is a master and bot not in BG, follow master's mount state regardless of group leader
    if (!noRealMaster && !inBattleground)
    {
        if (ShouldFollowMasterMountState(master, noAttackers, shouldMount) && !isBusyOnFoot)
        {
            return Mount();
        }

        else if (ShouldDismountForMaster(master) && bot->IsMounted())
        {
            Dismount();
            return true;
        }

        return false;
    }

    // A random bot rides to its goal, and gets off there (cmangos). Not to an enemy that is far away.
    if (!inBattleground && !currentTarget && botAI->HasStrategy("rpg", BOT_STATE_NON_COMBAT))
    {
        if (bot->IsMounted() && IsAtGoal())
        {
            Dismount();
            return true;
        }

        if (!bot->IsMounted() && !IsOnTrip())
        {
            return false;
        }
    }

    // No real master (random bot or SelfBot) OR bot in BG
    if ((noRealMaster || inBattleground) && !bot->IsMounted() && noAttackers && shouldMount && !bot->IsInCombat() &&
        !isBusyOnFoot)
    {
        return Mount();
    }

    if (!bot->IsFlying() && shouldDismount && bot->IsMounted() && (enemy || dps || (!noAttackers && bot->IsInCombat())))
    {
        Dismount();
        return true;
    }

    return false;
}

bool CheckMountStateAction::IsOnTrip() const
{
    if (botAI->rpgInfo.IsTraveling() || botAI->IsFarFromPlayer(sPlayerbotAIConfig.SightDistance))
    {
        return true;
    }

    // To the next NPC in a town.
    auto const* wander = std::get_if<NewRpgInfo::DoWanderNpc>(&botAI->rpgInfo.data);
    WorldObject const* npc = wander ? botAI->GetWorldObject(wander->npcOrGo) : nullptr;
    return npc && bot->GetDistance(npc) > sPlayerbotAIConfig.SightDistance;
}

// cmangos: near the "rpg target", or "travel target working".
bool CheckMountStateAction::IsAtGoal() const
{
    if (IsOnTrip())
    {
        return false;
    }

    auto const& data = botAI->rpgInfo.data;
    if (auto const* wander = std::get_if<NewRpgInfo::DoWanderNpc>(&data))
    {
        WorldObject const* npc = botAI->GetWorldObject(wander->npcOrGo);
        return npc && bot->GetDistance(npc) < sPlayerbotAIConfig.FarDistance;
    }

    if (auto const* quest = std::get_if<NewRpgInfo::DoQuest>(&data))
    {
        return quest->lastReachPOI != 0;
    }

    if (auto const* city = std::get_if<NewRpgInfo::GoCity>(&data))
    {
        return city->lastReach != 0;
    }

    if (auto const* fish = std::get_if<NewRpgInfo::GoFish>(&data))
    {
        return fish->lastReach != 0;
    }

    if (auto const* order = std::get_if<NewRpgInfo::DoGuildOrder>(&data))
    {
        return order->lastReach != 0;
    }

    if (auto const* gather = std::get_if<NewRpgInfo::DoGather>(&data))
    {
        return gather->isThere && !gather->prey.empty();
    }

    if (std::holds_alternative<NewRpgInfo::GuildMeeting>(data))
    {
        return true;
    }

    return std::holds_alternative<NewRpgInfo::DoGrindNear>(data) || std::holds_alternative<NewRpgInfo::DoRest>(data);
}

bool CheckMountStateAction::isUseful()
{
    // Not useful when:
    if (botAI->IsInVehicle() || bot->isDead() || bot->HasUnitState(UNIT_STATE_IN_FLIGHT) || !bot->IsOutdoors() ||
        bot->InArena() || BotMovementFlags::IsFloating(bot))
    {
        return false;
    }

    // From cmangos: far from its player the bot mounts to get there, also when the player has no mount.
    bool const isFarFromPlayer = botAI->IsFarFromPlayer(sPlayerbotAIConfig.SightDistance);
    // On another map, or in another copy of a dungeon, the player and its mount belong to another thread.
    Player* const player = botAI->GetFollowTarget();
    master = !isFarFromPlayer && botAI->IsSafe(player) ? player : nullptr;

    // Get shapeshift states, only applicable when there's a master
    botInShapeshiftForm = player ? bot->GetShapeshiftForm() : FORM_NONE;
    masterInShapeshiftForm = master ? master->GetShapeshiftForm() : FORM_NONE;

    // Not useful when in combat and not currently mounted / travel formed
    if ((bot->IsInCombat() || botAI->GetState() == BOT_STATE_COMBAT) && !bot->IsMounted() &&
        botInShapeshiftForm != FORM_TRAVEL && botInShapeshiftForm != FORM_FLIGHT &&
        botInShapeshiftForm != FORM_FLIGHT_EPIC)
    {
        return false;
    }

    if (!bot->IsMounted() && !bot->HasWaterWalkAura() && !IsOutdoorsAboveGround(bot))
    {
        return false;
    }

    // Not useful when bot does not have mount strat and is not currently mounted
    if (!GET_PLAYERBOT_AI(bot)->HasStrategy("mount", BOT_STATE_NON_COMBAT) && !bot->IsMounted())
    {
        return false;
    }

    // Not useful when level lower than minimum required
    if (bot->GetLevel() < sPlayerbotAIConfig.UseGroundMountAtMinLevel && !CanRunInForm())
    {
        return false;
    }

    // Allow mounting while transformed only if the form allows it
    if (bot->HasAuraType(SPELL_AURA_TRANSFORM) && bot->IsInDisallowedMountForm())
    {
        return false;
    }

    // Mount attempts stop movement, including active jumps.
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == EFFECT_MOTION_TYPE && bot->movespline &&
        !bot->movespline->Finalized())
    {
        return false;
    }

    // BG Logic
    if (bot->InBattleground())
    {
        // Do not use when carrying BG Flags
        if (bot->HasAura(BG_WS_SPELL_WARSONG_FLAG) || bot->HasAura(BG_WS_SPELL_SILVERWING_FLAG) ||
            bot->HasAura(BG_EY_NETHERSTORM_FLAG_SPELL))
        {
            return false;
        }

        // From cmangos: the mount would end these.
        if (!bot->IsMounted() && (bot->HasStealthAura() || botAI->HasAnyAuraOf(bot, "sprint", "dash", nullptr)))
        {
            return false;
        }

        // Only mount if BG starts in less than 30 sec
        if (Battleground* bg = bot->GetBattleground())
        {
            if (bg->GetStatus() == STATUS_WAIT_JOIN && bg->GetStartDelayTime() > BG_START_DELAY_30S)
            {
                return false;
            }
        }
    }

    return true;
}

// From cmangos: a form counts as a mount for a druid that is on its own, also below the level for a mount. Not Ghost
// Wolf: no spell of a shaman ends that one.
bool CheckMountStateAction::CanRunInForm() const
{
    return bot->IsClass(CLASS_DRUID) && !botAI->HasGameClientMaster() && !bot->InBattleground() &&
           bot->HasSpell(SPELL_TRAVEL_FORM);
}

bool CheckMountStateAction::Mount()
{
    if (CanRunInForm() && CollectMountData(bot).allSpells.empty() &&
        AI_VALUE2(std::vector<Item*>, "inventory items", "mount").empty())
    {
        return botAI->CanCastSpell(SPELL_TRAVEL_FORM, bot, true) && botAI->CastSpell(SPELL_TRAVEL_FORM, bot);
    }

    // One that it leads cannot ride: it stays with that one on foot, as in cmangos.
    if (bot->GetPureSkillValue(SKILL_RIDING) && !GetGroupRidingSkill())
    {
        return false;
    }

    // Remove current Shapeshift if need be
    if (botInShapeshiftForm != FORM_TRAVEL && botInShapeshiftForm != FORM_FLIGHT &&
        botInShapeshiftForm != FORM_FLIGHT_EPIC)
    {
        botAI->RemoveShapeshift();
        botAI->RemoveAura("tree of life");
    }

    if (TryPreferredMount(master))
    {
        return true;
    }

    // Get bot mount data
    MountData mountData = CollectMountData(bot);
    int32 masterMountType = GetMountType(master);
    int32 masterSpeed = CalculateMasterMountSpeed(master);

    // Try shapeshift
    if (TryForms(master, masterMountType, masterSpeed))
    {
        return true;
    }

    // From cmangos: a bot that cannot fly with its player takes the horse.
    bool const canFly = masterMountType == 1 && BotCanUseFlyingMount(bot) && !mountData.allSpells[1].empty();
    auto spellsIt = mountData.allSpells.find(canFly ? 1 : 0);
    if (spellsIt != mountData.allSpells.end())
    {
        auto& spells = spellsIt->second;
        if (TryRandomMountFiltered(spells, masterSpeed))
        {
            return true;
        }
    }

    // A mount that can be sold or traded is gone after its use. So not with the one of a player's own character.
    bool const isRandomBot = sPlayerbotAIConfig.IsInRandomAccountList(bot->GetSession()->GetAccountId());
    for (Item* item : AI_VALUE2(std::vector<Item*>, "inventory items", "mount"))
    {
        if (isRandomBot || item->IsSoulBound())
        {
            return UseItemAuto(item);
        }
    }

    return false;
}

void CheckMountStateAction::Dismount()
{
    // cmangos does not dismount in the air. The bot goes down first, so that it can fight there.
    if (botAI->IsAirborne())
    {
        botAI->LandMount();
        return;
    }

    if (bot->isMoving())
    {
        bot->StopMoving();
    }

    WorldPacket emptyPacket;
    bot->GetSession()->HandleCancelMountAuraOpcode(emptyPacket);
}

bool CheckMountStateAction::TryForms(Player* master, int32 masterMountType, int32 masterSpeed) const
{
    if (!master)
    {
        return false;
    }

    // If both master and bot are in matching forms or master is mounted with corresponding speed, nothing to do
    else if ((masterInShapeshiftForm == FORM_TRAVEL && botInShapeshiftForm == FORM_TRAVEL) ||
             ((masterInShapeshiftForm == FORM_FLIGHT || (masterMountType == 1 && masterSpeed == 149)) &&
              botInShapeshiftForm == FORM_FLIGHT) ||
             ((masterInShapeshiftForm == FORM_FLIGHT_EPIC || (masterMountType == 1 && masterSpeed >= 279)) &&
              botInShapeshiftForm == FORM_FLIGHT_EPIC))
    {
        return true;
    }

    // Check if master is in Travel Form and bot can do the same
    if (botAI->CanCastSpell(SPELL_TRAVEL_FORM, bot, true) && masterInShapeshiftForm == FORM_TRAVEL &&
        botInShapeshiftForm != FORM_TRAVEL)
    {
        botAI->CastSpell(SPELL_TRAVEL_FORM, bot);
        return true;
    }

    // Check if master is in Flight Form or has a flying mount and bot can flight form
    if (botAI->CanCastSpell(SPELL_FLIGHT_FORM, bot, true) &&
        ((masterInShapeshiftForm == FORM_FLIGHT && botInShapeshiftForm != FORM_FLIGHT) ||
         (masterMountType == 1 && masterSpeed == 149)))
    {
        botAI->CastSpell(SPELL_FLIGHT_FORM, bot);
        return true;
    }

    // Check if master is in Swift Flight Form or has an epic flying mount and bot can swift flight form
    if (botAI->CanCastSpell(SPELL_SWIFT_FLIGHT_FORM, bot, true) &&
        ((masterInShapeshiftForm == FORM_FLIGHT_EPIC && botInShapeshiftForm != FORM_FLIGHT_EPIC) ||
         (masterMountType == 1 && masterSpeed >= 279)))
    {
        botAI->CastSpell(SPELL_SWIFT_FLIGHT_FORM, bot);
        return true;
    }

    return false;
}

void CheckMountStateAction::LoadPreferredMounts()
{
    mountCache.clear();

    PlayerbotsDatabasePreparedStatement* stmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_PREFERRED_MOUNTS);
    PreparedQueryResult result = PlayerbotsDatabase.Query(stmt);
    if (!result)
    {
        return;
    }

    uint32 totalResults = 0;
    do
    {
        Field* fields = result->Fetch();
        uint32 guid = fields[0].Get<uint32>();
        uint32 spellId = fields[1].Get<uint32>();
        uint8 mountType = fields[2].Get<uint8>();

        if (mountType == 0)
        {
            mountCache[guid].groundMounts.push_back(spellId);
        }
        else if (mountType == 1)
        {
            mountCache[guid].flightMounts.push_back(spellId);
        }

        totalResults++;
    } while (result->NextRow());

    LOG_INFO("playerbots", "Preferred mounts initialized | Total records: {}", totalResults);
}

bool CheckMountStateAction::TryPreferredMount(Player* master) const
{
    uint32 botGUID = bot->GetGUID().GetRawValue();

    // mountCache is filled once on the world thread at startup and only read afterwards
    auto itr = mountCache.find(botGUID);
    if (itr == mountCache.end())
    {
        return false;
    }

    PreferredMountCache const& preferred = itr->second;

    // Pick a random preferred mount from the selection, if available
    uint32 chosenMountId = 0;

    if (GetMountType(master) == 0 && !preferred.groundMounts.empty())
    {
        uint32 index = urand(0, preferred.groundMounts.size() - 1);
        chosenMountId = preferred.groundMounts[index];
    }

    else if (GetMountType(master) == 1 && !preferred.flightMounts.empty())
    {
        uint32 index = urand(0, preferred.flightMounts.size() - 1);
        chosenMountId = preferred.flightMounts[index];
    }

    // No suitable preferred mount found
    if (chosenMountId == 0)
    {
        return false;
    }

    // Check if spell exists
    if (!sSpellMgr->GetSpellInfo(chosenMountId))
    {
        LOG_ERROR("playerbots", "Preferred mount failed: Invalid spell {} | Bot Guid: {}", chosenMountId, botGUID);
        return false;
    }

    // Required here as otherwise bots won't mount in BG's due to them constant moving
    if (bot->isMoving())
    {
        bot->StopMoving();
    }

    // Check if spell can be cast - for now allow all, even if the bot does not have the actual mount
    // if (botAI->CanCastSpell(mountId, botAI->GetBot()))
    //{
    botAI->CastSpell(chosenMountId, botAI->GetBot());
    return true;
    //}

    LOG_DEBUG("playerbots", "Preferred mount failed! | Bot Guid: {}", botGUID);
    return false;
}

bool CheckMountStateAction::TryRandomMountFiltered(std::map<int32, std::vector<uint32>> const& spells,
                                                   int32 masterSpeed) const
{
    bool const isLeadingSlowerOnes = GetGroupRidingSkill() < bot->GetPureSkillValue(SKILL_RIDING);
    for (auto it = spells.rbegin(); it != spells.rend(); ++it)
    {
        int32 currentSpeed = it->first;

        if (isLeadingSlowerOnes && currentSpeed > masterSpeed)
        {
            continue;
        }

        // Pick a random mount from the candidate group.
        auto const& ids = it->second;
        if (!ids.empty())
        {
            // Required here as otherwise bots won't mount in BGs due to them constant moving
            if (bot->isMoving())
            {
                bot->StopMoving();
            }

            uint32 index = urand(0, ids.size() - 1);

            if (botAI->CanCastSpell(ids[index], bot))
            {
                botAI->CastSpell(ids[index], bot);
                return true;
            }
        }
    }
    return false;
}

float CheckMountStateAction::CalculateDismountDistance() const
{
    // From cmangos: far enough for Stealth, Prowl and the first spells. On a mount the core allows none. A warrior
    // needs the distance for Charge.
    if (!PlayerbotAI::IsMelee(bot))
    {
        return LONGEST_SPELL_RANGE + 2.0f;
    }

    switch (bot->getClass())
    {
        case CLASS_WARRIOR:
            return 18.0f;
        case CLASS_PALADIN:
            return 10.0f;
        case CLASS_ROGUE:
            return 50.0f;
        default:
            return 35.0f;
    }
}

float CheckMountStateAction::CalculateMountDistance() const
{
    // Mount distance should be >= 21 regardless of class, because when travelling a distance < 21 it takes longer
    // to cast mount-spell than the time saved from the speed increase. At a distance of 21 both approaches take 3
    // seconds:
    // 21 / 7  =  21 / 14 + 1.5  =  3   (7 = dismounted speed  14 = epic-mount speed  1.5 = mount-spell cast time)
    bool isMelee = PlayerbotAI::IsMelee(bot);
    float baseDistance = isMelee ? sPlayerbotAIConfig.MeleeDistance + 10.0f : LONGEST_SPELL_RANGE + 10.0f;
    // Not where it would get off at once.
    return std::max({21.0f, baseDistance, CalculateDismountDistance() + 10.0f});
}

bool CheckMountStateAction::ShouldFollowMasterMountState(Player* master, bool noAttackers, bool shouldMount) const
{
    // From cmangos: at the same moment as its player.
    bool isMasterMounted = master->IsMounted() || GetMountSpell(master) ||
                           (masterInShapeshiftForm == FORM_FLIGHT || masterInShapeshiftForm == FORM_FLIGHT_EPIC ||
                            masterInShapeshiftForm == FORM_TRAVEL);
    bool isBotMountedOrForm = bot->IsMounted() || botInShapeshiftForm == FORM_FLIGHT ||
                              botInShapeshiftForm == FORM_FLIGHT_EPIC || botInShapeshiftForm == FORM_TRAVEL;
    return isMasterMounted && !isBotMountedOrForm && noAttackers && shouldMount && !bot->IsInCombat() &&
           botAI->GetState() != BOT_STATE_COMBAT;
}

bool CheckMountStateAction::ShouldDismountForMaster(Player* master) const
{
    bool isMasterMounted =
        master->IsMounted() || (masterInShapeshiftForm == FORM_FLIGHT || masterInShapeshiftForm == FORM_FLIGHT_EPIC ||
                                masterInShapeshiftForm == FORM_TRAVEL);
    return !isMasterMounted && bot->IsMounted();
}

// From cmangos ("max mount speed"): a bot that leads others rides as the slowest of them, so that they can follow.
int32 CheckMountStateAction::GetGroupRidingSkill() const
{
    constexpr float RANGE = 500.0f;
    int32 skill = bot->GetPureSkillValue(SKILL_RIDING);
    Group* group = bot->GetGroup();
    if (!group || group->GetLeaderGUID() != bot->GetGUID() || bot->InBattleground())
    {
        return skill;
    }

    for (GroupReference* itr = group->GetFirstMember(); itr; itr = itr->next())
    {
        Player* member = itr->GetSource();
        PlayerbotAI* memberAI = member && member != bot ? GET_PLAYERBOT_AI(member) : nullptr;
        if (memberAI && botAI->IsSafe(member) && member->IsAlive() && memberAI->HasFollowStrategy() &&
            bot->IsWithinDistInMap(member, RANGE))
        {
            skill = std::min<int32>(skill, member->GetPureSkillValue(SKILL_RIDING));
        }
    }

    return skill;
}

int32 CheckMountStateAction::CalculateMasterMountSpeed(Player* master) const
{
    // Check riding skill and level requirements
    int32 ridingSkill = GetGroupRidingSkill();
    int32 botLevel = bot->GetLevel();

    if (ridingSkill <= 75 && botLevel < static_cast<int32>(sPlayerbotAIConfig.UseFastGroundMountAtMinLevel))
    {
        return 59;
    }

    // check if bot has master and if master is self
    bool const noRealMaster = (!master || master == bot);

    if (!noRealMaster && !bot->InBattleground())
    {
        if (SpellInfo const* masterSpell = GetMountSpell(master))
        {
            int32 effect1 = masterSpell->Effects[1].BasePoints;
            int32 effect2 = masterSpell->Effects[2].BasePoints;
            return std::max(effect1, effect2);
        }
        else if (masterInShapeshiftForm == FORM_FLIGHT_EPIC)
        {
            return 279;
        }
        else if (masterInShapeshiftForm == FORM_FLIGHT)
        {
            return 149;
        }
        return 59;  // walk pace
    }

    // No real master OR battleground: pick speed by skill tier.
    if (!bot->InBattleground() && ridingSkill >= 225 && BotCanUseFlyingMount(bot))
    {
        return (ridingSkill >= 300) ? 279 : 149;
    }

    int32 maxGround = (ridingSkill >= 150) ? 99 : 59;
    if (bot->InBattleground() && maxGround > 99)
    {
        maxGround = 99;
    }
    return maxGround;
}

uint32 CheckMountStateAction::GetMountType(Player* master) const
{
    bool const noRealMaster = (!master || master == bot);

    if (noRealMaster)
    {
        return !bot->InBattleground() && BotCanUseFlyingMount(bot) && GetGroupRidingSkill() >= 225;
    }

    if (SpellInfo const* masterSpell = GetMountSpell(master))
    {
        return (masterSpell->Effects[1].ApplyAuraName == SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED ||
                masterSpell->Effects[2].ApplyAuraName == SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED)
                   ? 1
                   : 0;
    }
    else if (masterInShapeshiftForm == FORM_FLIGHT || masterInShapeshiftForm == FORM_FLIGHT_EPIC)
    {
        return 1;
    }

    return 0;
}
