-- MINIMAP BUTTON: Left-Click shows or hides the add-on, Right-Click opens the options.
MultiBot.whenReady(function()

local info = MultiBot.text.info
local RADIUS = 80

local button = CreateFrame("Button", "MultiBotMinimapButton", Minimap)

local function place()
    local angle = math.rad(MultiBotSave.minimapAngle or 220)
    button:ClearAllPoints()
    button:SetPoint("CENTER", Minimap, "CENTER", math.cos(angle) * RADIUS, math.sin(angle) * RADIUS)
end

local function followMouse()
    local x, y = Minimap:GetCenter()
    local mouseX, mouseY = GetCursorPosition()
    local scale = Minimap:GetEffectiveScale()
    MultiBotSave.minimapAngle = math.deg(math.atan2(mouseY / scale - y, mouseX / scale - x))
    place()
end

button:SetSize(31, 31)
button:SetFrameStrata("MEDIUM")
button:SetFrameLevel(8)
button:RegisterForDrag("LeftButton")
button:RegisterForClicks("LeftButtonUp", "RightButtonUp")
button:SetHighlightTexture("Interface\\Minimap\\UI-Minimap-ZoomButton-Highlight", "ADD")

local border = button:CreateTexture(nil, "OVERLAY")
border:SetTexture("Interface\\Minimap\\MiniMap-TrackingBorder")
border:SetSize(56, 56)
border:SetPoint("TOPLEFT")

local picture = button:CreateTexture(nil, "ARTWORK")
picture:SetTexture(MultiBot.icon("browse"))
picture:SetTexCoord(0.07, 0.93, 0.07, 0.93)
picture:SetSize(20, 20)
picture:SetPoint("CENTER")

button:SetScript("OnDragStart", function() button:SetScript("OnUpdate", followMouse) end)
button:SetScript("OnDragStop", function() button:SetScript("OnUpdate", nil) end)
button:SetScript("OnLeave", function() GameTooltip:Hide() end)
button:SetScript("OnEnter", function()
    GameTooltip:SetOwner(button, "ANCHOR_LEFT")
    GameTooltip:AddLine("MultiBot")
    GameTooltip:AddLine(info.buttontoggle)
    GameTooltip:AddLine(info.buttonoptions)
    GameTooltip:Show()
end)
button:SetScript("OnClick", function(_, mouse)
    if mouse == "RightButton" then
        MultiBot.Options:toggle()
    else
        MultiBot.showAll(not MultiBot.root:IsShown())
    end
end)

function MultiBot.showMinimapButton()
    place()
    if MultiBotSave.hidesMinimapButton then
        button:Hide()
    else
        button:Show()
    end
end

end)
