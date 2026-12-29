-- Plays the script VIEW_SCRIPT for the test program of the view. Its lines:
--   P addr hex    writes bytes, in main memory
--   G n           asks for drawing n and waits for it
--   S             saves the picture that was drawn last: 32K
--   D page offset length    saves bytes of RAM
--   W page offset hex       writes bytes of RAM
--   R number      saves the byte of a NextReg
--   Z             makes rows 0 to 127 of the hidden buffer black
-- What it saves goes to VIEW_OUT, one after the other, and the time of each
-- drawing in seconds to VIEW_OUT.time.
-- `done` gets 0xA5 when the program is ready and 0x5A after each drawing. The
-- loader writes there too, before that.
-- VIEW_PROBES can have addresses with commas between them: each time the
-- program runs the code at one of them, VIEW_OUT.time gets a line with it.
local pinesy = ...
local cpu = manager.machine.devices[":maincpu"]
local space = cpu.spaces["program"]
local env = function(n) return tonumber(os.getenv(n), 16) end
local ask, done, mark, hidden = env("VIEW_ASK"), env("VIEW_DONE"), env("VIEW_MARK"), env("VIEW_HIDDEN")
local out = io.open(os.getenv("VIEW_OUT"), "wb")
local times = io.open(os.getenv("VIEW_OUT") .. ".time", "w")
local ram = emu.item(manager.machine.devices[":ram"].items["0/m_pointer"])
local lines = {}
for l in io.lines(os.getenv("VIEW_SCRIPT")) do lines[#lines + 1] = l end
local at, start = 1, 0

local function step()
  while at <= #lines do
    local l = lines[at]
    at = at + 1
    local k = l:sub(1, 1)
    if k == "P" then
      local a, h = l:match("^P (%x+) (%x+)$")
      a = tonumber(a, 16)
      for b in h:gmatch("%x%x") do
        space:write_u8(a, tonumber(b, 16))
        a = a + 1
      end
    elseif k == "G" then
      space:write_u8(ask, tonumber(l:sub(3)))
      return
    elseif k == "S" then
      local bank = space:read_u8(hidden) == 9 and 24 or 9
      out:write(pinesy.ram_read(0x40000 + bank * 0x4000, 0x8000))
    elseif k == "D" then
      local p, o, n = l:match("^D (%d+) (%d+) (%d+)$")
      out:write(pinesy.ram_read(0x40000 + p * 0x2000 + o, tonumber(n)))
    elseif k == "W" then
      local p, o, h = l:match("^W (%d+) (%d+) (%x+)$")
      local a = 0x40000 + p * 0x2000 + o
      for b in h:gmatch("%x%x") do
        ram:write(a, tonumber(b, 16))
        a = a + 1
      end
    elseif k == "R" then
      local io = cpu.spaces["io"]
      local old = io:read_u8(0x243B)
      io:write_u8(0x243B, tonumber(l:sub(3)))
      out:write(string.char(io:read_u8(0x253B)))
      io:write_u8(0x243B, old)
    elseif k == "Z" then
      local a = 0x40000 + space:read_u8(hidden) * 0x4000
      for i = 0, 0x7FFF do ram:write(a + i, 0) end
    end
  end
  out:flush()
  times:write("end\n")
  times:flush()
  manager.machine:exit()
end

view_marks = space:install_write_tap(mark, mark, "mark", function(o, d, m)
  local t = manager.machine.time:as_double()
  if d == 1 then start = t end
  if d == 2 then times:write(string.format("%.7f\n", t - start)) times:flush() end
end)
view_done = space:install_write_tap(done, done, "done", function(o, d, m)
  if (d == 0xA5 and at == 1) or (d == 0x5A and at > 1) then step() end
end)

view_probes = {}
for a in (os.getenv("VIEW_PROBES") or ""):gmatch("%x+") do
  local n = tonumber(a, 16)
  view_probes[#view_probes + 1] = space:install_read_tap(n, n, "probe", function(o, d, m)
    if at > 1 and cpu.state["PC"].value == n then
      times:write(string.format("@%s %.7f\n", a, manager.machine.time:as_double() - start))
    end
  end)
end
