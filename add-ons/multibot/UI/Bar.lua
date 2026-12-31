-- BAR: the bar of the add-on. It never changes: every button is always there, at the same place.
local tips = MultiBot.text.tips

local bar = MultiBot.newWindow("Bar", -322, 144, 36)
local left = bar:addFrame("Left", -76, 2, 32)
local right = bar:addFrame("Right", 34, 2, 32)
local switches = {} -- { [name] = button }

local function toGroup(text)
    return function() MultiBot.toGroup(text) end
end

local function toTargetOrGroup(text)
    return function() MultiBot.toTargetOrGroup(text) end
end

-- Fills a menu from below to above: { key, icon, tip, onLeft }.
local function addItems(menu, items)
    for i, item in ipairs(items) do
        menu:addButton(item[1], 0, 30 * (i - 1), item[2], item[3], item[4])
    end
end

-- SWITCHES: on or off, also after the next login --

local function addSwitch(menu, name, y, icon, tip, onChange)
    local button = menu:addButton(name, 0, y, icon, tip)
    button:setLit(false)
    button.set = function(isOn)
        button:setLit(isOn)
        onChange(isOn)
    end
    button.onLeft = function() button.set(not button.isLit) end
    switches[name] = button
    return button
end

function MultiBot.isSwitchedOn(name)
    return switches[name].isLit
end

function MultiBot.saveBar()
    MultiBotSave.switches = {}
    for name, button in pairs(switches) do
        MultiBotSave.switches[name] = button.isLit
    end
end

function MultiBot.restoreBar()
    for name, isOn in pairs(MultiBotSave.switches or {}) do
        if switches[name] and isOn then
            switches[name].set(true)
        end
    end
    MultiBot.applyLayer()
end

-- The layer of the screen, see the options.
function MultiBot.applyLayer()
    bar:SetFrameStrata(MultiBotSave.layer or "HIGH")
end

-- ATTACK AND FLEE --

-- Left-Click on the main button: everybody. Right-Click: opens the menu with the roles.
local function addRoles(name, x, texts, order)
    local menu, main = left:addMenu(name, x, MultiBot.icon(name), texts.master)
    main.onRight = main.onLeft
    main.onLeft = function() order("") end

    for i, role in ipairs({ "ranged", "melee", "healer", "dps", "tank" }) do
        menu:addButton(role, 0, 30 * (i - 1), MultiBot.icon(name .. "_" .. role), texts[role], function()
            order("@" .. role .. " ")
        end)
    end
    return menu
end

local function attack(who)
    if MultiBot.getTarget() then
        MultiBot.toGroup(who .. "do attack my target")
    end
end

local function flee(who)
    MultiBot.toGroup(who .. "flee")
end

left:addButton("Tanker", -272, 0, "ability_warrior_shieldbash", tips.tanker.master, function() attack("@tank ") end)
local attackMenu = addRoles("attack", -238, tips.attack, attack)
attackMenu:addButton("icon", 0, 150, "Interface\\TargetingFrame\\UI-RaidTargetingIcon_8", tips.attack.icon,
    toGroup("attack rti"))
attackMenu:addButton("pull", 0, 180, "ability_hunter_snipershot", tips.attack.pull, function()
    if MultiBot.getTarget() then
        MultiBot.toGroup("pull")
    end
end)
local fleeMenu = addRoles("flee", -102, tips.flee, flee)
fleeMenu:addButton("target", 0, 150, MultiBot.icon("flee_target"), tips.flee.target, function()
    local name = MultiBot.getTargetedPlayer()
    if name then
        MultiBot.whisper(name, "flee")
    end
end)

-- RAID ICONS: Left-Click: attack the enemy with this icon first. Right-Click: keep it out of the fight. --

local icons = left:addMenu("Icons", -306, "Interface\\TargetingFrame\\UI-RaidTargetingIcon_1", tips.icons.master)
for i, name in ipairs({ "star", "circle", "diamond", "triangle", "moon", "square", "cross", "skull" }) do
    icons:addButton(name, 0, 30 * (i - 1), "Interface\\TargetingFrame\\UI-RaidTargetingIcon_" .. i, tips.icons.icon,
        toTargetOrGroup("rti " .. name), toTargetOrGroup("rti cc " .. name))
end

-- WHAT THE GROUP DOES: the last order is lit --

local orders = {}

local function addOrder(frame, x, y, icon, tip, text)
    local button = frame:addButton(text, x, y, icon, tip)
    button:setLit(false)
    button.onLeft = function()
        if MultiBot.toGroup(text) then
            for _, other in ipairs(orders) do
                other:setLit(other == button)
            end
        end
    end
    table.insert(orders, button)
end

local mode = left:addMenu("Mode", -204, MultiBot.icon("mode_passive"), tips.mode.master)
addOrder(mode, 0, 0, MultiBot.icon("mode_passive"), tips.mode.passive, "co +passive,?")
addOrder(mode, 0, 30, MultiBot.icon("mode_grind"), tips.mode.grind, "grind")
addOrder(mode, 0, 60, "ability_warrior_defensivestance", tips.mode.guard, "guard")
addOrder(mode, 0, 90, "ability_tracking", tips.mode.wander, "wander")
addOrder(mode, 0, 120, "ability_rogue_sprint", tips.mode.free, "free")
addOrder(left, -170, 0, MultiBot.icon("command_stay"), tips.stay, "stay")
addOrder(left, -136, 0, MultiBot.icon("command_follow"), tips.follow, "follow")

-- FORMATION --

local formations, formation = left:addMenu("Formation", -68, MultiBot.icon("formation_near"), tips.format.master)
formation.onRight = toGroup("formation")
for i, name in ipairs({ "arrow", "queue", "near", "melee", "line", "circle", "chaos", "shield" }) do
    local icon = MultiBot.icon("formation_" .. name)
    formations:addButton(name, 0, 30 * (i - 1), icon, tips.format[name], function()
        if MultiBot.toGroup("formation " .. name) then
            formation:setIcon(icon)
            formations:Hide()
        end
    end)
end

formations:addButton("Spread", 0, 240, "spell_nature_wispsplode", tips.format.spread, toTargetOrGroup("disperse set 8"))
formations:addButton("Together", 0, 270, "spell_holy_prayerofspirit", tips.format.together,
    toTargetOrGroup("disperse disable"))

-- PETS --

addItems(left:addMenu("Pets", -34, "ability_mount_swiftredwindrider", tips.beast.master), {
    { "Dismiss", "spell_nature_spiritwolf", tips.beast.release, toTargetOrGroup("pet dismiss") },
    { "Revive", "ability_hunter_beastsoothe", tips.beast.revive, toTargetOrGroup("cast revive pet") },
    { "Heal", "ability_hunter_mendpet", tips.beast.heal, toTargetOrGroup("cast mend pet") },
    { "Feed", "ability_hunter_beasttraining", tips.beast.feed, toTargetOrGroup("do feed pet") },
    { "Call", "ability_hunter_beastcall", tips.beast.call, toTargetOrGroup("pet call") }
})

-- NEW BOTS: for each class any gender, a man, a woman --

local creator = left:addMenu("Creator", 0, "inv_helmet_145a", tips.creator.master)

local function addClass(x, y, command, icon, tip)
    creator:addButton(command, x, y, icon, tip, function()
        MultiBot.command(".playerbot bot addclass " .. command)
    end)
end

for i, class in ipairs(MultiBot.classes) do
    local name = string.lower(class)
    local command = name == "deathknight" and "dk" or name
    local y = 30 * (i - 1)
    addClass(0, y, command, MultiBot.icon("addclass_" .. name), tips.creator[name])
    addClass(30, y, command .. " male", "INV_Misc_Toy_02", tips.creator.gendermale)
    addClass(60, y, command .. " female", "INV_Misc_Toy_04", tips.creator.genderfemale)
end

creator:addButton("Inspect", 0, 300, MultiBot.icon("filter_none"), tips.creator.inspect, function()
    if MultiBot.getTargetedPlayer() then
        InspectUnit("target")
    end
end)

-- The server allows it only for bots that were made with the buttons above.
local function initialize(name)
    MultiBot.command(".playerbot bot init=auto " .. name)
end

creator:addButton("Init", 0, 330, "inv_misc_enggizmos_27", tips.creator.init, function()
    local name = MultiBot.getTargetedPlayer()
    if name then
        initialize(name)
    end
end, function()
    for _, bot in ipairs(MultiBot.Bots:getRoster("actives")) do
        initialize(bot.name)
    end
end)

-- THE LIST OF BOTS --

MultiBot.Units:addTo(bar)

-- MAIN MENU --

local main, mainButton = bar:addMenu("Main", 0, "inv_gizmo_02", tips.main.master)
bar:makeHandle(mainButton)

main:addButton("Coords", 0, 0, "inv_gizmo_03", tips.main.coords, function()
    MultiBot.afterFight(MultiBot.resetWindows)
end)
main:addButton("Raidus", 0, 34, "inv_misc_head_dragon_01", tips.main.raidus, function() MultiBot.RaidPlanner:toggle() end)
main:addButton("RTSC", 0, 68, "ability_hunter_markedfordeath", tips.main.rtsc, function() MultiBot.Rtsc:toggle() end)
addSwitch(main, "Release", 102, "achievement_bg_xkills_avgraveyard", tips.main.release, function() end)
addSwitch(main, "Stats", 136, "inv_scroll_08", tips.main.stats, function(isOn) MultiBot.Stats:setOn(isOn) end)
addSwitch(main, "Reward", 170, MultiBot.icon("reward"), tips.main.reward, function() end).onRight = function()
    MultiBot.Rewards:open()
end
main:addButton("Reset", 0, 204, "inv_misc_tournaments_symbol_gnome", tips.main.reset, toTargetOrGroup("reset botAI"))
main:addButton("Actions", 0, 238, "inv_helmet_02", tips.main.action, toTargetOrGroup("reset"))
main:addButton("Options", 0, 272, "inv_misc_gear_02", tips.main.options, function() MultiBot.Options:toggle() end)

-- RIGHT --

MultiBot.addQuestMenu(right:addMenu("Quests", 0, "achievement_quests_completed_06", tips.quests.main))

addItems(right:addMenu("Group", 34, "Spell_unused2", tips.group.group), {
    { "Drink", "inv_drink_24_sealwhey", tips.drink.group, toGroup("drink") },
    { "Release", "achievement_bg_xkills_avgraveyard", tips.release.group, toGroup("release") },
    { "Revive", "spell_holy_guardianspirit", tips.revive.group, toGroup("revive") },
    { "Rebuff", "spell_holy_wordfortitude", tips.group.rebuff, toTargetOrGroup("rebuff") },
    { "Enter", "ability_mount_gyrocoptor", tips.group.enter, toTargetOrGroup("enter vehicle") },
    { "Leave", "ability_vehicle_launchplayer", tips.group.leave, toTargetOrGroup("leave vehicle") },
    { "Pvp", "Ability_Parry", tips.units.pvpstatsmaster, toTargetOrGroup("pvp stats") }
})

local function toEachBot(text)
    return function() MultiBot.Bots:tellGroup(text) end
end

addItems(right:addMenu("Gear", 68, "inv_chest_plate16", tips.gear.master), {
    { "Maintenance", "achievement_halloween_smiley_01", tips.allbots.maintenanceallbots, toEachBot("maintenance") },
    { "Autogear", "inv_misc_enggizmos_30", tips.gear.autogear, function()
        MultiBot.askYesNo(string.format(tips.every.autogearpopup, MultiBot.text.info.raid.group), toEachBot("autogear"))
    end },
    { "Upgrade", "inv_helmet_22", tips.gear.upgrade, toEachBot("equip upgrade") },
    { "Repair", "trade_blacksmithing", tips.gear.repair, toEachBot("repair") },
    { "Sell", "inv_misc_coin_18", tips.allbots.sellallvendor, toEachBot("s *") },
    { "Learn", "inv_misc_book_11", tips.gear.learn, toGroup("trainer learn") }
})

-- For the targeted bot, or for the whole group.
addItems(right:addMenu("Loot", 102, "inv_misc_bag_10", tips.loot.master), {
    { "Normal", "inv_misc_bag_08", tips.loot.normal, toTargetOrGroup("ll normal") },
    { "All", "inv_misc_bag_10_blue", tips.loot.all, toTargetOrGroup("ll all") },
    { "Gray", "inv_misc_coin_03", tips.loot.gray, toTargetOrGroup("ll gray") },
    { "Quest", "inv_misc_note_01", tips.loot.quest, toTargetOrGroup("ll quest") },
    { "Skill", "trade_mining", tips.loot.skill, toTargetOrGroup("ll skill") },
    { "Now", "inv_gauntlets_18", tips.loot.now, toTargetOrGroup("add all loot") },
    { "Need", "Interface\\Buttons\\UI-GroupLoot-Dice-Up", tips.loot.need, toTargetOrGroup("roll need") },
    { "Greed", "Interface\\Buttons\\UI-GroupLoot-Coin-Up", tips.loot.greed, toTargetOrGroup("roll greed") },
    { "Pass", "Interface\\Buttons\\UI-GroupLoot-Pass-Up", tips.loot.pass, toTargetOrGroup("roll pass") },
    { "Auto", "inv_misc_enggizmos_19", tips.loot.auto, toTargetOrGroup("roll auto") }
})

right:addButton("Summon", 136, 0, "ability_hunter_beastcall", tips.summon.group, toGroup("summon"))

local masters = right:addMenu("Masters", 170, "mail_gmicon", tips.game.master)
addSwitch(masters, "NecroNet", 0, "achievement_bg_xkills_avgraveyard", tips.game.necronet, function()
    MultiBot.Graveyards:refresh()
end)
MultiBot.GameMaster:addTo(masters)
