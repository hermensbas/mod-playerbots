-- DEVELOPER: for a game master who wants to see what the server and the bots do. Four columns, from left to right: the
-- server, the travel nodes, what a bot tells, and what it does from now on.
MultiBot.whenReady(function()

local tips, activity = MultiBot.text.tips.developer, MultiBot.text.tips.activity
local OFF = "Interface\\Buttons\\UI-GroupLoot-Pass-Up"

local function toServer(text)
    return function() MultiBot.command(text) end
end

local function toTargetOrGroup(text)
    return function() MultiBot.toTargetOrGroup(text) end
end

-- The title of a tip gets the name that the module has: "Debug: move", "Force RPG: goFish".
local function setTitle(tip, title, name)
    return MultiBot.fill(title, "NAME", name) .. string.match(tip, "\n.*")
end

-- SWITCHES: what a bot tells. One click is on ("nc +debug move"), the next one is off ("nc -debug move") --

local SWITCHES = {
    { "Move", "inv_boots_05", tips.move, "nc", "debug move" },
    { "Spells", "spell_holy_magicalsentry", tips.spells, "nc", "debug spell" },
    { "Quests", "inv_misc_note_04", tips.quests, "nc", "debug quest" },
    { "QuestsShort", "inv_misc_note_06", tips.questsShort, "co", "debug rpg" },
    { "Everything", "inv_misc_ear_human_02", tips.everything, "nc", "debug" },
    { "Llm", "inv_misc_punchcards_blue", tips.llm, "nc", "debug llm" }
}
local switches = {} -- { [button] = its line above }

-- ACTIVITIES: from now on a bot does only this. One click is on ("rpg only goFish"), the next one is off --

local ACTIVITIES = {
    { "doQuest", "inv_misc_note_01", activity.quest },
    { "doGrindNear", "ability_steelmelee", activity.near },
    { "goGrind", "ability_warrior_charge", activity.grind },
    { "doGather", "trade_herbalism", activity.gather },
    { "goFish", "trade_fishing", activity.fish },
    { "goExplore", "inv_misc_spyglass_02", activity.explore },
    { "goCity", "inv_misc_coin_02", activity.city },
    { "goInnOrVillage", "inv_drink_04", activity.inn },
    { "doWanderNpc", "inv_misc_grouplooking", tips.npc },
    { "goTravelFlight", "ability_mount_gryphon_01", tips.flight },
    { "goOutdoorPvp", "inv_bannerpvp_02", tips.pvp },
    { "doRest", "spell_nature_sleep", activity.rest }
}
local activities = {} -- { [button] = its name }

-- The bots that get the order. The target can be a bot of the server, which is not in the list of the player.
local function getBots()
    if UnitIsPlayer("target") then
        return { MultiBot.Bots:get(UnitName("target")) }
    end
    return MultiBot.Bots:getRoster("actives")
end

-- A light is on when one of these bots tells it. They are asked when the player sees one, in the menu or in the slot.
function MultiBot.refreshDeveloper()
    for button, switch in pairs(switches) do
        local isSeen = button:IsVisible() or button.main.default == button
        local isOn = false
        for _, bot in ipairs(getBots()) do
            if isSeen and bot:isInGroup() then
                bot:needStrategies()
            end
            isOn = isOn or bot.strategies[switch[4]][switch[5]] ~= nil
        end
        button:setLit(isOn)
    end

    for button, name in pairs(activities) do
        local isOn = false
        for _, bot in ipairs(getBots()) do
            isOn = isOn or bot.only == name
        end
        button:setLit(isOn)
    end
end

-- A bot of the server becomes known to the add-on as soon as it is the target of an order.
local function addTarget()
    if UnitIsPlayer("target") and not MultiBot.Bots:get(UnitName("target")) then
        MultiBot.Bots:add("targets", UnitName("target"), select(2, UnitClass("target")))
    end
end

-- The light changes at once. Then the bot answers with all it has ("?"), and the light shows that.
local function change(list, wanted, isOn)
    local parts = {}
    for _, switch in ipairs(wanted) do
        if switch[4] == list then
            table.insert(parts, (isOn and "+" or "-") .. switch[5])
        end
    end
    MultiBot.toTargetOrGroup(list .. " " .. table.concat(parts, ",") .. ",?")

    addTarget()
    for _, bot in ipairs(getBots()) do
        for _, switch in ipairs(wanted) do
            if switch[4] == list then
                bot.strategies[list][switch[5]] = isOn or nil
            end
        end
    end
    MultiBot.refreshDeveloper()
end

local function beSilent()
    change("nc", SWITCHES, false)
    change("co", SWITCHES, false)
end

local function addSwitches(menu, column, row)
    for i, switch in ipairs(SWITCHES) do
        local tip = setTitle(switch[3], tips.debug, string.match(switch[5], "^debug (.+)") or "all")
        tip = tip .. "\n" .. tips.bot .. "\n" .. tips.switch
        local button = menu:addItem(switch[1], column, row + i - 1, switch[2], tip, function(button)
            change(switch[4], { switch }, not button.isLit)
        end)
        button:setLit(false)
        switches[button] = switch
    end
end

-- name: an activity, or nil for all again.
local function force(name)
    MultiBot.toTargetOrGroup("rpg only " .. (name or "off"))
    addTarget()
    for _, bot in ipairs(getBots()) do
        bot.only = name
    end
    MultiBot.refreshDeveloper()
end

local function addActivities(menu, column, row)
    for i, item in ipairs(ACTIVITIES) do
        local name = item[1]
        local tip = setTitle(item[3], tips.force, name) .. "\n" .. tips.only .. "\n" .. tips.switch
        local button = menu:addItem("Only " .. name, column, row + i - 1, item[2], tip, function(button)
            force(not button.isLit and name or nil)
        end)
        button:setLit(false)
        activities[button] = name
    end
end

-- THE MENU --

-- note: a text for the whole column, below the tip of each button.
local function addColumn(menu, column, note, items)
    for i, item in ipairs(items) do
        menu:addItem(item[1], column, i - 1, item[2], item[3] .. "\n" .. note, item[4])
    end
end

function MultiBot.addDeveloperMenu(menu)
    addColumn(menu, 0, tips.server, {
        { "Info", "inv_misc_pocketwatch_02", tips.info, toServer(".server info") },
        { "Stats", "inv_misc_note_05", tips.stats, toServer(".playerbots rndbot stats") },
        { "Zones", "inv_misc_map08", tips.zones, toServer(".playerbots rndbot zones") },
        { "Auctions", "inv_misc_coin_01", tips.auctions, toServer(".playerbots ah stats") },
        { "Distance", "inv_misc_spyglass_03", tips.distance, toServer(".distance") },
        { "Gps", "ability_hunter_pathfinding", tips.gps, toServer(".gps") }
    })

    addColumn(menu, 1, tips.server, {
        { "ShowAll", "ability_tracking", tips.showAll, toServer(".playerbots travel show") },
        { "ShowNodes", "inv_misc_rune_01", tips.showNodes, toServer(".playerbots travel show node") },
        { "ShowLinks", "spell_frost_chainsofice", tips.showLinks, toServer(".playerbots travel show link") },
        { "Nodes", "inv_misc_map02", tips.nodes, toServer(".playerbots travel stats") }
    })

    addColumn(menu, 2, tips.bot, {
        { "Silent", OFF, tips.silent, beSilent },
        { "Rpg", "inv_misc_eye_01", tips.rpg, toTargetOrGroup("rpg status") }
    })
    addSwitches(menu, 2, 2)

    addColumn(menu, 3, tips.only, {
        { "OnlyOff", OFF, tips.onlyOff, function() force(nil) end }
    })
    addActivities(menu, 3, 1)
end

end)
