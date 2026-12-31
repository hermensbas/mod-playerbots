-- RAID ICONS: each icon has a text for the group. Left-Click puts the icon on the target of the player and sends the
-- text, and Right-Click lets the player write another one.
MultiBot.whenReady(function()

local tips = MultiBot.text.tips.icons

-- From below to above: the name, the number of the client, and the text at first. A ";" is between two messages.
-- As most groups do it: the skull dies first and the tank takes the cross. The next four are for crowd control, and the
-- last two for a bot with that icon.
local ICONS = {
    { "skull", 8, "rti skull; attack rti" },
    { "cross", 7, "@tank rti cross; @tank attack rti" },
    { "moon", 5, "rti cc moon" },
    { "square", 6, "@hunter rti cc square" },
    { "diamond", 3, "@warlock rti cc diamond" },
    { "triangle", 4, "@druid rti cc triangle" },
    { "circle", 2, "@circle move from group" },
    { "star", 1, "@star flee" }
}

local function getText(name, first)
    return MultiBotGlobalSave.icons and MultiBotGlobalSave.icons[name] or first
end

local function use(index, text)
    if MultiBot.Bots:getGroupSize() == 1 then
        return MultiBot.complain(MultiBot.text.info.group)
    end

    if UnitExists("target") and GetRaidTargetIndex("target") ~= index then
        SetRaidTarget("target", index)
    end
    for message in string.gmatch(text, "[^;]+") do
        message = strtrim(message)
        if message ~= "" then
            MultiBot.toGroup(message)
        end
    end
end

function MultiBot.addIconMenu(menu)
    for i, icon in ipairs(ICONS) do
        local name, index, first = icon[1], icon[2], icon[3]
        local title = _G["RAID_TARGET_" .. index]

        local function getTip()
            local text = "|cffffffff" .. getText(name, first) .. "|r"
            return title .. "\n" .. tips.use .. "\n" .. text .. "\n" .. tips.change
        end

        -- An empty text brings back the first one.
        local function change(button)
            MultiBot.askText(MultiBot.fill(tips.question, "ICON", title), function(text)
                MultiBotGlobalSave.icons = MultiBotGlobalSave.icons or {}
                MultiBotGlobalSave.icons[name] = text ~= "" and text ~= first and text or nil
                button.tip = getTip()
            end, getText(name, first))
        end

        menu:addButton(name, 0, 30 * (i - 1), "Interface\\TargetingFrame\\UI-RaidTargetingIcon_" .. index, getTip(),
            function() use(index, getText(name, first)) end, change)
    end
end

end)
