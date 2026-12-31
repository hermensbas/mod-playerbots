-- CONTROLS: the kinds of buttons in the bar of a bot. A control only describes a button. addTo(bar, frame, key, x, y) makes
-- it, and returns a function that shows what the bot told: { co = { aoe = true, ... }, nc = { ... } }.
--
-- The strategies are those of mod-playerbots. A bot ignores a name that it does not know, and tells nobody. It answers each
-- change with the complete list, because of the "?" at the end.
MultiBot.whenReady(function()

local Controls = {}
MultiBot.Controls = Controls

local function change(bot, list, sign, strategy)
    bot:tell(list .. " " .. sign .. strategy .. ",?")
end

-- TOGGLE: switches one strategy on or off --

local Toggle = {}
Toggle.__index = Toggle

-- list: "co" in a fight, "nc" outside of it. It is also lit by one of the other names, if there are any.
function Controls.toggle(icon, tip, list, strategy, ...)
    return setmetatable({ icon = icon, tip = tip, list = list, names = { strategy, ... } }, Toggle)
end

function Toggle:getActive(strategies)
    for _, name in ipairs(self.names) do
        if strategies[self.list][name] then
            return name
        end
    end
end

function Toggle:addTo(bar, frame, key, x, y)
    local active
    local button = frame:addButton(key, x, y, self.icon, self.tip, function()
        change(bar.bot, self.list, active and "-" or "+", active or self.names[1])
    end)

    return function(strategies)
        active = self:getActive(strategies)
        button:setLit(active ~= nil)
    end
end

-- CHOICE: a menu with strategies of which the bot has one at most --

local Choice = {}
Choice.__index = Choice

-- Each choice is { strategy, icon, tip }.
function Controls.choice(icon, tip, list, ...)
    return setmetatable({ icon = icon, tip = tip, list = list, choices = { ... } }, Choice)
end

function Choice:addTo(bar, frame, key, x, y)
    local menu = frame:addFrame(key, x - 2, y + 30, 24)
    menu:Hide()
    local main = frame:addButton(key, x, y, self.icon, self.tip)
    main:setMenu(menu)

    for i, choice in ipairs(self.choices) do
        menu:addButton(choice[1], 0, 26 * (i - 1), choice[2], choice[3], function(button)
            menu:Hide()
            change(bar.bot, self.list, button.isLit and "-" or "+", choice[1])
        end)
    end
    main:allowDefaults(bar.bot.name .. " " .. self.list .. " " .. self.icon)

    return function(strategies)
        main:setIcon(self.icon)
        main:setLit(false)
        for _, choice in ipairs(self.choices) do
            local isActive = strategies[self.list][choice[1]] ~= nil
            menu.buttons[choice[1]]:setLit(isActive)
            if isActive then
                main:setIcon(choice[2])
                main:setLit(true)
            end
        end
    end
end

-- ORDER: does something once --

local Order = {}
Order.__index = Order

-- order: a text for the bot, or a function(bot).
function Controls.order(icon, tip, order)
    return setmetatable({ icon = icon, tip = tip, order = order }, Order)
end

function Order:addTo(bar, frame, key, x, y)
    local button = frame:addButton(key, x, y, self.icon, self.tip, function()
        if type(self.order) == "function" then
            self.order(bar.bot)
        else
            bar.bot:tell(self.order)
        end
    end)
    button:setLit(true)
    return function() end
end

-- MENU: a column with other controls --

local Menu = {}
Menu.__index = Menu

function Controls.menu(icon, tip, ...)
    return setmetatable({ icon = icon, tip = tip, items = { ... } }, Menu)
end

function Menu:addTo(bar, frame, key, x, y)
    local menu = frame:addFrame(key, x - 2, y + 30, 24)
    menu:Hide()
    local main = frame:addButton(key, x, y, self.icon, self.tip)
    main:setMenu(menu)

    -- The icon is the name, because the place of an item can change with a new version.
    local shows = {}
    for i, item in ipairs(self.items) do
        shows[i] = item:addTo(bar, menu, item.icon, 0, 26 * (i - 1))
    end
    main:allowDefaults(bar.bot.name .. " " .. self.icon)

    return function(strategies)
        for _, show in ipairs(shows) do
            show(strategies)
        end
    end
end

end)
