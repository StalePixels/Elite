-- The cases of a run, one after the other. PANEL_CASES has one line for each:
-- "address:hex address:hex ...", which goes in memory at the write of 1 to
-- `mark`. PANEL_OUT gets what the machine has after each case: the panel in
-- both buffers and the sprites, or the sprites alone, and the times.
local pinesy = ...
local cpu = manager.machine.devices[":maincpu"]
local space = cpu.spaces["program"]
local mark = tonumber(os.getenv("PANEL_MARK"), 16)
local out = io.open(os.getenv("PANEL_OUT"), "wb")
local times = io.open(os.getenv("PANEL_OUT") .. ".times", "w")
local cases = {}
for line in io.lines(os.getenv("PANEL_CASES")) do cases[#cases + 1] = line end
local sprites
for tag, share in pairs(manager.machine.memory.shares) do
    if tag:find("sprites") and tag:find("attr_ram") then sprites = share end
end
local at, whole, last = 0, false, 0
local function now() return manager.machine.time:as_double() end

tap = space:install_write_tap(mark, mark, "mark", function(offset, data, mask)
    if data == 1 then
        at = at + 1
        local line = cases[at]
        if not line then
            if out then out:close() times:close() out = nil manager.machine:exit() end
            return
        end
        whole = line:sub(1, 1) == "W"
        for address, bytes in line:gmatch("(%x+):(%x+)") do
            local a = tonumber(address, 16)
            for b in bytes:gmatch("%x%x") do
                space:write_u8(a, tonumber(b, 16))
                a = a + 1
            end
        end
    elseif data == 2 or data == 4 then
        last = now()
    elseif data == 3 or data == 5 then
        times:write(string.format("%d %d %.2f\n", at, data, (now() - last) * 1e6))
    elseif data == 6 and out and cases[at] then
        if whole then
            for _, page in ipairs({22, 23, 52, 53}) do
                out:write(pinesy.ram_read(0x40000 + page * 0x2000, 0x2000))
            end
        end
        local b = {}
        for i = 0, 28 do
            for k = 0, 4 do b[#b + 1] = string.char(sprites:read_u8(i * 8 + k)) end
        end
        out:write(table.concat(b))
    end
end)
