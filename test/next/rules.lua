-- Plays with keys at random and writes the state after each pass, for test/next/play.py.
-- opt.seed; opt.stage and opt.street start there (the street's top); opt.stop in seconds.
local file = io.open(out .. "passes.bin", "wb")
local seed = tonumber(opt.seed or "1")
local function rnd(k) seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF; return (seed >> 12) % k end
local function bytes(name, len) local s = {} for i = 0, len - 1 do s[#s + 1] = string.char(peek(name, i)) end return table.concat(s) end
local n, down, start = 0, {}, nil
local ways = { { "o" }, { "k" }, { "z" }, { "x" }, { "o", "z" }, { "k", "x" }, { "o" }, { "k" } }
local at = sym["passes"] & 0xFFFF
pass_tap = mem:install_write_tap(at, at, "pass", function()
  if not file or not start then return end
  n = n + 1
  file:write(bytes("keys", 1), bytes("leaving", 1), bytes("game", 47), bytes("things", 112), bytes("shots", 153), bytes("beams", 25), bytes("rnd_seed", 2), bytes("rnd_count", 4))
  local mode = peek("game")
  if mode == 0 and opt.stage and not done_stage then
    done_stage = true
    local s = tonumber(opt.street)
    local list = 0x4440 + 0xD348 - 0xD290 + 2 * s
    poke("game", F.stage, tonumber(opt.stage)); poke("game", F.street, s)
    pokew("game", F.scroll, 16); pokew("game", F.map, mem:read_u8(list) | mem:read_u8(list + 1) << 8)
  end
  if mode <= 4 and n % 6 == 0 then
    for _, k in ipairs(down) do key(k, false) end
    down = {}
    if rnd(5) > 0 then for _, k in ipairs(ways[rnd(8) + 1]) do down[#down + 1] = k end end
    if rnd(2) == 0 then down[#down + 1] = "space" end
    for _, k in ipairs(down) do key(k, true) end
  end
end)
local last = 0
frame_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if not start and now > 9 and peekw("passes") > 0 and peekw("passes") < 5 then start = now; first = peekw("passes") end
  if not start then return end
  if now > start + 3.8 and now < start + 4.4 then key("0", true) elseif not released and now > start + 4.4 then released = true; key("0", false) end
  if opt.shots and now > last + tonumber(opt.shots) then last = now; machine.video:snapshot() end
  if now > tonumber(opt.stop or "55") and file then
    file:close(); file = nil
    say("first %d, %d passes, mode %d, stage %d, %d pictures, %d late", first, n, peek("game"), peek("game", F.stage), peekw("pictures"), peekw("late"))
  end
end)
