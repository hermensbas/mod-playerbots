-- GRAVEYARDS: buttons on the world map that take a game master to a graveyard.
local MARGIN = 12

local Graveyards = {}
MultiBot.Graveyards = Graveyards

local buttons = {} -- used again for the next map

local function getButton(i)
    if not buttons[i] then
        buttons[i] = MultiBot.newButton(WorldMapButton, 0, 0, 24, "achievement_bg_xkills_avgraveyard")
        buttons[i].onLeft = function(button) MultiBot.command(".go graveyard " .. button.graveyard) end
    end
    return buttons[i]
end

-- Shows the graveyards of the map that is open now.
function Graveyards:refresh()
    for _, button in ipairs(buttons) do
        button:Hide()
    end
    if not MultiBot.isSwitchedOn("NecroNet") then
        return
    end

    local count = 0
    for id, graveyard in pairs(MultiBot.data.graveyards) do
        if graveyard.continent == GetCurrentMapContinent() and graveyard.area == GetCurrentMapAreaID() then
            count = count + 1
            local button = getButton(count)
            button.graveyard = id
            button.tip = tostring(id)
            button:setPlace(
                WorldMapButton:GetWidth() * (graveyard.x / 100 - 1) + MARGIN,
                WorldMapButton:GetHeight() * (1 - graveyard.y / 100) - MARGIN)
            button:Show()
        end
    end
end
