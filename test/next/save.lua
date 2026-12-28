local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
local kept, objects
local function state() local s = {} for i = 0, 52 do s[#s + 1] = T.b("_game", i) end return table.concat(s, " ") end
local function flags() local s = 0 for a = 0xD36D, 0xF52A do s = (s * 31 + T.rb(T.orig(a))) % 1000003 end return s end
local function name(first) return
  function() T.press("I"); return 1.2 end, function() T.press(first); return 1 end, function() T.press("C"); return 0.3 end,
  function() T.press("M"); return 0.3 end, function() T.press("1"); return 0.3 end end
local a, b, c, d, e = name("S")
local f, g, h, i, j = name("L")
T.steps(17.5, {
  function() T.press("ENTER"); return 1 end, function() T.press("ENTER"); return 4.5 end,
  function() T.go(28, 224); T.press("X", 0.1); return 1.2 end,
  function() T.put_back(); T.set_var(29, 9); T.set_var(12, 3); T.wb(T.orig(0xF24D + 8 + 25), T.rb(T.orig(0xF24D + 8 + 25)) ~ 64); return 0.3 end,
  function() kept, objects = state(), flags(); return 0.1 end,
  a, b, c, d, e,
  function() T.press("ENTER"); return 1.5 end,
  function() T.say(kept); T.say(state()); T.check("the state after the save", state() == kept); T.go(1, 26); T.press("X", 0.1); return 1.2 end,
  function() T.put_back(); T.check("another room", T.game("room") == 1, T.game("room")); T.set_var(29, 3); return 0.2 end,
  f, g, h, i, j,
  function() T.press("ENTER"); return 1.5 end,
  function() T.check("the state after the load", state() == kept, T.game("room")); T.check("the objects", flags() == objects); T.say("the end of the script") end,
})
