-- PVP: honor and arena teams, as the bots told them.
MultiBot.whenReady(function()

local texts = MultiBot.text.tips.every
local MODES = { "2v2", "3v3", "5v5" }

local Pvp = {}
MultiBot.Pvp = Pvp

local list = MultiBot.newList("MultiBotPvp", texts.pvptitle, 380, 440)
local bots = {} -- { [name] = { arena = "10", honor = "20", teams = { ["2v2"] = "Name (1500)" } } }

local refresh = MultiBot.once(0.2, function()
    local lines = {}
    for _, name in ipairs(MultiBot.sortedKeys(bots)) do
        local bot = bots[name]
        table.insert(lines, { text = "|cffffffff" .. name .. "|r" })
        table.insert(lines, { text = "    " .. HONOR .. ": " .. bot.honor })
        table.insert(lines, { text = "    " .. texts.pvparenapoints .. ": " .. bot.arena })
        for _, mode in ipairs(MODES) do
            table.insert(lines, { text = "    " .. mode .. ": " .. (bot.teams[mode] or "-") })
        end
    end
    list:setLines(lines)
    list:Show()
end)

-- The answers to "pvp stats", in the language of the server:
-- "[PVP] Arena points: 10 | Honor Points: 20", and then "[PVP] 2v2: <Team> (rating 1500)" for each team.
function Pvp:read(bot, text)
    if not string.find(text, "[PVP]", 1, true) then
        return false
    end

    local arena, honor = string.match(text, "(%d+)[^|]*|[^%d]*(%d+)")
    local mode, team, rating = string.match(text, "(%dv%d)[^<]*<(.-)>[^%d]*(%d+)")
    if arena then
        bots[bot.name] = { arena = arena, honor = honor, teams = {} }
    elseif mode and bots[bot.name] then
        bots[bot.name].teams[mode] = team .. " (" .. rating .. ")"
    end
    refresh()
    return true
end

end)
