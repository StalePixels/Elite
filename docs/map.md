# The map of the original

Elite for the 128K Spectrum, `ELITE128.TAP`. Addresses are those of the running game. All coordinates are sign and magnitude: the top bit is the sign.

## The file

| Offset | Length | What | In memory |
|---|---|---|---|
| 24 | 123 | BASIC loader. It starts the game at 0x7000 | |
| 172 | 6912 | loading screen | 0x4000 |
| 7109 | 40801 | the game | 0x6048 to 0xFFA8 |

For an address in the game, the offset is 7109 + (address - 0x6048). No byte is packed or scrambled. The start-up moves the font from 0xC000 to 0x5D70 (0x2D8 bytes, codes 0x20 to 0x7A) and the attributes of the dashboard from 0xC700 to 0x5B00. The pixels of the dashboard stay at 0xC800, as the last third of a Spectrum screen. The game uses the 48K of memory at 0x4000 and no 128K paging or AY sound.

`tools/map/map.json` has each item with its place in the file, and `tools/map/check.py` decodes them all. The bytes in no item are zeros that nothing uses: 0x6FFF, 0xC2D8 to 0xC34F, 0xC40E to 0xC6FF, 0xFFA8.

## Ships

The table at 0x6180 has a record of 4 bytes for each type, from 1: 0xC3, the address of the ship, a category. The types: 1 station, 2 missile, 3 escape pod, 4 alloy plate, 5 canister, 6 splinter, 7 asteroid, 8 rock (the shape of 7), 9 Viper, 10 Cobra trader (the shape of 13), 11 Python trader (the shape of 12), 12 Python, 13 Cobra, 14 Asp, 15 Fer-de-lance, 16 Thargoid, 17 Sidewinder, 18 Krait, 19 Thargon.

The code numbers types from 0 at 0x6180, so its type `n` is `n + 1` here.

| Byte | Header of a ship |
|---|---|
| 0 | low 4 bits: canisters that it can drop. High 4 bits: what it is when scooped |
| 1 | half size of its collision box, and of the box that a shot can hit |
| 2 | chance of a shot, of 256 |
| 3, 4, 5 | numbers of vertices, edges, faces |
| 6 | highest speed |
| 7 | energy |
| 8, 9 | bounty |
| 10 | bits 0 to 2: missiles. Bits 4 to 7: another thing that it launches |
| 11 | distance (high byte of z) from which it is a dot of 2x2 pixels |
| 12, 14, 16 | offsets of vertices, edges and faces |
| 18 | role flags, for byte 0x21 of the slot. Bit 7: has an escape pod |
| 19 | shift of the normals |
| 20 | vertex that its laser starts from |
| 21, 22 | value of the kill |

- A vertex has 6 bytes: x, y, z, then signs in bits 7, 6, 5 with a visibility distance in bits 0 to 4, then four face numbers.
- An edge has 4: visibility, two vertices, two faces. An edge shows when one of its faces does. An edge with the same face twice is a mark on that face.
- A face has 4: the normal x, y, z, then signs and visibility as in a vertex. The normal, times the shift, is a point on the face. A face shows when its normal points at us.
- Type 4 has no face. Its outline shows from both sides.

`tools/map/ships.py` decodes the shapes and tests the outline of each face. These edges name faces that they do not border: the fins of the missile, the barrels 20-21 of the Cobra and 17-18 of the Asp, and the spikes 3-5 and 4-6 of the Krait. In the Thargon, edge 6-7 names face 1 in place of face 2.

## The slots

Eight slots of 0x27 bytes from 0x6048. Slot 0 is the station, 1 to 6 are for all ships, 7 is our missile or the ship of the title. The sun (0x7065) and the planet (0x706E) are positions only, 9 bytes.

| Byte | What |
|---|---|
| 0x00 to 0x08 | x, y, z: 16 bits, then a byte with the sign and the high bits |
| 0x09 to 0x1A | nose, roof and side vectors, three words each. Only the high bytes are kept exact |
| 0x1B, 0x1C | speed, acceleration |
| 0x1D, 0x1E | roll and pitch counters. Bit 7: does not end. Bit 6: direction. Low 4 bits: passes left |
| 0x20 | bits 0 to 2 missiles, 3 fires at us, 4 and 5 state of the explosion, 6 thinks, 7 escape pod |
| 0x21 | bit 0 is a type that goes at 4 times the speed, 1 bounty hunter, 2 hostile, 3 goes to the station, 5 and 6 a kill is a crime |
| 0x22 | energy. 0 is a free slot |
| 0x23 | address of the ship |
| 0x25 | bit 0 E.C.M., bit 7 flees, the rest its courage. For a missile: the target, 0 for us, else 8 less the slot |
| 0x26 | bit 0 missile, 1 can be scooped, 2 station, 3 does not stop the in-system jump, 5 turns away from us, 6 the ship of the mission |

## Time

A pass of the main loop (0x7287) has no fixed length. In a space view it waits for one interrupt in every second pass, and the drawing takes the rest. On any other screen in flight it waits for 8 interrupts. The controls and the sound run in the interrupt, 50 times a second.

The time of a pass in a space view, on a Spectrum 128:

| What | ms |
|---|---|
| nothing to see, front view | 91 |
| the same, rear view | 64 |
| the same, left or right view | 71 |
| each ship, seen or not | 9 |
| a ship that is drawn with lines | 13, and 1.5 for each of header byte 4, and 0.55 for each pixel of its size, 256 * byte 1 / depth |
| a ship that bursts | 100 |
| the sun or the planet in the view | 18 |
| our laser fires | 50 |
| our laser hits | 40 |
| the other sounds | the time that they play |

A pass of the scene of the death takes 60 ms and its ships. The ship of the first title turns once in 220 ms, and that of the second once in 160 ms.

The order in a space view: controls to roll, pitch and speed; view keys; hyperspace keys; docking and docking computer; in-system jump; sun and planet; station; stardust; messages; spawn; ships; our laser and E.C.M.; tunnel; rings; scanner; dials; missile, escape pod and bomb keys; damage and recharge; distances, compass; end of the game.

## Controls

At 50 a second (0xFE01), each rate is a word. The game uses its high byte.

| Rate | Step with a key | Step to 0 with none | Limit |
|---|---|---|---|
| roll | 0x00FF | 0x003C | below 0x1000 |
| pitch | 0x0066 | 0x0024 | below 0x1000 |
| speed | 0x00A0 | none | 0 to below 0x2000 |

Both keys of a pair do nothing. Option bit 3 of 0xFC14 is the step to 0. Option bit 2 makes a key for the other direction set the rate to 0 at once. The speed is 12 after a launch.

## Movement, once a pass

1. **Everything turns about us** (0xDED1): `z -= y * pitch / 256`, `x -= y * roll / 128`, `y += x * roll / 128`, `y += z * pitch / 256`, one after the other. A carry out of the low word of x adds 1 to the doubled roll of the third line. Then `z -= 2 * (speed + 1)`.
2. A ship goes away when the high byte of x or y is not 0, or z reaches 0x6000. The station stays until the high byte of z is not 0.
3. The three vectors turn by our roll and half of our pitch, each product / 128.
4. The ship turns by its own roll of 12 / 128 and pitch of 8 / 128 when a counter is on. A counter without bit 7 goes down by 1.
5. Its speed takes the acceleration, from 0 to its highest.
6. It moves along its nose by nose * speed / 0x4000 for each axis, rounded up (0xDDD6).
7. The roof is made square to the nose, and the vectors get their length again.

## The view

The view has 256x128 pixels with its centre at (128, 64) and a frame at x 8 and 247 and at rows 0 and 127. A point is at `256 * x / z`, up is positive y. The rear view uses -z, the left and right views use x as the depth.

- A ship is not drawn when it is behind us, when its depth is below header byte 1, or when it is off the screen by more than its size.
- It is in the sights when its |x| + |y| on the screen is below its size, 256 * byte 1 / depth, and the high byte of z is below 0x2C.
- Sun and planet have the radius `160 * 256 / z` in the units of the high bytes, 255 when z is below 0xA000. Below 9 they are not drawn. The sun is a filled disc and the planet a circle.
- An exploding ship is 15 circles from its size on, each 2 larger, in one picture.
- The sights are 4 lines from 8 to 16 pixels from the centre, when the view has a laser.
- Our laser is two pairs of lines from (63, 84) and (63, 64) on both sides to a point up to 2 pixels from the centre.
- The tunnel has 16 circles of radius 256 / r, with r from the table at 0x7AE0, 1 less in each picture. The launch has 8, from 0x7AF0.

## Stardust

16 stars, or 4 in witchspace, of 5 bytes at 0xA46C: x, y (sign and 7 bits), z, then the fractions of x and y. With `s = speed / 2 + 1`, a star at the front moves out by `x * s / z` and `y * s / z`, and z goes down by s. To the rear it moves in. At the sides all stars move along x by `256 * s / z / 2 + 1`. Roll moves x by `y * roll / 128` and y by `x * roll / 128`. A star that leaves the view starts again at a random place (0xA334).

## Our ship

- Four energy banks and two shields hold 0 to 0xA0. A pass gives 1 to the first bank that is not full, from the last bank down, else 1 to each shield. The energy unit does it twice.
- Damage of a pass takes 5 times its value off the front or rear shield. When a shield is empty, the energy banks take the rest, and a counter goes up by 5. At 13, or for damage of 0x46 and more, a thing is lost at random (0xA5F0). With all banks empty the game ends.
- A laser takes 1 energy and adds heat of 8 or 10. A pass takes 2 off. It does not fire at 0x90 and more. The hits are 15 (pulse and beam), 23 (mining) and 50 (military).
- A laser of type 1 fires in every second pass, and one of type 4 in every eighth, by the pass counter at 0xDA0E.
- A collision is damage of 0x50, and for a missile its energy too.

## Docking (0xEAD8)

In the box of the station the game ends unless all of this is true: the nose of the station points at us (z negative), it is in front, and it is not hostile. Then the larger of 2 * |nose x| and 2 * |nose y| decides: below 0x3C we dock, below 0xDC we take damage of 12 + 2 * speed, and from there the game ends.

## How a ship thinks (0xF733)

A ship with bit 6 of 0x20 thinks once in 4 passes, when the low 2 bits of slot XOR pass counter are 0. A missile thinks in every pass.

1. Its energy goes up by 1, by 4 when its highest is 0xF0 or more.
2. Below half of its energy, with a missile left, no E.C.M. on and a chance of 1/2, it launches a missile. A ship with bits 4 to 7 of header byte 10 launches that thing.
3. Below one eighth, and with a random number at or above its courage, it leaves in its escape pod, or drops a canister.
4. A ship with E.C.M. uses it, for 10 passes, when our missile flies.
5. The station launches: when hostile, a Viper with a chance of 0x24 / 256; else a trader with 2 / 256. Not with 4 ships that think.
6. A bounty hunter is hostile when our legal status is 40 or more.
7. Near us (x and y below 0x200, z below 0x400, or 0xA00 and 0xC00 while it turns away) it turns away. Else a hostile ship comes at us, or flees when its courage is below 8.
8. It steers with the products of its nose, roof and side with the direction (0xF9FA), and fires when it is hostile, near enough (distance below 0x0C00), pointing at us and a random number is below header byte 2, or half of that before our kills reach 256. A hit is damage of 7.

A missile goes to its target and explodes within 0x20 on each axis. An E.C.M. destroys it.

## New ships (0xF61D)

The pass counter goes down by 1 a pass. At 0, away from the station and the planet, not in witchspace and with fewer than 4 ships that think, one random number less our crime for slaves, narcotics (twice each) and firearms decides:

- from 0x50 to 0x59: an asteroid. Above: nothing;
- below: by the government of the system, a lone hunter, a trader or police, or 2 to 4 Sidewinders and Kraits.

The random number (0xED24) is one word: `b = high * 2 + carry`, `high = b + low + carry`, `low = b`. The carry comes from the code before the call.

## Instruments

- Dials, 0x7859: 11 bars of 0 to 0xA0, drawn at a quarter: 40 pixels by 5 rows. Two pointers, roll and pitch, at 0x15 plus or minus the rate.
- Scanner, 0x8C29: a ship shows when the high bytes of x, y, z are below 0x40 and the squares of x and z add to less than 0x1600. In high bytes it is at column 123 + 3/4 x (124 - 3/4 |x| for a negative x) and, for the plane, at row 37 - 5/16 z of the panel. A stick of 5/16 |y| rows goes from there, up for a positive y, to a dot of 3 pixels that end at the column of the stick. The code is one row off when 3/4 |x| is 4.
- The bars, in the order of the values from 0x7046, each 2 bytes: front shield, rear shield, fuel (2 * fuel + fuel / 4), cabin, laser, altitude, speed (5 * speed + 5), the four banks. The last column of a dial is its frame. A pointer has 2 pixels, in the columns before its value.
- Lights: the condition by 0x7062, red also with an empty shield, and red and black by turns every 2 passes for 0x63 (0xA4BD). E while an E.C.M. is on, S near the station (0xA660). A box for each missile, and beside them black for off, green for armed, red for locked (0xA6D3, 0xA50D). The ground of the dials has another colour with an escape pod (0x9A6E).
- Compass, 0x8AC7: a dot of 4x4 pixels at 8 * direction from column 178 and row 17 of the panel, full in front and hollow behind. It shows the station when we are near the planet, also out of reach, else the planet.

## Sound

The speaker only. A sound is a bit of 0x707D, and the lowest bit goes first. The interrupt plays one step of it each frame.

| Bit | Start | What |
|---|---|---|
| 0 | 0x9181 | energy bomb: noise, 8 frames |
| 1 | 0x917D | missile: noise, 8 frames |
| 2 | 0x919B | explosion: noise |
| 3 | 0x9167 | hit: tones, 1 frame |
| 4 | 0x914A | our laser: a sweep, 2 frames |
| 5 | 0x9151 | E.C.M.: a sweep, 8 frames |
| 6, 7 | 0x9160 | we are hit: tones, 1 frame |

- A sound can take longer than a frame. The interrupts in that time are lost, so its next step starts at the first interrupt after it. The missile's 8 steps take 16 frames, and the E.C.M.'s 8 take 11.
- Noise: 64 writes of the bytes of the Spectrum's ROM from 0x0127, each AND 0x18, 13 * D + 46 T-states apart. The next step goes on in the ROM, and D changes by the byte at 0x90C6.
- When D has bit 7 set at the end of a noise, 2 steps of 160 writes follow, from 0x90D8.
- Tones: 100 pulses. A ROM byte gives the length of both halves of a pulse: byte / 4 from 0x031A for a hit, and (byte + 16) / 2 from 0x1A1A when we are hit. The words at 0x9169 and 0x9163 are the instruction that goes to 0x90FB, not addresses.
- A sweep: 15 pulses a step, with E for both halves and `E = 2 * E + k` before each step. k is the operand at 0x9134.
- Launch, docking, hyperspace and death (0x91A4, 0x91B2, 0x91C0, 0x90D8) stop the game for a noise with no wait between its steps. The death takes the change of D from the noise before it.
- The pause has a chirp for a key with no use (0x9009): 6 frames of 4 pulses, a sweep with k = 5 that changes at each pulse.
- The beeps are the ROM's routine at 0x03B5: a key (0xAF39) and the target of the missile (0xA728). The second one does not read the option.

## Texts and tables

| Address | What |
|---|---|
| 0x91F2 | 17 goods, 4 bytes each |
| 0x9236 | prices of the equipment, 14 of 3 bytes: tens of thousands, then a word |
| 0x92B7 | texts 1 to 255, each ends with 0 |
| 0x9A9D | short texts 0 to 0x91, each ends with 0 |
| 0xFBA9, 0xFBC3 | pairs of letters |
| 0xBC76 | the first of 5 texts for each random word |
| 0xA910 | the first commander, 0x66 bytes |
| 0xF2A1 | the first state of a slot |
| 0xF2C0 | the vectors of the ship on the title |
| 0xFB51, 0xFF58 | the character and the action of each key |

## The commander, 0xA816

0x66 bytes. The first one is at 0xA910, and a saved one is these bytes and 2 more on tape.

| Address | What |
|---|---|
| 0xA816 | name, up to 10 characters, ends with 0 |
| 0xA821 | legal status: 0 clean, below 50 offender, else fugitive |
| 0xA822 | kills: 3 bytes, the last is what the rating uses with the middle one |
| 0xA825 | jumps, a word |
| 0xA827 | galaxy, 0 to 7 |
| 0xA828, 0xA82A | cash: a word of 10000s and a word of 0 to 9999, in tenths of a credit |
| 0xA82C | the random byte of the market |
| 0xA82D | the hold: 17 bytes |
| 0xA83E | free tonnes |
| 0xA83F | lasers: front, rear, left, right. 0 none, 1 pulse, 2 beam, 3 mining, 4 military |
| 0xA843 | the sun of this system is about to explode |
| 0xA844 | fuel, 0 to 70 |
| 0xA845 | missiles |
| 0xA846 to 0xA84F | cargo bay, E.C.M. (bit 7: on), 2 without use, scoops, pod, bomb, energy unit, docking computer, galactic drive |
| 0xA852 | seeds of the galaxy, 6 bytes |
| 0xA858 | seeds of this system, 6 bytes. 0xA859 is its y and 0xA85B its x |
| 0xA85E, 0xA85F | technology and government of this system |
| 0xA860 | goods for sale: 17 bytes |
| 0xA871, 0xA872 | missions |
| 0xA873 | position of the sun, 9 bytes, for a saved game |

An item of equipment `n` of the shop is at 0xA843 + n, for 1 to 12.

## The galaxy

Three words s0, s1, s2. A twist is `t = s0 + s1 + s2; s0 = s1; s1 = s2; s2 = t`. A system is 4 twists after the one before. 256 systems.

- x is the high byte of s1, y the high byte of s0.
- Economy: high byte of s0 AND 7. Government: bits 3 to 5 of s1. For government 0 and 1, economy OR 2.
- `f = economy XOR 7`. Technology = f + (high byte of s1 AND 3) + government / 2, rounded up.
- Population = 4 * technology + economy + government + 1, in tenths of a billion. Productivity = (f + 3) * (government + 4) * population * 8. All sums carry the carry of the one before (0xADDF), so take the order from the code.
- Name: 4 pairs of letters when bit 6 of s0 is set, else 3. A pair is the high byte of s2 AND 31 in the table at 0xFBC3, none for 0, then a twist. `?` is no letter.
- Species: human when bit 7 of s2 is clear, else four words by 0xD00F. Radius: ((high byte of s2 AND 15) + 11) * 256 + high byte of s1.
- Distance: 4 * root(dx * dx + (dy / 2) * (dy / 2)) in tenths of a light year. The root (0xDC53) is three steps of Newton from 256 on, so it can be up to 2 too large, and all distances have that fault. Of two systems at the same distance from the cursor, the later one is chosen.
- A galactic jump rotates each byte of the galaxy's seeds left by one.

## The market (0xAE96)

A good has 4 bytes: price p, then a byte with the sign s (bit 7) and factor (low 5 bits), quantity q, mask m. With `e = economy * factor` and the random byte r: quantity = q + (r AND m) - e - 1, or + e with the sign, 0 when below 0, AND 63. Price = 4 * (p + (r AND m) + e), or - e - 1 with the sign, in 8 bits before the 4. A new market comes with each jump. Goods 13 to 15 are not in tonnes. A trade or a scoop of slaves (3) or narcotics (6) adds 4 to the legal status, and one of firearms (10) adds 2, whatever the quantity: the code at 0xA8D4 doubles the 1 of a scoop, and the quantity of a trade.

## The shop (0xB53F)

It shows technology + 3 items, and all 14 from 12 on. Without item 1, fuel, when the sun is about to explode. Fuel costs what the last jump used, in the word at 0x9237. Item 2 is a missile, 4 at most. Item 3 adds 15 tonnes. Items 5, 6, 13 and 14 are lasers: pulse, beam, mining and military. The player chooses a view, and gets the price of the old laser back by the table at 0xFB9A. The prices are paid before the view is asked, and come back with a key that is no view.

## Flight between systems

- H starts a countdown of 21 passes, the number shown is half of it. The distance must be 1 to the fuel. The galactic drive needs both of its key bits.
- Arrival (0xD6B3): fuel less the distance, legal status halved, a new market. The planet and the sun get high bytes from the seeds, all other bytes 0. The station gets the planet's position moved by 0xD737 on.
- A jump goes wrong, into witchspace with 3 or 4 Thargoids, when option F is on or the random byte is 0xF9. We are then half way.
- By the government, the station turns us away (bit 7 of byte 0x1D clear): docking there ends the game with text 13.
- The in-system jump (0x9966) moves the planet, the sun and the station by 0x200000 / 0x100 along z. Not with a ship that stops it, near the planet or the sun, or at the station.
- Near the sun (all high bytes 0), 0x88FE has: with `d = 0x10000 - distance`, above 0x4000 is death, above 0x2000 fills the scoops. The cabin temperature is the high byte of d * 2.5. The planet is the same, with altitude 0xA0 less that.
- The state of danger at 0x7062: 0 docked, 4 green, 6 yellow, 2 red, 0x63 flashing. Each pass shows it with the messages (0xA4BD), red for an empty shield, and then makes it green again.

## Missions

The number of jumps starts them, outside the first galaxy. Bits 0 to 2 of 0xA872 say which have started.

1. At 32 jumps, the sun is about to explode and the fuel is gone. To buy cargo offers to take refugees: the hold goes. With a jump the galaxy changes. To sell cargo after that gives 256 kills and 100 gem stones.
2. At 128 jumps, a stolen ship can come (type 14 of the code), which hides and shows itself. When it is destroyed it leaves the cloaking device.
3. At 254 jumps, the Thargoids attack the first system of the galaxy. The offer comes when we dock. Its station is hostile, and a missile on it wins.

0xA871: 1 and 2 offered, 3 taken, 4 in the system under attack, 5 won.

## Keys

| Key | In flight | Docked |
|---|---|---|
| 1, 2, 3, 4 | front, rear, left, right | launch, buy, sell, equip |
| I, O, P, K, L, Enter | galaxy, near systems, data, prices, status, inventory | same |

On a chart, N and M move the cursor by 1 along x, S and X by 2 along y, each fiftieth of a second. B puts it on our system, D goes to the nearest system and shows its distance, R asks for a name. In the station, symbol shift opens the menu for files. In a question, caps shift with 0 deletes.

The other keys are in the table at 0xFF58: the byte of 0xFC0E and the bit, for each key in the order of 0xFB51. 0xFC0F: roll, pitch, speed. 0xFC10: views, H, jump, pause. 0xFC11: bit 0 fire, 1 arm, 2 launch, 3 disarm a missile, 4 E.C.M., 5 bomb, 6 pod, 7 docking computer. In the pause: B, D, F, K, Q, R, S, Y and space, and 1 for the title.

## The printer

A short text has: 0 to 13 control codes, 14 to 31 short text + 114, 32 to 95 characters, 96 to 127 short text, 128 to 159 a pair at 0xFBC3, 160 to 255 short text - 160. A long text has: 0 to 31 control codes, 32 to 90 characters, 91 to 128 one of 5 long texts from 0xBC76 by a random number at 51, 102, 153 and 204, 129 to 214 long text, 215 to 255 a pair at 0xFBA9. The tables of the codes are at 0x6FA3 and 0x6FBF. Letters are capitals at the start of a word, and small after it, by 0xA891 to 0xA893. Code 14 collects lines of 30 characters and fills them with spaces between words, and 15 ends that. The random numbers of a text come from the seeds of the system, so a system always has the same text.

A space does not change what is on the screen, because characters are drawn with XOR. So the end of a long name shows under the space before a price.

## Faults of the original in the screens

- Data on a system says "rich" for each economy that is not a mixed one (0xBA75): the words for average and poor are never used.
- With the sun about to explode, the list of the shop leaves out fuel, and each item shows the price of the one before it. The player pays the right price.
- A purchase is made at the first digit. A second digit takes it back and buys again, but the legal status rises for both. A letter after the first digit leaves it bought.

## The competition number (0xD386)

From galaxy, bits 3 and 6 of the missions, `kills / 128` and the high word of the cash, with one bit of parity for each of the last three. It shows after a save.
