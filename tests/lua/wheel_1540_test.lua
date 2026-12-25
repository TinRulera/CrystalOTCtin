-- Run from the repository root with LuaJIT.
local function loadSource(file)
    local f = assert(io.open(file, "rb"))
    local source = f:read("*a"):gsub("^\239\187\191", "")
    f:close()
    assert(loadstring(source, "@" .. file))()
end

local version = 1540
g_game = { getClientVersion = function() return version end }
WheelOfDestiny = {pointInvested={}, equipedGems={}, atelierGems={}, vocationId=5}
loadSource("modules/game_wheel/classes/bonus.lua")
loadSource("modules/game_wheel/classes/icons.lua")
loadSource("modules/game_wheel/classes/vessels1540.lua")
loadSource("modules/game_wheel/classes/gematelier.lua")
loadSource("modules/corelib/base64.lua")
local v, wheel = Vessels1540, WheelOfDestiny
v.configure()
assert(v.unlocked() == 0)
assert(not v.change({gemID=3, gemType=0}, false))
for i = 1, 36 do wheel.pointInvested[i] = WheelBonus[i-1].maxPoints end
assert(v.unlocked() == 8)
for _, value in ipairs(v.progress()) do assert(value == 125) end
for i, tier in ipairs({0,1,2,0,2,1,2,2}) do
    local gem = {gemID=(i-1)*512, gemType=tier, lesserBonus=i, regularBonus=2, supremeBonus=3}
    wheel.atelierGems[i] = gem
    wheel.equipedGems = assert(v.change(gem, false))
    assert(wheel.equipedGems[i] == gem.gemID)
    assert(not v.change(gem, false))
end
assert(not v.change({gemID=42, gemType=2}, false))
wheel.equipedGems = v.change(wheel.atelierGems[4], true)
assert(wheel.equipedGems[4] == -1 and wheel.equipedGems[8] == 3584)
-- Test the preset layout without requiring an engine. The zlib binding is tested separately.
wheelPresetCodec = function(bytes) return bytes end
local code = v.encode(wheel)
assert(code:sub(1,2) == "M1")
local bytes = base64.decode((code:sub(3):gsub("-", "+"):gsub("_", "/")))
assert(#bytes == 60 and bytes:byte(37) == 1 and bytes:byte(46) == 255)
local preset = v.decode(bytes)
for i = 1,8 do assert(preset.equipedGems[i] == wheel.equipedGems[i]) end
assert(next(v.decode(bytes:sub(2))) == nil)
version = 1530
v.configure()
assert(WheelBonus[2].conviction == "vessel")
print("wheel_1540_test: ok")
