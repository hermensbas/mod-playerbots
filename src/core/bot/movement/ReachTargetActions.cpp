/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ReachTargetActions.h"
#include "AoeValues.h"
#include "AttackersValue.h"
#include "Event.h"
#include "GenericBuffUtils.h"
#include "Map.h"
#include "PartyMemberValue.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "ServerFacade.h"
#include <algorithm>
#include <cmath>
#include <optional>

namespace
{
// The way around keeps this distance from the edge of the area.
constexpr float HAZARD_MARGIN = 1.0f;
// Farther up or down is another floor.
constexpr float HAZARD_HEIGHT = 10.0f;
// Longer ways around are not worth it.
constexpr float HAZARD_MAX_DETOUR = 10.0f;
constexpr float HAZARD_MAX_TURN = 0.7f * float(M_PI);
constexpr float HAZARD_MAX_STEP = 12.0f;

/// The point where the bot turns on its way past a circle: the line from the bot and the line from the end of its run
/// both touch the circle, and they meet there. `side`: 1 is counterclockwise.
std::optional<Position> GetTurningPoint(Position const& middle, float radius, Position const& start,
                                        Position const& end, float side)
{
    float const fromStart = middle.GetAngle(&start);
    float const between = Position::NormalizeOrientation(side * (middle.GetAngle(&end) - fromStart));
    float const touchStart = std::acos(std::min(1.0f, radius / middle.GetExactDist2d(&start)));
    float const touchEnd = std::acos(std::min(1.0f, radius / middle.GetExactDist2d(&end)));
    float const turn = between - touchStart - touchEnd;
    if (turn <= 0.0f || turn > HAZARD_MAX_TURN)
    {
        return std::nullopt;
    }

    float const angle = fromStart + side * (touchStart + turn / 2.0f);
    float const range = radius / std::cos(turn / 2.0f);
    return Position(middle.GetPositionX() + std::cos(angle) * range, middle.GetPositionY() + std::sin(angle) * range,
                    start.GetPositionZ());
}

/// How far a point is from a line.
float GetDistanceToLine(Position const& point, Position const& start, Position const& end)
{
    float const x = end.GetPositionX() - start.GetPositionX();
    float const y = end.GetPositionY() - start.GetPositionY();
    float const part = std::clamp(
        ((point.GetPositionX() - start.GetPositionX()) * x + (point.GetPositionY() - start.GetPositionY()) * y) /
            std::max(x * x + y * y, 0.01f),
        0.0f, 1.0f);
    return point.GetExactDist2d(start.GetPositionX() + part * x, start.GetPositionY() + part * y);
}
}  // namespace

// From cmangos: after 15 failed tries the bot gives up its enemy. Here only when it also stands still, because a try
// fails for other reasons too.
void ReachTargetAction::DropUnreachable(Unit* target)
{
    constexpr uint32 MAX_FAILS = 15;
    constexpr uint32 MIN_TIME = 10;
    // As long a free bot does not choose it again.
    constexpr uint32 WAIT = 5 * MINUTE * IN_MILLISECONDS;
    if (!target || bot->isMoving() || !botAI->CanMove() || bot->IsNonMeleeSpellCast(false) ||
        target != AI_VALUE(Unit*, "current target") || bot->InBattleground() || bot->GetMap()->IsDungeon())
    {
        return;
    }

    if (++fails < MAX_FAILS || AI_VALUE2(uint32, "time since last change", "current position") < MIN_TIME)
    {
        return;
    }

    fails = 0;
    LOG_DEBUG("playerbots", "[Target] {} cannot reach {} and gives it up", bot->GetName(), target->GetName());
    if (botAI->HasGameClientMaster())
    {
        botAI->TellError("I cannot reach " + target->GetName());
    }
    else
    {
        botAI->rpgInfo.SetQuestTargetUsed(target->GetGUID(), WAIT);
    }

    GuidVector prioritized = AI_VALUE(GuidVector, "prioritized targets");
    if (std::erase(prioritized, target->GetGUID()))
    {
        SET_AI_VALUE(GuidVector, "prioritized targets", prioritized);
    }

    botAI->DoSpecificAction("drop target", Event(), true);
}

bool ReachTargetAction::Execute(Event /*event*/)
{
    Unit* target = AI_VALUE(Unit*, GetTargetName());
    if (RunPastHazard(target))
    {
        return true;
    }

    if (!ReachCombatTo(target, GetDistance()))
    {
        DropUnreachable(target);
        return false;
    }

    fails = 0;
    if (!GetSpell().empty())
    {
        AI_VALUE(LastMovement&, "last movement").castTarget = target->GetGUID();
    }

    return true;
}

bool ReachTargetAction::RunPastHazard(Unit* target)
{
    if (bot->GetMap()->IsRaid() || !botAI->HasStrategy("avoid aoe", BOT_STATE_COMBAT) || !IsMovingAllowed(target) ||
        IsWaitingForLastMove(MovementPriority::MOVEMENT_COMBAT))
    {
        return false;
    }

    std::vector<Hazard> const hazards = AI_VALUE(std::vector<Hazard>, "hazards");
    if (hazards.empty())
    {
        return false;
    }

    // The place where the bot stops: in range of its target.
    Position const start = bot->GetPosition();
    float const run = start.GetExactDist2d(target) - GetDistance() - bot->GetCombatReach() - target->GetCombatReach();
    if (run <= 0.0f)
    {
        return false;
    }

    float const direction = start.GetAngle(target);
    Position const end(start.GetPositionX() + std::cos(direction) * run,
                       start.GetPositionY() + std::sin(direction) * run, target->GetPositionZ());

    // Inside of an area "avoid aoe" has to act, and a target in an area is worth it or not, as before.
    auto const isInWay = [&](Hazard const& hazard)
    {
        return std::fabs(hazard.middle.GetPositionZ() - start.GetPositionZ()) < HAZARD_HEIGHT &&
               hazard.middle.GetExactDist2d(&start) > hazard.range &&
               hazard.middle.GetExactDist2d(&end) > hazard.range &&
               GetDistanceToLine(hazard.middle, start, end) < hazard.range;
    };
    Hazard const* hazard = nullptr;
    for (Hazard const& other : hazards)
    {
        if (isInWay(other) && (!hazard || other.middle.GetExactDist2d(&start) < hazard->middle.GetExactDist2d(&start)))
        {
            hazard = &other;
        }
    }

    if (!hazard)
    {
        return false;
    }

    // A wall cuts a line short. And the same limit for a slope as in StepOutOfArea.
    auto const canRun = [&](Position const& from, Position& to)
    {
        float x = to.GetPositionX();
        float y = to.GetPositionY();
        float z = to.GetPositionZ();
        if (!bot->GetMap()->CheckCollisionAndGetValidCoords(bot, from.GetPositionX(), from.GetPositionY(),
                                                            from.GetPositionZ(), x, y, z) ||
            to.GetExactDist2d(x, y) > HAZARD_MARGIN || std::fabs(z - from.GetPositionZ()) > from.GetExactDist2d(x, y))
        {
            return false;
        }

        to.Relocate(x, y, z);
        return true;
    };

    Position best;
    float bestLength = run + HAZARD_MAX_DETOUR;
    bool found = false;
    for (float const side : {1.0f, -1.0f})
    {
        std::optional<Position> turn = GetTurningPoint(hazard->middle, hazard->range + HAZARD_MARGIN, start, end, side);
        if (!turn || start.GetExactDist2d(&*turn) + turn->GetExactDist2d(&end) >= bestLength)
        {
            continue;
        }

        // The way to the target can lead somewhere else, for example through a door. Then the bot would turn around
        // again and again, so the line behind the turning point must be free too.
        Position arrival = end;
        if (!canRun(start, *turn) || !canRun(*turn, arrival) ||
            std::any_of(hazards.begin(), hazards.end(), [&](Hazard const& other)
                        { return GetDistanceToLine(other.middle, start, *turn) < other.range; }))
        {
            continue;
        }

        best = *turn;
        bestLength = start.GetExactDist2d(&best) + best.GetExactDist2d(&end);
        found = true;
    }

    if (!found)
    {
        return false;
    }

    // In parts, so that the bot sees what happens around it.
    if (float const way = start.GetExactDist2d(&best); way > HAZARD_MAX_STEP)
    {
        float const part = HAZARD_MAX_STEP / way;
        best.Relocate(start.GetPositionX() + part * (best.GetPositionX() - start.GetPositionX()),
                      start.GetPositionY() + part * (best.GetPositionY() - start.GetPositionY()),
                      start.GetPositionZ() + part * (best.GetPositionZ() - start.GetPositionZ()));
        if (!canRun(start, best))
        {
            return false;
        }
    }

    return MoveTo(bot->GetMapId(), best.GetPositionX(), best.GetPositionY(), best.GetPositionZ(), false, false, false,
                  false, MovementPriority::MOVEMENT_COMBAT, true);
}

bool ReachTargetAction::isUseful()
{
    // do not move while staying
    if (botAI->HasStrategy("stay", botAI->GetState()))
    {
        return false;
    }

    // do not move while casting
    if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) != nullptr)
    {
        return false;
    }
    Unit* target = GetTarget();
    return target && (!bot->IsWithinCombatRange(target, GetDistance()) || AttackersValue::IsOutOfSight(target, bot));
}

std::string const ReachTargetAction::GetTargetName()
{
    return "current target";
}

float ReachTargetAction::GetDistance()
{
    std::string const spell = GetSpell();
    Unit* target = GetTarget();
    float const reach = target && !spell.empty() ? botAI->GetSpellReach(spell, target) : 0.0f;
    return reach > 0.0f ? reach - sPlayerbotAIConfig.ContactDistance : distance;
}

bool CastReachTargetSpellAction::isUseful()
{
    // do not move while staying
    if (botAI->HasStrategy("stay", botAI->GetState()))
    {
        return false;
    }

    return ServerFacade::instance().IsDistanceGreaterThan(AI_VALUE2(float, "distance", "current target"),
                                                          (distance + sPlayerbotAIConfig.ContactDistance));
}

ReachSpellAction::ReachSpellAction(PlayerbotAI* botAI)
    : ReachTargetAction(botAI, "reach spell", botAI->GetRange("spell"))
{
}

ReachPartyMemberToHealAction::ReachPartyMemberToHealAction(PlayerbotAI* botAI)
    : ReachTargetAction(botAI, "reach party member to heal", botAI->GetRange("heal"))
{
}

std::string const ReachPartyMemberToHealAction::GetTargetName()
{
    return "party member to heal";
}

ReachPartyMemberForTotemAction::ReachPartyMemberForTotemAction(PlayerbotAI* botAI)
    : ReachTargetAction(botAI, "reach party member for totem", PartyMemberForTotemValue::RANGE)
{
}

ReachPartyMemberToBuffAction::ReachPartyMemberToBuffAction(PlayerbotAI* botAI)
    : ReachTargetAction(botAI, "reach party member to buff", botAI->GetRange("heal"))
{
}

std::string const ReachPartyMemberToBuffAction::GetTargetName()
{
    return "party member without aura::" + ai::buff::MakeAuraQualifierForBuff(qualifier);
}

ReachPartyMemberToResurrectAction::ReachPartyMemberToResurrectAction(PlayerbotAI* botAI)
    : ReachTargetAction(botAI, "reach party member to resurrect", botAI->GetRange("spell"))
{
}

std::string const ReachPartyMemberToResurrectAction::GetTargetName()
{
    return "party member to resurrect";
}
