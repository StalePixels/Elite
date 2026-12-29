-- Logs what the sound does to the machine, for compare.py. SOUND_OUT gets lines
-- of a letter, a time in seconds and a value:
--   S stage   M mark   L, C, R a write to a DAC: left, both, right
--   A register * 256 + value, of the AY   V 1 at 60 Hz
-- It ends the run at stage 20, and writes the lengths of the tables.
local cpu = manager.machine.devices[":maincpu"]
local program, ports = cpu.spaces["program"], cpu.spaces["io"]
local regs = manager.machine.devices[":regs_map"].spaces["program"]
local out = io.open(os.getenv("SOUND_OUT"), "w")
local stage = tonumber(os.getenv("SOUND_STAGE"), 16)
local mark = tonumber(os.getenv("SOUND_MARK"), 16)
local hz60 = os.getenv("SOUND_60") == "1"
local on, line, reg = false, {}, 0

local function put(letter, value)
    line[#line + 1] = string.format("%s %.7f %d\n", letter, manager.machine.time:as_double(), value)
    if #line > 2000 then out:write(table.concat(line)) line = {} end
end

taps = {}
taps[1] = program:install_write_tap(stage, stage, "stage", function(o, d)
    if d == 100 then
        on = true
        if hz60 then regs:write_u8(5, regs:read_u8(5) | 4) end
    end
    if not on then return end
    if d == 1 then put("V", (regs:read_u8(5) & 4) // 4) end
    put("S", d)
    if d == 20 then
        out:write(table.concat(line)) out:close()
        on = false
        manager.machine:exit()
    end
end)
taps[2] = program:install_write_tap(mark, mark, "mark", function(o, d) if on then put("M", d) end end)
taps[3] = regs:install_write_tap(0x2C, 0x2E, "dac", function(o, d)
    if on then put(o == 0x2C and "L" or o == 0x2D and "C" or "R", d) end
end)
taps[4] = ports:install_write_tap(0xFFFD, 0xFFFD, "ay", function(o, d) reg = d end)
taps[5] = ports:install_write_tap(0xBFFD, 0xBFFD, "ay2", function(o, d) if on then put("A", reg * 256 + d) end end)
