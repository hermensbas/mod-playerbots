-- DIALOG: a window with a title in the middle of the screen --
MultiBot.whenReady(function()


function MultiBot.newDialog(title, width, height)
    local dialog = CreateFrame("Frame", nil, MultiBot.root)
    dialog:Hide()
    dialog:SetSize(width, height)
    dialog:SetPoint("CENTER", UIParent)
    dialog:SetFrameStrata("DIALOG")
    dialog:SetBackdrop({
        bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background",
        edgeFile = "Interface\\Tooltips\\UI-Tooltip-Border",
        tile = true, tileSize = 32, edgeSize = 16,
        insets = { left = 4, right = 4, top = 4, bottom = 4 }
    })
    dialog:EnableMouse(true)
    dialog:SetMovable(true)
    dialog:RegisterForDrag("LeftButton")
    dialog:SetScript("OnDragStart", dialog.StartMoving)
    dialog:SetScript("OnDragStop", dialog.StopMovingOrSizing)
    CreateFrame("Button", nil, dialog, "UIPanelCloseButton"):SetPoint("TOPRIGHT", -2, -2)

    dialog.title = dialog:CreateFontString(nil, "ARTWORK", "GameFontNormalLarge")
    dialog.title:SetPoint("TOP", 0, -10)
    dialog.title:SetText(title)
    return dialog
end

-- LIST: a dialog with lines. Only the visible lines have a frame. --

local LINE = 20
local List = {}

-- "name" is for the scroll bar, the client wants one. The lines begin "top" below the upper side.
function MultiBot.newList(name, title, width, height, top)
    local list = MultiBot.newDialog(title, width, height)
    for method, call in pairs(List) do
        list[method] = call
    end

    list.lines = {}
    list.rows = {}
    list.top = top or 38
    list.scroll = CreateFrame("ScrollFrame", name, list, "FauxScrollFrameTemplate")
    list.scroll:SetPoint("TOPLEFT", 10, -list.top)
    list.scroll:SetPoint("BOTTOMRIGHT", -30, 12)
    list.scroll:SetScript("OnVerticalScroll", function(scroll, offset)
        FauxScrollFrame_OnVerticalScroll(scroll, offset, LINE, function() list:refresh() end)
    end)

    for i = 1, math.floor((height - list.top - 12) / LINE) do
        list:addRow(i, width - 50)
    end
    return list
end

function List:addRow(i, width)
    local row = CreateFrame("Button", nil, self)
    row:SetFrameLevel(self.scroll:GetFrameLevel() + 1)
    row:SetSize(width, LINE)
    row:SetPoint("TOPLEFT", 14, -self.top - LINE * (i - 1))
    row:SetHighlightTexture("Interface\\QuestFrame\\UI-QuestTitleHighlight", "ADD")
    row:RegisterForClicks("LeftButtonUp", "RightButtonUp")
    row.text = row:CreateFontString(nil, "ARTWORK", "GameFontNormal")
    row.text:SetPoint("LEFT")
    row.text:SetWidth(width)
    row.text:SetHeight(LINE)
    row.text:SetJustifyH("LEFT")

    row:SetScript("OnClick", function(_, mouse)
        if row.line.onClick then
            row.line.onClick(mouse)
        end
    end)
    row:SetScript("OnEnter", function()
        if row.line.showTip then
            GameTooltip:SetOwner(row, "ANCHOR_RIGHT")
            row.line.showTip()
            GameTooltip:Show()
        end
    end)
    row:SetScript("OnLeave", function() GameTooltip:Hide() end)
    self.rows[i] = row
end

-- lines: { { text = "...", onClick = function(mouse), showTip = function() }, ... }
function List:setLines(lines)
    self.lines = lines
    self:refresh()
end

function List:refresh()
    FauxScrollFrame_Update(self.scroll, #self.lines, #self.rows, LINE)
    local offset = FauxScrollFrame_GetOffset(self.scroll) or 0

    for i, row in ipairs(self.rows) do
        row.line = self.lines[i + offset]
        if row.line then
            row.text:SetText(row.line.text)
            row:Show()
        else
            row:Hide()
        end
    end
end

-- PROMPT: asks for a text --

local prompt

function MultiBot.addInput(parent, width, y)
    local input = CreateFrame("EditBox", nil, parent, "InputBoxTemplate")
    input:SetSize(width, 20)
    input:SetPoint("TOP", 0, y)
    input:SetScript("OnEscapePressed", function() parent:Hide() end)
    return input
end

local function newPrompt()
    prompt = MultiBot.newDialog("", 380, 90)
    prompt.input = MultiBot.addInput(prompt, 330, -34)

    local function accept()
        local text = strtrim(prompt.input:GetText())
        prompt:Hide()
        if text ~= "" or prompt.isForChange then
            prompt.onAccept(text)
        end
    end

    local okay = CreateFrame("Button", nil, prompt, "UIPanelButtonTemplate")
    okay:SetSize(60, 20)
    okay:SetPoint("BOTTOM", 0, 10)
    okay:SetText(OKAY)
    okay:SetScript("OnClick", accept)
    prompt.input:SetScript("OnEnterPressed", accept)
end

-- With a text to change, the player can also make it empty. Without one, an empty answer does not call onAccept(text).
function MultiBot.askText(title, onAccept, text)
    if not prompt then
        newPrompt()
    end
    prompt.title:SetText(title)
    prompt.onAccept = onAccept
    prompt.isForChange = text ~= nil
    prompt.input:SetText(text or "")
    prompt:Show()
    prompt.input:SetFocus()
end

-- QUESTION: yes or no --

StaticPopupDialogs["MULTIBOT_QUESTION"] = {
    text = "%s",
    button1 = YES,
    button2 = NO,
    OnAccept = function(_, onYes) onYes() end,
    timeout = 0,
    whileDead = true,
    hideOnEscape = true
}

function MultiBot.askYesNo(question, onYes)
    local popup = StaticPopup_Show("MULTIBOT_QUESTION", question)
    if popup then
        popup.data = onYes
    end
end

end)
