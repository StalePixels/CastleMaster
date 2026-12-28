-- For each function of the view: the time from its call to the next one of the list,
-- for each picture, and in the slowest picture alone.
local T = dofile(os.getenv("CM_LUA") .. "/lib.lua")(...)
local names = { "view_c__camera_set", "_sky_fill", "_order_make", "view_c__box_draw", "view_c__rect_draw", "view_c__taper_draw",
  "view_c__flat_draw", "_point", "_column", "_clip_edge", "view_c__poly_make", "_poly_put", "view_c__clip", "_project", "view_c__poly_back",
  "view_c__poly_done", "_poly_fill", "fast_c_pf_rows", "fast_c_pf_exit" }
local acc, calls, pics, this, that, t0, prev, begin = {}, {}, 0, {}, {}, 0, nil, 0
local worst, worst_acc, on = 0, {}, false
local function step(n)
  local t = T.now()
  if prev then this[prev] = (this[prev] or 0) + t - t0 end
  prev, t0 = n, t
end
local function tap(name, f) T.taps[#T.taps + 1] = T.space:install_read_tap(T.addr(name), T.addr(name), name, f) end
local list = {
  function() T.press("ENTER"); return 1 end, function() T.press("ENTER"); return 4 end,
  function() T.go(tonumber(os.getenv("CM_ROOM")), tonumber(os.getenv("CM_PLACE"))); T.hold("8"); return 0.6 end,
  function() T.put_back()
    tap("_view_draw", function() on, begin, prev, this, that = true, T.now(), nil, {}, {} end)
    tap("_flip", function() if not on then return end; step(nil); on = false; pics = pics + 1
      for k, v in pairs(this) do acc[k] = (acc[k] or 0) + v end
      for k, v in pairs(that) do calls[k] = (calls[k] or 0) + v end
      if T.now() - begin > worst then worst = T.now() - begin; worst_acc = { this, that, T.game("yaw"), T.w("_cam", 6) } end end)
    for _, n in ipairs(names) do tap(n, function() if on then step(n); that[n] = (that[n] or 0) + 1 end end) end
    return tonumber(os.getenv("CM_WAIT") or 6) end,
  function() T.free(); on = false
    T.say(string.format("room %d, %d pictures; the slowest %.1f ms at camera yaw %d", T.game("room"), pics, worst * 1000, worst_acc[4]))
    table.sort(names, function(a, b) return (acc[a] or 0) > (acc[b] or 0) end)
    for _, n in ipairs(names) do T.say(string.format("%-22s %6.2f ms %5.1f calls   slowest: %6.2f ms %4d calls", n, (acc[n] or 0) * 1000 / pics, (calls[n] or 0) / pics, (worst_acc[1][n] or 0) * 1000, worst_acc[2][n] or 0)) end
  end,
}
T.steps(17.5, list)
