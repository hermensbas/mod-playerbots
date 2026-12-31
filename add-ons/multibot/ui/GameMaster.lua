-- GAME MASTER: commands that need the rights of a game master.
local tips, info = MultiBot.text.tips.game, MultiBot.text.info
local GameMaster = {}
MultiBot.GameMaster = GameMaster

-- MEMORY GEMS --

-- A gem remembers a place: { map = 0, x = 1, y = 2, z = 3, mapName = "Eastern Kingdoms", zoneName = "Elwynn Forest" }.
local waitingGem -- the gem that waits for the answer to ".gps"

local function showGem(gem)
    local place = MultiBotSave.gems and MultiBotSave.gems[gem.name]
    local text = info.location
    if place then
        text = MultiBot.fill(MultiBot.fill(info.teleport, "MAP", place.mapName), "ZONE", place.zoneName)
    end
    gem.tip = MultiBot.fill(tips.memory, "ABOUT", text)
    gem:setLit(place ~= nil)
end

local function setPlace(gem, place)
    MultiBotSave.gems = MultiBotSave.gems or {}
    MultiBotSave.gems[gem.name] = place
    showGem(gem)
end

-- Left-Click: remembers this place, or goes to it. Right-Click: forgets it.
local function onLeft(gem)
    local place = MultiBotSave.gems and MultiBotSave.gems[gem.name]
    if place then
        MultiBot.command(".go xyz " .. table.concat({ place.x, place.y, place.z, place.map }, " "))
    else
        waitingGem = gem
        waitingGem.place = nil
        MultiBot.command(".gps")
    end
end

local function onRight(gem)
    setPlace(gem, nil)
end

-- The two lines of ".gps": "Map: 0 (Eastern Kingdoms) Zone: 12 (Elwynn Forest) ..." and "X: 1.0 Y: 2.0 Z: 3.0 ...".
function GameMaster:readPosition(text)
    if not waitingGem then
        return
    end

    local map, mapName, zoneName = string.match(text, "^%S+ (%d+) %((.-)%) %S+ %d+ %((.-)%)")
    local x, y, z = string.match(text, "^X: (%S+) Y: (%S+) Z: (%S+)")

    if map then
        waitingGem.place = { map = map, mapName = mapName, zoneName = zoneName }
    elseif x and waitingGem.place then
        waitingGem.place.x, waitingGem.place.y, waitingGem.place.z = x, y, z
        setPlace(waitingGem, waitingGem.place)
        waitingGem = nil
    end
end

-- MENU --

-- A command for the targeted player: ".summon Name".
function GameMaster:commandForTarget(command, arguments)
    local name = MultiBot.getTargetedPlayer()
    if name then
        MultiBot.command(command .. " " .. name .. (arguments and " " .. arguments or ""))
    end
end

local function deleteSaved()
    MultiBot.askYesNo(tips.delsvwarning, function()
        MultiBotGlobalSave = {}
        ReloadUI()
    end)
end

function GameMaster:addTo(menu)
    for i, color in ipairs({ "16", "13", "17" }) do
        local gem = menu:addButton("Gem" .. i, 30 * (i - 1), 34, "inv_jewelcrafting_gem_" .. color, nil, onLeft, onRight)
        gem.name = "Gem" .. i
        gem:SetScript("OnShow", showGem)
        showGem(gem)
    end

    menu:addButton("Itemus", 0, 68, "inv_box_01", tips.itemus, function() MultiBot.ItemCatalog:toggle() end)
    menu:addButton("Iconos", 0, 102, "inv_mask_01", tips.iconos, function() MultiBot.IconCatalog:toggle() end)
    menu:addButton("Summon", 0, 136, "spell_holy_prayerofspirit", tips.summon, function()
        self:commandForTarget(".summon")
    end)
    menu:addButton("Appear", 0, 170, "spell_holy_divinespirit", tips.appear, function()
        self:commandForTarget(".appear")
    end)
    menu:addButton("Delete", 0, 204, "ability_golemstormbolt", tips.delsv, deleteSaved)
end
