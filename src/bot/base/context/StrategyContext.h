/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STRATEGYCONTEXT_H
#define PLAYERBOTS_STRATEGYCONTEXT_H

#include "AggressiveStrategy.h"
#include "AttackEnemyPlayersStrategy.h"
#include "AvoidMobsStrategy.h"
#include "BattlegroundStrategy.h"
#include "CastTimeStrategy.h"
#include "ChatCommandHandlerStrategy.h"
#include "CombatStrategy.h"
#include "ConserveManaStrategy.h"
#include "CustomStrategy.h"
#include "DeadStrategy.h"
#include "DebugStrategy.h"
#include "DpsAssistStrategy.h"
#include "DuelStrategy.h"
#include "EmoteStrategy.h"
#include "FleeStrategy.h"
#include "FocusTargetStrategy.h"
#include "FollowMasterStrategy.h"
#include "ForceRebuff.h"
#include "GrindingStrategy.h"
#include "GroupStrategy.h"
#include "GuardStrategy.h"
#include "GuildStrategy.h"
#include "KiteStrategy.h"
#include "LfgStrategy.h"
#include "LootNonCombatStrategy.h"
#include "MaintenanceStrategy.h"
#include "MarkRtiStrategy.h"
#include "MeleeCombatStrategy.h"
#include "MoveFromGroupStrategy.h"
#include "NamedObjectContext.h"
#include "NewRpgStrategy.h"
#include "NonCombatStrategy.h"
#include "PassiveStrategy.h"
#include "PullStrategy.h"
#include "QuestStrategies.h"
#include "RTSCStrategy.h"
#include "RacialsStrategy.h"
#include "RangedCombatStrategy.h"
#include "ReactionStrategy.h"
#include "ReturnStrategy.h"
#include "JumpStrategy.h"
#include "RunawayStrategy.h"
#include "StayStrategy.h"
#include "SurviveStrategy.h"
#include "TankAssistStrategy.h"
#include "TellTargetStrategy.h"
#include "ThreatStrategy.h"
#include "UseFoodStrategy.h"
#include "UsePotionsStrategy.h"
#include "WaitForAttackStrategy.h"
#include "WanderStrategy.h"
#include "WorldPacketHandlerStrategy.h"

/// The names of all strategies that every class has.
class StrategyContext : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    StrategyContext()
    {
        creators["racials"] = &StrategyContext::racials;
        creators["loot"] = &StrategyContext::loot;
        creators["gather"] = &StrategyContext::gather;
        creators["fetch"] = &StrategyContext::fetch;
        creators["emote"] = &StrategyContext::emote;
        creators["passive"] = &StrategyContext::passive;
        creators["aggressive"] = &StrategyContext::aggressive;
        creators["save mana"] = &StrategyContext::auto_save_mana;
        creators["food"] = &StrategyContext::food;
        creators["chat"] = &StrategyContext::chat;
        creators["default"] = &StrategyContext::world_packet;
        creators["ready check"] = &StrategyContext::ready_check;
        creators["force rebuff"] = &StrategyContext::force_rebuff;
        creators["dead"] = &StrategyContext::dead;
        creators["duel"] = &StrategyContext::duel;
        creators["start duel"] = &StrategyContext::start_duel;
        creators["kite"] = &StrategyContext::kite;
        creators["flee"] = &StrategyContext::flee;
        creators["survive"] = &StrategyContext::survive;
        creators["self heal"] = &StrategyContext::self_heal;
        creators["call for help"] = &StrategyContext::call_for_help;
        creators["potions"] = &StrategyContext::potions;
        creators["explosives"] = &StrategyContext::explosives;
        creators["react"] = &StrategyContext::react;
        creators["cast time"] = &StrategyContext::cast_time;
        creators["threat"] = &StrategyContext::threat;
        creators["focus"] = &StrategyContext::focus;
        creators["tell target"] = &StrategyContext::tell_target;
        creators["pvp"] = &StrategyContext::pvp;
        creators["return"] = &StrategyContext::_return;
        creators["lfg"] = &StrategyContext::lfg;
        creators["avoid mobs"] = &StrategyContext::avoid_mobs;
        creators["custom"] = &StrategyContext::custom;
        creators["reveal"] = &StrategyContext::reveal;
        creators["collision"] = &StrategyContext::collision;
        creators["rpg"] = &StrategyContext::rpg;
        creators["new rpg"] = &StrategyContext::rpg;  // its old name
        creators["rpg jump"] = &StrategyContext::rpg_jump;
        creators["sit"] = &StrategyContext::sit;
        creators["mark rti"] = &StrategyContext::mark_rti;
        creators["adds"] = &StrategyContext::possible_adds;
        creators["pull back"] = &StrategyContext::pull_back;
        creators["close"] = &StrategyContext::close;
        creators["ranged"] = &StrategyContext::ranged;
        creators["behind"] = &StrategyContext::behind;
        creators["bg"] = &StrategyContext::bg;
        creators["battleground"] = &StrategyContext::battleground;
        creators["warsong"] = &StrategyContext::warsong;
        creators["alterac"] = &StrategyContext::alterac;
        creators["arathi"] = &StrategyContext::arathi;
        creators["eye"] = &StrategyContext::eye;
        creators["isle"] = &StrategyContext::isle;
        creators["arena"] = &StrategyContext::arena;
        creators["mount"] = &StrategyContext::mount;
        creators["rtsc"] = &StrategyContext::rtsc;
        creators["attack tagged"] = &StrategyContext::attack_tagged;
        creators["debug"] = &StrategyContext::debug;
        creators["debug move"] = &StrategyContext::debug_move;
        creators["debug rpg"] = &StrategyContext::debug_rpg;
        creators["debug spell"] = &StrategyContext::debug_spell;
        creators["debug quest"] = &StrategyContext::debug_quest;
        creators["maintenance"] = &StrategyContext::maintenance;
        creators["group"] = &StrategyContext::group;
        creators["guild"] = &StrategyContext::guild;
        creators["grind"] = &StrategyContext::grind;
        creators["avoid aoe"] = &StrategyContext::avoid_aoe;
        creators["tank face"] = &StrategyContext::tank_face;
        creators["move random"] = &StrategyContext::move_random;
        creators["formation"] = &StrategyContext::combat_formation;
        creators["move from group"] = &StrategyContext::move_from_group;
        creators["worldbuff"] = &StrategyContext::world_buff;
        creators["silent"] = &StrategyContext::silent;
        creators["ai chat"] = &StrategyContext::ai_chat;
        creators["debug llm"] = &StrategyContext::debug_llm;
        creators["fish"] = &StrategyContext::fish;
        creators["wait for attack"] = &StrategyContext::wait_for_attack;
        creators["focus heal targets"] = &StrategyContext::focus_heal_targets;
    }

private:
    /// Makes the strategy "behind".
    static Strategy* behind(PlayerbotAI* botAI) { return new SetBehindCombatStrategy(botAI); }
    /// Makes the strategy "ranged".
    static Strategy* ranged(PlayerbotAI* botAI) { return new RangedCombatStrategy(botAI); }
    /// Makes the strategy "close".
    static Strategy* close(PlayerbotAI* botAI) { return new MeleeCombatStrategy(botAI); }
    /// Makes the strategy "mark rti".
    static Strategy* mark_rti(PlayerbotAI* botAI) { return new MarkRtiStrategy(botAI); }
    /// Makes the strategy "tell target".
    static Strategy* tell_target(PlayerbotAI* botAI) { return new TellTargetStrategy(botAI); }
    /// Makes the strategy "threat".
    static Strategy* threat(PlayerbotAI* botAI) { return new ThreatStrategy(botAI); }
    /// Makes the strategy "focus".
    static Strategy* focus(PlayerbotAI* botAI) { return new FocusStrategy(botAI); }
    /// Makes the strategy "cast time".
    static Strategy* cast_time(PlayerbotAI* botAI) { return new CastTimeStrategy(botAI); }
    /// Makes the strategy "potions".
    static Strategy* potions(PlayerbotAI* botAI) { return new UsePotionsStrategy(botAI); }
    /// Makes the strategy "explosives".
    static Strategy* explosives(PlayerbotAI* botAI) { return new ExplosivesStrategy(botAI); }
    /// Makes the strategy "react".
    static Strategy* react(PlayerbotAI* botAI) { return new ReactionStrategy(botAI); }
    /// Makes the strategy "kite".
    static Strategy* kite(PlayerbotAI* botAI) { return new KiteStrategy(botAI); }
    /// Makes the strategy "flee".
    static Strategy* flee(PlayerbotAI* botAI) { return new FleeStrategy(botAI); }
    /// Makes the strategy "survive".
    static Strategy* survive(PlayerbotAI* botAI) { return new SurviveStrategy(botAI); }
    /// Makes the strategy "self heal".
    static Strategy* self_heal(PlayerbotAI* botAI) { return new SelfHealStrategy(botAI); }
    /// Makes the strategy "call for help".
    static Strategy* call_for_help(PlayerbotAI* botAI) { return new CallForHelpStrategy(botAI); }
    /// Makes the strategy "duel".
    static Strategy* duel(PlayerbotAI* botAI) { return new DuelStrategy(botAI); }
    /// Makes the strategy "start duel".
    static Strategy* start_duel(PlayerbotAI* botAI) { return new StartDuelStrategy(botAI); }
    /// Makes the strategy "dead".
    static Strategy* dead(PlayerbotAI* botAI) { return new DeadStrategy(botAI); }
    /// Makes the strategy "racials".
    static Strategy* racials(PlayerbotAI* botAI) { return new RacialsStrategy(botAI); }
    /// Makes the strategy "loot".
    static Strategy* loot(PlayerbotAI* botAI) { return new LootNonCombatStrategy(botAI); }
    /// Makes the strategy "fetch".
    static Strategy* fetch(PlayerbotAI* botAI) { return new FetchStrategy(botAI); }
    /// Makes the strategy "gather".
    static Strategy* gather(PlayerbotAI* botAI) { return new GatherStrategy(botAI); }
    /// Makes the strategy "emote".
    static Strategy* emote(PlayerbotAI* botAI) { return new EmoteStrategy(botAI); }
    /// Makes the strategy "passive".
    static Strategy* passive(PlayerbotAI* botAI) { return new PassiveStrategy(botAI); }
    /// Makes the strategy "aggressive".
    static Strategy* aggressive(PlayerbotAI* botAI) { return new AggressiveStrategy(botAI); }
    // static Strategy* conserve_mana(PlayerbotAI* botAI) { return new ConserveManaStrategy(botAI); }
    /// Makes the strategy "save mana".
    static Strategy* auto_save_mana(PlayerbotAI* botAI) { return new HealerAutoSaveManaStrategy(botAI); }
    /// Makes the strategy "food".
    static Strategy* food(PlayerbotAI* botAI) { return new UseFoodStrategy(botAI); }
    /// Makes the strategy "chat".
    static Strategy* chat(PlayerbotAI* botAI) { return new ChatCommandHandlerStrategy(botAI); }
    /// Makes the strategy "default".
    static Strategy* world_packet(PlayerbotAI* botAI) { return new WorldPacketHandlerStrategy(botAI); }
    /// Makes the strategy "ready check".
    static Strategy* ready_check(PlayerbotAI* botAI) { return new ReadyCheckStrategy(botAI); }
    /// Makes the strategy "force rebuff".
    static Strategy* force_rebuff(PlayerbotAI* botAI) { return new ForceRebuffStrategy(botAI); }
    /// Makes the strategy "pvp".
    static Strategy* pvp(PlayerbotAI* botAI) { return new AttackEnemyPlayersStrategy(botAI); }
    /// Makes the strategy "return".
    static Strategy* _return(PlayerbotAI* botAI) { return new ReturnStrategy(botAI); }
    /// Makes the strategy "lfg".
    static Strategy* lfg(PlayerbotAI* botAI) { return new LfgStrategy(botAI); }
    /// Makes the strategy "avoid mobs".
    static Strategy* avoid_mobs(PlayerbotAI* botAI) { return new AvoidMobsStrategy(botAI); }
    /// Makes the strategy "custom".
    static Strategy* custom(PlayerbotAI* botAI) { return new CustomStrategy(botAI); }
    /// Makes the strategy "reveal".
    static Strategy* reveal(PlayerbotAI* botAI) { return new RevealStrategy(botAI); }
    /// Makes the strategy "collision".
    static Strategy* collision(PlayerbotAI* botAI) { return new CollisionStrategy(botAI); }
    /// Makes the strategy "rpg" and "new rpg".
    static Strategy* rpg(PlayerbotAI* botAI) { return new NewRpgStrategy(botAI); }
    /// Makes the strategy "rpg jump".
    static Strategy* rpg_jump(PlayerbotAI* botAI) { return new RpgJumpStrategy(botAI); }
    /// Makes the strategy "sit".
    static Strategy* sit(PlayerbotAI* botAI) { return new SitStrategy(botAI); }
    /// Makes the strategy "adds".
    static Strategy* possible_adds(PlayerbotAI* botAI) { return new PossibleAddsStrategy(botAI); }
    /// Makes the strategy "pull back".
    static Strategy* pull_back(PlayerbotAI* botAI) { return new PullBackStrategy(botAI); }
    /// Makes the strategy "mount".
    static Strategy* mount(PlayerbotAI* botAI) { return new MountStrategy(botAI); }
    /// Makes the strategy "bg".
    static Strategy* bg(PlayerbotAI* botAI) { return new BGStrategy(botAI); }
    /// Makes the strategy "battleground".
    static Strategy* battleground(PlayerbotAI* botAI) { return new BattlegroundStrategy(botAI); }
    /// Makes the strategy "warsong".
    static Strategy* warsong(PlayerbotAI* botAI) { return new WarsongStrategy(botAI); }
    /// Makes the strategy "alterac".
    static Strategy* alterac(PlayerbotAI* botAI) { return new AlteracStrategy(botAI); }
    /// Makes the strategy "arathi".
    static Strategy* arathi(PlayerbotAI* botAI) { return new ArathiStrategy(botAI); }
    /// Makes the strategy "eye".
    static Strategy* eye(PlayerbotAI* botAI) { return new EyeStrategy(botAI); }
    /// Makes the strategy "isle".
    static Strategy* isle(PlayerbotAI* botAI) { return new IsleStrategy(botAI); }
    /// Makes the strategy "arena".
    static Strategy* arena(PlayerbotAI* botAI) { return new ArenaStrategy(botAI); }
    /// Makes the strategy "rtsc".
    static Strategy* rtsc(PlayerbotAI* botAI) { return new RTSCStrategy(botAI); }
    /// Makes the strategy "attack tagged".
    static Strategy* attack_tagged(PlayerbotAI* botAI) { return new AttackTaggedStrategy(botAI); }
    /// Makes the strategy "debug".
    static Strategy* debug(PlayerbotAI* botAI) { return new DebugStrategy(botAI); }
    /// Makes the strategy "debug move".
    static Strategy* debug_move(PlayerbotAI* botAI) { return new DebugMoveStrategy(botAI); }
    /// Makes the strategy "debug rpg".
    static Strategy* debug_rpg(PlayerbotAI* botAI) { return new DebugRpgStrategy(botAI); }
    /// Makes the strategy "debug spell".
    static Strategy* debug_spell(PlayerbotAI* botAI) { return new DebugSpellStrategy(botAI); }
    /// Makes the strategy "debug quest".
    static Strategy* debug_quest(PlayerbotAI* botAI) { return new DebugQuestStrategy(botAI); }
    /// Makes the strategy "maintenance".
    static Strategy* maintenance(PlayerbotAI* botAI) { return new MaintenanceStrategy(botAI); }
    /// Makes the strategy "group".
    static Strategy* group(PlayerbotAI* botAI) { return new GroupStrategy(botAI); }
    /// Makes the strategy "guild".
    static Strategy* guild(PlayerbotAI* botAI) { return new GuildStrategy(botAI); }
    /// Makes the strategy "grind".
    static Strategy* grind(PlayerbotAI* botAI) { return new GrindingStrategy(botAI); }
    /// Makes the strategy "avoid aoe".
    static Strategy* avoid_aoe(PlayerbotAI* botAI) { return new AvoidAoeStrategy(botAI); }
    /// Makes the strategy "tank face".
    static Strategy* tank_face(PlayerbotAI* botAI) { return new TankFaceStrategy(botAI); }
    /// Makes the strategy "move random".
    static Strategy* move_random(PlayerbotAI* botAI) { return new MoveRandomStrategy(botAI); }
    /// Makes the strategy "formation".
    static Strategy* combat_formation(PlayerbotAI* botAI) { return new CombatFormationStrategy(botAI); }
    /// Makes the strategy "move from group".
    static Strategy* move_from_group(PlayerbotAI* botAI) { return new MoveFromGroupStrategy(botAI); }
    /// Makes the strategy "worldbuff".
    static Strategy* world_buff(PlayerbotAI* botAI) { return new WorldBuffStrategy(botAI); }
    /// Makes the strategy "silent".
    static Strategy* silent(PlayerbotAI* botAI) { return new SilentStrategy(botAI); }
    /// Makes the strategy "ai chat".
    static Strategy* ai_chat(PlayerbotAI* botAI) { return new AiChatStrategy(botAI); }
    /// Makes the strategy "debug llm".
    static Strategy* debug_llm(PlayerbotAI* botAI) { return new DebugLlmStrategy(botAI); }
    /// Makes the strategy "fish".
    static Strategy* fish(PlayerbotAI* botAI) { return new FishStrategy(botAI); }
    /// Makes the strategy "wait for attack".
    static Strategy* wait_for_attack(PlayerbotAI* botAI) { return new WaitForAttackStrategy(botAI); }
    /// Makes the strategy "focus heal targets".
    static Strategy* focus_heal_targets(PlayerbotAI* botAI) { return new FocusHealTargetsStrategy(botAI); }
};

/// The strategies for where to go. A bot has only one of them.
class MovementStrategyContext : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    MovementStrategyContext() : NamedObjectContext<Strategy>(false, true)
    {
        creators["follow"] = &MovementStrategyContext::follow_master;
        creators["wander"] = &MovementStrategyContext::wander;
        creators["stay"] = &MovementStrategyContext::stay;
        creators["runaway"] = &MovementStrategyContext::runaway;
        creators["guard"] = &MovementStrategyContext::guard;
    }

private:
    /// Makes the strategy "guard".
    static Strategy* guard(PlayerbotAI* botAI) { return new GuardStrategy(botAI); }
    /// Makes the strategy "follow".
    static Strategy* follow_master(PlayerbotAI* botAI) { return new FollowMasterStrategy(botAI); }
    /// Makes the strategy "wander".
    static Strategy* wander(PlayerbotAI* botAI) { return new WanderStrategy(botAI); }
    /// Makes the strategy "stay".
    static Strategy* stay(PlayerbotAI* botAI) { return new StayStrategy(botAI); }
    /// Makes the strategy "runaway".
    static Strategy* runaway(PlayerbotAI* botAI) { return new RunawayStrategy(botAI); }
};

/// The strategies for whom to attack. A bot has only one of them.
class AssistStrategyContext : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    AssistStrategyContext() : NamedObjectContext<Strategy>(false, true)
    {
        creators["dps assist"] = &AssistStrategyContext::dps_assist;
        creators["dps aoe"] = &AssistStrategyContext::dps_aoe;
        creators["tank assist"] = &AssistStrategyContext::tank_assist;
    }

private:
    /// Makes the strategy "dps assist".
    static Strategy* dps_assist(PlayerbotAI* botAI) { return new DpsAssistStrategy(botAI); }
    /// Makes the strategy "dps aoe".
    static Strategy* dps_aoe(PlayerbotAI* botAI) { return new DpsAoeStrategy(botAI); }
    /// Makes the strategy "tank assist".
    static Strategy* tank_assist(PlayerbotAI* botAI) { return new TankAssistStrategy(botAI); }
};

/// The strategies for which quests to take. A bot has only one of them.
class QuestStrategyContext : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    QuestStrategyContext() : NamedObjectContext<Strategy>(false, true)
    {
        creators["quest"] = &QuestStrategyContext::quest;
        creators["accept all quests"] = &QuestStrategyContext::accept_all_quests;
    }

private:
    /// Makes the strategy "quest".
    static Strategy* quest(PlayerbotAI* botAI) { return new DefaultQuestStrategy(botAI); }
    /// Makes the strategy "accept all quests".
    static Strategy* accept_all_quests(PlayerbotAI* botAI) { return new AcceptAllQuestsStrategy(botAI); }
};

#endif
