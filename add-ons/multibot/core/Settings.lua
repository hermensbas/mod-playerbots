-- The settings of the panel in the interface options, in this order. Saved for each character.
local Settings = {
    { name = "size", min = 50, max = 150, default = 90, -- of the bar, in percent
        apply = function() MultiBot.applySize() end },
    { name = "stats", min = 5, max = 300, default = 45 }, -- seconds between two questions for the stats
    { name = "invite", min = 1, max = 60, default = 5 },  -- seconds between two bots that log in
    { name = "rate", min = 1, max = 20, default = 5 },    -- messages per second
    { name = "burst", min = 1, max = 50, default = 8 }    -- messages at once
}
MultiBot.Settings = Settings

function Settings:getDefault(name)
    for _, setting in ipairs(self) do
        if setting.name == name then
            return setting.default
        end
    end
end

function Settings:get(name)
    return MultiBotSave.settings and MultiBotSave.settings[name] or self:getDefault(name)
end

-- Only what differs from the default is saved, so a new default in a later version reaches the player.
function Settings:set(name, value)
    MultiBotSave.settings = MultiBotSave.settings or {}
    MultiBotSave.settings[name] = value ~= self:getDefault(name) and value or nil
end

-- Once for each character: version 3.1 saved all defaults when the player only opened the panel, so its size of 85 is no
-- choice. With the new size the buttons of a bot need more room at the right edge of the screen.
function Settings:repair()
    local size = self:get("size")
    if not MultiBotSave.isSizeRepaired and (size == 85 or size == self:getDefault("size")) then
        self:set("size", nil)
        local place = MultiBotSave.windows and MultiBotSave.windows.Bar
        if place then
            place.x = math.min(place.x, -330)
        end
    end
    MultiBotSave.isSizeRepaired = true
end

function Settings:reset()
    MultiBotSave.settings = nil
end
