-- BOT WINDOW: a window that shows one bot at a time, such as its inventory. It keeps its button in the bars of the bots lit.
MultiBot.whenReady(function()

local BotWindow = {}

function MultiBot.newBotWindow(name, x, y, size, width, height)
    local window = MultiBot.newWindow(name, x, y, size, width, height)
    window:Hide()
    window.name = name
    for method, call in pairs(BotWindow) do
        window[method] = call
    end
    return window
end

function BotWindow:setBot(bot)
    self.bot = bot
    MultiBot.Units:setWindowButton(self.name, bot and bot.name)
end

function BotWindow:isFor(bot)
    return self.bot == bot
end

function BotWindow:close()
    self:Hide()
    self:setBot(nil)
end

end)
