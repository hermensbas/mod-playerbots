-- BUTTON: a square button with an icon and a tooltip. A button that is not lit is gray and has no border.
local Button = {}

function MultiBot.newButton(parent, x, y, size, icon, tip, template)
    local button = CreateFrame("Button", nil, parent, template)
    for name, method in pairs(Button) do
        button[name] = method
    end

    button.picture = button:CreateTexture(nil, "BACKGROUND")
    button.picture:SetAllPoints()
    button.border = button:CreateTexture(nil, "ARTWORK")
    button.border:SetTexture(MultiBot.icon("border"))
    button.border:SetPoint("BOTTOMRIGHT", 2, -2)
    button.border:SetSize(size + 4, size + 4)
    button.border:Hide()

    button.parent = parent
    button:SetSize(size, size)
    button:SetHighlightTexture("Interface\\Buttons\\ButtonHilight-Square", "ADD")
    button:SetPushedTexture("Interface\\Buttons\\UI-Quickslot-Depress")
    button:RegisterForClicks("LeftButtonUp", "RightButtonUp")
    button:SetScript("PostClick", MultiBot.onClick)
    button:SetScript("OnEnter", button.showTip)
    button:SetScript("OnLeave", function() GameTooltip:Hide() end)

    button:setPlace(x, y)
    button:setIcon(icon)
    button.tip = tip
    return button
end

-- For all kinds of buttons.
function MultiBot.onClick(button, mouse)
    GameTooltip:Hide()
    if mouse == "RightButton" and button.onRight then
        button.onRight(button)
    elseif mouse == "LeftButton" and button.onLeft then
        button.onLeft(button)
    end
end

function Button:setPlace(x, y)
    self:ClearAllPoints()
    self:SetPoint("BOTTOMRIGHT", x, y)
end

function Button:setShown(isShown)
    if isShown then
        self:Show()
    else
        self:Hide()
    end
end

-- The name of an icon of the game, or the complete path of another picture.
function Button:setIcon(icon)
    icon = icon or "INV_Misc_QuestionMark"
    if not string.find(icon, "\\", 1, true) then
        icon = "Interface\\Icons\\" .. icon
    end
    self.icon = icon
    self:draw()
end

function Button:setGray(isGray)
    self.isGray = isGray
    self:draw()
end

-- Only the border: the picture keeps its colors, because gray looks as if a click does nothing.
function Button:setChosen(isChosen)
    self.isLit = isChosen
    self:draw()
end

function Button:setLit(isLit)
    self.isGray = not isLit
    self:setChosen(isLit)
end

function Button:draw()
    local shown = self.default or self
    self.picture:SetTexture(shown.icon)
    self.picture:SetDesaturated(shown.isGray)
    if shown.isLit then
        self.border:Show()
    else
        self.border:Hide()
    end

    if self.main and self.main.default == self then
        self.main:draw()
    end
end

-- MENU --

-- Right-Click opens or closes the menu. onLeft, leftTip: what Left-Click does, and the text that tells it. Without them
-- it opens the menu too.
function Button:setMenu(menu, onLeft, leftTip)
    self.menu = menu
    self.about = self.tip
    self.onRight = function() menu:toggle() end
    self.firstOrder, self.firstTip = onLeft or self.onRight, leftTip
    self:setDefault(nil)
end

-- DEFAULT: something of the menu that the player wants with one click --

-- The button looks like this item of its menu, and Left-Click does the same. Without one it is as it was at first.
function Button:setDefault(item)
    local leftTip = self.firstTip
    if item then
        local title = string.match(MultiBot.toPlain(item.tip), "^[^\n]+")
        leftTip = MultiBot.fill(MultiBot.text.tips.left.default, "NAME", title)
    end

    self.default = item
    self.onLeft = item and function() item.onLeft(item) end or self.firstOrder
    self.tip = self.about .. (leftTip and "\n" .. leftTip or "") .. "\n" .. MultiBot.text.tips.menu
    self:draw()
end

-- A slot between the button and its menu. It always has a default, so the button itself keeps its picture and the player
-- sees what the menu is about. x, y, size: of the slot. stepX, stepY: how far the menu goes up or aside for it.
function Button:addSlot(x, y, size, stepX, stepY)
    self.slot = MultiBot.newButton(self.parent, x, y, size, self.icon, self.about)
    self.slot:setMenu(self.menu)
    self.menu:setPlace(self.menu.x + stepX, self.menu.y + stepY)
end

-- A check mark on the default in the menu, and on a button without a slot that has one.
function Button:setMark(isMarked)
    if not self.mark then
        self.mark = self:CreateTexture(nil, "OVERLAY")
        self.mark:SetTexture("Interface\\Buttons\\UI-CheckBox-Check")
        self.mark:SetSize(20, 20)
        self.mark:SetPoint("TOPRIGHT", 6, 6)
    end
    if isMarked then
        self.mark:Show()
    else
        self.mark:Hide()
    end
end

-- In the bar of a bot there is no room for a slot. There the button itself shows the default.
function Button:showDefault(item)
    for _, each in pairs(self.menu.buttons) do
        if each.main then
            each:setMark(each == item)
        end
    end

    if self.slot then
        self.slot:setDefault(item)
    else
        self:setDefault(item)
        self:setMark(item ~= nil)
    end
end

-- Right-Click on a button of the menu makes it the default, and closes the menu. Without a slot, a second time takes it
-- back. key: the name of the menu in the saved settings. first: the default until the player chooses one.
function Button:allowDefaults(key, first)
    local buttons = self.menu.buttons
    MultiBotSave.defaults = MultiBotSave.defaults or {}
    for name, item in pairs(buttons) do
        if item.onLeft and not item.onRight then
            item.main = self.slot or self
            item.tip = item.tip .. "\n" .. MultiBot.text.tips.default
            item.onRight = function()
                local isWanted = self.slot ~= nil or MultiBotSave.defaults[key] ~= name
                MultiBotSave.defaults[key] = isWanted and name or nil
                self:showDefault(isWanted and item or nil)
                self.menu:Hide()
            end
        end
    end
    self:showDefault(buttons[MultiBotSave.defaults[key]] or buttons[first])
end

function Button:setAmount(amount)
    if not self.amount then
        self.amount = self:CreateFontString(nil, "ARTWORK")
        self.amount:SetFont("Fonts\\ARIALN.ttf", 13, "OUTLINE")
        self.amount:SetPoint("BOTTOMRIGHT")
    end
    self.amount:SetText(amount)
end

-- The tip is a text, or the link of an item, a spell or a talent ("|Hitem:123|h[Name]|h" or "item:123").
function Button:showTip()
    if not self.tip then
        return
    end

    GameTooltip:SetOwner(self, "ANCHOR_TOPRIGHT")
    if string.find(self.tip, "|H", 1, true) or string.find(self.tip, "^%l+:%-?%d") then
        GameTooltip:SetHyperlink(self.tip)
    else
        GameTooltip:SetText(self.tip)
    end
    GameTooltip:Show()
end

-- A red button with a text.
function MultiBot.newTextButton(parent, text, x, y, width)
    local button = CreateFrame("Button", nil, parent, "UIPanelButtonTemplate")
    button.setShown = Button.setShown
    button:SetPoint("BOTTOMRIGHT", x, y)
    button:SetSize(width, 20)
    button:SetText(text)
    button:RegisterForClicks("LeftButtonUp", "RightButtonUp")
    button:SetScript("OnClick", MultiBot.onClick)
    return button
end
