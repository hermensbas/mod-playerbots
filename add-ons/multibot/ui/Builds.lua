-- BUILDS: the talent builds of the server. Left-Click: for the first talents of the bot, Right-Click: for the second ones.
MultiBot.whenReady(function()

local info = MultiBot.text.info

local Builds = MultiBot.newBotWindow("Builds", -400, 300, 32, 260, 320)
MultiBot.Builds = Builds
Builds:setPicture("Interface\\Tooltips\\UI-Tooltip-Background")
Builds.picture:SetVertexColor(0, 0, 0, 0.85)
Builds:addHandle(Builds, -220, 280, 36, MultiBot.text.tips.move.builds)
Builds:addTextButton("Close", "X", -6, 294, 18, function() Builds:close() end)

local title = Builds:addText("Title", "", "TOP", 0, -12, 13)
local buttons = {} -- used again for the next bot
local count = 0
local current -- the points of the talents that the bot has now: "54-17-0"

function Builds:open(bot)
    self:setBot(bot)
    title:SetText(MultiBot.fill(info.builds, "NAME", bot.name))
    count = 0
    current = nil
    for _, button in ipairs(buttons) do
        button:Hide()
    end
    self:Show()

    -- First what the bot has now, then what it can have.
    bot:tell("talents")
    bot:tell("talents spec list")
end

local function choose(build, group)
    Builds.bot:tell("talents switch " .. group)
    Builds.bot:tell("talents spec " .. build)
    Builds:close()
end

local function addBuild(name, points)
    count = count + 1
    local button = buttons[count]
    if not button then
        button = Builds:addTextButton(count, "", -20, 290 - 24 * count, 220)
        buttons[count] = button
    end

    button:SetText(name .. " (" .. points .. ")" .. (points == current and " *" or ""))
    button.onLeft = function() choose(name, 1) end
    button.onRight = function() choose(name, 2) end
    button:Show()
end

-- "My current talent spec is: arms (54/17/0)", and then "1. arms pve (54-17-0)" for each build.
function Builds:read(bot, text)
    if not self:isFor(bot) then
        return false
    end

    text = MultiBot.toPlain(text)
    if string.find(text, "^My current talent spec is:") then
        current = table.concat({ string.match(text, "%((%d+)/(%d+)/(%d+)%)") }, "-")
        return true
    end

    local name, points = string.match(text, "^%d+%. (.-) %((%d+%-%d+%-%d+)%)$")
    if name then
        addBuild(name, points)
        return true
    end
    return string.find(text, "^Total %d+ specs found") ~= nil
end

end)
