-- QUESTS: the quests of the player and of the bots.
MultiBot.whenReady(function()

local tips = MultiBot.text.tips.quests

local function showQuestTip(link)
    return function() GameTooltip:SetHyperlink(string.match(link, "quest:%-?%d+:%-?%d+")) end
end

-- QUESTS OF THE PLAYER: Left-Click shares a quest, Right-Click drops it together with the bots --

local OwnQuests = {}
MultiBot.OwnQuests = OwnQuests
local ownList = MultiBot.newList("MultiBotOwnQuests", QUEST_LOG, 370, 460)

-- The place of a quest in the log changes, so look for the link again.
local function findQuest(link)
    for i = 1, GetNumQuestLogEntries() do
        if GetQuestLink(i) == link then
            return i
        end
    end
end

local function onClickQuest(link, mouse)
    local i = findQuest(link)
    if not i then
        return
    end

    SelectQuestLogEntry(i)
    if mouse ~= "RightButton" then
        return QuestLogPushQuest()
    end

    if MultiBot.Bots:getGroupSize() > 1 then
        MultiBot.toGroup("drop " .. link)
    end
    SetAbandonQuest()
    AbandonQuest()
end

local function showOwnQuestTip(link)
    local i = findQuest(link)
    if not i then
        return
    end

    showQuestTip(link)()
    for objective = 1, GetNumQuestLeaderBoards(i) do
        GameTooltip:AddLine("- " .. (GetQuestLogLeaderBoard(objective, i) or ""), 1, 1, 1)
    end
    for name, unit in pairs(MultiBot.Bots:getMembers()) do
        if IsUnitOnQuest(i, unit) then
            GameTooltip:AddLine(name, 0.8, 0.8, 0.8)
        end
    end
end

OwnQuests.refresh = MultiBot.once(0.2, function()
    if not ownList:IsShown() then
        return
    end

    local lines = {}
    for i = 1, GetNumQuestLogEntries() do
        local link = GetQuestLink(i)
        if link then
            table.insert(lines, {
                text = link,
                onClick = function(mouse) onClickQuest(link, mouse) end,
                showTip = function() showOwnQuestTip(link) end
            })
        end
    end
    ownList:setLines(lines)
end)

local function openOwnQuests()
    ownList:Show()
    OwnQuests.refresh()
end

-- QUESTS OF THE BOTS --

local Quests = {}
MultiBot.Quests = Quests
local botList = MultiBot.newList("MultiBotBotQuests", "", 380, 440)

local TITLES = { incompleted = tips.incomplist, completed = tips.complist, all = tips.alllist }
local HEADERS = { ["--- Incompleted quests ---"] = "incompleted", ["--- Completed quests ---"] = "completed" }

local quests = {}  -- { [link] = { kind = "completed", bots = { "Aria", "Bram" } } }
local reading = {} -- { [bot name] = the kind of quests that it tells now }
local lastAsk = 0

-- A bot does not say the same text twice within two seconds. So after a second click the answers of the first one stay.
local function isNewAsk()
    local isNew = GetTime() - lastAsk > 2.5
    lastAsk = GetTime()
    return isNew
end

local refresh = MultiBot.once(0.2, function()
    local lines = {}
    for _, kind in ipairs({ "completed", "incompleted" }) do
        table.insert(lines, { text = kind == "completed" and tips.compheader or tips.incompheader })
        for _, key in ipairs(MultiBot.sortedKeys(quests)) do
            local quest = quests[key]
            if quest.kind == kind then
                table.insert(lines, { text = quest.link, showTip = showQuestTip(quest.link) })
                table.insert(lines, { text = "    |cffffffff" .. table.concat(quest.bots, ", ") .. "|r" })
            end
        end
    end
    botList:setLines(lines)
end)

-- which: "completed", "incompleted" or "all"
local function ask(which)
    if isNewAsk() then
        quests, reading = {}, {}
    end
    botList.title:SetText(TITLES[which])
    refresh()
    botList:Show()
    MultiBot.toTargetOrGroup("quests " .. which)
end

-- "--- Completed quests ---", then a link for each quest, and at the end "--- Summary ---" with "Total: 5 / 25 (...)".
function Quests:read(bot, text)
    local kind = reading[bot.name]
    if HEADERS[text] then
        reading[bot.name] = HEADERS[text]
        return true
    elseif text == "--- Summary ---" then
        reading[bot.name] = nil
        return true
    elseif string.find(text, "^Total: %d+ / 25 ") then
        return true
    elseif not kind or not string.find(text, "|Hquest:") then
        return false
    end

    local key = kind .. text
    quests[key] = quests[key] or { kind = kind, link = text, bots = {} }
    table.insert(quests[key].bots, bot.name)
    refresh()
    return true
end

-- GAME OBJECTS: what the bots see around them. A click lets the bot use it. --

local Objects = {}
MultiBot.Objects = Objects
local objectList = MultiBot.newList("MultiBotObjects", tips.gobsfound, 340, 340)
local objects = {} -- { [bot name] = { link, ... } }

local refreshObjects = MultiBot.once(0.2, function()
    local lines = {}
    for _, name in ipairs(MultiBot.sortedKeys(objects)) do
        table.insert(lines, { text = "|cffffffff" .. name .. "|r" })
        for _, link in ipairs(objects[name]) do
            table.insert(lines, { text = "    " .. link, onClick = function() MultiBot.whisper(name, "u " .. link) end })
        end
    end
    objectList:setLines(lines)
end)

local function askObjects()
    if isNewAsk() then
        objects = {}
    end
    refreshObjects()
    objectList:Show()
    MultiBot.toTargetOrGroup("los gos")
end

-- "--- Game objects ---", and then "|cffffff00|Hfound:<guid>:<entry>:|h[Name]|h|r" for each object.
function Objects:read(bot, text)
    if text == "--- Game objects ---" then
        objects[bot.name] = {}
    elseif objects[bot.name] and string.find(text, "^|c%x+|Hfound:[^|]*|h%[.-%]|h|r$") then
        table.insert(objects[bot.name], text)
    else
        return false
    end
    refreshObjects()
    return true
end

-- MENU --

local function talk()
    if UnitExists("target") and not UnitIsPlayer("target") then
        MultiBot.toGroup("talk")
    else
        MultiBot.print(tips.talkerror)
    end
end

function MultiBot.addQuestMenu(menu)
    for i, item in ipairs({
        { "Own", "inv_misc_book_07", tips.master, openOwnQuests },
        { "Talk", "ability_hunter_pet_devilsaur", tips.talk, talk },
        { "Accept", "inv_misc_note_02", tips.accept, function() MultiBot.toGroup("accept *") end },
        { "Completed", "INV_Misc_Bag_20", tips.completed, function() ask("completed") end },
        { "Incompleted", "INV_Misc_Bag_22", tips.incompleted, function() ask("incompleted") end },
        { "All", "INV_Misc_Book_09", tips.allcompleted, function() ask("all") end },
        { "Objects", "inv_misc_spyglass_01", tips.gobsearch, askObjects }
    }) do
        menu:addButton(item[1], 0, 30 * (i - 1), item[2], item[3], item[4])
    end
end

end)
