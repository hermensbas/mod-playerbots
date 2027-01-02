-- UNITS: the list of bots above the bar, with a page of ten rows. A bot in the group is lit and has its own bar.
MultiBot.whenReady(function()

local tips = MultiBot.text.tips
local ROWS = 10

local Units = {}
MultiBot.Units = Units

local frame, control, pages
local bots = {}                          -- the bots of the chosen roster and class
local roster, class = "players", nil
local bars = {}                          -- { [name] = bar of this bot }
local closed = {}                        -- { [name] = true when the player closed the bar }

-- Left-Click: logs the bot in, or opens and closes its bar. Right-Click: logs the bot out.
local function onLeft(button)
    local bot = button.bot
    if bot.name == UnitName("player") then
        MultiBot.command(".playerbot bot self")
    elseif bot:isInGroup() then
        closed[bot.name] = not closed[bot.name]
        Units:refresh()
    else
        MultiBot.command(".playerbot bot add " .. bot.name)
    end
end

local function onRight(button)
    MultiBot.command(".playerbot bot remove " .. button.bot.name)
end

local function getTip(bot)
    if bot.name == UnitName("player") then
        return tips.unit.selfbot
    end
    local title = bot.class .. " - " .. (bot.level and bot.level .. " - " or "") .. bot.name
    return title .. MultiBot.fill(tips.unit.button, "NAME", bot.name)
end

-- The own character has a robot: with a click the server plays it. A bot has the icon of its class.
local function getIcon(bot)
    if bot.name == UnitName("player") then
        return "inv_misc_head_clockworkgnome_01"
    end
    return MultiBot.icon("class_" .. string.lower(bot.class))
end

local function showRow(i, bot)
    local row = frame.buttons[i]
    row:setShown(bot ~= nil)
    if not bot then
        return
    end

    row.bot = bot
    row.tip = getTip(bot)
    row:setIcon(getIcon(bot))
    row:setLit(bot:isInGroup())

    if bot:isInGroup() and not closed[bot.name] then
        bars[bot.name] = bars[bot.name] or MultiBot.newBotBar(frame, bot)
        bars[bot.name]:setPlace(-34, 34 * (i - 1) + 2)
        bars[bot.name]:Show()
        Units:refreshBar(bot)
    end
end

local function showRows(first, last)
    for _, bar in pairs(bars) do
        bar:Hide()
    end
    for i = 1, ROWS do
        showRow(i, first + i - 1 <= last and bots[first + i - 1] or nil)
    end
    control:setPlace(-2, 34 * math.max(0, last - first + 1))
end

function Units:refresh()
    bots = MultiBot.Bots:getRoster(roster, class)
    pages:refresh(#bots)
end

function Units:refreshBar(bot)
    local bar = bars[bot.name]
    if bar and bar:IsVisible() then
        bar:refresh()
    end
end

-- Only one bot at a time can show its inventory, spellbook or talents.
function Units:setWindowButton(key, name)
    for botName, bar in pairs(bars) do
        if bar.buttons[key] then
            bar.buttons[key]:setLit(botName == name)
        end
    end
end

-- GUILD AND FRIENDS --

local function readGuildAndFriends()
    local showsOffline = GetGuildRosterShowOffline()
    SetGuildRosterShowOffline(true)
    for i = 1, GetNumGuildMembers() do
        local name, _, _, level, className = GetGuildRosterInfo(i)
        if name and name ~= UnitName("player") then
            MultiBot.Bots:add("members", name, className, level)
        end
    end
    SetGuildRosterShowOffline(showsOffline)

    for i = 1, GetNumFriends() do
        local name, level, className = GetFriendInfo(i)
        if name and level > 0 then
            MultiBot.Bots:add("friends", name, className, level)
        end
    end
    Units:refresh()
end

-- Reads everything again. The client gets the guild and the friends from the server a moment later.
local function readAgain()
    if IsInGuild() then
        GuildRoster()
    end
    ShowFriends()
    MultiBot.after(1.5, readGuildAndFriends)
    MultiBot.Bots.askRoster()
    for _, bot in ipairs(MultiBot.Bots:getRoster("actives")) do
        bot.isAsked = false
    end
end

-- BUTTONS ABOVE THE LIST --

-- A button with a row of choices to its left: { icon, tip, onClick }. onLeft, leftTip: see Button:setMenu.
local function addChoices(key, y, icon, tip, choices, onLeft, leftTip)
    local size = 31 -- larger than the button itself, as in all menus
    local row = control:addFrame(key, -30, y + (control.size - size) / 2, size)
    row:Hide()
    for i, choice in ipairs(choices) do
        row:addItem(i, 1 - i, 0, choice[1], choice[2], function()
            row:Hide()
            choice[3](choice[1])
        end)
    end
    local button = control:addButton(key, 0, y, icon, tip)
    button:setMenu(row, onLeft, leftTip)
    button:makeRound()
end

local function setClass(name, icon)
    class = name
    control.buttons["Filter"]:setIcon(icon)
    pages.page = 1
    Units:refresh()
end

local function setRoster(name, icon)
    roster = name
    control.buttons["Roster"]:setIcon(icon)
    pages.page = 1
    Units:refresh()
    if name == "members" or name == "friends" then
        readAgain()
    end
end

local function addFilter()
    local all = MultiBot.icon("filter_none")
    local choices = { { all, tips.units.none, function() setClass(nil, all) end } }
    for _, name in ipairs(MultiBot.classes) do
        local icon = MultiBot.icon("filter_" .. string.lower(name))
        table.insert(choices, { icon, tips.units[string.lower(name)], function() setClass(name, icon) end })
    end
    addChoices("Filter", 0, all, tips.units.filter, choices, choices[1][3], tips.left.filter)
end

local function addRosters()
    local choices = {}
    for _, name in ipairs({ "players", "actives", "members", "friends", "favorites" }) do
        local icon = MultiBot.icon("roster_" .. name)
        if name == "favorites" then
            icon = "inv_valentinescard01"
        end
        table.insert(choices, { icon, tips.units[name], function() setRoster(name, icon) end })
    end
    addChoices("Roster", 30, choices[1][1], tips.units.roster, choices, choices[2][3], tips.left.roster)
end

-- Logs in bots of the list until the group has this size.
local function fillGroup(size)
    MultiBot.Bots:logIn(bots, size - MultiBot.Bots:getGroupSize())
end

local function addInvite()
    local choices = {}
    for _, size in ipairs({ 5, 10, 25, 40 }) do
        local kind = size == 5 and "Party" or "Raid"
        table.insert(choices, {
            MultiBot.icon("invite_" .. string.lower(kind) .. "_" .. size), tips.units["invite" .. kind .. size],
            function() fillGroup(size) end
        })
    end
    addChoices("Invite", 60, "achievement_reputation_02", tips.units.invite, choices)
end

-- All characters of the account: log in or log out. They stand between the scroll and the first bot, at the height of the
-- slots.
local function addAll(y)
    local banner = UnitFactionGroup("player") == "Horde" and "orc" or "human"
    local all = frame:addFrame("All", -2, y, 28)
    all:addButton("LogIn", 0, 0, "inv_misc_tournaments_banner_" .. banner, tips.units.loginall,
        function() MultiBot.command(".playerbot bot add *") end)
    all:addButton("LogOut", -34, 0, "Interface\\Buttons\\UI-GroupLoot-Pass-Up", tips.units.logoutall,
        function() MultiBot.command(".playerbot bot remove *") end)
end

-- Adds the list to the bar of the add-on. It begins above the slots, because the bar of a bot would cover those.
function Units:addTo(bar)
    local height = bar.itemSize + 2
    frame = bar:addFrame("Units", -2, bar.size + bar.gap + height, 32)
    frame:Hide()
    frame:SetScript("OnShow", function() Units:refresh() end)
    for i = 1, ROWS do
        frame:addButton(i, 0, 34 * (i - 1), nil, nil, onLeft, onRight)
    end

    control = frame:addFrame("Control", -2, 0, 28)
    addFilter()
    addRosters()
    addInvite()
    addAll(-height)

    local place = control:addFrame("Pages", 0, 92, 28, 80, 20)
    pages = MultiBot.newPages(place, -60, 0, 0, 4, 0, ROWS, showRows)

    local button = bar:addButton("Units", 0, 0, "inv_scroll_04", tips.units.master)
    button:setMenu(frame, readAgain, tips.left.units)
    button:makeRound()
    button:addLine()
end

end)
