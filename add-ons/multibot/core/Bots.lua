-- BOT --
local Bot = {}
Bot.__index = Bot

function Bot:tell(text)
    MultiBot.whisper(self.name, text)
end

-- "party1", "raid7", "player", or nil when the bot is not in the group.
function Bot:getUnit()
    if self.name == UnitName("player") then
        return "player"
    end
    return MultiBot.Bots:getMembers()[self.name]
end

function Bot:isInGroup()
    return self.isOnline and self:getUnit() ~= nil
end

-- roster: "players" (the characters of the account and the bots in the group), "actives", "members", "friends", "favorites"
function Bot:isIn(roster)
    if roster == "actives" then
        return self:isInGroup()
    elseif roster == "favorites" then
        return self:isFavorite()
    end
    return self.rosters[roster]
end

function Bot:isFavorite()
    return MultiBotSave.favorites ~= nil and MultiBotSave.favorites[self.name] == true
end

function Bot:toggleFavorite()
    MultiBotSave.favorites = MultiBotSave.favorites or {}
    MultiBotSave.favorites[self.name] = not self:isFavorite() or nil
end

-- What the bot has on. Only for something that the player sees now, and once: after a change the bot tells it again.
function Bot:needStrategies()
    if not self.isAsked then
        self.isAsked = true
        self:tell("co ?")
        self:tell("nc ?")
    end
end

-- BOTS --
local Bots = { all = {} } -- { [name] = bot }
MultiBot.Bots = Bots

function Bots:get(name)
    return self.all[name]
end

function Bots:add(roster, name, class, level)
    local bot = self.all[name]
    if not bot then
        bot = setmetatable({ name = name, rosters = {}, strategies = { co = {}, nc = {} }, ignoredSpells = {} }, Bot)
        self.all[name] = bot
    end

    bot.class = MultiBot.toClass(class)
    bot.level = level or bot.level
    bot.rosters[roster] = true
    return bot
end

-- The bots of a roster, sorted by name. With a class only those of that class.
function Bots:getRoster(roster, class)
    local bots = {}
    for _, name in ipairs(MultiBot.sortedKeys(self.all)) do
        local bot = self.all[name]
        if bot:isIn(roster) and (class == nil or bot.class == class) then
            table.insert(bots, bot)
        end
    end
    return bots
end

-- GROUP --

-- The names of the group and their units, without the player: { Aria = "party1" }
function Bots:getMembers()
    local members = {}
    local kind, count = "party", GetNumPartyMembers()
    if GetNumRaidMembers() > 0 then
        kind, count = "raid", GetNumRaidMembers()
    end

    for i = 1, count do
        local name = UnitName(kind .. i)
        if name and name ~= UNKNOWNOBJECT and name ~= UnitName("player") then
            members[name] = kind .. i
        end
    end
    return members
end

function Bots:getGroupSize()
    return math.max(GetNumRaidMembers(), GetNumPartyMembers() + 1)
end

-- Each bot of the group gets a whisper, so that real players do not have to read it.
function Bots:tellGroup(text)
    for _, bot in ipairs(self:getRoster("actives")) do
        bot:tell(text)
    end
end

-- Asks the server which bots there are. The answer goes to readRoster.
Bots.askRoster = MultiBot.once(0.5, function()
    MultiBot.command(".playerbot bot list")
end)

-- "+Name Warrior, -Other DeathKnight": the bots that are online, and the other characters of the account.
function Bots:readRoster(text)
    for _, bot in pairs(self.all) do
        bot.rosters.players = nil
        bot.isOnline = bot.isSelf
    end

    self:addSelf()
    for sign, name, class in string.gmatch(text, "([%+%-])(%S+) ([^,]+)") do
        self:add("players", name, class).isOnline = sign == "+"
    end
    self:refresh()
end

-- The character of the player. With "bot self" an admin lets the server play it.
function Bots:addSelf()
    local _, class = UnitClass("player")
    return self:add("players", UnitName("player"), class, UnitLevel("player"))
end

function Bots:setSelf(isBot)
    local bot = self:addSelf()
    bot.isSelf = isBot
    bot.isOnline = isBot
    MultiBotSave.isSelf = isBot or nil
    self:refresh()
end

-- After the client has loaded the add-on again. Only the answer of the character tells that it is still a bot.
function Bots:askSelf()
    if MultiBotSave.isSelf and not self:addSelf().isSelf then
        MultiBotSave.isSelf = nil
        self:addSelf():tell("nc ?")
    end
end

-- Shows how it is now. A bot that left can come back with other strategies.
function Bots:refresh()
    for _, bot in pairs(self.all) do
        bot.isAsked = bot.isAsked and bot:isInGroup()
        bot.only = bot:isInGroup() and bot.only or nil
    end
    MultiBot.Units:refresh()
    MultiBot.refreshDeveloper()
end

-- LOG IN --

local names, wanted, onDone = {}, 0, nil

local login = MultiBot.newLoop(function() return MultiBot.Settings:get("invite") end, function()
    local name = table.remove(names, 1)
    while name and Bots:getMembers()[name] do
        name = table.remove(names, 1)
    end

    if not name or wanted <= 0 then
        if onDone then
            onDone()
        end
        return false
    end

    wanted = wanted - 1
    MultiBot.print(MultiBot.fill(MultiBot.text.info.inviting, "NAME", name))
    MultiBot.command(".playerbot bot add " .. name)
end)

-- Logs some of these bots in, one after the other. The server puts them in the group.
function Bots:logIn(bots, amount, done)
    if login.isRunning then
        return MultiBot.print(MultiBot.text.info.wait)
    end

    names, wanted, onDone = {}, amount, done
    for _, bot in ipairs(bots) do
        table.insert(names, bot.name)
    end
    login:start()
end
