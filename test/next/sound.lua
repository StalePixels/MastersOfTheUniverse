-- Lists the registers of the first AY in the menu each opt.step seconds, and the times between
-- changes of the speaker after a shot, in T-states of 3.5 MHz. It reads what the program writes
-- to the ports, so it needs no sound.
local io_space = cpu.spaces["io"]
local start, chip, reg, regs, last_edge, edges, level, lastp = nil, 3, 0, {}, nil, {}, 0, 0
tap_reg = io_space:install_write_tap(0xFFFD, 0xFFFD, "reg", function(o, d) if d >= 0xFC then chip = d & 3 else reg = d end end)
tap_val = io_space:install_write_tap(0xBFFD, 0xBFFD, "val", function(o, d) if chip == 3 then regs[reg] = d end end)
tap_spk = io_space:install_write_tap(0x00FE, 0x00FE, "spk", function(o, d) end, 0)
local function spk(o, d)
  if (o & 1) == 0 and (d & 0x10) ~= level then
    level = d & 0x10
    local t = machine.time:as_double()
    if last_edge then edges[#edges + 1] = math.floor((t - last_edge) * 3500000 + 0.5) end
    last_edge = t
  end
end
tap_all = io_space:install_write_tap(0x0000, 0xFFFF, "all", spk)
local shown = false
frame_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if not start then
    if now > 9 and peekw("passes") > 0 and peekw("passes") < 40 then start = now end
    return
  end
  local t = now - start
  if t > 2 and t < 12 and now > lastp + tonumber(opt.step or "0.12") then
    lastp = now
    local s = {}
    for r = 0, 10 do s[#s + 1] = string.format("%d", regs[r] or 0) end
    say("ay %.3f %s", t, table.concat(s, " "))
  end
  if t > 12 and t < 12.4 then key("0", true) elseif t > 12.4 and t < 12.6 then key("0", false) end
  if t > 14 and t < 14.05 then edges = {}; last_edge = nil end
  if t > 14.2 and t < 14.4 then key("space", true) elseif t > 14.4 and t < 14.6 then key("space", false) end
  if t > 14.6 and not shown then shown = true; say("speaker %s", table.concat(edges, " ")) end
end)
