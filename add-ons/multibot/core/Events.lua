-- What the client, the server and the bots say, and who gets it.

-- SYSTEM MESSAGES --

-- "add: Name - ok" and "remove: Name - ok"
local function readAnswer(command, name, answer)
    if command == "add" and answer == "player already logged in" then
        if not MultiBot.Bots:getMembers()[name] then
            InviteUnit(name)
        end
    elseif command == "remove" and answer == "not your bot" then
        -- A bot of the server only leaves the group.
        MultiBot.whisper(name, "leave")
    end
    MultiBot.Bots.askRoster()
end

-- "%s has died." in the language of the client.
local DIED = "^" .. string.gsub(string.gsub(ERR_PLAYER_DIED_S, "([%.%-%(%)])", "%%%1"), "%%s", "(.+)") .. "$"

local function onSystem(text)
    if string.sub(text, 1, 12) == "Bot roster: " then
        return MultiBot.Bots:readRoster(string.sub(text, 13))
    elseif text == "SelfBot is now active." then
        return MultiBot.Bots:setSelf(true)
    elseif text == "SelfBot is now deactivated." then
        return MultiBot.Bots:setSelf(false)
    end

    local command, name, answer = string.match(text, "^(%a+): (%S+) %- (.+)$")
    if command == "add" or command == "remove" then
        return readAnswer(command, name, answer)
    end

    local dead = MultiBot.Bots:get(string.match(text, DIED) or "")
    if dead and dead:isInGroup() and MultiBot.isSwitchedOn("Release") then
        dead:tell("release")
    end
end

-- WHISPERS OF BOTS --

-- "Strategies: aoe, dps assist, ...". The answers to "co ?" and "nc ?" look the same, but only the second one has "nc".
local function readStrategies(bot, text)
    if string.sub(text, 1, 12) ~= "Strategies: " then
        return false
    end

    local strategies = {}
    for name in string.gmatch(string.sub(text, 13), "[^,]+") do
        strategies[strtrim(name)] = true
    end

    -- In a battleground a bot has no "nc".
    local isNormal = strategies["nc"] or not strategies["formation"]
    bot.strategies[isNormal and "nc" or "co"] = strategies
    MultiBot.Units:refreshBar(bot)
    MultiBot.refreshDeveloper()
    return true
end

-- After these answers the bot has other strategies.
local NEW_STRATEGIES = {
    "^AI was reset to defaults", "^Picking ", "^Applying ", "^Active first talent", "^Active second talent",
    "^Auto pick talents", "^I forgot my talents"
}

-- "rpg only -> goFish", in all languages. nil: the bot chooses for itself again.
local function readOnly(bot, text)
    local only = string.match(text, "^rpg only %-> (%a+)$")
    if not only then
        return false
    end
    bot.only = only ~= "off" and only or nil
    MultiBot.refreshDeveloper()
    return true
end

local function readNewStrategies(bot, text)
    for _, pattern in ipairs(NEW_STRATEGIES) do
        if string.find(text, pattern) then
            bot.isAsked = false
            MultiBot.Units:refreshBar(bot)
            MultiBot.refreshDeveloper()
            return true
        end
    end
    return false
end

-- "Meet me at the graveyard", in the languages of the server.
local GRAVEYARD = {
    ["Meet me at the graveyard"] = true, ["묘지에서 만나요"] = true, ["Retrouvez-moi au cimetière"] = true,
    ["Triff mich auf dem Friedhof"] = true, ["墓地见"] = true, ["墓地見"] = true,
    ["Encuéntrame en el cementerio"] = true, ["Встречаемся на кладбище"] = true
}

local function readGraveyard(bot, text)
    if not GRAVEYARD[text] or not MultiBot.isSwitchedOn("Release") then
        return false
    end
    bot:tell("summon")
    return true
end

local function onWhisper(text, name)
    local bot = MultiBot.Bots:get(name)
    if name == UnitName("player") and not bot.isSelf and string.sub(text, 1, 12) == "Strategies: " then
        MultiBot.Bots:setSelf(true)
    end
    if not bot or not bot.isOnline then
        return
    end

    if readStrategies(bot, text) or readOnly(bot, text) or readNewStrategies(bot, text) or readGraveyard(bot, text) then
        return
    end

    -- Each window takes what is for it.
    for _, window in ipairs({
        MultiBot.RaidPlanner, MultiBot.Spellbook, MultiBot.Stats, MultiBot.Inventory, MultiBot.Quests, MultiBot.Objects,
        MultiBot.Pvp, MultiBot.Builds, MultiBot.Talents
    }) do
        if window:read(bot, text) then
            return
        end
    end
end

-- EVENTS --

-- Asks for the bots again when somebody came or left.
local group = nil
local checkGroup = MultiBot.once(0.5, function()
    local members = {}
    for name, unit in pairs(MultiBot.Bots:getMembers()) do
        table.insert(members, name .. tostring(UnitIsConnected(unit)))
    end
    table.sort(members)

    local now = table.concat(members, ",")
    if now ~= group then
        group = now
        MultiBot.Bots.askRoster()
    end
end)

function MultiBot.showAll(isShown)
    MultiBotSave.isHidden = not isShown
    MultiBot.afterFight(function()
        if isShown then
            MultiBot.root:Show()
        else
            MultiBot.root:Hide()
        end
    end)
end

local handlers = {
    ADDON_LOADED = function(name)
        if string.lower(name) == "multibot" then
            MultiBot.loadTexts()
            MultiBot.Settings:repair()
            MultiBot.buildWindows()
            MultiBot.restoreWindows()
            MultiBot.restoreBar()
            MultiBot.showMinimapButton()
            MultiBot.showAll(not MultiBotSave.isHidden)
        end
    end,

    PLAYER_ENTERING_WORLD = function()
        MultiBot.Bots:addSelf()
        MultiBot.Bots:askSelf()
        MultiBot.RaidPlanner:learnSelf()
        checkGroup()
    end,

    PLAYER_LOGOUT = function()
        MultiBot.saveWindows()
        MultiBot.saveBar()
    end,

    CHAT_MSG_SYSTEM = onSystem,
    CHAT_MSG_WHISPER = onWhisper,
    PARTY_MEMBERS_CHANGED = checkGroup,
    RAID_ROSTER_UPDATE = checkGroup,
    PLAYER_TARGET_CHANGED = function() MultiBot.refreshDeveloper() end,
    QUEST_LOG_UPDATE = function() MultiBot.OwnQuests:refresh() end,
    QUEST_COMPLETE = function()
        if MultiBot.isSwitchedOn("Reward") then
            MultiBot.Rewards:open()
        end
    end,
    TRADE_CLOSED = function() MultiBot.Inventory:refresh() end,
    INSPECT_TALENT_READY = function() MultiBot.Talents:onInspect() end
}

local listener = CreateFrame("Frame")
for event in pairs(handlers) do
    listener:RegisterEvent(event)
end
listener:SetScript("OnEvent", function(_, event, ...)
    handlers[event](...)
end)

-- COMMANDS --

SLASH_MULTIBOT1 = "/multibot"
SLASH_MULTIBOT2 = "/mbot"
SLASH_MULTIBOT3 = "/mb"
SlashCmdList["MULTIBOT"] = function() MultiBot.showAll(not MultiBot.root:IsShown()) end

SLASH_MULTIBOTOPTIONS1 = "/mbopt"
SlashCmdList["MULTIBOTOPTIONS"] = function() MultiBot.Options:toggle() end
