Rewards1540 = {}
local R = Rewards1540
local bundles, chance, cards = {}, {}, {}
local window, prompt, timer, state
local function describe(items)
    local names = {}
    for _, item in ipairs(items or {}) do
        local kind, id, name, amount = item[1], item[2], item[3], item[4]
        if kind == 3 then
            names[#names+1] = tr("%d%% XP boost for %d minutes", amount, id)
        else
            names[#names+1] = amount .. " x " .. (kind == 1 and name or kind == 2 and "Prey Wildcard" or "Cosmetic Token")
        end
    end
    return table.concat(names, ", ")
end

local function cancel()
    if prompt then prompt:destroy() end
    prompt = nil
end

function R.close()
    cancel()
    if timer then removeEvent(timer) end
    timer, state = nil, nil
    if window then
        g_modalManager.hide(window)
        window:hide()
    end
end

function R.reset()
    R.close()
    if window then window:destroy() end
    window, bundles, chance, cards = nil, {}, {}, {}
end

function R.history()
    local show = not window.historyPanel:isVisible()
    window.historyPanel:setVisible(show)
    window.daily:setVisible(not show)
    window.bonus:setVisible(not show)
    window.history:setText(show and tr("Back") or tr("History"))
    if show then g_game.requestOpenRewardHistory() end
end

function R.historyList()
    return window and window.historyPanel.historyList.List
end

local function claim()
    if not state or state.sent or prompt or state.dayState == 2 or state.nextTime > os.time() then return end
    local warning = state.dayState == 1 and state.message or ""
    if not state.shrine then
        if g_game.getLocalPlayer():getResourceBalance(ResourceTypes.DAILYREWARD_STREAK) < 1 then
            window.daily.details:setText(tr("Visit a reward shrine to collect for free."))
            return
        end
        warning = warning .. "\n" .. tr("Use one Instant Reward Access? You can collect for free at a shrine.")
    end
    local function send()
        cancel()
        if not state or state.sent then return end
        state.sent = true
        cards[state.day].claim:setEnabled(false)
        g_game.requestGetRewardDaily(state.shrine and 0 or 1, {})
    end
    if warning == "" then return send() end
    prompt = displayGeneralBox(tr("Collect Reward"), warning, {
        {text=tr("Collect"), callback=send}, {text=tr("Cancel"), callback=cancel}
    }, nil, cancel)
end

local function update()
    if not state then return end
    local remaining = math.max(0, state.nextTime - os.time())
    local time = remaining > 0 and remaining or math.max(0, state.deadline - os.time())
    local status = ({[0]="Collected", "Expired", "Running", "Frozen", "First reward"})[state.streakState] or ""
    window.bonus.status:setText(string.format("%s  %dh %02dm\n%d jokers needed", status, math.floor(time/3600), math.floor(time/60)%60, state.jokers))
    local button = cards[state.day].claim
    button:setEnabled(not state.sent and state.dayState ~= 2 and remaining == 0 and bundles[state.day*2] ~= nil)
    button:setText(remaining > 0 and tr("Wait") or tr("Claim"))
    timer = scheduleEvent(update, 1000)
end

local function draw()
    if not window or not state then return end
    local player = g_game.getLocalPlayer()
    local premium = player:isPremium()
    window.daily.premiumInfo:setText(premium and tr("Your Premium account grants the best daily rewards.") or tr("Upgrade to unlock Premium rewards."))
    window.daily.premium:setEnabled(not premium)
    for i, card in ipairs(cards) do
        local free, paid = bundles[2*i-1], bundles[2*i]
        local list = premium and paid or free
        local reward = list and list[1]
        local kind = reward and reward[1]
        local info = tr("Day %d", i) .. "\nFree: " .. describe(free) .. "\nPremium: " .. describe(paid)
        card.tile:setTooltip(info)
        card.tile.onHoverChange = function(_, hover) if hover and window then window.daily.details:setText(info) end end
        card.tile:setOpacity(i == state.day and 1 or 0.55)
        card.tile.item:setVisible(kind == 1)
        if kind == 1 then card.tile.item:setItemId(reward[2]) end
        card.tile.kind:setText(({[2]="Prey", [3]="XP", [4]="Tokens"})[kind] or "")
        card.tile.amount:setText(reward and (kind == 3 and (reward[4] .. "%") or ("x" .. reward[4])) or "")
        card.claim:setEnabled(false)
        card.claim:setText(i < state.day and tr("Done") or tr("Locked"))
        card.claim.onClick = i == state.day and claim or nil
        if i == state.day then window.daily.details:setText(state.message ~= "" and state.message or info) end
    end
    window.bonus.streak:setText(state.streak)
    window.bonus.chance:setText(tr("Your reward streak grants a %d%% chance to gain double weapon proficiency XP.", chance[math.min(#chance,state.streak)] or 0))
    window.balances:setText(tr("Cosmetic Tokens  %d     Jokers  %d     Instant Reward Access  %d",
        player:getResourceBalance(ResourceTypes.COSMETIC_TOKENS), player:getResourceBalance(ResourceTypes.DAILYREWARD_JOKERS),
        player:getResourceBalance(ResourceTypes.DAILYREWARD_STREAK)))
    if timer then removeEvent(timer) end
    update()
end

function R.receive(data, chances)
    bundles, chance = data, chances
    draw()
end

function R.open(shrine, nextTime, day, dayState, message, jokers, deadline, streak, streakState)
    if day > 6 then return end
    if not window then
        window = g_ui.displayUI("reward1540")
        for i = 1, 7 do
            local card = g_ui.createWidget("DailyCard1540", window.daily)
            card:setMarginLeft(11 + (i-1)*71)
            cards[i] = card
        end
    end
    cancel()
    state = {shrine=shrine == 1, nextTime=nextTime, day=day+1, dayState=dayState, message=message or "",
             jokers=jokers, deadline=deadline, streak=streak, streakState=streakState}
    window.historyPanel:hide()
    window.daily:show()
    window.bonus:show()
    window.history:setText(tr("History"))
    window:show()
    g_modalManager.show(window)
    draw()
end

function R.toggle()
    if window and window:isVisible() then R.close() else g_game.sendOpenRewardWall() end
end
