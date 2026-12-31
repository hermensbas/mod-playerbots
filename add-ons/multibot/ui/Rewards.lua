-- REWARDS: the bots choose the same rewards of a quest as the player sees, one row for each bot.
MultiBot.whenReady(function()

local tips, info = MultiBot.text.tips, MultiBot.text.info
local BOTS_PER_PAGE = 12
local MOST_CHOICES = 6

local Rewards = MultiBot.newWindow("Rewards", -754, 238, 28, 384, 512)
MultiBot.Rewards = Rewards
Rewards:Hide()
Rewards:addBook(256, MultiBot.texture("Reward"), -313, 443, 64)

local page = Rewards:addFrame("Content", -48, 97, 28, 310, 330)
page:SetFrameLevel(Rewards:GetFrameLevel() + 6)
Rewards:addHandle(page, -270, 354, 50, tips.move.reward)
page:addText("Title", info.reward, "CENTER", 16, 226, 13)
page:addTextButton("Close", "X", 13, 381, 18, function() Rewards:Hide() end)

local bots = {} -- the bots that did not choose yet
local rows = {}
local pages

local function choose(button)
    local bot = button.parent.bot
    bot:tell("r " .. button.tip)
    for i, each in ipairs(bots) do
        if each == bot then
            table.remove(bots, i)
        end
    end

    pages:refresh(#bots)
    if #bots == 0 then
        Rewards:Hide()
    end
end

local function addRow(i)
    local x = i % 2 == 1 and -156 or 0
    local y = 282 - 54 * math.floor((i - 1) / 2)
    local row = page:addFrame("Row" .. i, x, y, 23, 154, 48)
    row:addText("Name", "", "BOTTOMLEFT", 20, 28, 13)
    for choice = 1, MOST_CHOICES do
        row:addButton(choice, -26 * (MOST_CHOICES - choice), 0, nil, nil, choose)
    end

    local inspect = row:addFrame("Inspect", -137, 26, 16)
    inspect:addButton("Inspect", 0, 0, MultiBot.icon("filter_none"), INSPECT, function()
        InspectUnit(row.bot:getUnit())
    end)
    return row
end

local function showRow(row, bot)
    row.bot = bot
    row:setShown(bot ~= nil)
    if not bot then
        return
    end

    row.texts.Name:SetText(bot.name .. " - " .. bot.class)
    for choice, button in ipairs(row.buttons) do
        local _, icon = GetQuestItemInfo("choice", choice)
        button.tip = GetQuestItemLink("choice", choice)
        button:setIcon(icon)
        button:setShown(button.tip ~= nil)
    end
end

for i = 1, BOTS_PER_PAGE do
    rows[i] = addRow(i)
end

pages = MultiBot.newPages(page, -182, -82, 351, 16, 196, BOTS_PER_PAGE, function(first)
    for i, row in ipairs(rows) do
        showRow(row, bots[first + i - 1])
    end
end)

-- For the quest that the player finishes now.
function Rewards:open()
    bots = {}
    for _, bot in ipairs(MultiBot.Bots:getRoster("actives")) do
        if not bot.isSelf then
            table.insert(bots, bot)
        end
    end

    if #bots > 0 and GetNumQuestChoices() > 0 then
        pages:refresh(#bots)
        self:Show()
    end
end

end)
