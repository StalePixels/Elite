-- Plays the game by a script, for game.py. The lines of the script, by time:
--   T down KEY | T up KEY | T poke ADDRESS HEX | T snap | T when ADDRESS VALUE STOP
-- `when` stops the clock of the script until the byte has the value. ADDRESS is
-- hex, in main memory. It logs the watched variables whenever one changes.
local pinesy = ...
local cpu = manager.machine.devices[":maincpu"]
local space = cpu.spaces["program"]
local folder = os.getenv("GAME_OUT")
local out = io.open(folder .. "/log.txt", "w")
local keys = {}
local rows = {
  [0] = {"CAPS", "Z", "X", "C", "V"}, {"A", "S", "D", "F", "G"}, {"Q", "W", "E", "R", "T"},
  {"1", "2", "3", "4", "5"}, {"0", "9", "8", "7", "6"}, {"P", "O", "I", "U", "Y"},
  {"ENTER", "L", "K", "J", "H"}, {"SPACE", "SYM", "M", "N", "B"},
}
for line = 0, 7 do
  for _, field in pairs(manager.machine.ioport.ports[":LINE" .. line].fields) do
    for bit, name in ipairs(rows[line]) do
      if field.mask == 1 << (bit - 1) then keys[name] = field end
    end
  end
end

-- Main memory is always there: pages 10, 11, 4, 5, 0 and 1 from 0x4000.
local pages = {10, 11, 4, 5, 0, 1}
local function read(a, n)
  local p = pages[(a >> 13) - 1]
  return pinesy.ram_read(0x40000 + p * 0x2000 + (a & 0x1fff), n)
end

local script, watch = {}, {}
for l in io.lines(folder .. "/script.txt") do
  local w = {}
  for x in l:gmatch("%S+") do w[#w + 1] = x end
  if w[1] == "watch" then
    watch[#watch + 1] = {name = w[2], at = tonumber(w[3], 16), size = tonumber(w[4])}
  else
    script[#script + 1] = w
  end
end

local regs = manager.machine.devices[":regs_map"].spaces["program"]
-- With GAME_60 the machine shows 60 frames a second, before the game starts.
local sixty = os.getenv("GAME_60") == "1"

-- Pictures: each write to hidden_bank is a flip.
local flips, second, rates = 0, 0, {}
if os.getenv("GAME_FLIP") then
  local a = tonumber(os.getenv("GAME_FLIP"), 16)
  game_tap = space:install_write_tap(a, a, "flips", function() flips = flips + 1 end)
end

local at, zero, i, waits, last, snaps = 0, 0, 1, nil, "", 0
local function step()
  local now = manager.machine.time:as_double()
  if sixty and now > 9 then
    regs:write_u8(5, regs:read_u8(5) | 4)
    sixty = false
  end
  if waits then
    if read(waits.at, 1):byte() ~= waits.value then
      if now > waits.stop then
        out:write(string.format("%.3f STUCK at line %d\n", now, i - 1)) out:flush()
        manager.machine:exit()
      end
      zero = now - at
    else
      waits = nil
      out:write(string.format("%.3f the script goes on at %.2f\n", now, at))
    end
  end
  while not waits and script[i] and now - zero >= tonumber(script[i][1]) do
    local w = script[i]
    at = tonumber(w[1])
    i = i + 1
    if w[2] == "down" then keys[w[3]]:set_value(1)
    elseif w[2] == "up" then keys[w[3]]:clear_value()
    elseif w[2] == "poke" then
      local a = tonumber(w[3], 16)
      for b in w[4]:gmatch("%x%x") do space:write_u8(a, tonumber(b, 16)) a = a + 1 end
    elseif w[2] == "snap" then
      snaps = snaps + 1
      manager.machine.screens[":screen"]:snapshot(string.format("game-%02d.png", snaps))
    elseif w[2] == "end" then
      out:write("pictures in each second of the script: " .. table.concat(rates, " ") .. "\n")
      out:write(string.format("%.3f END\n", now)) out:flush()
      manager.machine:exit()
    elseif w[2] == "when" then
      waits = {at = tonumber(w[3], 16), value = tonumber(w[4]), stop = now + tonumber(w[5] or 20)}
    end
  end
  if math.floor(now) ~= second then
    if zero > 0 then rates[#rates + 1] = string.format("%.0f:%d", now - zero, flips) end
    second, flips = math.floor(now), 0
  end
  local text = {}
  for _, v in ipairs(watch) do
    text[#text + 1] = v.name .. "=" .. read(v.at, v.size):gsub(".", function(c)
      return string.format("%02x", c:byte()) end)
  end
  text = table.concat(text, " ")
  if text ~= last then
    out:write(string.format("%.3f pc=%04x %s\n", now, cpu.state["PC"].value, text))
    out:flush()
    last = text
  end
end
game_step = emu.add_machine_frame_notifier(step)
