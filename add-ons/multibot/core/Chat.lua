-- The add-on talks to the server and the bots with chat messages. The server mutes a player who sends too many at once, so
-- they wait for their turn.
local messages = {}
local free = 0

local sender = CreateFrame("Frame")
sender:SetScript("OnUpdate", function(_, elapsed)
    free = math.min(MultiBot.Settings:get("burst"), free + MultiBot.Settings:get("rate") * elapsed)

    while free >= 1 and #messages > 0 do
        local message = table.remove(messages, 1)
        free = free - 1
        SendChatMessage(message.text, message.channel, nil, message.name)
    end
end)

local function send(text, channel, name)
    table.insert(messages, { text = text, channel = channel, name = name })
end

-- A command of the server, such as ".playerbot bot list". Nobody else reads it.
function MultiBot.command(text)
    send(text, "SAY")
end

function MultiBot.whisper(name, text)
    send(text, "WHISPER", name)
end

-- Alone it is for the own character, when the server plays it. Returns false, with a message for the player, when nobody
-- hears it.
function MultiBot.toGroup(text)
    if GetNumRaidMembers() > 0 then
        send(text, "RAID")
    elseif GetNumPartyMembers() > 0 then
        send(text, "PARTY")
    elseif MultiBot.Bots:addSelf().isSelf then
        MultiBot.whisper(UnitName("player"), text)
    else
        MultiBot.complain(MultiBot.text.info.group)
        return false
    end
    return true
end

-- TARGET --

-- The name of the target, or nil with a message for the player.
function MultiBot.getTarget()
    if UnitExists("target") then
        return UnitName("target")
    end
    MultiBot.complain(MultiBot.text.info.target)
end

-- The same, but only for a player or a bot.
function MultiBot.getTargetedPlayer()
    if UnitIsPlayer("target") then
        return UnitName("target")
    end
    MultiBot.complain(MultiBot.text.info.target)
end

function MultiBot.toTargetOrGroup(text)
    if UnitIsPlayer("target") then
        MultiBot.whisper(UnitName("target"), text)
    else
        MultiBot.toGroup(text)
    end
end
