-- TALENT TREE: one of the three trees of a class. Left-Click adds a point, Right-Click takes one away.
MultiBot.whenReady(function()

local info = MultiBot.text.info
local ROW_POINTS = 5 -- in the rows above for each row
local GOLD, GREEN, WHITE = "|cffffcc00", "|cff4db24d", "|cffffffff"

local Tree = {}

-- onChange() is called when the player changes a talent. canAdd() returns true while there are points left.
function MultiBot.newTalentTree(window, index, x, canAdd, onChange)
    local tree = window:addFrame("Tree" .. index, x, 518, 28, 170, 408)
    for name, method in pairs(Tree) do
        tree[name] = method
    end

    tree.index = index
    tree.canAdd = canAdd
    tree.onChange = onChange
    tree.arrows = {}
    tree.talents = {} -- { { row, column, max, needs, rank, name, id }, ... }
    tree:addText("Title", "", "CENTER", 0, 214, 13)
    return tree
end

-- What the client knows after an inspection: { ["row,column"] = { name, rank, id } }, or nil when it is not there yet.
function Tree:readInspected()
    local group = GetActiveTalentGroup(true) or 1
    local known = {}
    for i = 1, GetNumTalents(self.index, true) do
        local name, _, row, column, rank = GetTalentInfo(self.index, i, true, false, group)
        local link = GetTalentLink(self.index, i, true, false, group)
        if not name or not link then
            return nil
        end
        known[row .. "," .. column] = { name = name, rank = rank, id = string.match(link, "talent:(%d+)") }
    end
    return known
end

-- Without "keepsPoints" all talents are empty.
function Tree:load(class, known, keepsPoints)
    self.class = class
    self.talents = {}
    for i, data in ipairs(MultiBot.data.talents[class][self.index]) do
        local own = known[data[1] .. "," .. data[2]] or { name = "?", rank = 0 }
        self.talents[i] = {
            row = data[1], column = data[2], icon = data[3], max = data[4], needs = self.talents[data[5]],
            rank = keepsPoints and own.rank or 0, name = own.name, id = own.id
        }
    end
    self:setPicture(MultiBot.texture("Talent_" .. class .. self.index))
    self:build()
    self:refresh()
end

-- POINTS --

function Tree:getPoints(lastRow)
    local points = 0
    for _, talent in ipairs(self.talents) do
        if not lastRow or talent.row <= lastRow then
            points = points + talent.rank
        end
    end
    return points
end

function Tree:isOpen(talent)
    return self:getPoints(talent.row - 1) >= ROW_POINTS * (talent.row - 1)
        and (not talent.needs or talent.needs.rank == talent.needs.max)
end

-- Is every talent with points still allowed?
function Tree:isValid()
    for _, talent in ipairs(self.talents) do
        if talent.rank > 0 and not self:isOpen(talent) then
            return false
        end
    end
    return true
end

function Tree:change(talent, points)
    local rank = talent.rank + points
    if rank < 0 or rank > talent.max or (points > 0 and not (self.canAdd() and self:isOpen(talent))) then
        return
    end

    talent.rank = rank
    if not self:isValid() then
        talent.rank = rank - points
        return
    end
    self.onChange()
end

-- The ranks in the order of the server: "3250010...".
function Tree:getCode()
    local ranks = {}
    for i, talent in ipairs(self.talents) do
        ranks[i] = talent.rank
    end
    return table.concat(ranks)
end

-- PICTURE --

local function getPlace(row, column)
    return column * 36 - 161, 406 - row * 36
end

-- The buttons and arrows are used again for the next class.
function Tree:build()
    for i, talent in ipairs(self.talents) do
        local x, y = getPlace(talent.row, talent.column)
        local button = self.buttons[i]
        if not button then
            button = self:addButton(i, 0, 0)
            button:SetFrameLevel(self:GetFrameLevel() + 2)
            button.onLeft = function() self:change(self.talents[i], 1) end
            button.onRight = function() self:change(self.talents[i], -1) end
            button.label = button:CreateFontString(nil, "OVERLAY")
            button.label:SetFont("Fonts\\ARIALN.ttf", 11, "OUTLINE")
            button.label:SetPoint("BOTTOMRIGHT", 4, -4)
        end
        button:setPlace(x, y)
        button:setIcon(talent.icon)
    end
    for i, button in ipairs(self.buttons) do
        button:setShown(self.talents[i] ~= nil)
    end

    local arrows = MultiBot.data.talentArrows[self.class][self.index]
    for i, data in ipairs(arrows) do
        local x, y = getPlace(data[3], data[2])
        self.arrows[i] = self.arrows[i] or self:addFrame("Arrow" .. i, 0, 0, 44)
        self.arrows[i]:setPlace(x + 8, y - 8)
        self.arrows[i]:SetFrameLevel(self:GetFrameLevel() + 1)
    end
    for i, arrow in ipairs(self.arrows) do
        arrow:setShown(arrows[i] ~= nil)
    end
end

function Tree:refresh()
    self.texts.Title:SetText(info.talent[self.class .. self.index] .. " (" .. self:getPoints() .. ")")

    for i, talent in ipairs(self.talents) do
        local button = self.buttons[i]
        local color = talent.rank == talent.max and GOLD or talent.rank > 0 and GREEN or WHITE
        local isUsable = talent.rank > 0 or (self.canAdd() and self:isOpen(talent))
        button:setGray(not isUsable)
        button.label:SetText(isUsable and color .. talent.rank .. "/" .. talent.max .. "|r" or "")
        button.tip = talent.id and "talent:" .. talent.id .. ":" .. talent.rank - 1
    end

    for i, data in ipairs(MultiBot.data.talentArrows[self.class][self.index]) do
        local needed = self.talents[data[1]]
        local color = needed.rank == needed.max and "Gold" or "Silver"
        self.arrows[i]:setPicture(MultiBot.texture("Talent_" .. color .. "_" .. data[4]))
    end
end

end)
