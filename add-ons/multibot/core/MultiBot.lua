-- The add-on is this one table. Every file adds its own part to it.
MultiBot = {
    data = {},      -- the tables in the folder data
    languages = {}, -- the texts in the folder locales
    text = {}       -- the texts in the language of the client, see locales/Locale.lua
}

-- Saved by the client: the first one for each character, the second one for the account.
MultiBotSave = {}
MultiBotGlobalSave = {}

-- Everything that the player sees is in this frame.
MultiBot.root = CreateFrame("Frame", nil, UIParent)
MultiBot.root:SetPoint("BOTTOMRIGHT")
MultiBot.root:SetSize(1, 1)

-- WINDOWS --

-- The client reads the saved settings only after it has run all files, and the windows need them, such as the language.
-- So each file in the folder ui is one function, which waits here.
local waiting = {}

function MultiBot.whenReady(build)
    table.insert(waiting, build)
end

-- A mistake in one file does not stop the others.
function MultiBot.buildWindows()
    for _, build in ipairs(waiting) do
        xpcall(build, geterrorhandler())
    end
    waiting = {}
end

-- A message for the player only.
function MultiBot.print(text)
    DEFAULT_CHAT_FRAME:AddMessage("|cffff7f00[MultiBot]|r " .. text)
end

-- Why a click did nothing: in red in the middle of the screen, where the game does it too.
function MultiBot.complain(text)
    UIErrorsFrame:AddMessage(text, 1, 0.1, 0.1, 1)
end

-- PICTURES --

function MultiBot.icon(name)
    return "Interface\\AddOns\\MultiBot\\icons\\" .. name .. ".blp"
end

function MultiBot.texture(name)
    return "Interface\\AddOns\\MultiBot\\textures\\" .. name .. ".blp"
end

-- TEXTS --

-- Without the color codes and link marks of the client.
function MultiBot.toPlain(text)
    text = string.gsub(text, "|c%x%x%x%x%x%x%x%x", "")
    text = string.gsub(text, "|[hr]", "")
    return text
end

-- Puts a value in a text: fill("Inventory of NAME", "NAME", "Aria").
function MultiBot.fill(text, word, value)
    local from, to = string.find(text, word, 1, true)
    if not from then
        return text
    end
    return string.sub(text, 1, from - 1) .. value .. string.sub(text, to + 1)
end

-- TABLES --

function MultiBot.sortedKeys(values)
    local keys = {}
    for key in pairs(values) do
        table.insert(keys, key)
    end
    table.sort(keys)
    return keys
end

-- CLASSES --

MultiBot.classes = {
    "DeathKnight", "Druid", "Hunter", "Mage", "Paladin", "Priest", "Rogue", "Shaman", "Warlock", "Warrior"
}

local classByName = { ["death knight"] = "DeathKnight" }
for _, class in ipairs(MultiBot.classes) do
    local token = string.upper(class)
    classByName[string.lower(class)] = class
    classByName[string.lower(LOCALIZED_CLASS_NAMES_MALE[token])] = class
    classByName[string.lower(LOCALIZED_CLASS_NAMES_FEMALE[token])] = class
end

-- From any name of a class to the one that the add-on uses: "DEATHKNIGHT" and "Todesritter" to "DeathKnight".
function MultiBot.toClass(name)
    return classByName[string.lower(name or "")] or "Unknown"
end
