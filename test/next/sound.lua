local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
local n, first, last, was = 0, nil, nil, 0
T.taps[#T.taps + 1] = manager.machine.devices[":maincpu"].spaces["io"]:install_write_tap(0, 0xFFFF, "speaker", function(port, data)
  if port % 256 == 0xFE and (data & 16) ~= was then was = data & 16; n = n + 1; last = T.now(); first = first or last end end)
-- a sound's number, its changes, and its length in ms at 3.5 MHz (test/sound)
local function heard(what, changes, ms)
  T.check(string.format("sound %s has %d changes", what, changes), math.abs(n - changes) <= 2, n)
  T.check(string.format("sound %s takes %d ms", what, ms), first and math.abs((last - first) * 1000 - ms) < ms * 0.03 + 3, first and string.format("%.0f", (last - first) * 1000))
end
local function fresh() n, first, last = 0, nil, nil end
T.steps(17.5, {
  function() fresh(); T.press("2"); return 0.5 end,
  function() heard("3, a key of the menu", 28, 33); T.press("ENTER"); return 1 end,
  function() T.press("ENTER"); return 2.2 end,
  function() fresh(); return 2.6 end,
  function() heard("7, the gate is up", 912, 471); fresh(); T.press("0"); return 1.6 end,
  function() T.check("a throw is 5 and 4", n >= 480 and n <= 490, n); T.go(28, 224); T.press("X", 0.1); return 0.05 end,
  function() T.put_back(); return 1.2 end,
  function() fresh(); T.hold("O"); return 3 end,
  function() T.free(); T.check("at most 13 bumps a second", n < 13 * 28 * 3, n) end,
})
