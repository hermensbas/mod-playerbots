-- OPTIONS: the panel in the interface options of the game.
local texts, info = MultiBot.text.tips.sliders, MultiBot.text.info
local LAYERS = { "BACKGROUND", "LOW", "MEDIUM", "HIGH", "DIALOG" }

local panel = CreateFrame("Frame", "MultiBotOptions", UIParent)
panel.name = "MultiBot"
panel:Hide()

local title = panel:CreateFontString(nil, "ARTWORK", "GameFontNormalLarge")
title:SetPoint("TOPLEFT", 16, -16)
title:SetText(texts.frametitle)

-- MINIMAP BUTTON --

local minimap = CreateFrame("CheckButton", "MultiBotOptionMinimap", panel, "InterfaceOptionsCheckButtonTemplate")
minimap:SetPoint("TOPLEFT", 16, -44)
minimap.tooltipText = info.buttonoptionshidetooltip
MultiBotOptionMinimapText:SetText(info.buttonoptionshide)
minimap:SetScript("OnClick", function()
    MultiBotSave.hidesMinimapButton = minimap:GetChecked() and true or false
    MultiBot.showMinimapButton()
end)

-- LAYER --

local layer = CreateFrame("Frame", "MultiBotOptionLayer", panel, "UIDropDownMenuTemplate")
layer:SetPoint("TOPLEFT", 0, -84)
UIDropDownMenu_SetWidth(layer, 200)

local function showLayer()
    UIDropDownMenu_SetText(layer, texts.layer .. ": " .. (MultiBotSave.layer or "HIGH"))
end

UIDropDownMenu_Initialize(layer, function()
    for _, name in ipairs(LAYERS) do
        local item = UIDropDownMenu_CreateInfo()
        item.text = name
        item.notCheckable = true
        item.func = function()
            MultiBotSave.layer = name
            MultiBot.applyLayer()
            showLayer()
        end
        UIDropDownMenu_AddButton(item)
    end
end)

-- SETTINGS --

local sliders = {}
for i, setting in ipairs(MultiBot.Settings) do
    local name = "MultiBotOption" .. i
    local slider = CreateFrame("Slider", name, panel, "OptionsSliderTemplate")
    slider:SetPoint("TOPLEFT", 20, -100 - 50 * i)
    slider:SetWidth(300)
    slider:SetMinMaxValues(setting.min, setting.max)
    slider:SetValueStep(1)
    _G[name .. "Low"]:SetText(setting.min)
    _G[name .. "High"]:SetText(setting.max)
    slider:SetScript("OnValueChanged", function(_, value)
        value = math.floor(value + 0.5)
        MultiBot.Settings:set(setting.name, value)
        _G[name .. "Text"]:SetText(texts[setting.name] .. ": " .. value)
    end)
    sliders[setting.name] = slider
end

local function refresh()
    minimap:SetChecked(MultiBotSave.hidesMinimapButton)
    showLayer()
    for name, slider in pairs(sliders) do
        slider:SetValue(MultiBot.Settings:get(name))
    end
end

local reset = CreateFrame("Button", nil, panel, "UIPanelButtonTemplate")
reset:SetSize(140, 22)
reset:SetPoint("TOPLEFT", 20, -350)
reset:SetText(texts.rstbutn)
reset:SetScript("OnClick", function()
    MultiBot.Settings:reset()
    refresh()
end)

panel:SetScript("OnShow", refresh)
InterfaceOptions_AddCategory(panel)

-- OPEN AND CLOSE --

MultiBot.Options = {}

function MultiBot.Options:toggle()
    if panel:IsVisible() then
        HideUIPanel(InterfaceOptionsFrame)
        return
    end

    -- The first call only opens the options, the second one also finds the panel.
    InterfaceOptionsFrame_OpenToCategory(panel)
    InterfaceOptionsFrame_OpenToCategory(panel)
end
