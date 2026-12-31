-- BAR: the bar of the add-on, one row of buttons. It never changes: every button is always there, at the same place.
-- The columns are counted from the scroll, the list of bots: the first one is -6, the last one is 7.
MultiBot.whenReady(function()

local tips = MultiBot.text.tips

local STEP = 34 -- from one button to the next one
local bar = MultiBot.newWindow("Bar", -310, 144, 32)
local switches = {} -- { [name] = button }

local function toGroup(text)
    return function() MultiBot.toGroup(text) end
end

local function toTargetOrGroup(text)
    return function() MultiBot.toTargetOrGroup(text) end
end

-- MENUS --

-- onLeft, leftTip: see Button:setMenu.
local function addMenu(key, column, icon, tip, onLeft, leftTip)
    local menu, button = bar:addMenu(key, STEP * column, icon, tip, onLeft, leftTip)
    menu:SetFrameLevel(bar:GetFrameLevel() + 10) -- above the bars of the bots
    return menu, button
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

function MultiBot.setSwitch(name, isOn)
    switches[name].set(isOn)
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

-- The layer of the screen and the size, see the options.
function MultiBot.applyLayer()
    bar:SetFrameStrata(MultiBotSave.layer or "HIGH")
end

function MultiBot.applySize()
    bar:resize(MultiBot.Settings:get("size") / 100)
end

-- ATTACK AND FLEE --

-- Left-Click is for everybody, and the menu for one role.
local function addRoles(name, column, texts, order)
    local menu = addMenu(name, column, MultiBot.icon(name), texts.master, function() order("") end, tips.left[name])

    for i, role in ipairs({ "tank", "melee", "ranged", "dps", "healer" }) do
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

local attackMenu = addRoles("attack", -5, tips.attack, attack)
attackMenu:addButton("pull", 0, 150, "ability_hunter_snipershot", tips.attack.pull, function()
    if MultiBot.getTarget() then
        MultiBot.toGroup("pull")
    end
end)
local fleeMenu = addRoles("flee", -4, tips.flee, flee)
fleeMenu:addButton("target", 0, 150, MultiBot.icon("flee_target"), tips.flee.target, function()
    local name = MultiBot.getTargetedPlayer()
    if name then
        MultiBot.whisper(name, "flee")
    end
end)

-- RAID ICONS --

-- The button is always the star: Right-Click on an icon is for its text, so the player cannot choose another one.
local icons, star = addMenu("Icons", -6, "Interface\\TargetingFrame\\UI-RaidTargetingIcon_1", tips.icons.master)
MultiBot.addIconMenu(icons)
star:setDefault(icons.buttons.star)

-- ORDERS: what the group does until the next one --

local orders
orders = addMenu("Orders", -3, MultiBot.icon("command_follow"), tips.mode.master, function()
    orders.buttons.follow:onLeft()
end, tips.left.orders)

local function addOrder(y, icon, tip, text)
    orders:addButton(text, 0, y, icon, tip, function(button)
        if MultiBot.toGroup(text) then
            orders:choose(button)
        end
    end)
end

addOrder(0, MultiBot.icon("command_follow"), tips.follow, "follow")
addOrder(30, MultiBot.icon("command_stay"), tips.stay, "stay")
addOrder(60, "ability_warrior_defensivestance", tips.mode.guard, "guard")
addOrder(90, MultiBot.icon("mode_passive"), tips.mode.passive, "co +passive,?")
addOrder(120, MultiBot.icon("mode_grind"), tips.mode.grind, "grind")
addOrder(150, "ability_tracking", tips.mode.wander, "wander")
addOrder(180, "ability_rogue_sprint", tips.mode.free, "free")

-- FORMATION --

local formations = addMenu("Formation", -2, MultiBot.icon("formation_near"), tips.format.master, toGroup("formation"),
    tips.left.formation)
for i, name in ipairs({ "arrow", "queue", "near", "melee", "line", "circle", "chaos", "shield" }) do
    local icon = MultiBot.icon("formation_" .. name)
    formations:addButton(name, 0, 30 * (i - 1), icon, tips.format[name], function(button)
        if MultiBot.toGroup("formation " .. name) then
            formations:choose(button)
        end
    end)
end

formations:addButton("Spread", 0, 240, "spell_nature_wispsplode", tips.format.spread, toTargetOrGroup("disperse set 8"))
formations:addButton("Together", 0, 270, "spell_holy_prayerofspirit", tips.format.together,
    toTargetOrGroup("disperse disable"))

-- NEW BOTS: for each class any gender, a man, a woman --

local creator = addMenu("Creator", 5, "inv_helmet_145a", tips.creator.master)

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
    local title = string.match(tips.creator[name], "^[^\n]+\n")
    addClass(30, y, command .. " male", "INV_Misc_Toy_02", title .. tips.creator.gendermale)
    addClass(60, y, command .. " female", "INV_Misc_Toy_04", title .. tips.creator.genderfemale)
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
end)
creator:addButton("InitGroup", 30, 330, "inv_misc_enggizmos_30", tips.creator.initgroup, function()
    MultiBot.askYesNo(tips.creator.initquestion, function()
        for _, bot in ipairs(MultiBot.Bots:getRoster("actives")) do
            initialize(bot.name)
        end
    end)
end)

-- THE LIST OF BOTS --

MultiBot.Units:addTo(bar)

-- MAIN MENU --

local main, mainButton = addMenu("Main", 7, "inv_gizmo_02", tips.main.master)
bar:makeHandle(mainButton)

main:addButton("Coords", 0, 0, "inv_gizmo_03", tips.main.coords, function()
    MultiBot.afterFight(MultiBot.resetWindows)
end)
main:addButton("Raidus", 0, 34, "inv_misc_head_dragon_01", tips.main.raidus, function() MultiBot.RaidPlanner:toggle() end)
main:addButton("RTSC", 0, 68, "ability_hunter_markedfordeath", tips.main.rtsc, function() MultiBot.Rtsc:toggle() end)
addSwitch(main, "Release", 102, "achievement_bg_xkills_avgraveyard", tips.main.release, function() end)
addSwitch(main, "Stats", 136, "inv_scroll_08", tips.main.stats, function(isOn) MultiBot.Stats:setOn(isOn) end)
addSwitch(main, "Reward", 170, MultiBot.icon("reward"), tips.main.reward, function(isOn)
    if isOn then
        MultiBot.Rewards:open() -- for a quest that the player finishes just now
    end
end)
main:addButton("Reset", 0, 204, "inv_misc_tournaments_symbol_gnome", tips.main.reset, toTargetOrGroup("reset botAI"))
main:addButton("Actions", 0, 238, "inv_helmet_02", tips.main.action, toTargetOrGroup("reset"))
main:addButton("Options", 0, 272, "inv_misc_gear_02", tips.main.options, function() MultiBot.Options:toggle() end)

-- THE GROUP --

MultiBot.addQuestMenu(addMenu("Quests", 4, "achievement_quests_completed_06", tips.quests.main))

addItems(addMenu("Group", 1, "Spell_unused2", tips.group.group), {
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

addItems(addMenu("Gear", 2, "inv_chest_plate16", tips.gear.master), {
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
addItems(addMenu("Loot", 3, "inv_misc_bag_10", tips.loot.master), {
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

bar:addButton("Summon", STEP * -1, 0, "ability_hunter_beastcall", tips.summon.group, toGroup("summon"))

MultiBot.addDeveloperMenu(addMenu("Developer", 6, "inv_misc_questionmark", tips.developer.master))

-- The menus of the last three buttons have more columns, which cover each other. So one closes the others.
local LAST = { "Creator", "Developer", "Main" }
for _, key in ipairs(LAST) do
    bar.frames[key]:SetScript("OnShow", function()
        for _, other in ipairs(LAST) do
            if other ~= key then
                bar.frames[other]:Hide()
            end
        end
        MultiBot.refreshDeveloper()
    end)
end

-- What the slots above the bar have until the player chooses something. The raid icons, the list of bots and the gear
-- have none.
for key, first in pairs({
    attack = "tank", flee = "melee", Orders = "stay", Formation = "near", Group = "Drink", Gear = "Repair",
    Loot = "Now", Quests = "Talk", Creator = "Inspect", Developer = "Info"
}) do
    local button = bar.buttons[key]
    button:addSlot(button.menu.x, button.menu.y, button.menu.size, 0, 30)
    button:allowDefaults(key, first)
end

MultiBot.applySize()

end)
