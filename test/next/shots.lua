local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
local function put(o, v) T.set("_game", v % 256, o); T.set("_game", v // 256, o + 1) end
local list = { function() T.press("ENTER"); return 1 end, function() T.press("ENTER"); return 7 end }
-- room, place, x, z in units, eyes, yaw before a turn of 10 degrees to the right
for _, s in ipairs{ { 21, 174, 60, 18, 40, 70 }, { 6, 215, 100, 100, 30, 41 }, { 18, 175, 110, 100, 36, 43 }, { 14, 215, 112, 20, 26, 57 },
  { 2, 1, 86, 92, 4, 43 }, { 16, 214, 20, 110, 40, 25 }, { 7, 164, 110, 30, 26, 58 } } do
  list[#list + 1] = function() T.go(s[1], s[2]); T.press("X", 0.1); return 1.4 end
  list[#list + 1] = function() T.put_back(); put(0, s[3] * 64); put(4, s[4] * 64); put(2, s[5] * 64); T.set("_game", 0, 6); T.set("_game", s[6], 7); T.press("X", 0.1); return 3.1 end
end
T.steps(17.5, list)
