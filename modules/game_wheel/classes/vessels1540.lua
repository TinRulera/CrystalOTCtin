-- Indices here are one-based, in packet order. WheelBonus uses zero-based keys.
Vessels1540 = {}
local V = Vessels1540
local quality = {0, 1, 2, 0, 2, 1, 2, 2}
local names = {"Lesser", "Regular", "Greater"}
local nodes = {5, 7, 10, 15, 22, 27, 30, 32}
local mastery = {[9] = 1, [17] = 2, [20] = 3, [28] = 4}
local original, clips = {}, {}

function V.enabled()
    return g_game.getClientVersion() >= 1540
end

function V.configure()
    for i, perk in pairs({[3]="lifeleech", [18]="lifeleech", [19]="manaleech", [34]="manaleech",
                          [9]="mastery", [17]="mastery", [20]="mastery", [28]="mastery"}) do
        local bonus = WheelBonus[i - 1]
        original[i] = original[i] or bonus.conviction
        bonus.conviction = V.enabled() and perk or original[i]
        for vocation, icons in pairs(WheelIcons or {}) do
            clips[vocation] = clips[vocation] or {}
            local icon = icons[i]
            clips[vocation][i] = clips[vocation][i] or icon.iconRect
            local x = perk == "lifeleech" and 180 or perk == "manaleech" and 150 or 1110 + (bonus.domain-1)*30
            icon.iconRect = V.enabled() and (x .. " 0 30 30") or clips[vocation][i]
        end
    end
end

local function complete(i)
    return (WheelOfDestiny.pointInvested[i] or 0) >= WheelBonus[i - 1].maxPoints
end

function V.unlocked()
    local count = 0
    for _, i in ipairs(nodes) do
        if complete(i) then count = count + 1 end
    end
    return count
end

function V.progress()
    local points = {0, 0, 0, 0}
    for i, domain in pairs(mastery) do
        if complete(i) then points[domain] = 125 end
    end
    return points
end

function V.description(index)
    if mastery[index] then return "Revelation Mastery\n+125 points towards this domain's Revelation perk." end
    if WheelBonus[index-1].conviction == "vessel" then
        return "Gem Vessel\n+1 damage and healing and one more gem slot."
    end
end

function V.slots(source)
    local result = {}
    for i = 1, 8 do result[i] = tonumber(source and source[i]) or -1 end
    return result
end

function V.change(gem, remove)
    local slots = V.slots(WheelOfDestiny.equipedGems)
    local free
    for i, id in ipairs(slots) do
        if id == gem.gemID then
            if not remove then return end
            slots[i] = -1
            return slots
        end
        if id == -1 and i <= V.unlocked() and quality[i] == gem.gemType then
            free = free or i
        end
    end
    if free and not remove then
        slots[free] = gem.gemID
        return slots
    end
end

function V.bonuses()
    local list = {}
    for i = 1, V.unlocked() do
        local gem = GemAtelier.getGemDataById(WheelOfDestiny.equipedGems[i])
        if gem and gem.gemType == quality[i] then
            local ids = {gem.lesserBonus, gem.regularBonus, gem.supremeBonus}
            for j = 1, gem.gemType + 1 do
                local descriptions = j == 3 and SupremeGemDescription or RegularGemDescription
                if descriptions[ids[j]] then
                    list[#list+1] = {gemID=gem.gemID, bonusID=ids[j], supreme=j == 3}
                end
            end
        end
    end
    return list
end

local pending, dialog
local prices = {125000, 1000000, 5000000}

function V.clear()
    pending = nil
    if dialog then dialog:destroy() end
    dialog = nil
end

local function confirm(message, accept)
    if dialog then return end
    local function close()
        dialog:destroy()
        dialog = nil
    end
    local function yes()
        close()
        accept()
    end
    dialog = displayGeneralBox(tr("Reshape Gem"), message, {
        {text=tr("Yes"), callback=yes}, {text=tr("No"), callback=close}
    }, nil, close)
end

local function modName(id, supreme)
    local description = (supreme and SupremeGemDescription or RegularGemDescription)[id]
    return description and description.text or ("Mod #" .. id)
end

function V.offer(tier, ids)
    local request = pending
    pending = nil
    if not request or tier ~= request.tier or not ids[request.slot+1] then return end
    local name = modName(ids[request.slot+1], request.slot == 2)
    confirm(tr("Replace %s with %s?", request.old, name), function()
        if GemAtelier.getGemDataById(request.id) then
            g_game.gemAction(2, request.id, request.slot)
        end
    end)
end

function V.select(content, gem)
    local player = g_game.getLocalPlayer()
    local editable = WheelOfDestiny.changeState == 1 and not WheelOfDestiny.isPreview
    local equipped = GemAtelier.isGemEquipped(gem.gemID)
    content.place:setText(equipped and tr("Remove from Vessel") or tr("Place in Vessel"))
    content.place:setEnabled(editable and V.change(gem, equipped) ~= nil)
    content.place.onClick = function() GemAtelier.manageVessel(equipped) end
    local mutable = editable and gem.locked == 0
    content.destroy:setOn(mutable and not equipped)
    content.destroy:setEnabled(mutable and not equipped)
    local gold = player:getResourceBalance(ResourceTypes.BANK_BALANCE) + player:getResourceBalance(ResourceTypes.GOLD_EQUIPPED)
    for slot = 0, 2 do
        local row = content:getChildById("mod" .. slot)
        row:setVisible(slot <= gem.gemType)
        if slot <= gem.gemType then
            local id = ({gem.lesserBonus, gem.regularBonus, gem.supremeBonus})[slot+1]
            local old = modName(id, slot == 2)
            row.description:setText(old)
            GemAtelier.createGemInformation(row.description, id, slot == 2, true, gem, slot)
            local price = prices[slot+1]
            local fragment = slot == 2 and ResourceTypes.GREATER_FRAGMENT or ResourceTypes.LESSER_FRAGMENT
            local canPay = gold >= price and player:getResourceBalance(fragment) >= slot+1
            local cost = tr("%s gold and %d %s fragments", comma_value(price), slot+1, slot == 2 and "greater" or "lesser")
            row.cost:setText(({"125k", "1M", "5M"})[slot+1] .. " + " .. (slot+1) .. (slot == 2 and " greater" or " lesser"))
            row.cost:setColor(canPay and "#dfc481" or "#e48679")
            row.reshape:setTooltip(cost)
            row.reshape:setEnabled(mutable and canPay and player:isPremium())
            row.reshape.onClick = function()
                if pending then return end
                confirm(tr("Spend %s for a new option for %s?", cost, old), function()
                    pending = {id=gem.gemID, slot=slot, tier=gem.gemType, old=old}
                    g_game.gemAction(5, gem.gemID, slot)
                end)
            end
        end
    end
end

function V.render(panel)
    local unlocked = V.unlocked()
    for i, tier in ipairs(quality) do
        local button = panel:getChildById("slot" .. i)
        local gem = GemAtelier.getGemDataById(WheelOfDestiny.equipedGems[i])
        button.title:setText(names[tier+1])
        button.socket:setImageSource("/images/game/wheel/backdrop_skillwheel_socket_" .. (i <= unlocked and "active" or "inactive"))
        button.socket.stone:setVisible(gem ~= nil)
        if gem then
            button.socket.stone:setImageClip(((WheelOfDestiny.vocationId-1)*384 + tier*32) .. " 0 32 32")
        end
        button.state:setText(i > unlocked and tr("Locked") or gem and tr("Equipped") or tr("Empty"))
        button.state:setColor(i > unlocked and "#888888" or gem and "#91df9d" or "#dfc481")
        button:setTooltip(gem and ("Gem #" .. gem.gemID) or tr("Unlock vessels by completing Gem Vessel perks."))
        button.onClick = function() if gem then GemAtelier.redirectToGem(gem) end end
    end
end

function V.prefix(id)
    if not V.enabled() then return getVocationSt(id) end
    return ({"K1", "P1", "S1", "D1", "M1"})[id]
end

local function mods(gem)
    if not gem then return string.char(255, 255, 255) end
    return string.char(gem.lesserBonus, gem.gemType >= 1 and gem.regularBonus or 255,
                       gem.gemType == 2 and gem.supremeBonus or 255)
end

function V.encode(preset)
    local bytes = {}
    for i = 1, 36 do bytes[i] = string.char(preset.pointInvested[i] or 0) end
    for i, id in ipairs(V.slots(preset.equipedGems)) do
        bytes[36+i] = mods(GemAtelier.getGemDataById(id))
    end
    local payload = wheelPresetCodec(table.concat(bytes), true)
    if payload == "" then return "" end
    local code = base64.encode(payload):gsub("%+", "-"):gsub("/", "_"):gsub("=+$", "")
    local prefix = V.prefix(preset.vocationId or WheelOfDestiny.vocationId)
    return prefix and (prefix .. code) or ""
end

function V.decode(compressed)
    if not compressed or #compressed > 256 then return {} end
    local bytes = wheelPresetCodec(compressed, false)
    if #bytes ~= 60 then return {} end
    local points, used, slots, seen = {}, 0, V.slots(), {}
    for i = 1, 36 do
        points[i] = bytes:byte(i)
        if points[i] > WheelBonus[i-1].maxPoints then return {} end
        used = used + points[i]
    end
    for i, tier in ipairs(quality) do
        local wanted = bytes:sub(34+i*3, 36+i*3)
        for _, gem in pairs(WheelOfDestiny.atelierGems or {}) do
            if gem.gemType == tier and not seen[gem.gemID] and mods(gem) == wanted then
                slots[i], seen[gem.gemID] = gem.gemID, true
                break
            end
        end
    end
    return {maxPoints=math.max(used, WheelOfDestiny.points or 0), usedPoints=used,
            pointInvested=points, equipedGems=slots}
end

function V.summary(panel)
    local strip = panel.vesselStrip
    strip:show()
    panel.tabContent:setMarginTop(46)
    local count = V.unlocked()
    panel.vesselTitle:setText(tr("Gem Vessels (%d/8)", count))
    for i, tier in ipairs(quality) do
        local tile = strip:getChildByIndex(i) or g_ui.createWidget("WheelVessel1540", strip)
        local gem = GemAtelier.getGemDataById(WheelOfDestiny.equipedGems[i])
        tile:setImageSource("/images/game/wheel/backdrop_skillwheel_socket_" .. (i <= count and "active" or "inactive"))
        tile:setText(gem and "" or names[tier+1]:sub(1,1))
        tile:setColor(i <= count and "#edcc83" or "#777777")
        tile.stone:setVisible(gem ~= nil)
        if gem then tile.stone:setImageClip(((WheelOfDestiny.vocationId-1)*384 + tier*32) .. " 0 32 32") end
        tile:setTooltip(names[tier+1] .. (i > count and " - locked" or gem and (" #" .. gem.gemID) or " - empty"))
        tile.onClick = function()
            loadMenu("gemMenu")
            if gem then GemAtelier.redirectToGem(gem) end
        end
    end
end
