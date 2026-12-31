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
    { "Quests", "inv_misc_note_01", tips.quests, "nc", "debug quest" },
    { "QuestsShort", "inv_misc_note_02", tips.questsShort, "co", "debug rpg" },
    { "Everything", "inv_misc_ear_human_02", tips.everything, "nc", "debug" },
    { "Llm", "inv_misc_punchcards_blue", tips.llm, "nc", "debug llm" }
}
local switches = {} -- { [button] = its line above }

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

    if UnitIsPlayer("target") and not MultiBot.Bots:get(UnitName("target")) then
        MultiBot.Bots:add("targets", UnitName("target"), select(2, UnitClass("target")))
    end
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

local function addSwitches(menu, x, y)
    for i, switch in ipairs(SWITCHES) do
        local tip = setTitle(switch[3], tips.debug, string.match(switch[5], "^debug (.+)") or "all")
        tip = tip .. "\n" .. tips.bot .. "\n" .. tips.switch
        local button = menu:addButton(switch[1], x, y + 30 * (i - 1), switch[2], tip, function(button)
            change(switch[4], { switch }, not button.isLit)
        end)
        button:setLit(false)
        switches[button] = switch
    end
end

-- THE MENU --

-- Only one activity.
local function force(name, icon, tip)
    return { "Only " .. name, icon, setTitle(tip, tips.force, name), toTargetOrGroup("rpg only " .. name) }
end

-- note: a text for the whole column, below the tip of each button.
local function addColumn(menu, x, note, items)
    for i, item in ipairs(items) do
        menu:addButton(item[1], x, 30 * (i - 1), item[2], item[3] .. "\n" .. note, item[4])
    end
end

function MultiBot.addDeveloperMenu(menu)
    addColumn(menu, 0, tips.server, {
        { "Info", "inv_misc_gear_01", tips.info, toServer(".server info") },
        { "Stats", "inv_misc_note_05", tips.stats, toServer(".playerbots rndbot stats") },
        { "Zones", "inv_misc_map_01", tips.zones, toServer(".playerbots rndbot zones") },
        { "Auctions", "inv_misc_coin_01", tips.auctions, toServer(".playerbots ah stats") },
        { "Distance", "inv_misc_spyglass_03", tips.distance, toServer(".distance") },
        { "Gps", "inv_misc_pocketwatch_01", tips.gps, toServer(".gps") }
    })

    addColumn(menu, 30, tips.server, {
        { "ShowAll", "ability_tracking", tips.showAll, toServer(".playerbots travel show") },
        { "ShowNodes", "inv_misc_rune_01", tips.showNodes, toServer(".playerbots travel show node") },
        { "ShowLinks", "inv_misc_spyglass_02", tips.showLinks, toServer(".playerbots travel show link") },
        { "Nodes", "inv_misc_map02", tips.nodes, toServer(".playerbots travel stats") }
    })

    addColumn(menu, 60, tips.bot, {
        { "Silent", OFF, tips.silent, beSilent },
        { "Rpg", "inv_misc_eye_01", tips.rpg, toTargetOrGroup("rpg status") }
    })
    addSwitches(menu, 60, 60)

    addColumn(menu, 90, tips.only, {
        { "OnlyOff", OFF, tips.onlyOff, toTargetOrGroup("rpg only off") },
        force("doQuest", "inv_misc_note_01", activity.quest),
        force("doGrindNear", "ability_steelmelee", activity.near),
        force("goGrind", "ability_warrior_charge", activity.grind),
        force("doGather", "trade_herbalism", activity.gather),
        force("goFish", "trade_fishing", activity.fish),
        force("goExplore", "inv_misc_spyglass_02", activity.explore),
        force("goCity", "inv_misc_coin_02", activity.city),
        force("goInnOrVillage", "inv_drink_04", activity.inn),
        force("doWanderNpc", "inv_misc_grouplooking", tips.npc),
        force("goTravelFlight", "ability_mount_gryphon_01", tips.flight),
        force("goOutdoorPvp", "inv_bannerpvp_02", tips.pvp),
        force("doRest", "spell_nature_sleep", activity.rest)
    })
end

end)
