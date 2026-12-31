-- RTSC: sends bots to places. The player points at a place with a spell that the server teaches ("rtsc").
MultiBot.whenReady(function()

local tips = MultiBot.text.tips.rtsc
local LEFT, RIGHT = 1, 2
local SPELL = "aedm"
local PLACES = 9

local Rtsc = MultiBot.newWindow("Rtsc", -360, 60, 28, 400, 60)
MultiBot.Rtsc = Rtsc
Rtsc:Hide()

local selected = {} -- { [button] = "@tank", ... }: the lit parts of the group

function Rtsc:toggle()
    MultiBot.afterFight(function()
        if MultiBot.toGroup(self:IsShown() and "rtsc reset" or "rtsc") then
            self:setShown(not self:IsShown())
        end
    end)
end

local function unselect()
    for button in pairs(selected) do
        button:setLit(false)
    end
    selected = {}
end

-- PLACES: Left-Click sends the lit parts of the group there, or everybody. Right-Click remembers a new place. --

local function goTo(place)
    if not next(selected) then
        MultiBot.toGroup("rtsc go " .. place)
    end
    for _, part in pairs(selected) do
        MultiBot.toGroup(part .. " rtsc go " .. place)
    end
    unselect()
end

local function addPlace(place, x)
    local button = Rtsc:addSpellButton("Place" .. place, x, 30, "achievement_bg_winwsg_3-0", tips.place, RIGHT, SPELL,
        function() goTo(place) end,
        function() MultiBot.toGroup("rtsc save " .. place) end)
    button:setAmount(place)
end

-- PARTS OF THE GROUP: Left-Click sends them to a new place. Right-Click lights them up for a click on a place. --

local function addPart(name, x)
    local part = "@" .. name
    local button = Rtsc:addSpellButton(part, x, 0, MultiBot.icon("rtsc_" .. name), tips[name], LEFT, SPELL,
        function()
            unselect()
            MultiBot.toGroup(part .. " rtsc select")
        end,
        function(button)
            button:setLit(not button.isLit)
            selected[button] = button.isLit and part or nil
        end)
    button:setLit(false)
end

-- BUTTONS --

Rtsc:addHandle(Rtsc, -360, 30, 28, MultiBot.text.tips.move.rtsc)

for place = 1, PLACES do
    addPlace(place, 30 * (place - 12))
end

Rtsc:addSpellButton("All", -360, 0, MultiBot.icon("rtsc"), tips.all, LEFT, SPELL, function()
    unselect()
    MultiBot.toGroup("rtsc select")
end)

for i, name in ipairs({ "group1", "group2", "group3", "group4", "group5", "tank", "healer", "dps", "melee", "ranged" }) do
    addPart(name, 30 * (i - 12))
end

Rtsc:addButton("Cancel", -30, 0, "Interface\\Buttons\\UI-GroupLoot-Pass-Up", tips.cancel, function()
    unselect()
    MultiBot.toGroup("rtsc cancel")
end)

-- The bots stay where they were sent.
Rtsc:addButton("Guard", -30, 30, "ability_warrior_defensivestance", tips.guard, function()
    MultiBot.toGroup("co +rtsc,+guard,?")
    MultiBot.toGroup("nc +rtsc,+guard,?")
end)

end)
