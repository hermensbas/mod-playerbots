-- PETS: gives a hunter another pet ("tame").
MultiBot.whenReady(function()

local info = MultiBot.text.info
local Pets = {}
MultiBot.Pets = Pets

-- The names in the languages of the client: name_en, name_de ...
local LANGUAGES = {
    deDE = "de", esES = "es", esMX = "esmx", frFR = "fr", koKR = "ko", ruRU = "ru", zhCN = "zhcn", zhTW = "zhtw"
}
local NAME = "name_" .. (LANGUAGES[GetLocale()] or "en")

local function getFamily(id)
    local names = MultiBot.data.petFamilyNames[GetLocale()]
    return names and names[id] or MultiBot.data.petFamilies[id] or "?"
end

local function sortByText(lines)
    table.sort(lines, function(a, b) return a.text < b.text end)
    return lines
end

-- CREATURES: a list that shows what fits the text above it. Left-Click: this pet. Right-Click: how does it look? --

local creatures, preview

local function showPreview(id)
    if not preview then
        preview = MultiBot.newDialog("", 200, 280)
        preview:SetPoint("CENTER", UIParent, "CENTER", 290, 0)
        preview.model = CreateFrame("PlayerModel", nil, preview)
        preview.model:SetPoint("TOPLEFT", 10, -30)
        preview.model:SetPoint("BOTTOMRIGHT", -10, 10)
    end
    preview:Show()
    preview.model:SetCreature(id)
end

local function onClickCreature(id, mouse)
    if mouse == "RightButton" then
        return showPreview(id)
    end
    creatures.bot:tell("tame id " .. id)
    creatures:Hide()
end

local function filterCreatures()
    local wanted = string.lower(creatures.input:GetText())
    local lines = {}
    for id, creature in pairs(MultiBot.data.creatures) do
        local name = creature[NAME] or creature.name_en
        if string.find(string.lower(name), wanted, 1, true) then
            table.insert(lines, {
                text = name .. " |cff888888" .. getFamily(creature.family) .. "|r",
                onClick = function(mouse) onClickCreature(id, mouse) end
            })
        end
    end
    creatures:setLines(sortByText(lines))
end

function Pets:chooseCreature(bot)
    if not creatures then
        creatures = MultiBot.newList("MultiBotCreatures", info.hunterpetcreaturelist, 360, 400, 60)
        creatures.input = MultiBot.addInput(creatures, 240, -32)
        creatures.input:SetScript("OnTextChanged", filterCreatures)
    end
    creatures.bot = bot
    creatures.input:SetText("")
    filterCreatures()
    creatures:Show()
end

-- FAMILIES: a random pet of a family --

local families

function Pets:chooseFamily(bot)
    families = families or MultiBot.newList("MultiBotFamilies", info.hunterpetrandomfamily, 260, 400)

    local lines = {}
    for id, englishName in pairs(MultiBot.data.petFamilies) do
        table.insert(lines, {
            text = getFamily(id),
            onClick = function()
                bot:tell("tame family " .. englishName)
                families:Hide()
            end
        })
    end
    families:setLines(sortByText(lines))
    families:Show()
end

-- TEXTS --

function Pets:enterId(bot)
    MultiBot.askText(info.hunterpetid, function(id) bot:tell("tame id " .. id) end)
end

function Pets:rename(bot)
    MultiBot.askText(info.hunterpetnewname, function(name) bot:tell("tame rename " .. name) end)
end

end)
