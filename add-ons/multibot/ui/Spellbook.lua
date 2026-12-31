-- SPELLBOOK: the spells of a bot. Without the check mark the bot does not use the spell.
MultiBot.whenReady(function()

local tips, info = MultiBot.text.tips, MultiBot.text.info
local SPELLS_PER_PAGE = 16
local MOST_MACROS = 18 -- that a character can have

local Spellbook = MultiBot.newBotWindow("Spellbook", -802, 302, 28, 336, 448)
MultiBot.Spellbook = Spellbook
Spellbook:addBook(224, "Interface\\Spellbook\\Spellbook-Icon", -276, 392, 50)

local page = Spellbook:addFrame("Content", -47, 81, 28, 258, 292)
page:SetFrameLevel(Spellbook:GetFrameLevel() + 6)
Spellbook:addHandle(page, -226, 310, 50, tips.move.spellbook)
page:addTextButton("Close", "X", 16, 336, 18, function() Spellbook:close() end)

local title = page:addText("Title", "", "CENTER", 14, 200, 13)
local spells = {}   -- { { id, name, rank, icon, link }, ... }
local lastSpell = 0 -- when the bot told the last one
local rows = {}

function Spellbook:open(bot)
    self:setBot(bot)
    bot:tell("ss ?")
    bot:tell("spells")
end

-- CLICKS --

-- Left-Click: the bot casts the spell.
local function cast(button)
    Spellbook.bot:tell("cast " .. button.spell.id)
end

local function getMacroIcon(icon)
    for i = 1, GetNumMacroIcons() do
        if GetMacroIconInfo(i) == icon then
            return i
        end
    end
    return 1
end

-- Right-Click: a macro for the action bar, that lets the bot cast the spell.
local function makeMacro(button)
    local _, amount = GetNumMacros()
    if amount >= MOST_MACROS then
        return MultiBot.print(info.macro)
    end

    local name = Spellbook.bot.name
    local body = "/w " .. name .. " cast " .. button.spell.id
    PickupMacro(CreateMacro(string.sub(name, 1, 14) .. amount, getMacroIcon(button.spell.icon), body, true))
end

-- The bot gets the complete list of the spells that it must not use.
local function tellIgnoredSpells()
    local ids = MultiBot.sortedKeys(Spellbook.bot.ignoredSpells)
    Spellbook.bot:tell("ss " .. (#ids > 0 and table.concat(ids, ",") or "reset"))
end

-- ROWS --

local function addRow(i)
    local x = i % 2 == 1 and -230 or -101
    local y = 264 - 36 * math.floor((i - 1) / 2)
    local row = { button = page:addButton(i, x, y, nil, nil, cast, makeMacro) }

    row.name = page:addText("Name" .. i, "", "BOTTOMLEFT", 258 + x + 4, y + 14, 12)
    row.rank = page:addText("Rank" .. i, "", "BOTTOMLEFT", 258 + x + 20, y, 11)
    row.name:SetTextColor(1, 0.8, 0)
    row.rank:SetTextColor(0.25, 0.13, 0)

    row.check = CreateFrame("CheckButton", nil, page, "UICheckButtonTemplate")
    row.check:SetSize(18, 18)
    row.check:SetPoint("BOTTOMRIGHT", x + 18, y - 3)
    row.check:SetScript("OnClick", function(check)
        Spellbook.bot.ignoredSpells[row.button.spell.id] = not check:GetChecked() or nil
        tellIgnoredSpells()
    end)
    return row
end

local function showRow(row, spell)
    for _, part in pairs(row) do
        if spell then
            part:Show()
        else
            part:Hide()
        end
    end

    if spell then
        row.button.spell = spell
        row.button.tip = spell.link
        row.button:setIcon(spell.icon)
        row.name:SetText(string.sub(spell.name, 1, 16))
        row.rank:SetText(spell.rank)
        row.check:SetChecked(not Spellbook.bot.ignoredSpells[spell.id])
    end
end

for i = 1, SPELLS_PER_PAGE do
    rows[i] = addRow(i)
end

local pages = MultiBot.newPages(page, -159, -59, 309, 14, 173, SPELLS_PER_PAGE, function(first)
    for i = 1, SPELLS_PER_PAGE do
        showRow(rows[i], spells[first + i - 1])
    end
end)

local refresh = MultiBot.once(0.2, function()
    if Spellbook.bot then
        pages:refresh(#spells)
    end
end)

-- WHAT THE BOT TELLS --

-- "Ignored spell list: |cff...|Hspell:123|h[Name]|h|r, ..." or "Ignored spell list is empty"
local function readIgnoredSpells(bot, text)
    bot.ignoredSpells = {}
    for id in string.gmatch(text, "|Hspell:(%d+)") do
        bot.ignoredSpells[tonumber(id)] = true
    end
end

local function readSpell(id)
    local name, rank, icon = GetSpellInfo(id)
    lastSpell = GetTime()
    if name then
        table.insert(spells, { id = id, name = name, rank = rank or "", icon = icon, link = GetSpellLink(id) })
    end
end

-- The list starts with "=== Spells ===", and then a line for each spell.
function Spellbook:read(bot, text)
    if string.find(text, "^Ignored spell list") then
        readIgnoredSpells(bot, text)
        refresh()
        return true
    elseif not self:isFor(bot) then
        return false
    end

    local id = string.match(text, "^|c%x+|Hspell:(%d+)")
    if string.find(text, "=== Spells ===", 1, true) then
        spells = {}
        lastSpell = GetTime()
        title:SetText(MultiBot.fill(info.spellbook, "NAME", bot.name))
        self:Show()
    elseif id and GetTime() - lastSpell < 3 then
        readSpell(tonumber(id))
    else
        return false
    end
    refresh()
    return true
end

end)
