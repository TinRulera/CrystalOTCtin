-- Run from the repository root. Exercise the exact claim path with UI stand-ins.
local function noop() end
local function widget()
    return setmetatable({
        setText = function(self, v) self.text = v end,
        setEnabled = function(self, v) self.enabled = v end,
        setVisible = function(self, v) self.visible = v end,
        show = function(self) self.visible = true end,
        hide = function(self) self.visible = false end,
        isVisible = function(self) return self.visible end,
        setTooltip = noop, setItemId = noop, setOpacity = noop, setMarginLeft = noop, destroy = noop
    }, {__index = function(t, key) local child = widget() t[key] = child return child end})
end
local w, cards, requests = widget(), {}, {}
g_ui = {
    displayUI = function() return w end,
    createWidget = function() local c = widget() cards[#cards+1] = c return c end
}
g_modalManager = {show=noop, hide=noop}
ResourceTypes = {DAILYREWARD_STREAK=20, DAILYREWARD_JOKERS=21, COSMETIC_TOKENS=89}
local player = {isPremium=function() return true end, getResourceBalance=function() return 2 end}
g_game = {getLocalPlayer=function() return player end, requestOpenRewardHistory=noop,
    requestGetRewardDaily=function(token, items) assert(next(items)==nil) requests[#requests+1]=token end}
scheduleEvent, removeEvent, tr = noop, noop, string.format
local confirmation
displayGeneralBox = function(_, _, buttons) confirmation = buttons return widget() end
dofile("modules/game_rewardwall/reward1540.lua")
local data = {}
for i=1,7 do
    data[2*i-1] = {{1, 3031, "gold", 5}}
    data[2*i] = {{4, 0, "", 3}, {3, 30, "", 50}, {2, 0, "", 1}}
end
Rewards1540.receive(data, {1, 2, 3})
Rewards1540.open(1, 0, 0, 0, "", 0, 0, 5, 2)
assert(#cards==7 and cards[1].claim.enabled and not cards[2].claim.enabled)
assert(cards[1].tile.amount.text=="x3")
cards[1].claim.onClick()
cards[1].claim.onClick()
assert(#requests==1 and requests[1]==0)
Rewards1540.open(0, 0, 6, 0, "", 0, 0, 0, 4)
cards[7].claim.onClick()
assert(#requests==1)
confirmation[1].callback()
assert(#requests==2 and requests[2]==1)
Rewards1540.open(1, 0, 3, 2, "Unavailable", 0, 0, 4, 0)
assert(not cards[4].claim.enabled)
Rewards1540.history()
assert(w.historyPanel.visible and not w.daily.visible)
Rewards1540.reset()
print("reward_1540_test: ok")
