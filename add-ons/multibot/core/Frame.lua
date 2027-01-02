-- FRAME: a frame of the client with some methods of our own. All places are counted from the lower right corner.
local Frame = {
    gap = 6 -- from a round button to what stands above it
}

function MultiBot.newFrame(parent, x, y, size, width, height)
    local frame = CreateFrame("Frame", nil, parent)
    for name, method in pairs(Frame) do
        frame[name] = method
    end

    frame.size = size -- of the buttons in it
    frame.buttons = {}
    frame.frames = {}
    frame.texts = {}
    frame:SetSize(width or size, height or size)
    frame:setPlace(x, y)
    return frame
end

function Frame:setPlace(x, y)
    self.x, self.y = x, y
    self:ClearAllPoints()
    self:SetPoint("BOTTOMRIGHT", x, y)
end

function Frame:setShown(isShown)
    if isShown then
        self:Show()
    else
        self:Hide()
    end
end

function Frame:toggle()
    self:setShown(not self:IsShown())
end

function Frame:setPicture(texture)
    self.picture = self.picture or self:CreateTexture(nil, "BACKGROUND")
    self.picture:SetTexture(texture)
    self.picture:SetAllPoints()
end

function Frame:addFrame(key, x, y, size, width, height)
    self.frames[key] = MultiBot.newFrame(self, x, y, size, width, height)
    return self.frames[key]
end

function Frame:addText(key, text, anchor, x, y, size)
    local label = self:CreateFontString(nil, "ARTWORK")
    label:SetFont("Fonts\\ARIALN.ttf", size)
    label:SetPoint(anchor, x, y)
    label:SetText(text)
    self.texts[key] = label
    return label
end

-- The button that the player chose last has a border.
function Frame:choose(button)
    for _, other in pairs(self.buttons) do
        other:setChosen(other == button)
    end
end

-- A square button with an icon. onLeft(button) and onRight(button) are for the two mouse buttons.
function Frame:addButton(key, x, y, icon, tip, onLeft, onRight, size)
    local button = MultiBot.newButton(self, x, y, size or self.size, icon, tip)
    button.onLeft, button.onRight = onLeft, onRight
    self.buttons[key] = button
    return button
end

-- The same, but a click with one of the mouse buttons (1 = left, 2 = right) also casts a spell.
function Frame:addSpellButton(key, x, y, icon, tip, mouse, spell, onLeft, onRight)
    local button = MultiBot.newButton(self, x, y, self.size, icon, tip, "SecureActionButtonTemplate")
    button:SetAttribute("type" .. mouse, "macro")
    button:SetAttribute("macrotext", "/cast " .. spell)
    button.onLeft, button.onRight = onLeft, onRight
    self.buttons[key] = button
    return button
end

-- A red button with a text.
function Frame:addTextButton(key, text, x, y, width, onLeft, onRight)
    local button = MultiBot.newTextButton(self, text, x, y, width)
    button.onLeft, button.onRight = onLeft, onRight
    self.buttons[key] = button
    return button
end

-- A button of a menu, which has columns and rows. The first one is 0, 0, right above the button of the menu.
function Frame:addItem(key, column, row, icon, tip, onLeft, onRight)
    local step = self.size + 2
    return self:addButton(key, column * step, row * step, icon, tip, onLeft, onRight)
end

-- A menu above a round button, closed at first, with items of the size self.itemSize. Returns the menu and the button.
-- onLeft, leftTip: see Button:setMenu.
function Frame:addMenu(key, x, icon, tip, onLeft, leftTip)
    local size = self.itemSize
    local menu = self:addFrame(key, x + (size - self.size) / 2, self.size + self.gap, size)
    menu:Hide()
    local button = self:addButton(key, x, 0, icon, tip)
    button:setMenu(menu, onLeft, leftTip)
    button:makeRound()
    button:addLine()
    return menu, button
end
