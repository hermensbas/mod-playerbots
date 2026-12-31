-- OPTIONS: the panel in the interface options of the game.
MultiBot.whenReady(function()

local texts, info = MultiBot.text.tips.sliders, MultiBot.text.info
local LAYERS = { "BACKGROUND", "LOW", "MEDIUM", "HIGH", "DIALOG" }

local panel = CreateFrame("Frame", "MultiBotOptions", UIParent)
panel.name = "MultiBot"
panel:Hide()

local title = panel:CreateFontString(nil, "ARTWORK", "GameFontNormalLarge")
title:SetPoint("TOPLEFT", 16, -16)
title:SetText(texts.frametitle)

-- CHECK BOXES --

local checks = {} -- { [button] = a function that tells whether it is on }

local function addCheck(name, y, text, tip, isOn, onChange)
    local check = CreateFrame("CheckButton", name, panel, "InterfaceOptionsCheckButtonTemplate")
    check:SetPoint("TOPLEFT", 16, y)
    check.tooltipText = tip
    _G[name .. "Text"]:SetText(text)
    check:SetScript("OnClick", function() onChange(check:GetChecked() and true or false) end)
    checks[check] = isOn
end

addCheck("MultiBotOptionMinimap", -38, info.buttonoptionshide, info.buttonoptionshidetooltip,
    function() return MultiBotSave.hidesMinimapButton end,
    function(isOn)
        MultiBotSave.hidesMinimapButton = isOn
        MultiBot.showMinimapButton()
    end)

-- All that the add-on does without a click. The same switches as in the menu of the gear.
for i, name in ipairs({ "Release", "Stats" }) do
    local tip = MultiBot.toPlain(MultiBot.text.tips.main[string.lower(name)])
    addCheck("MultiBotOption" .. name, -38 - 26 * i, string.match(tip, "^[^\n]+"), string.match(tip, "^(.-)\n\n"),
        function() return MultiBot.isSwitchedOn(name) end,
        function(isOn) MultiBot.setSwitch(name, isOn) end)
end

-- DROPDOWNS --

-- choices: { text, onClick }.
local function addDropdown(name, y, choices)
    local dropdown = CreateFrame("Frame", name, panel, "UIDropDownMenuTemplate")
    dropdown:SetPoint("TOPLEFT", 0, y)
    UIDropDownMenu_SetWidth(dropdown, 200)
    UIDropDownMenu_Initialize(dropdown, function()
        for _, choice in ipairs(choices) do
            local item = UIDropDownMenu_CreateInfo()
            item.text = choice[1]
            item.func = choice[2]
            item.notCheckable = true
            UIDropDownMenu_AddButton(item)
        end
    end)
    return dropdown
end

-- LANGUAGE: for all characters. The windows get their texts when the client makes them, so it has to do that again.

local languages = {}
local language = addDropdown("MultiBotOptionLanguage", -118, languages)

local function showLanguage()
    local name = MultiBot.languageNames[MultiBotGlobalSave.language] or texts.automatic
    UIDropDownMenu_SetText(language, texts.language .. ": " .. name)
end

local function addLanguage(key, name)
    table.insert(languages, { name, function()
        MultiBotGlobalSave.language = key
        showLanguage()
        MultiBot.askYesNo(texts.reload, ReloadUI)
    end })
end

addLanguage(nil, texts.automatic)
for _, key in ipairs(MultiBot.sortedKeys(MultiBot.languageNames)) do
    addLanguage(key, MultiBot.languageNames[key])
end

-- LAYER --

local layers = {}
local layer = addDropdown("MultiBotOptionLayer", -150, layers)

local function showLayer()
    UIDropDownMenu_SetText(layer, texts.layer .. ": " .. (MultiBotSave.layer or "HIGH"))
end

for _, name in ipairs(LAYERS) do
    table.insert(layers, { name, function()
        MultiBotSave.layer = name
        MultiBot.applyLayer()
        showLayer()
    end })
end

-- SETTINGS --

local sliders = {}
for i, setting in ipairs(MultiBot.Settings) do
    local name = "MultiBotOption" .. i
    local slider = CreateFrame("Slider", name, panel, "OptionsSliderTemplate")
    slider:SetPoint("TOPLEFT", 20, -156 - 44 * i)
    slider:SetWidth(300)
    slider:SetMinMaxValues(setting.min, setting.max)
    slider:SetValueStep(1)
    _G[name .. "Low"]:SetText(setting.min)
    _G[name .. "High"]:SetText(setting.max)
    slider:SetScript("OnValueChanged", function(_, value)
        value = math.floor(value + 0.5)
        MultiBot.Settings:set(setting.name, value)
        if setting.apply then
            setting.apply()
        end
        _G[name .. "Text"]:SetText(texts[setting.name] .. ": " .. value)
    end)
    sliders[setting.name] = slider
end

local function refresh()
    for check, isOn in pairs(checks) do
        check:SetChecked(isOn())
    end
    showLanguage()
    showLayer()
    for name, slider in pairs(sliders) do
        slider:SetValue(MultiBot.Settings:get(name))
    end
end

local reset = CreateFrame("Button", nil, panel, "UIPanelButtonTemplate")
reset:SetSize(140, 22)
reset:SetPoint("TOPRIGHT", -16, -14)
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

end)
