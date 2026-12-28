local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
T.steps(68, { function() T.press("ENTER"); return 1 end, function() T.press("ENTER"); return 4 end,
  function() T.check("the game starts after the download", T.game("room") == 1, T.game("room")) end })
