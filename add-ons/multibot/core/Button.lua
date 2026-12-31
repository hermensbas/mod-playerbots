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
    self.picture:SetTexture(icon)
end

function Button:setLit(isLit)
    self.isLit = isLit
    self.picture:SetDesaturated(not isLit)
    if isLit then
        self.border:Show()
    else
        self.border:Hide()
    end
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
