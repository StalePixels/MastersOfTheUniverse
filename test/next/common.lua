local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local function say(...) print("probe: " .. string.format(...)) end
-- A variable in main memory, by its name in C.
local function peek(name, at) return mem:read_u8((sym[name] & 0xFFFF) + (at or 0)) end
local function peekw(name, at) return peek(name, at) | peek(name, (at or 0) + 1) << 8 end
local function poke(name, at, v) mem:write_u8((sym[name] & 0xFFFF) + at, v) end
local function pokew(name, at, v) poke(name, at, v & 255); poke(name, at + 1, v >> 8) end
-- Fields of `game`, as in src/rules/rules.h.
local F = { mode = 0, street = 1, scroll = 2, speed = 4, map = 6, stage = 8, flight = 9, store = 10, fight = 11, flight_left = 12,
            minutes = 14, tens = 15, units = 16, colon = 17, tick = 18, late = 19, lives = 20, sword = 21, staff = 22, chords = 23,
            stun = 24, score = 25, drift = 33 }
local keymap = {}
for tag, port in pairs(machine.ioport.ports) do
  for n, field in pairs(port.fields) do keymap[(n:match("^%S+") or n):lower()] = field end
end
local function key(c, on)
  local f = keymap[c]
  if not f then say("no key %s", c) return end
  if on then f:set_value(1) else f:clear_value() end
end
-- opt.hz=60 changes the video before the program starts.
if opt.hz == "60" then
  local io_space, done = cpu.spaces["io"], false
  hz_hook = emu.add_machine_frame_notifier(function()
    if done or machine.time:as_double() < 9 then return end
    done = true
    local was = io_space:read_u8(0x243B)
    io_space:write_u8(0x243B, 5)
    io_space:write_u8(0x253B, io_space:read_u8(0x253B) | 4)
    io_space:write_u8(0x243B, was)
  end)
end
