-- One frame counts for all timers, because the client never frees a frame.
local waiting = {}
local clock = CreateFrame("Frame")

clock:SetScript("OnUpdate", function(_, elapsed)
    local due = {}

    for i = #waiting, 1, -1 do
        waiting[i].rest = waiting[i].rest - elapsed
        if waiting[i].rest <= 0 then
            table.insert(due, 1, table.remove(waiting, i).call)
        end
    end

    for _, call in ipairs(due) do
        call()
    end
end)

-- Calls a function after some seconds.
function MultiBot.after(seconds, call)
    table.insert(waiting, { rest = seconds, call = call })
end

-- Returns a function that calls "call" once after some seconds, no matter how often it is called in the meantime.
function MultiBot.once(seconds, call)
    local isWaiting = false

    return function()
        if isWaiting then
            return
        end

        isWaiting = true
        MultiBot.after(seconds, function()
            isWaiting = false
            call()
        end)
    end
end

-- LOOP: calls a function again and again, until it returns false or somebody stops it. --

local Loop = {}
Loop.__index = Loop

-- getSeconds() is the time between two calls.
function MultiBot.newLoop(getSeconds, call)
    return setmetatable({ getSeconds = getSeconds, call = call, run = 0, isRunning = false }, Loop)
end

function Loop:start()
    self.run = self.run + 1
    self.isRunning = true
    self:next(self.run)
end

function Loop:stop()
    self.isRunning = false
end

function Loop:next(run)
    if not self.isRunning or run ~= self.run then
        return
    end

    if self.call() == false then
        self.isRunning = false
        return
    end

    MultiBot.after(self.getSeconds(), function() self:next(run) end)
end

-- FIGHT --

local afterFight = {}
local fight = CreateFrame("Frame")
fight:RegisterEvent("PLAYER_REGEN_ENABLED")
fight:SetScript("OnEvent", function()
    local calls = afterFight
    afterFight = {}
    for _, call in ipairs(calls) do
        call()
    end
end)

-- In a fight the client does not let an add-on show, hide or move a button that casts a spell. Then this waits.
function MultiBot.afterFight(call)
    if InCombatLockdown() then
        table.insert(afterFight, call)
    else
        call()
    end
end
