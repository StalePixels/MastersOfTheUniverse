-- Goes to the parts of the game and saves pictures. opt.go is a list of time:stage:street, or
-- time:street:n for the street behind the exit of street n, time:end:chords for the end of the flight, in seconds from the first pass. opt.at has the pictures.
-- opt.keys as in look.lua. opt.chords sets how many he has.
local at, presses, go = {}, {}, {}
for t in (opt.at or "1"):gmatch("[%d.]+") do at[#at + 1] = tonumber(t) end
for t, k, d in (opt.keys or ""):gmatch("([%d.]+):(%w+):([%d.]+)") do presses[#presses + 1] = { tonumber(t), k, tonumber(d) } end
for t, s, n in (opt.go or ""):gmatch("([%d.]+):(%w+):(%d+)") do go[#go + 1] = { tonumber(t), s, tonumber(n) } end
local start
frame_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if not start then
    if now > 9 and peekw("passes") > 0 and peekw("passes") < 40 then start = now; say("first pass at %.2f", now) end
    return
  end
  local t = now - start
  for _, p in ipairs(presses) do
    if not p.on and t >= p[1] then p.on = true; key(p[2], true) elseif p.on and not p.off and t >= p[1] + p[3] then p.off = true; key(p[2], false) end
  end
  if go[1] and t >= go[1][1] then
    local g = table.remove(go, 1)
    if g[2] == "end" then pokew("game", F.flight_left, 3); poke("game", F.chords, g[3])
    elseif g[2] == "hits" then poke("game", 39, g[3])
    elseif g[2] == "push" then poke("things", 48, g[3]); poke("things", 64, g[3])      -- the rival's place
    elseif g[2] == "staff" then poke("game", F.staff, g[3])
    else
      local list = 0x4440 + 0xD348 - 0xD290 + 2 * g[3]
      if g[2] ~= "street" then poke("game", F.stage, tonumber(g[2])) end
      poke("game", F.street, g[3]); pokew("game", F.scroll, 16)
      if g[2] == "street" then poke("game", 35, 255) end       -- he goes out at the side
      pokew("game", F.map, mem:read_u8(list) | mem:read_u8(list + 1) << 8)
    end
  end
  if at[1] and t >= at[1] then
    table.remove(at, 1); machine.video:snapshot()
    say("%.2f pc %04x mode %d stage %d fight %d street %d scroll %d passes %d late %d hits %d staff %d chords %d hero %d,%d", t, cpu.state["PC"].value, peek("game"), peek("game", 8), peek("game", 11), peek("game", 1),
      peekw("game", 2), peekw("passes"), peekw("late"), peek("game", 39), peek("game", 22), peek("game", 23), peek("things"), peek("things", 1))
  end
end)
