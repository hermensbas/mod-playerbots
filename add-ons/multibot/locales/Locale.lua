-- The texts of the add-on. Each language has one file with only texts: copy enUS.lua, translate it, and add the file to
-- MultiBot.toc. What a language does not have stays English.

local function copy(from, to)
    for key, value in pairs(from) do
        if type(value) == "table" then
            to[key] = to[key] or {}
            copy(value, to[key])
        else
            to[key] = value
        end
    end
end

MultiBot.languageNames = {} -- { deDE = "Deutsch", ... }

-- The language that the player chose in the options, or the one of the client.
function MultiBot.loadTexts()
    for language, texts in pairs(MultiBot.languages) do
        MultiBot.languageNames[language] = texts.name
    end

    copy(MultiBot.languages.enUS, MultiBot.text)
    copy(MultiBot.languages[MultiBotGlobalSave.language or GetLocale()] or {}, MultiBot.text)
    MultiBot.languages = nil -- the client can forget the others
end
