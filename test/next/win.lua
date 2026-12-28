local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
local function put(o, v) T.set("_game", v % 256, o); T.set("_game", v // 256, o + 1) end
T.steps(17.5, {
  function() T.press("ENTER"); return 1 end, function() T.press("ENTER"); return 4.5 end,
  function() T.go(16, 214); T.press("X", 0.1); return 1.2 end,
  function() T.put_back(); T.check("the Magister's room", T.game("room") == 16, T.game("room"))
    T.set_var(31, 10); T.set_var(29, 24); put(0, 90 * 64); put(4, 58 * 64 + 32); T.set("_game", 16, 7); return 0.2 end,
  function() T.press("X", 0.1); return 0.8 end,
  -- the lock is 32 units ahead and 15 lower
  function() T.check("looks at the door", T.game("yaw") == 18, T.game("yaw")); T.set("_aiming", 1); T.set("_aim_x", 96); T.set("_aim_y", 4); return 0.1 end,
  function() T.press("A"); return 1 end,
  function() T.check("the lock is open", T.b("_touched") == 11 or T.b("_touched_at") == 11, T.b("_touched_at")); T.set("_aiming", 0); T.hold("O"); return 2.4 end,
  function() T.free(); T.say("room " .. T.game("room") .. " at " .. T.game("x") .. " " .. T.game("y") .. " " .. T.game("z") .. " strength " .. T.var(29) .. " over " .. T.b("_over")); return 18 end,
  function() T.check("the game is won", T.b("_over") == 5, T.b("_over")); T.press("ENTER"); return 2 end,
  function() T.say("the end of the script") end,
})
