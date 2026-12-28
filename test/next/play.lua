local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
local x, z, yaw, aim
T.steps(17.5, {
  function() T.press("2"); return 0.5 end,
  function() T.press("ENTER"); return 1 end,
  function() T.check("the princess", T.b("_game", 21 + 3) == 128, T.b("_game", 21 + 3)); T.press("3"); return 0.5 end,
  function() T.check("the Kempston joystick", T.b("_joystick") == 2, T.b("_joystick")); T.press("1"); return 0.4 end,
  function() T.press("ENTER"); return 4.5 end,
  function() T.check("the first room", T.game("room") == 1, T.game("room")); T.check("strength", T.var(29) == 16, T.var(29))
    x, z = T.game("x"), T.game("z"); T.press("O", 1.4); return 2.4 end,
  -- a step of 240 is 153 on x and -184 on z at yaw 28
  function() local n = (T.game("x") - x) / 153; T.check("whole steps forward", n >= 4 and n <= 6 and T.game("z") - z == -184 * n, n)
    yaw = T.game("yaw"); T.press("Z", 0.1); return 0.8 end,
  function() T.check("a turn of 10 degrees left", T.game("yaw") == yaw - 2, T.game("yaw")); T.hold("CAPS"); T.press("X", 0.1); return 0.9 end,
  function() T.free(); T.check("a quarter turn right", T.game("yaw") == yaw + 16, T.game("yaw")); T.press("L"); return 0.8 end,
  function() T.check("looks down", T.game("pitch") == 2, T.game("pitch")); T.press("F"); return 0.8 end,
  function() T.check("looks ahead", T.game("pitch") == 0, T.game("pitch")); T.press("C"); return 1 end,
  function() T.check("crawls", T.game("tall") == 1 and T.var(30) == 0, T.game("tall")); T.press("R"); return 1 end,
  function() T.check("runs", T.game("tall") == 2 and T.var(30) == 2, T.var(30)); T.press("SPACE"); return 0.4 end,
  function() T.check("the pointer is on", T.b("_aiming") == 1, T.b("_aiming")); T.press("X", 0.4); return 0.8 end,
  function() aim = T.b("_aim_x"); T.check("the pointer went right", aim > 110, aim); T.press("0"); return 1 end,
  function() T.press("SPACE"); return 0.4 end,
  function() T.check("the pointer is off", T.b("_aiming") == 0, T.b("_aiming")); T.press("I"); return 1.5 end,
  function() T.press("Q"); return 4 end,
  function() T.check("the game is over", T.b("_over") == 6, T.b("_over")); T.press("ENTER"); return 1.5 end,
  function() T.say("the end of the script") end,
})
