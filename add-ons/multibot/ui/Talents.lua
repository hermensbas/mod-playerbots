-- TALENTS: the talents and glyphs of a bot, to look at and to change.
MultiBot.whenReady(function()

local tips, info = MultiBot.text.tips, MultiBot.text.info
local FIRST_LEVEL = 10

local Talents = MultiBot.newBotWindow("Talents", -104, -276, 28, 1024, 1024)
MultiBot.Talents = Talents
Talents:SetClampedToScreen(false) -- most of this frame is empty
Talents:setPicture(MultiBot.texture("Talent"))
Talents:addHandle(Talents, -960, 960, 64, tips.move.talent)
Talents:addTextButton("Close", "X", -470, 992, 18, function() Talents:close() end)

local title = Talents:addText("Title", "", "CENTER", -228, 491, 13)
local pointsText = Talents:addText("Points", "", "CENTER", -228, -8, 13)
local trees = {}
local glyphs
local points = 0        -- that the bot can use
local known             -- what the client knows of the talents, see TalentTree
local isWaiting = false -- for the inspection
local page = "talents"  -- "talents", "empty" (a new build) or "glyphs"

local function getPointsLeft()
    return points - trees[1]:getPoints() - trees[2]:getPoints() - trees[3]:getPoints()
end

-- BUTTONS --

local function apply()
    if page == "glyphs" then
        Talents.bot:tell("glyph equip " .. glyphs:getCode())
    else
        Talents.bot:tell("talents apply " .. Talents:getCode())
    end
    Talents.buttons.Apply:Hide()
end

-- The targeted bot gets the same talents.
local function copy()
    local name = MultiBot.getTargetedPlayer()
    local bot = name and MultiBot.Bots:get(name)
    if not bot or not bot:isInGroup() then
        return
    end

    if bot.class ~= Talents.bot.class then
        MultiBot.print(info.classes)
    elseif UnitLevel("target") ~= UnitLevel(Talents.bot:getUnit()) then
        MultiBot.print(info.levels)
    else
        bot:tell("talents apply " .. Talents:getCode())
    end
end

Talents:addTextButton("Apply", info.talent.Apply, -474, 966, 100, apply)
Talents:addTextButton("Copy", info.talent.Copy, -854, 966, 100, copy)

-- PAGES --

local function onChange()
    pointsText:SetText(info.talent.Points .. getPointsLeft())
    for _, tree in ipairs(trees) do
        tree:refresh()
    end
    Talents.buttons.Apply:Show()
end

local function showPage(name)
    page = name
    title:SetText(MultiBot.fill(info.talent.Title, "NAME", Talents.bot.name))
    pointsText:SetText("")
    glyphs:setShown(name == "glyphs")
    for i, tree in ipairs(trees) do
        tree:setShown(name ~= "glyphs")
        tree:load(Talents.bot.class, known[i], name == "talents")
    end

    if name == "glyphs" then
        glyphs:load(Talents.bot.class, UnitLevel(Talents.bot:getUnit()), {})
        Talents.bot:tell("glyphs")
    else
        onChange()
    end
    Talents.buttons.Copy:setShown(name ~= "glyphs")
    Talents.buttons.Apply:Hide()
end

for i, name in ipairs({ "talents", "empty", "glyphs" }) do
    Talents:addTextButton(name, info.talent[name], -880 + 110 * (i - 1), 466, 106, function() showPage(name) end)
end

for i = 1, 3 do
    trees[i] = MultiBot.newTalentTree(Talents, i, -830 + 174 * (i - 1), function() return getPointsLeft() > 0 end, onChange)
end
glyphs = MultiBot.newGlyphs(Talents, function() Talents.buttons.Apply:Show() end)

-- "3250010...-000...-000...", as the server wants it.
function Talents:getCode()
    return trees[1]:getCode() .. "-" .. trees[2]:getCode() .. "-" .. trees[3]:getCode()
end

-- OPEN --

local function readInspected()
    known = {}
    points = GetUnspentTalentPoints(true, false, GetActiveTalentGroup(true) or 1) or 0
    for i, tree in ipairs(trees) do
        known[i] = tree:readInspected()
        if not known[i] then
            return false
        end
        for _, talent in pairs(known[i]) do
            points = points + talent.rank
        end
    end
    return true
end

-- The client has the talents now.
function Talents:onInspect()
    if isWaiting and self.bot and readInspected() then
        isWaiting = false
        showPage("talents")
        self:Show()
    end
end

function Talents:open(bot)
    local unit = bot:getUnit()
    if not unit or UnitLevel(unit) < FIRST_LEVEL then
        return MultiBot.print(info.talent.Level)
    elseif not CheckInteractDistance(unit, 1) then
        return MultiBot.print(info.talent.OutOfRange)
    end

    self:Hide()
    self:setBot(bot)
    isWaiting = true
    NotifyInspect(unit)

    -- When the client does not tell that it is ready.
    MultiBot.after(3, function()
        if self.bot ~= bot then
            return
        end
        self:onInspect()
        if isWaiting then
            isWaiting = false
            self:close()
        end
    end)
end

-- "Glyphs: [Name], [Name]" or "No glyphs equipped"
function Talents:read(bot, text)
    if not self:isFor(bot) or not (string.find(text, "^Glyphs: ") or string.find(text, "^No glyphs equipped")) then
        return false
    end

    local items = {}
    for item in string.gmatch(text, "|Hitem:(%d+)") do
        table.insert(items, tonumber(item))
    end
    glyphs:load(bot.class, UnitLevel(bot:getUnit()), items)
    return true
end

end)
