-- Writes a line for each pass of the flight of test/flight/script.h to
-- FLIGHT_OUT: the ships, the sum of the state, and the time of the pass in
-- microseconds. FLIGHT_MARK, FLIGHT_SUM and FLIGHT_SHIPS are addresses.
local cpu = manager.machine.devices[":maincpu"]
local space = cpu.spaces["program"]
local env = function(n) return tonumber(os.getenv(n), 16) end
local mark, sum, ships = env("FLIGHT_MARK"), env("FLIGHT_SUM"), env("FLIGHT_SHIPS")
local out = io.open(os.getenv("FLIGHT_OUT"), "w")
local first, last = 0, 0

flight_tap = space:install_write_tap(mark, mark, "flight", function(_, d)
  local now = manager.machine.time:as_double()
  if d == 1 then
    first = now
  elseif d == 2 then
    last = now
  elseif d == 3 then
    out:write(string.format("%d %d %.1f\n", space:read_u8(ships), space:read_u16(sum),
      (last - first) * 1e6))
  elseif d == 4 then
    out:write("end\n")
    out:flush()
  end
end)
