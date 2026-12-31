-- The settings of the panel in the interface options, in this order. Saved for each character.
local Settings = {
    { name = "size", min = 50, max = 150, default = 85, -- of the bar, in percent
        apply = function() MultiBot.applySize() end },
    { name = "stats", min = 5, max = 300, default = 45 }, -- seconds between two questions for the stats
    { name = "invite", min = 1, max = 60, default = 5 },  -- seconds between two bots that log in
    { name = "rate", min = 1, max = 20, default = 5 },    -- messages per second
    { name = "burst", min = 1, max = 50, default = 8 }    -- messages at once
}
MultiBot.Settings = Settings

function Settings:get(name)
    local saved = MultiBotSave.settings and MultiBotSave.settings[name]
    if saved then
        return saved
    end

    for _, setting in ipairs(self) do
        if setting.name == name then
            return setting.default
        end
    end
end

function Settings:set(name, value)
    MultiBotSave.settings = MultiBotSave.settings or {}
    MultiBotSave.settings[name] = value
end

function Settings:reset()
    MultiBotSave.settings = nil
end
