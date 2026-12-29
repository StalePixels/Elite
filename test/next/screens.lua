-- The probe of screens.sh. It sets up each case of the file CASES, feeds the
-- keys, saves the picture, and writes the tilemap and the variables to OUT.
local pinesy = ...
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = io.open(os.getenv("OUT"), "wb")
local cases, vars = {}, {}

for line in io.lines(os.getenv("CASES")) do
    local word, rest = line:match("^(%S+)%s*(.*)$")
    if word == "var" then
        local name, at = rest:match("(%S+) (%S+)")
        vars[name] = tonumber(at)
    elseif word == "case" then
        cases[#cases + 1] = { name = rest, pokes = {}, keys = {}, quit = {}, holds = {} }
    elseif word == "poke" then
        local at, hex = rest:match("(%S+) (%S+)")
        table.insert(cases[#cases].pokes, { tonumber(at), hex })
    elseif word == "settle" then
        cases[#cases].settle = tonumber(rest)
    elseif word == "job" then
        cases[#cases].job = tonumber(rest)
    elseif word == "keys" or word == "quit" then
        for b in rest:gmatch("%x%x") do table.insert(cases[#cases][word], tonumber(b, 16)) end
    elseif word == "hold" then
        local at, value, n = rest:match("(%S+) (%S+) (%S+)")
        table.insert(cases[#cases].holds, { tonumber(at), tonumber(value), tonumber(n) })
    end
end

local function poke(at, hex)
    for b in hex:gmatch("%x%x") do
        mem:write_u8(at, tonumber(b, 16))
        at = at + 1
    end
end

-- One step a frame, as a coroutine: `wait(n)` lets n frames go by.
local wait = coroutine.yield
local KEY = vars.key_char

local function press(k, to_the_end)
    mem:write_u8(KEY, k)
    for _ = 1, 3 do wait() end
    mem:write_u8(KEY, 0xFF)
    for _ = 1, 3 do wait() end
end

local function all()
    while mem:read_u8(vars.ready) ~= 1 do wait() end
    for i, c in ipairs(cases) do
        while mem:read_u8(vars.job) ~= 0 do wait() end
        for _, p in ipairs(c.pokes) do poke(p[1], p[2]) end
        mem:write_u8(KEY, 0xFF)
        local from = manager.machine.time:as_double()
        mem:write_u8(vars.job, c.job)
        local bank, frames = mem:read_u8(vars.hidden_bank), 0
        for n = 1, c.settle or 45 do
            wait()
            if frames == 0 and mem:read_u8(vars.hidden_bank) ~= bank then frames = n end
        end
        print(string.format("harness: time %s: %d frames until it shows", c.name, frames))
        for _, h in ipairs(c.holds) do
            for _ = 1, h[3] do
                mem:write_u8(h[1], h[2])
                wait()
            end
            for _ = 1, 12 do wait() end
        end
        for _, k in ipairs(c.keys) do
            press(k)
            for _ = 1, 60 do wait() end
        end
        for _ = 1, 20 do wait() end
        manager.machine.screens[":screen"]:snapshot(string.format("%02d-%s.png", i, c.name))
        out:write(string.format("case %s\n", c.name))
        out:write(pinesy.ram_read(0x40000 + 10 * 0x2000, 2560))
        local s = {}
        for a = 0, 0x65 do s[#s + 1] = string.char(mem:read_u8(vars.cmdr + a)) end
        for a = 0, 24 do s[#s + 1] = string.char(mem:read_u8(vars.chosen + a)) end
        s[#s + 1] = string.char(mem:read_u8(vars.result), mem:read_u8(vars.options), mem:read_u8(vars.title_again))
        out:write(table.concat(s))
        out:flush()
        mem:write_u8(vars.leave, 1)
        local n = 0
        while mem:read_u8(vars.job) ~= 0 do
            n = n + 1
            press(c.quit[(n - 1) % math.max(#c.quit, 1) + 1] or 0x41)
        end
    end
    out:write("end\n")
    out:close()
    manager.machine:exit()
end

local co = coroutine.create(all)
notifier = emu.add_machine_frame_notifier(function()
    if coroutine.status(co) == "suspended" then
        local ok, e = coroutine.resume(co)
        if not ok then print("harness: expect probe " .. tostring(e) .. " DIFFERENT") manager.machine:exit() end
    end
end)
