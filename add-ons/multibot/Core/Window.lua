-- WINDOW: a frame that the player can move. Its place is saved for each character.
local Window = {}
local windows = {} -- { [name] = window }

function MultiBot.newWindow(name, x, y, size, width, height)
    local window = MultiBot.newFrame(MultiBot.root, x, y, size, width, height)
    for method, call in pairs(Window) do
        window[method] = call
    end

    window.homeX, window.homeY = x, y
    window:SetMovable(true)
    window:SetClampedToScreen(true)
    windows[name] = window
    return window
end

-- A place where the player can drag the window with the right mouse button.
function Window:addHandle(parent, x, y, size, tip)
    local handle = CreateFrame("Button", nil, parent)
    handle:SetPoint("BOTTOMRIGHT", x, y)
    handle:SetSize(size, size)
    self:makeHandle(handle)
    handle:SetScript("OnLeave", function() GameTooltip:Hide() end)
    handle:SetScript("OnEnter", function()
        GameTooltip:SetOwner(handle, "ANCHOR_TOPRIGHT")
        GameTooltip:SetText(tip)
        GameTooltip:Show()
    end)
end

function Window:makeHandle(button)
    button:RegisterForDrag("RightButton")
    button:SetScript("OnDragStart", function() MultiBot.afterFight(function() self:StartMoving() end) end)
    button:SetScript("OnDragStop", function() self:StopMovingOrSizing() end)
end

-- Two pages of a book as the background. "half" is the width of the left part.
function Window:addBook(half, icon, iconX, iconY, iconSize)
    for level, part in ipairs({
        { icon, iconX, iconY, iconSize, iconSize },
        { "Interface\\ItemTextFrame\\UI-ItemText-TopLeft", -half / 2, half, half, half },
        { "Interface\\Spellbook\\UI-SpellbookPanel-TopRight", 0, half, half / 2, half },
        { "Interface\\ItemTextFrame\\UI-ItemText-BotLeft", -half / 2, 0, half, half },
        { "Interface\\Spellbook\\UI-SpellbookPanel-BotRight", 0, 0, half / 2, half }
    }) do
        local frame = self:addFrame("Page" .. level, part[2], part[3], 28, part[4], part[5])
        frame:setPicture(part[1])
        frame:SetFrameLevel(self:GetFrameLevel() + level)
    end
end

-- All windows at the place where they were when the player logged out.
function MultiBot.restoreWindows()
    MultiBotSave.windows = MultiBotSave.windows or {}
    for name, place in pairs(MultiBotSave.windows) do
        if windows[name] then
            windows[name]:setPlace(place.x, place.y)
        end
    end
end

function MultiBot.saveWindows()
    for name, window in pairs(windows) do
        local right, bottom = window:GetRight(), window:GetBottom()
        if right and bottom then
            MultiBotSave.windows[name] = {
                x = math.floor(right - UIParent:GetRight() + 0.5),
                y = math.floor(bottom + 0.5)
            }
        end
    end
end

function MultiBot.resetWindows()
    for _, window in pairs(windows) do
        window:setPlace(window.homeX, window.homeY)
    end
end

-- PAGES: "<", ">" and the number of the page in a frame --

local Pages = {}
Pages.__index = Pages

-- show(first, last) shows the things with these numbers.
function MultiBot.newPages(frame, leftX, rightX, y, textX, textY, pageSize, show)
    local pages = setmetatable({ page = 1, amount = 0, pageSize = pageSize, show = show }, Pages)
    pages.text = frame:addText("Pages", "", "CENTER", textX, textY, 13)
    pages.back = frame:addTextButton("Back", "<", leftX, y, 18, function() pages:turn(-1) end)
    pages.next = frame:addTextButton("Next", ">", rightX, y, 18, function() pages:turn(1) end)
    return pages
end

function Pages:turn(direction)
    self:setPage(self.page + direction)
end

function Pages:setPage(page)
    local last = math.max(1, math.ceil(self.amount / self.pageSize))
    self.page = math.min(math.max(page, 1), last)
    self.text:SetText(self.page .. "/" .. last)
    self.back:setShown(self.page > 1)
    self.next:setShown(self.page < last)
    self.show((self.page - 1) * self.pageSize + 1, math.min(self.page * self.pageSize, self.amount))
end

-- Something changed: shows the same page again.
function Pages:refresh(amount)
    self.amount = amount
    self:setPage(self.page)
end
