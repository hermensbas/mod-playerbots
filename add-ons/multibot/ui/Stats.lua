-- STATS: money, bags, repair and experience of the bots in the party.
MultiBot.whenReady(function()

local tips, info = MultiBot.text.tips, MultiBot.text.info
local TOP_LEVEL = 80

local Stats = MultiBot.newWindow("Stats", -60, 560, 32)
MultiBot.Stats = Stats
Stats:Hide()
Stats:addHandle(Stats, 0, -80, 160, tips.move.stats)

local panels = {} -- { party1 = panel, ... }

local function addPanel(unit, y)
    local panel = Stats:addFrame(unit, 0, y, 32, 192, 96)
    panel:setPicture(MultiBot.texture("Stats"))
    panel:addText("Name", "", "TOPLEFT", 54, -11, 11)
    panel:addText("Values", "", "TOPLEFT", 54, -27, 11)
    panel:addText("Level", "", "CENTER", 85, 5, 11)
    panel.ring = panel:addFrame("Ring", -2, 46, 48)
    panel.ring:addText("Percent", "", "CENTER", 0, 0, 11)
    panel:Hide()
    panels[unit] = panel
end

for i = 1, 4 do
    addPanel("party" .. i, -60 * (i - 1))
end

-- There is a picture of the ring for each 9 percent, and one for 99.
local function getRingPicture(percent)
    if percent >= 99 then
        return MultiBot.icon("xp_progress_99_percent")
    end
    local step = math.min(math.floor(percent / 9) * 9, 90)
    return step > 0 and MultiBot.icon("xp_progress_" .. step .. "_percent") or nil
end

local function showPanel(panel, name, level, values, percent, label)
    panel.texts.Name:SetText(name)
    panel.texts.Level:SetText(level)
    panel.texts.Values:SetText(values)
    panel.ring.texts.Percent:SetText(percent .. "%\n" .. label)
    panel.ring:setPicture(getRingPicture(percent))
    panel:Show()
end

-- Asks the bots of the party. A real player is not asked: the client knows the mana.
local loop = MultiBot.newLoop(function() return MultiBot.Settings:get("stats") end, function()
    for unit, panel in pairs(panels) do
        local bot = MultiBot.Bots:get(UnitName(unit) or "")
        if not UnitExists(unit) then
            panel:Hide()
        elseif bot and bot:isInGroup() then
            bot:tell("stats")
        else
            local mana = math.floor(100 * UnitMana(unit) / math.max(1, UnitManaMax(unit)))
            showPanel(panel, UnitName(unit), UnitLevel(unit), "", mana, info.shorts.mp)
        end
    end
end)

function Stats:setOn(isOn)
    self:setShown(isOn)
    if isOn then
        loop:start()
    else
        loop:stop()
    end
end

-- "12g 3s, 12/16 Bag, 80% (1g 2s) Dur, 10/0% XP"
function Stats:read(bot, text)
    text = MultiBot.toPlain(text)
    local money, bags, repair = string.match(text, "^(.-), (%d+/%d+) Bag, (%d+)%% %(.-%) Dur")
    if not money then
        return false
    end

    local values = money .. ", " .. bags .. " " .. info.shorts.bag
    local percent, label = tonumber(repair), info.shorts.dur
    local experience = string.match(text, "(%d+)/%d+%% XP")
    if experience and UnitLevel(bot:getUnit()) < TOP_LEVEL then
        percent, label = tonumber(experience), info.shorts.xp
    end

    for unit, panel in pairs(panels) do
        if UnitName(unit) == bot.name then
            showPanel(panel, bot.name, UnitLevel(unit), values, percent, label)
        end
    end
    return true
end

end)
