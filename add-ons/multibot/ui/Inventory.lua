-- INVENTORY: what a bot has in its bags. A click on an item does what is chosen at the side.
MultiBot.whenReady(function()

local tips, info = MultiBot.text.tips, MultiBot.text.info
local HEARTHSTONE = 6948
local EPIC = 4
local COLUMNS = 8

local Inventory = MultiBot.newBotWindow("Inventory", -700, -144, 32, 442, 884)
MultiBot.Inventory = Inventory
Inventory:setPicture(MultiBot.texture("Inventory"))
Inventory:addHandle(Inventory, -406, 849, 34, tips.move.inventory)
Inventory:addTextButton("Close", "X", -126, 862, 18, function() Inventory:close() end)

local title = Inventory:addText("Title", "", "CENTER", -58, 429, 12)
local items = Inventory:addFrame("Items", -397, 807, 32)
local count = 0       -- of the items that the bot told
local lastItem = 0    -- when it told the last one
local action = "sell" -- one of ACTIONS

function Inventory:open(bot)
    self:setBot(bot)
    bot:tell("items")
end

-- Asks for the items again. A bot does not say the same text twice within two seconds, so a list that comes too soon would
-- have holes.
Inventory.refresh = MultiBot.once(2.5, function()
    if Inventory.bot then
        Inventory.bot:tell("items")
    end
end)

-- WHAT A CLICK DOES --

local function isKey(item)
    return string.find(item.name, "%f[%a][Kk]ey%f[%A]") ~= nil
end

-- word: what the bot is told, with the link of the item.
local ACTIONS = {
    sell = { word = "s", icon = "inv_misc_coin_16", tip = tips.inventory.sell, y = 806 },
    equip = { word = "e", icon = "inv_helmet_22", tip = tips.inventory.equip, y = 694 },
    use = { word = "u", icon = "inv_gauntlets_25", tip = tips.inventory.use, y = 657 },
    trade = { word = "t", icon = "achievement_reputation_01", tip = tips.inventory.trade, y = 620 },
    destroy = { word = "destroy", icon = "inv_hammer_15", tip = tips.inventory.drop, y = 583 },
    bank = { word = "bank", icon = "inv_misc_bag_17", tip = tips.inventory.bank, y = 546 },
    keep = { word = "keep", icon = "inv_misc_key_14", tip = tips.inventory.keep, y = 509 }
}

local function setAction(name)
    action = name
    for key in pairs(ACTIONS) do
        Inventory.buttons[key]:setLit(key == name)
    end

    if name == "trade" and Inventory.bot:getUnit() then
        InitiateTrade(Inventory.bot:getUnit())
    else
        CancelTrade()
    end
end

local function doAction(item)
    Inventory.bot:tell(ACTIONS[action].word .. " " .. item.tip)
    Inventory:refresh()
end

local function onClickItem(item)
    if action == "sell" then
        if item.id == HEARTHSTONE then
            return MultiBot.print(info.itemsellalert)
        elseif isKey(item) then
            return MultiBot.print(info.keydestroyalert)
        end
    elseif action == "destroy" and (item.id == HEARTHSTONE or isKey(item) or item.quality >= EPIC) then
        return MultiBot.askYesNo(string.format(info.itemdestroyalert, item.tip), function() doAction(item) end)
    end
    doAction(item)
end

for name, each in pairs(ACTIONS) do
    Inventory:addButton(name, -94, each.y, each.icon, each.tip, function() setAction(name) end):setLit(name == action)
end

-- An order for all items at once.
local function addOrder(key, y, icon, tip, text)
    Inventory:addButton(key, -94, y, icon, tip, function()
        Inventory.bot:tell(text)
        Inventory:refresh()
    end)
end

addOrder("SellGrey", 768, "inv_misc_coin_03", tips.inventory.sellgrey, "s *")
addOrder("SellVendor", 731, "inv_misc_coin_04", tips.inventory.sellvendor, "s vendor")
addOrder("Open", 322, "inv_misc_gift_05", tips.inventory.open, "open items")

-- WHAT THE BOT TELLS --

local function clear()
    count = 0
    for _, button in ipairs(items.buttons) do
        button:Hide()
    end
end

-- The buttons are used again for the next list.
local function getItemButton(i)
    if not items.buttons[i] then
        local column, row = (i - 1) % COLUMNS, math.floor((i - 1) / COLUMNS)
        items:addButton(i, column * 38, row * -37, nil, nil, onClickItem)
    end
    return items.buttons[i]
end

local function addItem(id, name, link, amount)
    count = count + 1
    local button = getItemButton(count)
    local _, _, quality = GetItemInfo(id)
    button.id, button.name, button.tip = id, name, link
    button.quality = quality or EPIC -- the client does not know the item yet: better ask first
    button:setIcon(GetItemIcon(id))
    button:setAmount(amount or "")
    button:Show()
end

-- The list starts with "=== Inventory ===". Then a line for each item: "|cff9d9d9d|Hitem:123:...|h[Name]|h|rx5 (soulbound)".
function Inventory:read(bot, text)
    if not self:isFor(bot) then
        return false
    end

    if string.find(text, "=== Inventory ===", 1, true) then
        clear()
        lastItem = GetTime()
        title:SetText(MultiBot.fill(info.inventory, "NAME", bot.name))
        self:Show()
        return true
    end

    -- Only lines with nothing but an item. "Equipping [Name]" is an answer.
    local link, id, name, rest = string.match(text, "^(|c%x+|Hitem:(%d+)[^|]*|h%[(.-)%]|h|r)(.*)$")
    if not link or GetTime() - lastItem > 3 then
        return false
    end

    local amount = string.match(rest, "^x(%d+)")
    rest = string.gsub(string.gsub(rest, "^x%d+", ""), " %(soulbound%)$", "")
    if rest ~= "" then
        return false
    end

    lastItem = GetTime()
    addItem(tonumber(id), name, link, amount)
    return true
end

end)
