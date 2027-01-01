-- What the bar of a bot has for each class, from right to left.
MultiBot.whenReady(function()

local tips = MultiBot.text.tips
local Controls = MultiBot.Controls
local toggle, choice, order, menu = Controls.toggle, Controls.choice, Controls.order, Controls.menu

local dk, druid, hunter, mage = tips.deathknight, tips.druid, tips.hunter, tips.mage
local paladin, priest, rogue = tips.paladin, tips.priest, tips.rogue
local shaman, warlock, warrior = tips.shaman, tips.warlock, tips.warrior

-- WHAT MORE CLASSES HAVE --

local function dpsAssist(class) return toggle("spell_holy_heroism", class.dps.dpsAssist, "co", "dps assist") end
local function dpsAoe(class) return toggle("spell_holy_surgeoflight", class.dps.dpsAoe, "co", "dps aoe") end
local function tankAssist(class) return toggle("ability_warrior_innerrage", class.tankAssist, "co", "tank assist") end
local function aoe() return toggle("spell_shadow_rainoffire", tips.every.aoe, "co", "aoe") end
local function healerDps(tip) return toggle("INV_Alchemy_Elixir_02", tip, "co", "healer dps") end
local function heal(class, ...) return toggle("spell_holy_aspiration", class.heal, "co", ...) end
local function tank(class, name) return toggle("ability_warrior_shieldmastery", class.tank, "co", name) end
local function control() return toggle("spell_nature_polymorph", tips.fight.control, "co", "cc") end
local function boost() return toggle("spell_nature_bloodlust", tips.fight.boost, "co", "boost") end
local function playbook(class, ...) return menu("inv_misc_book_06", class.playbook.master, ...) end
local function dps(class, ...) return menu("ability_warrior_challange", class.dps.master, ...) end

local function aspect(icon, tip, list)
    return choice(icon, tip.master, list,
        { "rnature", "spell_nature_protectionformnature", tip.rnature },
        { "bspeed", "ability_mount_whitetiger", tip.bspeed },
        { "bdps", "ability_hunter_pet_dragonhawk", tip.bdps })
end

local function aura(icon, tip, list)
    return choice(icon, tip.master, list,
        { "bspeed", "spell_holy_crusaderaura", tip.bspeed },
        { "rfire", "spell_fire_sealoffire", tip.rfire },
        { "rfrost", "spell_frost_wizardmark", tip.rfrost },
        { "rshadow", "spell_shadow_sealofkings", tip.rshadow },
        { "baoe", "spell_holy_auraoflight", tip.baoe },
        { "barmor", "spell_holy_devotionaura", tip.barmor },
        { "bcast", "spell_holy_mindsooth", tip.bcast })
end

-- An order about the targeted player: "focus heal +Name".
local function forTarget(text)
    return function(bot)
        local name = MultiBot.getTargetedPlayer()
        if name then
            bot:tell(text .. name)
        end
    end
end

local function healFirst()
    return menu("spell_holy_greaterheal", tips.healFirst.master,
        order("spell_holy_flashheal", tips.healFirst.add, forTarget("focus heal +")),
        order("spell_holy_silence", tips.healFirst.clear, "focus heal clear"))
end

-- CLASSES --

local totem, pet = shaman.ctotem, hunter.pet

MultiBot.strategies = {
    DeathKnight = {
        choice("spell_deathknight_classicon", dk.presence.master, "co",
            { "unholy", "spell_deathknight_unholypresence", dk.presence.unholy },
            { "frost", "spell_deathknight_frostpresence", dk.presence.frost },
            { "blood", "spell_deathknight_bloodpresence", dk.presence.blood }),
        dps(dk, dpsAssist(dk), dpsAoe(dk),
            toggle("spell_frost_frostbolt02", dk.dps.frostAoe, "co", "frost aoe"),
            toggle("spell_fire_felflamering", dk.dps.unholyAoe, "co", "unholy aoe")),
        tankAssist(dk),
        order("spell_deathknight_frozenruneweapon", dk.runeforge, "runeforge")
    },

    Druid = {
        heal(druid, "resto"),
        toggle("spell_holy_power", druid.buff, "nc", "buff"),
        playbook(druid, aoe(),
            toggle("spell_nature_starfall", druid.playbook.caster, "co", "balance"),
            toggle("ability_druid_catform", druid.playbook.cat, "co", "cat"),
            toggle("ability_racial_bearform", druid.playbook.bear, "co", "bear")),
        dps(druid, dpsAssist(druid), dpsAoe(druid),
            toggle("spell_nature_healingtouch", druid.dps.offheal, "co", "offheal"),
            healerDps(druid.dps.healerdps), control(), boost()),
        tankAssist(druid),
        tank(druid, "bear"),
        healFirst()
    },

    Hunter = {
        aspect("ability_hunter_aspectmastery", hunter.naspect, "nc"),
        aspect("spell_nature_ravenform", hunter.caspect, "co"),
        dps(hunter, dpsAssist(hunter), dpsAoe(hunter), aoe(),
            toggle("ability_ensnare", hunter.trapweave, "co", "trap weave"), control()),
        tankAssist(hunter),
        menu("ability_hunter_beasttaming", pet.stances,
            order("ability_Racial_BloodRage", pet.aggressive, "pet aggressive"),
            order("Ability_Defend", pet.defensive, "pet defensive"),
            order("Spell_Nature_Sleep", pet.passive, "pet passive"),
            order("Ability_GhoulFrenzy", pet.attack, "pet attack"),
            order("ability_tracking", pet.follow, "pet follow"),
            order("Spell_Nature_TimeStop", pet.stay, "pet stay"),
            order("ability_hunter_beastsoothe", pet.curstance, "pet stance")),
        menu("inv_box_petcarrier_01", pet.master,
            order("inv_scroll_11", pet.name, function(bot) MultiBot.Pets:chooseCreature(bot) end),
            order("inv_misc_enggizmos_03", pet.family, function(bot) MultiBot.Pets:chooseFamily(bot) end),
            order("inv_scroll_14", pet.id, function(bot) MultiBot.Pets:enterId(bot) end),
            order("inv_scroll_01", pet.rename, function(bot) MultiBot.Pets:rename(bot) end),
            order("spell_nature_spiritwolf", pet.abandon, "tame abandon"))
    },

    Mage = {
        choice("inv_elemental_primal_mana", mage.buff.master, "nc",
            { "bmana", "spell_magearmor", mage.buff.bmana },
            { "bdps", "ability_mage_moltenarmor", mage.buff.bdps }),
        playbook(mage, aoe(),
            toggle("ability_mage_arcanebarrage", mage.playbook.arcane, "co", "arcane"),
            toggle("spell_frost_frostbolt02", mage.playbook.frost, "co", "frost"),
            toggle("spell_fire_fireball02", mage.playbook.fire, "co", "fire"),
            toggle("ability_mage_frostfirebolt", mage.playbook.frostfire, "co", "frostfire"),
            toggle("ability_mage_firestarter", mage.playbook.firestarter, "co", "firestarter")),
        dps(mage, dpsAssist(mage), dpsAoe(mage), control(), boost()),
        tankAssist(mage)
    },

    Paladin = {
        heal(paladin, "holy"),
        choice("spell_holy_healingaura", paladin.seal.master, "nc",
            { "bsanc", "spell_nature_lightningshield", paladin.seal.bhealth },
            { "bwisdom", "spell_holy_sealofwisdom", paladin.seal.bmana },
            { "bkings", "spell_magic_magearmor", paladin.seal.bstats },
            { "bmight", "inv_hammer_01", paladin.seal.bdps }),
        aura("spell_holy_auramastery", paladin.naura, "nc"),
        aura("ability_paladin_swiftretribution", paladin.caura, "co"),
        dps(paladin, dpsAssist(paladin), dpsAoe(paladin),
            toggle("spell_holy_divinepurpose", paladin.dps.dps, "co", "ret"),
            toggle("spell_holy_heal", paladin.dps.offheal, "co", "offheal"),
            healerDps(paladin.dps.healerdps), control(), boost()),
        tankAssist(paladin),
        tank(paladin, "prot"),
        healFirst()
    },

    Priest = {
        heal(priest, "disc", "holy heal"),
        toggle("spell_holy_power", priest.buff, "nc", "buff"),
        playbook(priest,
            toggle("spell_shadow_demonicempathy", priest.playbook.shadowDebuff, "co", "shadow debuff"),
            toggle("spell_arcane_arcanetorrent", priest.playbook.shadowAoe, "co", "shadow aoe"),
            toggle("spell_holy_devotion", priest.playbook.shadow, "co", "shadow"),
            toggle("spell_holy_guardianspirit", priest.playbook.holyheal, "co", "holy heal"),
            toggle("spell_holy_holybolt", priest.playbook.holydps, "co", "holy dps"),
            toggle("spell_shadow_antishadow", priest.playbook.rshadow, "nc", "rshadow")),
        dps(priest, dpsAssist(priest), dpsAoe(priest), healerDps(paladin.dps.healerdps), control(), boost()),
        tankAssist(priest),
        healFirst()
    },

    Rogue = {
        dps(rogue, dpsAssist(rogue), dpsAoe(rogue), aoe(),
            toggle("ability_stealth", rogue.dps.stealth, "nc", "stealth"),
            toggle("ability_sap", rogue.dps.stealthed, "co", "stealthed"),
            toggle("ability_mage_potentspirit", rogue.dps.boost, "co", "boost"), control()),
        tankAssist(rogue),
        menu("inv_misc_key_03", rogue.locks.master,
            order("inv_box_01", rogue.locks.bags, "unlock items"),
            order("inv_misc_key_10", rogue.locks.near, "lockpick"),
            order("inv_misc_gift_05", rogue.locks.trade, "unlock traded item"))
    },

    Shaman = {
        heal(shaman, "resto"),
        playbook(shaman, aoe(),
            toggle("spell_nature_lightning", shaman.playbook.caster, "co", "ele"),
            toggle("ability_parry", shaman.playbook.melee, "co", "enh")),
        dps(shaman, dpsAssist(shaman), dpsAoe(shaman), healerDps(shaman.dps.healerdps), control(), boost()),
        tankAssist(shaman),
        toggle("Ability_Creature_Poison_02", shaman.playbook.cure, "co", "cure"),
        choice("inv_elemental_primal_earth", totem.earthtot, "co",
            { "strength of earth", "spell_nature_earthbindtotem", totem.stoe },
            { "stoneskin", "spell_nature_stoneskintotem", totem.stoskin },
            { "tremor", "spell_nature_tremortotem", totem.tremor },
            { "earthbind", "spell_nature_strengthofearthtotem02", totem.eabind }),
        choice("inv_elemental_primal_fire", totem.firetot, "co",
            { "searing", "spell_fire_searingtotem", totem.searing },
            { "magma", "spell_fire_selfdestruct", totem.magma },
            { "flametongue", "spell_nature_guardianward", totem.fltong },
            { "wrath", "spell_fire_totemofwrath", totem.towrath },
            { "frost resistance", "spell_frostresistancetotem_01", totem.frostres }),
        choice("inv_elemental_primal_water", totem.watertot, "co",
            { "healing stream", "spell_nature_healingwavelesser", totem.healstream },
            { "mana spring", "spell_nature_manaregentotem", totem.manasprin },
            { "cleansing", "spell_nature_diseasecleansingtotem", totem.cleansing },
            { "fire resistance", "spell_fireresistancetotem_01", totem.fireres }),
        choice("inv_elemental_primal_air", totem.airtot, "co",
            { "wrath of air", "spell_nature_slowingtotem", totem.wrhatair },
            { "windfury", "spell_nature_windfury", totem.windfury },
            { "nature resistance", "spell_nature_natureresistancetotem", totem.natres },
            { "grounding", "spell_nature_groundingtotem", totem.grounding }),
        order("spell_shaman_dropall_01", totem.place, "place totems"),
        healFirst()
    },

    Warlock = {
        dps(warlock, dpsAssist(warlock), dpsAoe(warlock), aoe(),
            toggle("Spell_Shadow_DemonForm", warlock.dps.metamelee, "co", "meta melee"), control(), boost()),
        tankAssist(warlock),
        tank(warlock, "tank"),
        choice("ability_warlock_avoidance", warlock.curses.master, "co",
            { "curse of agony", "Spell_Shadow_CurseOfSargeras", warlock.curses.agony },
            { "curse of elements", "Spell_Shadow_ChillTouch", warlock.curses.elements },
            { "curse of exhaustion", "Spell_Shadow_GrimWard", warlock.curses.exhaustion },
            { "curse of doom", "Spell_Shadow_AuraOfDarkness", warlock.curses.doom },
            { "curse of weakness", "Spell_Shadow_CurseOfMannoroth", warlock.curses.weakness },
            { "curse of tongues", "Spell_Shadow_CurseOfTounges", warlock.curses.tongues }),
        choice("inv_misc_orb_05", warlock.stones.master, "nc",
            { "spellstone", "inv_misc_gem_amethyst_02", warlock.stones.spellstone },
            { "firestone", "inv_ammo_firetar", warlock.stones.firestone }),
        choice("inv_misc_orb_04", warlock.soulstones.masterbutton, "nc",
            { "ss self", "Spell_shadow_Shadowform", warlock.soulstones.self },
            { "ss master", "Achievement_WorldEvent_LittleHelper", warlock.soulstones.master },
            { "ss tank", "ability_warrior_defensivestance", warlock.soulstones.tank },
            { "ss healer", "INV_Elemental_Primal_life", warlock.soulstones.healer }),
        choice("ability_warlock_demonicempowerment", warlock.pets.master, "nc",
            { "imp", "spell_shadow_summonimp", warlock.pets.imp },
            { "voidwalker", "spell_shadow_summonvoidwalker", warlock.pets.voidwalker },
            { "succubus", "spell_shadow_summonsuccubus", warlock.pets.succubus },
            { "felhunter", "spell_shadow_summonfelhunter", warlock.pets.felhunter },
            { "felguard", "spell_shadow_summonfelguard", warlock.pets.felguard }),
        order("spell_shadow_twilight", warlock.summon, forTarget("cast summon "))
    },

    Warrior = {
        dps(warrior, dpsAssist(warrior), dpsAoe(warrior), aoe()),
        tankAssist(warrior),
        tank(warrior, "prot")
    }
}

-- What each bot has.
local fight, activity, ask = tips.fight, tips.activity, tips.ask

MultiBot.commonStrategies = {
    toggle("inv_drink_24_sealwhey", tips.every.food, "nc", "food"),
    toggle("inv_misc_coin_16", tips.every.loot, "nc", "loot"),
    toggle("trade_mining", tips.every.gather, "nc", "gather"),
    menu("ability_dualwield", fight.master,
        toggle("ability_hunter_snipershot", fight.focus, "co", "focus"),
        toggle("ability_seal", fight.threat, "co", "threat"),
        toggle("spell_holy_borrowedtime", fight.wait, "co", "wait for attack"),
        toggle("Interface\\TargetingFrame\\UI-RaidTargetingIcon_8", fight.mark, "co", "mark rti"),
        toggle("ability_rogue_sprint", fight.avoid, "co", "avoid aoe"),
        toggle("inv_potion_54", fight.potions, "co", "potions"),
        toggle("racial_orc_berserkerstrength", fight.racials, "co", "racials"),
        toggle("spell_nature_manaregentotem", fight.mana, "co", "save mana")),
    menu("inv_misc_map_01", activity.master,
        order("inv_misc_note_01", activity.quest, "rpg status do quest"),
        order("ability_steelmelee", activity.near, "rpg status do grind near"),
        order("ability_warrior_charge", activity.grind, "rpg status go grind"),
        order("trade_herbalism", activity.gather, "rpg status do gather"),
        order("trade_fishing", activity.fish, "rpg status go fish"),
        order("inv_misc_spyglass_02", activity.explore, "rpg status go explore"),
        order("inv_misc_coin_02", activity.city, "rpg status go city"),
        order("inv_drink_04", activity.inn, "rpg status go inn or village"),
        order("spell_nature_sleep", activity.rest, "rpg status do rest"),
        order("inv_misc_dice_01", activity.idle, "rpg status idle")),
    menu("inv_misc_ear_human_01", ask.master,
        order("inv_misc_map02", ask.where, "where"),
        order("trade_engineering", ask.skill, "skill"),
        order("achievement_reputation_argentchampion", ask.reputation, "rep all"),
        order("spell_holy_championsbond", ask.emblems, "emblems"),
        order("spell_holy_wordfortitude", ask.aura, "aura"),
        order("inv_misc_coin_17", ask.auction, "auction"),
        order("inv_letter_15", ask.mail, "mail ?"))
}

end)
