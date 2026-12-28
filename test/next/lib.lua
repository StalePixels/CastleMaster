-- What the scenarios share: the program's variables by name, and checks.
-- A scenario starts with: local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
return function(pinesy)
  local T, map, jobs = {}, {}, {}
  for l in io.lines(os.getenv("CM_MAP")) do
    local n, a, s = l:match("^([%w_]+)%s+= %$(%x+) ; addr, %a+, %w*, [%w_]*, ([%w_]*),")
    if n then map[n] = { tonumber(a, 16) % 65536, s } end
  end
  local main = { [0] = 0, 1, 10, 11, 4, 5, 0, 1 }
  T.ram = emu.item(manager.machine.devices[":ram"].items["0/m_pointer"])
  T.space = manager.machine.devices[":maincpu"].spaces["program"]
  -- the place of a variable in RAM
  function T.where(name, ofs)
    local m = map[name] or error("the map has no " .. name)
    local a, bank, half = m[1] + (ofs or 0), m[2]:match("BANK_(%d+)_?([LH]?)")
    local page = bank and 2 * bank + (half == "H" and 1 or half == "L" and 0 or (a - 0xC000) // 0x2000) or main[a // 0x2000]
    return 0x40000 + page * 0x2000 + a % 0x2000
  end
  function T.addr(name) return (map[name] or error("the map has no " .. name))[1] end
  -- the original's memory, in pages 48 to 52
  function T.orig(a) return 0x40000 + 48 * 0x2000 + a - 0x6800 end
  function T.rb(place) return pinesy.ram_read(place, 1):byte() end
  function T.wb(place, v) T.ram:write(place, v) end
  function T.b(name, ofs) return T.rb(T.where(name, ofs)) end
  function T.w(name, ofs)
    local p = T.where(name, ofs)
    local v = T.rb(p) + 256 * T.rb(p + 1)
    return v > 32767 and v - 65536 or v
  end
  function T.set(name, v, ofs) T.wb(T.where(name, ofs), v) end
  -- the state: game_t
  T.G = { x = 0, y = 2, z = 4, pitch = 6, yaw = 7, tall = 8, room = 9, vars = 21 }
  function T.game(f) local o = T.G[f]; return o < 6 and T.w("_game", o) or T.b("_game", o) end
  function T.var(n) return T.b("_game", T.G.vars + n - 1) end
  function T.set_var(n, v) T.set("_game", v, T.G.vars + n - 1) end
  function T.now() return manager.machine.time:as_double() end
  function T.say(s) print(string.format("harness: probe %.2f %s", T.now(), s)) end
  function T.check(what, ok, found)
    print(string.format("harness: expect %s, found %s: %s", what, tostring(found == nil and ok or found), ok and "MATCH" or "DIFFERENT"))
  end
  function T.at(t, f) jobs[#jobs + 1] = { t, f } end
  -- a list of steps: each is a function that gives the seconds to the next one
  function T.steps(t, list)
    local i = 1
    local function go() local f = list[i]; i = i + 1; if f then local d = f(); if d then T.at(T.now() + d, go) end end end
    T.at(t, go)
  end
  T.keep = emu.add_machine_frame_notifier(function()
    local t = T.now()
    for i = #jobs, 1, -1 do if t >= jobs[i][1] then local f = jobs[i][2]; table.remove(jobs, i); f() end end
    if T.frame then T.frame(t) end
  end)
  -- keys that the script holds: the ports of the Spectrum's rows
  local rows, at = {}, { "CZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "ELKJH", "_$MNB" }
  for r, cs in ipairs(at) do for c = 1, 5 do rows[cs:sub(c, c)] = { r - 1, c - 1 } end end
  rows.CAPS, rows.ENTER, rows.SPACE = { 0, 0 }, { 6, 0 }, { 7, 0 }
  rows.C = { 0, 3 }
  local held = {}
  T.taps = {}
  T.taps[1] = manager.machine.devices[":maincpu"].spaces["io"]:install_read_tap(0x0000, 0xFFFF, "keys", function(port, data)
    if port % 256 ~= 0xFE then return end
    for _, k in pairs(held) do if (port >> (8 + k[1])) % 2 == 0 then data = data & ~(1 << k[2]) end end
    return data
  end)
  function T.hold(k) held[k] = rows[k] or error("no key " .. k) end
  function T.free(k) if k then held[k] = nil else held = {} end end
  function T.press(k, d) T.hold(k); T.at(T.now() + (d or 0.1), function() T.free(k) end) end
  -- to a place of a room: the common script that runs each ten seconds becomes a go-to
  function T.go(room, place)
    local db = 0xD29B
    local a = db + T.rb(T.orig(db + 0x44)) + 256 * T.rb(T.orig(db + 0x45)) + 1
    for _ = 1, 3 do a = a + 1 + T.rb(T.orig(a)) end
    local n = T.rb(T.orig(a))
    if not T.saved then T.saved = {}; for i = 1, n do T.saved[i] = T.rb(T.orig(a + i)) end end
    for i = 1, n do T.wb(T.orig(a + i), i == 1 and 0x12 or i == 2 and room or i == 3 and place or 0) end
    T.put_back = function() for i = 1, n do T.wb(T.orig(a + i), T.saved[i]) end end
  end
  return T
end
