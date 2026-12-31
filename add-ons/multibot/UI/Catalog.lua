-- CATALOG: a window with pages of icons. There is one with all items and one with all icons of the game.
local tips = MultiBot.text.tips
local COLUMNS, ROWS = 8, 14

local function newCatalog(name, title, texture, handleTip, onClick)
    local catalog = MultiBot.newWindow(name, -860, -144, 32, 442, 884)
    catalog:Hide()
    catalog:setPicture(MultiBot.texture(texture))
    catalog:addText("Title", title, "CENTER", -57, 429, 13)
    catalog:addHandle(catalog, -407, 850, 32, handleTip)
    catalog:addTextButton("Close", "X", -126, 862, 18, function() catalog:Hide() end)

    local grid = catalog:addFrame("Grid", -397, 807, 32)
    for i = 1, COLUMNS * ROWS do
        local column, row = (i - 1) % COLUMNS, math.floor((i - 1) / COLUMNS)
        grid:addButton(i, column * 38, row * -37, nil, nil, onClick)
    end

    catalog.things = {} -- getButton(thing) returns the icon and the tip of one
    catalog.pages = MultiBot.newPages(catalog, -319, -225, 841, -57, 409, COLUMNS * ROWS, function(first)
        for i, button in ipairs(grid.buttons) do
            button.thing = catalog.things[first + i - 1]
            button:setShown(button.thing ~= nil)
            if button.thing then
                local icon, tip = catalog.describe(button.thing)
                button:setIcon(icon)
                button.tip = tip
            end
        end
    end)
    return catalog
end

-- ICONS --

local Icons = newCatalog("IconCatalog", "Iconos", "Iconos", tips.move.iconos)
MultiBot.IconCatalog = Icons
Icons.things = MultiBot.data.icons
Icons.describe = function(icon) return icon, icon end
Icons:SetScript("OnShow", function() Icons.pages:refresh(#Icons.things) end)

-- ITEMS: a click gives the item to the target (only for a game master) --

local ID, LEVEL, QUALITY, SLOT, NAME = 1, 2, 3, 4, 5

local Items = newCatalog("ItemCatalog", "Itemus", "Inventory", tips.move.itemus, function(button)
    MultiBot.GameMaster:commandForTarget(".additem", button.thing[ID] .. " 1")
end)
MultiBot.ItemCatalog = Items

-- Items for the levels 1 to 10 have level = 10, and so on. NPC items cannot be used by players.
local filter = { level = 10, quality = 0, slot = 0, isNpc = false }

local function fits(item)
    local level = math.min(math.max(math.ceil(item[LEVEL] / 10), 1), 8) * 10
    return level == filter.level and item[QUALITY] == filter.quality and item[SLOT] == filter.slot
        and (string.sub(item[NAME], 1, 3) == "NPC") == filter.isNpc
end

Items.describe = function(item)
    local color = ITEM_QUALITY_COLORS[item[QUALITY]].hex
    return GetItemIcon(item[ID]), color .. "|Hitem:" .. item[ID] .. ":0:0:0:0:0:0:0:0|h[" .. item[NAME] .. "]|h|r"
end

local function refresh()
    Items.things = {}
    for _, item in ipairs(MultiBot.data.items) do
        if fits(item) then
            table.insert(Items.things, item)
        end
    end
    Items.pages.page = 1
    Items.pages:refresh(#Items.things)
end

Items:SetScript("OnShow", refresh)

-- A button with choices to its right: { value, icon, tip }.
local function addFilter(key, y, tip, choices)
    local row = Items:addFrame(key, -61, y + 2, 28)
    row:Hide()
    local main = Items:addButton(key, -94, y, choices[1][2], tip, function() row:toggle() end)
    for i, choice in ipairs(choices) do
        local column, line = (i - 1) % 8, math.floor((i - 1) / 8)
        row:addButton(i, 30 * column, -30 * line, choice[2], choice[3], function()
            row:Hide()
            main:setIcon(choice[2])
            filter[key] = choice[1]
            refresh()
        end)
    end
end

local levels, qualities, slots = {}, {}, {}
for level = 10, 80, 10 do
    table.insert(levels, { level, "achievement_level_" .. level, tips.itemus.level["L" .. level] })
end
for quality = 0, 7 do
    table.insert(qualities, {
        quality, "achievement_quests_completed_0" .. quality + 1, tips.itemus.rare["R0" .. quality]
    })
end
for i, icon in ipairs({
    "inv_drink_18", "inv_misc_desecrated_platehelm", "inv_jewelry_necklace_22", "inv_misc_desecrated_plateshoulder",
    "inv_shirt_grey_01", "inv_misc_desecrated_platechest", "inv_misc_desecrated_platebelt",
    "inv_misc_desecrated_platepants", "inv_misc_desecrated_plateboots", "inv_misc_desecrated_platebracer",
    "inv_misc_desecrated_plategloves", "inv_jewelry_ring_19", "inv_jewelry_ring_07", "inv_sword_23", "inv_shield_04",
    "inv_weapon_bow_05", "inv_misc_cape_20", "inv_axe_14", "inv_misc_bag_07_black", "inv_shirt_guildtabard_01",
    "inv_misc_desecrated_clothchest", "inv_hammer_07", "inv_sword_15", "inv_misc_book_09", "inv_misc_ammo_arrow_01",
    "inv_throwingknife_02", "inv_wand_07", "inv_misc_quiver_07", "inv_relics_idolofrejuvenation"
}) do
    table.insert(slots, { i - 1, icon, tips.itemus.slot[string.format("S%02d", i - 1)] })
end

addFilter("level", 806, tips.itemus.level.master, levels)
addFilter("quality", 768, tips.itemus.rare.master, qualities)
addFilter("slot", 731, tips.itemus.slot.master, slots)

Items:addButton("Npc", -94, 694, "inv_misc_head_clockworkgnome_01", tips.itemus.type, function(button)
    filter.isNpc = not filter.isNpc
    button:setLit(filter.isNpc)
    refresh()
end):setLit(false)
