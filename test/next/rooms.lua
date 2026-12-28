-- The picture rate in each room, and the time that the slowest view takes.
local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
local part, parts = tonumber(os.getenv("CM_PART") or 0), tonumber(os.getenv("CM_PARTS") or 4)
local places, seen = {}, {}
local n, frames, last, start, worst, sum, room = 0, 0, -1, nil, 0, 0, 0
T.frame = function() frames = frames + 1 end
local function tap(name, f) T.taps[#T.taps + 1] = T.space:install_read_tap(T.addr(name), T.addr(name), name, f) end
tap("_flip", function() if start then local d = T.now() - start; start = nil; n = n + 1; sum = sum + d; if d > worst then worst = d end end end)
tap("_view_frame", function() if not start then start = T.now() end end)
local list = {
  function() for a = 0xD36D, 0xF52A do
      local r, p = T.rb(T.orig(a + 1)), T.rb(T.orig(a + 2))
      if T.rb(T.orig(a)) % 64 == 18 and r > 0 and r < 34 and not seen[r] then seen[r] = true; places[#places + 1] = { r, p } end
    end
    T.press("ENTER"); return 1 end,
  function() T.press("ENTER"); return 4 end,
}
for i = 1, 33 do
  if i % parts == part then
    list[#list + 1] = function() if not places[i] then return end; room = places[i][1]; T.go(room, places[i][2]); T.set_var(29, 24); T.hold("8"); return 0.5 end
    list[#list + 1] = function() T.put_back(); n, frames, worst, sum = 0, 0, 0, 0; return 5.8 end
    list[#list + 1] = function() T.free(); T.say(string.format("room %2d: %5.1f pictures a second, view %4.1f ms, slowest %4.1f ms, %d objects", T.game("room"), n * 50 / frames, sum / math.max(n, 1) * 1000, worst * 1000, T.b("_things_n")))
      T.check("room " .. room, T.game("room") == room, T.game("room")); return 0.6 end
  end
end
T.steps(17.5, list)
