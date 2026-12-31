-- GLYPHS: the six sockets of a bot. The player drags a glyph from the own bags on a socket. Right-Click: back to the glyph
-- that the bot has.
MultiBot.whenReady(function()

local info = MultiBot.text.info
local SOCKETS = {
    { kind = "Major", level = 15, x = -176, y = 310, size = 102 },
    { kind = "Minor", level = 15, x = -187, y = 18, size = 82 },
    { kind = "Major", level = 30, x = -18, y = 50, size = 102 },
    { kind = "Minor", level = 50, x = -302, y = 218, size = 82 },
    { kind = "Minor", level = 70, x = -72, y = 218, size = 82 },
    { kind = "Major", level = 80, x = -336, y = 50, size = 102 }
}

local Glyphs = {}

-- onChange() is called when the player puts another glyph in.
function MultiBot.newGlyphs(window, onChange)
    local glyphs = window:addFrame("Glyphs", -513, 518, 28, 456, 430)
    for name, method in pairs(Glyphs) do
        glyphs[name] = method
    end
    glyphs:setPicture(MultiBot.texture("Background-GlyphFrame"))
    glyphs.onChange = onChange
    glyphs.sockets = {}
    for i, socket in ipairs(SOCKETS) do
        glyphs.sockets[i] = glyphs:addSocket(i, socket)
    end
    return glyphs
end

function Glyphs:addSocket(i, data)
    local socket = self:addFrame("Socket" .. i, data.x, data.y, data.size)
    socket.kind, socket.level = data.kind, data.level
    socket:setPicture(MultiBot.texture(data.kind == "Major" and "gliph_majeur_layout" or "gliph_mineur_layout"))

    local size = math.floor(data.size / 2)
    socket.button = MultiBot.newButton(socket, -(data.size - size) / 2, (data.size - size) / 2, size)
    socket.button:RegisterForDrag("LeftButton")
    socket.button:SetScript("OnReceiveDrag", function() self:drop(socket) end)
    socket.button.onLeft = function() self:drop(socket) end
    socket.button.onRight = function() self:put(socket, socket.oldItem) end
    return socket
end

function Glyphs:showSocket(socket)
    local isLocked = self.level < socket.level
    local icon = isLocked and MultiBot.texture("UI-GlyphFrame-Locked") or "Interface\\Icons\\INV_Misc_QuestionMark"
    socket.button:setIcon(socket.item and GetItemIcon(socket.item) or icon)
    socket.button:setGray(not socket.item)
    socket.button.tip = socket.item and "item:" .. socket.item or info.glyphs[socket.kind] .. " (" .. socket.level .. ")"
end

function Glyphs:put(socket, item)
    socket.item = item
    self:showSocket(socket)
    self.onChange()
end

-- The glyph that the player holds with the mouse.
function Glyphs:drop(socket)
    local kind, item = GetCursorInfo()
    if kind ~= "item" then
        return
    end

    local level = MultiBot.data.glyphs[self.class][socket.kind][item]
    if self.level < socket.level then
        MultiBot.print(info.glyphs.locked)
    elseif not level then
        MultiBot.print(info.glyphs.wrong)
    elseif self.level < level then
        MultiBot.print(info.glyphs.level)
    else
        ClearCursor()
        self:put(socket, item)
    end
end

-- items: the glyphs that the bot has. It does not tell the socket, so each one goes to the first free one of its kind.
function Glyphs:load(class, level, items)
    self.class, self.level = class, level
    for _, socket in ipairs(self.sockets) do
        socket.oldItem = nil
        for i, item in ipairs(items) do
            if MultiBot.data.glyphs[class][socket.kind][item] then
                socket.oldItem = table.remove(items, i)
                break
            end
        end
        socket.item = socket.oldItem
        self:showSocket(socket)
    end
end

-- The bot gets all glyphs, because each one goes to the first free socket.
function Glyphs:getCode()
    local items = {}
    for _, socket in ipairs(self.sockets) do
        if socket.item then
            table.insert(items, socket.item)
        end
    end
    return table.concat(items, " ")
end

end)
