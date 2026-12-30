/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AoeValues.h"
#include "CellImpl.h"
#include "DynamicObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Playerbots.h"
#include "ServerFacade.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <array>
#include <list>

GuidVector FindMaxDensity(Player* bot)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    GuidVector units = *botAI->GetAiObjectContext()->GetValue<GuidVector>("possible targets");

    std::map<ObjectGuid, GuidVector> groups;
    uint32 maxCount = 0;
    ObjectGuid maxGroup;
    for (GuidVector::iterator i = units.begin(); i != units.end(); ++i)
    {
        Unit* unit = botAI->GetUnit(*i);
        if (!unit)
            continue;

        for (GuidVector::iterator j = units.begin(); j != units.end(); ++j)
        {
            Unit* other = botAI->GetUnit(*j);
            if (!other)
                continue;

            float d = ServerFacade::instance().GetDistance2d(unit, other);
            if (ServerFacade::instance().IsDistanceLessOrEqualThan(d, sPlayerbotAIConfig.AoeRadius * 2))
                groups[*i].push_back(*j);
        }

        if (maxCount < groups[*i].size())
        {
            maxCount = groups[*i].size();
            maxGroup = *i;
        }
    }

    if (!maxCount)
        return GuidVector();

    return groups[maxGroup];
}

WorldLocation AoePositionValue::Calculate()
{
    GuidVector group = FindMaxDensity(bot);
    if (group.empty())
        return WorldLocation();

    // Note: don't know where these values come from or even used.
    float x1 = 0.f;
    float y1 = 0.f;
    float x2 = 0.f;
    float y2 = 0.f;
    for (GuidVector::iterator i = group.begin(); i != group.end(); ++i)
    {
        Unit* unit = GET_PLAYERBOT_AI(bot)->GetUnit(*i);
        if (!unit)
            continue;

        if (i == group.begin() || x1 > unit->GetPositionX())
            x1 = unit->GetPositionX();

        if (i == group.begin() || x2 < unit->GetPositionX())
            x2 = unit->GetPositionX();

        if (i == group.begin() || y1 > unit->GetPositionY())
            y1 = unit->GetPositionY();

        if (i == group.begin() || y2 < unit->GetPositionY())
            y2 = unit->GetPositionY();
    }

    float x = (x1 + x2) / 2;
    float y = (y1 + y2) / 2;
    float z = bot->GetPositionZ() + CONTACT_DISTANCE;
    ;
    bot->UpdateAllowedPositionZ(x, y, z);
    return WorldLocation(bot->GetMapId(), x, y, z, 0);
}

uint8 AoeCountValue::Calculate() { return FindMaxDensity(bot).size(); }

bool HasAreaDebuffValue::Calculate()
{
    for (uint32 auraType = SPELL_AURA_BIND_SIGHT; auraType < TOTAL_AURAS; auraType++)
    {
        Unit::AuraEffectList const& auras = botAI->GetBot()->GetAuraEffectsByType((AuraType)auraType);

        if (auras.empty())
            continue;

        for (AuraEffect const* aurEff : auras)
        {
            SpellInfo const* proto = aurEff->GetSpellInfo();

            if (!proto)
                continue;

            uint32 trigger_spell_id = proto->Effects[aurEff->GetEffIndex()].TriggerSpell;
            if (trigger_spell_id == 29767)  // Overload
            {
                return true;
            }
            else
            {
                return (!proto->IsPositive() && aurEff->IsPeriodic() && proto->HasAreaAuraEffect());
            }
        }
    }

    return false;
}

Aura* AreaDebuffValue::Calculate()
{
    // Unit::AuraApplicationMap& map = bot->GetAppliedAuras();
    Unit::AuraEffectList const& aurasPeriodicDamage = bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE);
    Unit::AuraEffectList const& aurasPeriodicDamagePercent =
        bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE_PERCENT);
    Unit::AuraEffectList const& aurasPeriodicTriggerSpell =
        bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    Unit::AuraEffectList const& aurasPeriodicTriggerWithValueSpell =
        bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE);
    Unit::AuraEffectList const& aurasDummy = bot->GetAuraEffectsByType(SPELL_AURA_DUMMY);
    for (Unit::AuraEffectList const& list : {aurasPeriodicDamage, aurasPeriodicDamagePercent, aurasPeriodicTriggerSpell,
                                             aurasPeriodicTriggerWithValueSpell, aurasDummy})
    {
        for (auto i = list.begin(); i != list.end(); ++i)
        {
            AuraEffect* aurEff = *i;
            if (!aurEff)
                continue;
            Aura* aura = aurEff->GetBase();
            if (!aura)
                continue;
            AuraObjectType type = aura->GetType();
            bool isPositive = aura->GetSpellInfo()->IsPositive();
            if (type == DYNOBJ_AURA_TYPE && !isPositive)
            {
                DynamicObject* dynOwner = aura->GetDynobjOwner();
                if (!dynOwner)
                {
                    continue;
                }
                // float radius = dynOwner->GetRadius();
                // if (radius > 12.0f)
                //     continue;
                return aura;
            }
        }
    }
    return nullptr;
}

std::vector<Hazard> HazardsValue::Calculate()
{
    // The area spells that "avoid aoe" leaves (AreaDebuffValue, AvoidAoeAction::AvoidAuraWithDynamicObj).
    constexpr std::array<AuraType, 5> HARMFUL_AURAS = {
        SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_DAMAGE_PERCENT, SPELL_AURA_PERIODIC_TRIGGER_SPELL,
        SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE, SPELL_AURA_DUMMY};

    float const searchRange = sPlayerbotAIConfig.SpellDistance + sPlayerbotAIConfig.MaxAoeAvoidRadius;
    std::list<WorldObject*> objects;
    Acore::AllWorldObjectsInRange check(bot, searchRange);
    Acore::WorldObjectListSearcher<Acore::AllWorldObjectsInRange> searcher(bot, objects, check,
                                                                            GRID_MAP_TYPE_MASK_DYNAMICOBJECT);
    Cell::VisitObjects(bot, searcher, searchRange);

    std::vector<Hazard> hazards;
    for (WorldObject const* object : objects)
    {
        DynamicObject const* area = object->ToDynObject();
        if (!area || area->GetRadius() <= 0.0f || area->GetRadius() > sPlayerbotAIConfig.MaxAoeAvoidRadius ||
            sPlayerbotAIConfig.AoeAvoidSpellWhitelist.contains(area->GetSpellId()))
            continue;

        SpellInfo const* spell = sSpellMgr->GetSpellInfo(area->GetSpellId());
        Unit const* caster = area->GetCaster();
        if (!spell || spell->IsPositive() || !caster || bot->IsFriendlyTo(caster) ||
            std::none_of(HARMFUL_AURAS.begin(), HARMFUL_AURAS.end(),
                         [spell](AuraType type) { return spell->HasAura(type); }))
            continue;

        hazards.push_back({area->GetPosition(), area->GetRadius() + bot->GetObjectSize() + area->GetObjectSize()});
    }

    return hazards;
}

namespace
{
bool HitsAroundCaster(SpellEffectInfo const& effect)
{
    uint32 const first = effect.TargetA.GetTarget();
    uint32 const second = effect.TargetB.GetTarget();
    return effect.Effect == SPELL_EFFECT_SCHOOL_DAMAGE &&
           (first == TARGET_UNIT_SRC_AREA_ENEMY ||
            (first == TARGET_SRC_CASTER && second == TARGET_UNIT_SRC_AREA_ENEMY) ||
            (first == TARGET_DEST_CASTER && second == TARGET_UNIT_DEST_AREA_ENEMY));
}
}  // namespace

RingCast RingCastValue::Calculate()
{
    // In percent of its health. A weak spell is not worth the walk, and a wide one takes the bot out of its own range.
    constexpr float MIN_DAMAGE = 10.0f;
    constexpr float MIN_DAMAGE_WIDE = 30.0f;
    constexpr float BESIDE = 10.0f;
    if (!sPlayerbotAIConfig.AvoidRingSpells || !bot->GetMap()->IsDungeon() || PlayerbotAI::IsTank(bot) ||
        PlayerbotAI::IsMelee(bot))
        return {};

    auto const isForScript = [this](Unit const* enemy)
    {
        Creature const* creature = enemy->ToCreature();
        return botAI->HasInstanceScript() && creature && (creature->IsDungeonBoss() || creature->isWorldBoss());
    };

    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "attackers"))
    {
        Unit* enemy = botAI->GetUnit(guid);
        Spell const* spell = enemy ? enemy->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr;
        if (!spell || spell->getState() != SPELL_STATE_PREPARING ||
            sPlayerbotAIConfig.AoeAvoidSpellWhitelist.contains(spell->GetSpellInfo()->Id) || isForScript(enemy))
            continue;

        for (SpellEffectInfo const& effect : spell->GetSpellInfo()->Effects)
        {
            if (!HitsAroundCaster(effect))
                continue;

            float const radius = effect.CalcRadius(enemy);
            float const range = radius + bot->GetObjectSize();
            float const damage = 100.0f * effect.CalcValue(enemy) / bot->GetMaxHealth();
            bool const isWide = radius > sPlayerbotAIConfig.MaxAoeAvoidRadius;
            if (radius > 0.0f && damage >= (isWide ? MIN_DAMAGE_WIDE : MIN_DAMAGE) &&
                bot->GetExactDist2d(enemy) < range + BESIDE)
                return {guid, spell->GetSpellInfo()->Id, range};
        }
    }

    return {};
}
