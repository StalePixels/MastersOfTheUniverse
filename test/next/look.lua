-- Snapshots and key presses. Times are in seconds from the first pass of the program.
--   at=1,2.5   keys=1:0:0.3,4:z:2 (when:key:how long)   set=5:stage:1,5:minutes:8 (fields of game)
local at, presses, sets = {}, {}, {}
for t in (opt.at or "1"):gmatch("[%d.]+") do at[#at + 1] = tonumber(t) end
for t, k, d in (opt.keys or ""):gmatch("([%d.]+):(%w+):([%d.]+)") do presses[#presses + 1] = { tonumber(t), k, tonumber(d) } end
for t, f, v in (opt.set or ""):gmatch("([%d.]+):([%w_]+):(%w+)") do sets[#sets + 1] = { tonumber(t), f, tonumber(v) } end
local start, last, lastp = nil, 0, 0
frame_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if not start then
    if now > 9 and peekw("passes") > 0 and peekw("passes") < 40 then start = now; say("first pass at %.2f", now) end
    if now > 9 and now - last > 5 then last = now; say("%.1f pc %04x", now, cpu.state["PC"].value) end
    return
  end
  local t = now - start
  for _, p in ipairs(presses) do
    if not p.on and t >= p[1] then p.on = true; key(p[2], true) elseif p.on and not p.off and t >= p[1] + p[3] then p.off = true; key(p[2], false) end
  end
  for _, s in ipairs(sets) do
    if not s.on and t >= s[1] then s.on = true
      if s[2] == "scroll" or s[2] == "map" or s[2] == "flight_left" then pokew("game", F[s[2]], s[3]) else poke("game", F[s[2]], s[3]) end
    end
  end
  if at[1] and t >= at[1] then
    table.remove(at, 1); machine.video:snapshot()
    say("%.2f pc %04x mode %d street %d scroll %d passes %d pictures %d late %d sword %d clock %d%d%d hero %d,%d pic %04x", t, cpu.state["PC"].value, peek("game"), peek("game", 1),
      peekw("game", 2), peekw("passes"), peekw("pictures"), peekw("late"), peek("game", 21), peek("game", 14), peek("game", 15), peek("game", 16), peek("things"), peek("things", 1), peekw("things", 4))
  end
end)
