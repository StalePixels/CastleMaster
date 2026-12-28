-- A pass is 16 steps of 1/50 s, at both rates.
local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
local io = manager.machine.devices[":maincpu"].spaces["io"]
local hz = os.getenv("CM_HZ") or "50"
local start, passes = nil, 0
T.steps(9, {
  function() io:write_u8(0x243B, 5); local v = io:read_u8(0x253B); io:write_u8(0x253B, hz == "60" and (v | 4) or (v & ~4)); return 8.5 end,
  function() T.press("ENTER"); return 1 end, function() T.press("ENTER"); return 5 end,
  function() T.check("the rate that the game sees", T.b("system_c__is_60") == (hz == "60" and 1 or 0), T.b("system_c__is_60"))
    T.taps[#T.taps + 1] = T.space:install_read_tap(T.addr("play_c__picture_now"), T.addr("play_c__picture_now"), "pass", function()
      if not start then start = T.now() elseif T.now() - start > passes * 0.2 + 0.1 then passes = passes + 1; T.last = T.now() end end)
    T.hold("X"); return 6 end,
  function() T.free(); local each = (T.last - start) / passes; T.check("a pass of 0.32 s", each >= 0.31 and each <= 0.335, string.format("%.3f", each)) end,
})
