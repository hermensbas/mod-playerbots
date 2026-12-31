-- RAID PLANNER: puts known characters in the eight groups of a raid, and makes that raid.
MultiBot.whenReady(function()

local tips, info = MultiBot.text.tips, MultiBot.text.info
local GROUPS, GROUP_SIZE = 8, 5
local CARDS_PER_PAGE = 11
local PLANS = 10
local MOST_TRIES = 60 -- seconds to put everybody in the right group
local SHIRT = 4 -- the place of the shirt, that has no item level

local Planner = MultiBot.newWindow("RaidPlanner", -340, -126, 32, 884, 884)
MultiBot.RaidPlanner = Planner
Planner:Hide()
Planner:setPicture(MultiBot.texture("Raidus"))
Planner:addHandle(Planner, -780, 790, 90, tips.move.raidus)
Planner:addTextButton("Close", "X", -13, 841, 18, function() Planner:Hide() end)

local plan = {}         -- plan[group][place] = name
local planNumber = 1    -- where Save and Load find it
local sorting = "score" -- "score", "level" or "class"
local pool = {}         -- the characters that are not in the plan
local pages

for group = 1, GROUPS do
    plan[group] = {}
end

-- CHARACTERS: what the bots told, saved for the account --

local function getCharacters()
    MultiBotGlobalSave.characters = MultiBotGlobalSave.characters or {}
    return MultiBotGlobalSave.characters
end

local function learn(name, class, level, score, first, second, third)
    getCharacters()[name] = {
        class = class, level = tonumber(level) or 0, score = tonumber(score) or 0,
        talents = { tonumber(first) or 0, tonumber(second) or 0, tonumber(third) or 0 }
    }
end

-- "Human [M] Arms (51/10/0) Warrior (80 lvl), 5000 GS (12/5), (Dalaran), playing with Somebody"
function Planner:read(bot, text)
    text = MultiBot.toPlain(text)
    local first, second, third, level = string.match(text, "%((%d+)/(%d+)/(%d+)%).-%((%d+) lvl%)")
    if not first or not string.find(text, "playing with ", 1, true) then
        return false
    end
    learn(bot.name, bot.class, level, string.match(text, "(%d+) GS"), first, second, third)
    self:refresh()
    return true
end

-- The average item level of the player.
local function getItemLevel()
    local sum = 0
    for slot = 1, 18 do
        local link = GetInventoryItemLink("player", slot)
        if link and slot ~= SHIRT then
            sum = sum + (select(4, GetItemInfo(link)) or 0)
        end
    end
    return math.floor(sum / 17)
end

function Planner:learnSelf()
    local _, class = UnitClass("player")
    local talents = {}
    for i = 1, 3 do
        talents[i] = select(3, GetTalentTabInfo(i))
    end
    learn(UnitName("player"), MultiBot.toClass(class), UnitLevel("player"), getItemLevel(), unpack(talents))
end

-- ROLES --

-- The role of each talent tree.
local ROLES = {
    DeathKnight = { "tank", "tank", "dps" },
    Druid = { "dps", "tank", "healer" },
    Paladin = { "healer", "tank", "dps" },
    Priest = { "healer", "healer", "dps" },
    Shaman = { "dps", "dps", "healer" },
    Warrior = { "dps", "dps", "tank" }
}

local function getRole(character)
    local talents, best = character.talents, 1
    for i = 2, 3 do
        if talents[i] > talents[best] then
            best = i
        end
    end
    local roles = ROLES[character.class]
    return roles and roles[best] or "dps"
end

-- SORTING --

local ROLE_ORDER = { tank = 1, healer = 2, dps = 3 }
local comparisons = {
    score = function(a, b) return b.score - a.score end,
    level = function(a, b) return b.level - a.level end,
    class = function(a, b) return a.class == b.class and 0 or a.class < b.class and -1 or 1 end,
    role = function(a, b) return ROLE_ORDER[getRole(a)] - ROLE_ORDER[getRole(b)] end
}

-- Sorts names: first by one thing, then by score, then by name.
local function sortNames(names, by)
    local characters = getCharacters()
    table.sort(names, function(a, b)
        local difference = comparisons[by](characters[a], characters[b])
        if difference == 0 then
            difference = comparisons.score(characters[a], characters[b])
        end
        if difference == 0 then
            return a < b
        end
        return difference < 0
    end)
end

-- PLAN --

-- The group of everybody in the plan: { Aria = 1, Bram = 3 }
local function getPlannedGroups()
    local groups = {}
    for group = 1, GROUPS do
        for place = 1, GROUP_SIZE do
            if plan[group][place] then
                groups[plan[group][place]] = group
            end
        end
    end
    return groups
end

local function copyPlan(from)
    local copy = {}
    for group = 1, GROUPS do
        copy[group] = {}
        for place = 1, GROUP_SIZE do
            local name = from and from[group] and from[group][place]
            copy[group][place] = getCharacters()[name or ""] and name or nil
        end
    end
    return copy
end

local function save()
    MultiBotSave.raids = MultiBotSave.raids or {}
    MultiBotSave.raids[planNumber] = copyPlan(plan)
    MultiBot.print(info.raid.saved)
end

local function load()
    local saved = MultiBotSave.raids and MultiBotSave.raids[planNumber]
    if not saved then
        MultiBot.print(info.nothing)
    end
    plan = copyPlan(saved)
    Planner:refresh()
end

-- Deals the bots of the group out over the raid, or all known characters when there is no bot in the group.
local function deal(by)
    local names = {}
    Planner:learnSelf()
    for _, bot in ipairs(MultiBot.Bots:getRoster("actives")) do
        if getCharacters()[bot.name] and not bot.isSelf then
            table.insert(names, bot.name)
        end
    end
    if #names == 0 then
        names = MultiBot.sortedKeys(getCharacters())
    else
        table.insert(names, UnitName("player"))
    end

    sortNames(names, by)
    plan = copyPlan(nil)
    local amount = math.min(#names, GROUPS * GROUP_SIZE)
    local groups = math.ceil(amount / GROUP_SIZE)
    for i = 1, amount do
        plan[(i - 1) % groups + 1][math.floor((i - 1) / groups) + 1] = names[i]
    end
    Planner:refresh()
end

-- MAKE THE RAID --

-- Puts one member in the right group. Returns true when nobody is in a wrong one.
local function moveOne()
    local planned = getPlannedGroups()
    local members, sizes = {}, {}
    for i = 1, GetNumRaidMembers() do
        local name, _, group = GetRaidRosterInfo(i)
        members[i] = { index = i, name = name, group = group }
        sizes[group] = (sizes[group] or 0) + 1
    end

    for _, member in ipairs(members) do
        local group = planned[member.name]
        if group and group ~= member.group then
            if (sizes[group] or 0) < GROUP_SIZE then
                SetRaidSubgroup(member.index, group)
                return false
            end
            for _, other in ipairs(members) do
                if other.group == group and planned[other.name] ~= group then
                    SwapRaidSubgroup(member.index, other.index)
                    return false
                end
            end
        end
    end
    return true
end

local tries = 0
local mover = MultiBot.newLoop(function() return 1 end, function()
    tries = tries + 1
    local isComplete = true
    for name in pairs(getPlannedGroups()) do
        if name ~= UnitName("player") and not MultiBot.Bots:getMembers()[name] then
            isComplete = false
        end
    end

    if (moveOne() and isComplete) or tries > MOST_TRIES then
        MultiBot.print(info.raid.ready)
        return false
    end
end)

-- Real players stay in the raid, also when they are not in the plan.
local function apply()
    local planned = getPlannedGroups()
    if not planned[UnitName("player")] then
        return MultiBot.print(info.raid.self)
    end

    for _, bot in ipairs(MultiBot.Bots:getRoster("actives")) do
        if not planned[bot.name] then
            MultiBot.command(".playerbot bot remove " .. bot.name)
        end
    end

    local missing = {}
    for name in pairs(planned) do
        if name ~= UnitName("player") then
            table.insert(missing, { name = name })
        end
    end
    MultiBot.Bots:logIn(missing, #missing, function()
        tries = 0
        mover:start()
    end)
end

-- CARDS: a card shows one character, or an empty place. The player drags a card on another one to swap them. --

local cards = {}

local function getName(card)
    if card.group then
        return plan[card.group][card.place]
    end
    return card.name
end

local function setName(card, name)
    if card.group then
        plan[card.group][card.place] = name
    end
end

local function drop(card)
    card:StopMovingOrSizing()
    card:setPlace(card.x, card.y)
    for _, other in ipairs(cards) do
        if other ~= card and other:IsVisible() and MouseIsOver(other) then
            local name = getName(card)
            setName(card, getName(other))
            setName(other, name)
        end
    end
    Planner:refresh()
end

-- Right-Click: logs the bot in or out.
local function onRight(card)
    local bot = MultiBot.Bots:get(card.name or "")
    if card.name and card.name ~= UnitName("player") then
        local command = bot and bot:isInGroup() and "remove" or "add"
        MultiBot.command(".playerbot bot " .. command .. " " .. card.name)
    end
end

local function showCard(card, name)
    local character = name and getCharacters()[name]
    card.name = name
    card.icon:setShown(character ~= nil)
    card.texts.First:SetText(character and name or "")
    card.texts.Second:SetText(character and character.level .. " - " .. character.score or "")
    if character then
        card.icon:setIcon(MultiBot.icon("class_" .. string.lower(character.class)))
        card.icon.tip = table.concat({
            "|cffffffff" .. name .. "|r",
            character.class .. " " .. character.level,
            table.concat(character.talents, "/") .. " (" .. getRole(character) .. ")",
            info.raid.score .. ": " .. character.score
        }, "\n")
    end
end

-- A card of the pool has no group and place.
local function addCard(frame, y, group, place)
    local card = frame:addFrame("Card" .. y, 0, y, 28, 160, 36)
    card.group, card.place = group, place
    card:setPicture(MultiBot.texture("Grey"))
    card:addText("First", "", "BOTTOMLEFT", 36, 18, 12)
    card:addText("Second", "", "BOTTOMLEFT", 36, 6, 12)
    card.icon = card:addButton("Icon", -128, 3, nil, nil, nil, function() onRight(card) end)
    card:SetMovable(true)
    card:EnableMouse(true)
    for _, part in ipairs({ card, card.icon }) do
        part:RegisterForDrag("LeftButton")
        part:SetScript("OnDragStart", function()
            if card.name then
                card:StartMoving()
            end
        end)
        part:SetScript("OnDragStop", function() drop(card) end)
    end
    table.insert(cards, card)
    return card
end

local poolFrame = Planner:addFrame("Pool", -20, 360, 28, 160, 490)
local poolCards, groupFrames = {}, {}
for i = 1, CARDS_PER_PAGE do
    poolCards[i] = addCard(poolFrame, 426 - 40 * (i - 1))
end

for group = 1, GROUPS do
    local column, line = (group - 1) % 4, math.floor((group - 1) / 4)
    local frame = Planner:addFrame("Group" .. group, -680 + 165 * column, 604 - 240 * line, 28, 160, 240)
    frame:addText("Title", "", "BOTTOM", 0, 223, 12)
    frame.cards = {}
    for place = 1, GROUP_SIZE do
        frame.cards[place] = addCard(frame, 182 - 40 * (place - 1), group, place)
    end
    groupFrames[group] = frame
end

pages = MultiBot.newPages(Planner, -160, -20, 360, 342, -72, CARDS_PER_PAGE, function(first)
    for i, card in ipairs(poolCards) do
        showCard(card, pool[first + i - 1])
    end
end)

local function showGroup(group)
    local frame, sum, count = groupFrames[group], 0, 0
    for place, card in ipairs(frame.cards) do
        local name = plan[group][place]
        showCard(card, name)
        if name then
            sum = sum + getCharacters()[name].score
            count = count + 1
        end
    end
    local average = count > 0 and math.floor(sum / count) or 0
    frame.texts.Title:SetText(info.raid.group .. " " .. group .. ": " .. average)
end

function Planner:refresh()
    if not self:IsShown() then
        return
    end

    local planned = getPlannedGroups()
    pool = {}
    for name in pairs(getCharacters()) do
        if not planned[name] then
            table.insert(pool, name)
        end
    end
    sortNames(pool, sorting)
    pages:refresh(#pool)
    for group = 1, GROUPS do
        showGroup(group)
    end
end

-- The bots tell who they are when the window opens.
Planner:SetScript("OnShow", function()
    Planner:refresh()
    for _, bot in ipairs(MultiBot.Bots:getRoster("actives")) do
        bot:tell("who")
    end
end)

-- BUTTONS --

local function addTip(button, tip)
    button:SetScript("OnLeave", function() GameTooltip:Hide() end)
    button:SetScript("OnEnter", function()
        GameTooltip:SetOwner(button, "ANCHOR_TOP")
        GameTooltip:SetText(tip)
        GameTooltip:Show()
    end)
end

local number -- the button with the number of the plan

-- Left-Click: the next number. Right-Click: the one before.
local function changeNumber(step)
    planNumber = (planNumber - 1 + step) % PLANS + 1
    number:SetText(info.raid.plan .. " " .. planNumber)
end

Planner:addTextButton("Load", info.raid.load, -762, 360, 80, load)
number = Planner:addTextButton("Number", info.raid.plan .. " 1", -680, 360, 80, function() changeNumber(1) end, function()
    changeNumber(-1)
end)
Planner:addTextButton("Save", info.raid.save, -598, 360, 80, save)
Planner:addTextButton("Apply", info.talent.Apply, -516, 360, 80, apply)
addTip(Planner:addTextButton("Auto", info.raid.auto, -434, 360, 80, function() deal("score") end, function()
    deal("role")
end), tips.raidus.autobalance)

for i, by in ipairs({ "score", "level", "class" }) do
    local button = Planner:addTextButton(by, info.raid[by], -352 + 62 * (i - 1), 360, 60, function()
        sorting = by
        Planner:refresh()
    end)
    addTip(button, tips.raidus[by])
end

end)
