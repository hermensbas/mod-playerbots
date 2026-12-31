-- BOT BAR: the buttons of one bot. To the left the strategies of its class, to the right what each bot has.
MultiBot.whenReady(function()

local tips = MultiBot.text.tips.every
local BotBar = {}

function MultiBot.newBotBar(parent, bot)
    local bar = parent:addFrame("Bar" .. bot.name, 0, 0, 28)
    for name, method in pairs(BotBar) do
        bar[name] = method
    end

    bar.bot = bot
    bar.shows = {}
    bar:addControls(MultiBot.strategies[bot.class] or {}, 0, -30)
    bar:addMisc()
    bar:addButton("Summon", 94, 0, "ability_hunter_beastcall", tips.summon, function() bot:tell("summon") end)
    bar:addControls(MultiBot.commonStrategies, 124, 30)
    bar:addWindows()
    return bar
end

function BotBar:addControls(controls, x, step)
    for i, control in ipairs(controls) do
        table.insert(self.shows, control:addTo(self, self, "Control" .. x .. "_" .. i, x + step * (i - 1), 0))
    end
end

-- Lights up what the bot has. The bot tells it when the player sees the bar for the first time.
function BotBar:refresh()
    self.bot:needStrategies()
    for _, show in ipairs(self.shows) do
        show(self.bot.strategies)
    end
    self.favorite:setLit(self.bot:isFavorite())
end

function BotBar:addMisc()
    local bot = self.bot
    local menu, main = self:addMenu("Misc", 64, "inv_misc_enggizmos_swissarmy", tips.misc)

    menu:addButton("Wipe", 0, 0, "Achievement_Halloween_Ghost_01", tips.wipe, function() bot:tell("wipe") end)
    menu:addButton("Autogear", 0, 28, "inv_misc_enggizmos_30", tips.autogear, function()
        MultiBot.askYesNo(string.format(tips.autogearpopup, bot.name), function() bot:tell("autogear") end)
    end)
    menu:addButton("Maintenance", 0, 56, "Achievement_Halloween_Smiley_01", tips.maintenance, function()
        bot:tell("maintenance")
    end)
    menu:addButton("Save", 0, 112, "inv_scroll_05", tips.save, function()
        MultiBot.askText(tips.saveName, function(name) bot:tell("save ai " .. name) end)
    end)
    menu:addButton("Load", 0, 140, "inv_scroll_06", tips.load, function()
        MultiBot.askText(tips.saveName, function(name) bot:tell("load ai " .. name) end)
    end)
    menu:addButton("Leader", 0, 168, "inv_crown_01", tips.leader, function() bot:tell("give leader") end)
    menu:addButton("Uninvite", 0, 196, "inv_misc_grouplooking", tips.uninvite, function() UninviteUnit(bot.name) end)

    self.favorite = menu:addButton("Favorite", 0, 84, "Interface\\TargetingFrame\\UI-RaidTargetingIcon_1", tips.favorite,
        function()
            bot:toggleFavorite()
            MultiBot.Units:refresh()
        end)
    main:allowDefaults(bot.name .. " Misc")
end

-- A button for a window that shows one bot at a time. It is lit while the window shows this bot.
function BotBar:addWindows()
    for i, window in ipairs({
        { "Inventory", "inv_misc_bag_08", tips.inventory },
        { "Spellbook", "inv_misc_book_09", tips.spellbook },
        { "Talents", "ability_marksmanship", tips.talent },
        { "Builds", "inv_sword_22", tips.settalent }
    }) do
        local key = window[1]
        self:addButton(key, 274 + 30 * i, 0, window[2], window[3], function(button)
            if button.isLit then
                MultiBot[key]:close()
            else
                MultiBot[key]:open(self.bot)
            end
        end):setLit(false)
    end
end

end)
