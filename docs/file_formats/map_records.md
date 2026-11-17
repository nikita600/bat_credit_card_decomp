[Index](README.md)

# Records in the body of a map (`MAP0`)

The tables of the body (header offsets `H+0x24` .. `H+0x44`, see [maps_and_levels.md](maps_and_levels.md)). Only the
tables that are understood are listed here.
Evidence: **[code]** = read in the ported code, **[asm]** = read in the OVL2 assembly (the function is not ported yet),
**[disc]** = statistics over the 683 maps of the disc.

## Enemy record (36 bytes, `H+0x24`, count `u16[0x58]`)

2015 records in 320 of the 683 maps **[disc]**. The record index is the enemy number used by the script commands
`Enemy(n).Power += x`, `Enemy(n).Power = x`, `Give world position to enemy (n)`, `Wait until enemy n has property p`, ...
(handlers `func_800C626C`, `func_800C63F0`, `func_800C64CC` ... **[asm]**).

Spawning: `func_800C53B4` (0x800C53B4, `ovl2_enemies.c`) creates the enemy `idx` of a map piece. The record must be active
(flag 4 of the flags, or power >= 0x80) and `func_800A31C0(b0B, h1C)` must allow it. The new object keeps a pointer to the record
(`obj+0x34`), the record keeps a pointer to the object (the first word, 0 in the files).

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u32 | slot | Run time: pointer to the file slot of the running enemy (0 in all files) **[code]** |
| 0x04 | s16 | x | Position inside the piece, 0..32767 (214..32600 seen); added to the piece origin `(cell % 128) << 15`, then snapped to the middle of a 512 unit cell (`& ~0x1FF`, `+ 0x100`) **[code]** |
| 0x06 | s16 | z | Same for z (the origin is `(cell / 128) << 15`) **[code]** |
| 0x08 | u8 | b08 | 2..27 (25 values); not read by the spawn code. [unknown] |
| 0x09 | u8 | power | **Power**, set and changed by the scripts. `>= 0x80` = the enemy is present: `Power +=` / `Power =` taking an absent enemy up to `0x80` or more spawns it (or, if its object still exists, sets state 0x1A); `Power =` below `0x80` on a present enemy puts it into state 0x19 (killed). Initial values: `0x7F` in 1957 records (absent until a script raises it), `0x80` in 33 (present from the start), `0x7E` in 24 **[asm][disc]** |
| 0x0A | u8 | facing | Facing in 32 steps: yaw = `((0x30 - b) & 0x1F) << 7` (12-bit angle, 0x80 per step), 0..31 **[code]** |
| 0x0B | u8 | cond | First argument of the spawn filter `func_800A31C0`; 0 (95 %), 1, 0xFF, 0x0E **[code]** (meaning of the filter: [unknown]) |
| 0x0C | u8 | event | Script / event number started by the state function `func_800C46B0` at its first call when `0 < b < 0x80` (`func_800A2130`); 0x3C, 0x7D, 0x3D, 0x3E, ... seen **[code]** |
| 0x0D | u8 | init | Argument of `func_80090448_2` at spawn; 5 in all records **[code][disc]** |
| 0x0E | u8 | b0E | 0x1C in 95 %, 0 / 0xAA / ...  [unknown] |
| 0x0F | u8 | b0F | 6..10, 7 in 95 % [unknown] |
| 0x10 | u8 | b10 | 0 in 67 %, 110 distinct values [unknown] |
| 0x11 | u8 | b11 | 2..49 [unknown] |
| 0x12 | u8 | b12 | 0 in 96 % [unknown] |
| 0x13 | u8 | b13 | 1..18, 4 in 91 % [unknown] |
| 0x14 | u16 | model | **Model number** (32..55, 19 distinct values) looked up with `Models_GetEntry`. The state functions also switch on it (0x31, 0x32, 0x33 are the three variants of one family in `func_800C512C`) **[code]** |
| 0x16 | u16 | flags | Bit 1 (`0x02`): the enemy gets an extra object (`func_8002747C`). Bit 2 (`0x04`): active whatever the power. Seen: 0x03 (1019), 0x02 (709), 0x82 (217), 0xC2 (41), 0x8A, 0x0B, 0x83, 0x42. Bits 0, 3, 6, 7 are not read by the spawn code [unknown] **[code]** |
| 0x18 | u16 | health | Hit points (20..1000, 28 distinct values). A comparison with the current power decides when the enemy is down; the debug message prints it as "health" **[code]** |
| 0x1A | u16 | type | **Enemy type** 1..46 in the file. At level load `Asset_Load_Enemies` (0x800C5728) collects the distinct types of the level, copies their 210-byte type records from the sub file `NMES` of `INGAME.MCD` into a table (`D_800D2114`) and **replaces this field by the index in that table**. The state functions index the table with it (`func_800C1D9C(anim, type)`) **[code]** |
| 0x1C | u16 | h1C | Second argument of `func_800A31C0`; 0xFF in 86 %, also 0xFE, 0x3C, 0x37, ... [unknown] |
| 0x1E | u16 | h1E | 0xFF or 0x18..0x1F [unknown] |
| 0x20 | u16 | h20 | 0..300 (0x78, 0x8C, 0x6E, 0x3C ... most common) [unknown] |
| 0x22 | u16 | - | 0 in all records |

(Names are mine. "[unknown]" fields are never read by the spawn code or the state functions that are already ported; the
unported part of OVERLAY2 may use them.)

### Enemy type file `NMES`
The behaviour of an enemy type: which animations it uses and how it chooses its next action. The enemy record's `type` field
(`+0x1A`) selects the record. Game code: `Asset_Load_Enemies` (0x800C5728, loads and copies), `func_800C1D9C` (animation lookup),
`func_800C303C` (random action), `func_800C67BC` (reset) in `ovl2_enemies.c`; the helpers `func_800C5644` / `func_800C56E0` keep the
list of types used by the level. Evidence: **[code]**, **[disc]** (all 47 records parsed), **[guess]**.

- `GFX0/INGAME.MCD`, sub file `NMES`, raw (no IFF), 10240 bytes = **48 records of 210 bytes (0xD2)** + 160 unused bytes. Records 0..46 are
  filled (47 records); the loader refuses a larger file (`> 0x2800`).
- Record index = enemy type. Type 0 is a neutral dummy (every table is `{9, 255}`, nearly all animations `-1`). The types that occur in the map files
  are 1..46 (e.g. the exterior city pieces use 26..34, `IB` 6/9/15/16/19) **[disc]**.
- **Loading**: for normal levels only the records of the types that occur in the level's enemy records are copied (in order of first
  appearance) into a table `D_800D2114`, and the `type` field of every enemy record of the level is replaced by the index in that table.
  For the levels 0, 16 and 17 (the exterior city) the loader instead copies the **10 records 26..35** (offset `0x1554` = 26 x 210, size
  `0x834`) to the start of the table and does not rewrite the type field, although the exterior enemy records carry the types 26..34
  and the lookups use `table + type * 210`. How these two fit together is not clear (an index beyond the 10 copied records, or an adjustment
  I did not find) **[unknown]**.

### Type record (210 bytes)
| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 4 | tint | `{80 80 80 00}` in 13 of the 47 records, others `60 80 A0`, `C0 C0 80`, ...: the same pattern as the `TINT` colours, probably an RGB colour factor of the enemy [guess]. Not read by the ported code |
| 0x04 | 8 | table 0x1D | **Weighted action table** (4 pairs), see below |
| 0x0C | 18 | table 0x1E | 9 pairs |
| 0x1E | 16 | table 0x1F | 8 pairs |
| 0x2E | 16 | table 0x20 | 8 pairs |
| 0x3E | 14 | table 0x21 | 7 pairs |
| 0x4C | 12 | table 0x22 | 6 pairs |
| 0x58 | 8 | table 0x23 | 4 pairs |
| 0x60 | 12 | table 0x24 | 6 pairs |
| 0x6C | 12 | table 0x25 | 6 pairs |
| 0x78 | 6 | table 0x26 | 3 pairs |
| 0x7E | 6 | table 0x27 | 3 pairs |
| 0x84 | 8 | table 0x28 | 4 pairs |
| 0x8C | 35 x s16 | anims | **Animation numbers** by action number `a` (0..34); `-1` = use the default `D_800D1F70[a]` of the overlay. The numbers are ids of animation chunks `N<nnn>` (see [models.md](models.md)), up to 350. `func_800C1D9C(a, type)` returns the value |

**Weighted action table** (`func_800C303C`): the table id (0x1D .. 0x28) is passed in by the enemy's state function. A table is a list of pairs
`{u8 value, u8 limit}` with ascending cumulative limits, the last real pair has the limit `255`; unused pairs at the end are `{255, 0}`.
The function takes `r = random % 255 + 1` (1..255) and returns the `value` of the first pair whose limit is at least `r`, sets the
enemy's state to `0x1C` (or, in mode 1, returns the first value and sets state `0x29`). The value is the next action of the enemy. Example
(type 1): table 0x1E = `{51 until 1, 14 until 60, 16 until 100, 15 until 140, 21 until 160, 19 until 200, 16 until 255}`, i.e. action 14 with
probability 59/255, action 16 with 40/255 + 55/255 ... Example of a type without behaviour (type 0): `{9, 255}` = always action 9.
When the enemy has been hit (object flag `0x4000000`) `func_800C67BC` resets the four tables at `0x04`, `0x3E`, `0x4C` and `0x84` to
`{0, 1}, {9, 255}` (action 0 with probability 1/255, otherwise action 9) **[code]**.
The meaning of the individual action numbers (14 .. 21, 30 .. 51 ...) is not documented yet. **TODO**

## 3D object record (28 bytes, `H+0x2C`, count `u16[0x5C]`)

10 920 records in the disc **[disc]**. The record index is the number in the script commands `3DObject(n).Power +=/-=/=`,
`Give world position To 3DObject (n)`, `Is Object n Powered up`, `Damage object n`, `Wait until object n has property p`
(handlers `func_80038FE4`, `func_800390B8`, `func_8003917C`, `func_800392F8`, `func_80039270`, `func_800394E0`,
`func_800393B4`, all in `text_80031BF0.c`). These are the objects of the map that are not plain enemies (the content depends on `kind`
and `type`, big enemies are among them). Spawning: `func_80038A30` (0x80038A30) when the map piece is set up and when a script powers the
object up. At run time the object's state machine (`Fsm`, `FsmParams` in `include/game.h`) keeps a pointer to the record
(`obj+0x34`) and the record points back to the file slot of the object (first word).

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u32 | slot | Run time: pointer to the running object's slot (0 in all files) **[code][disc]** |
| 0x04 | u16 | x | Position inside the piece, 0..32767, added to `(cell % 128) << 15`. With flag bit 0 the result is snapped to the middle of a 512 unit cell **[code]** |
| 0x06 | u16 | z | Same for z, origin `(cell / 128) << 15` **[code]** |
| 0x08 | u8 | kind | What the object is, 26..105 (48 values). Special kinds in the spawn code: `0x58`, `0x59`, `0x65` (effect-like objects placed at a fixed height `byte11 << 5`) and `0x68` (created by the overlay function `func_800AC780`, no state machine here); `0x66` / `0x67` are handled specially by the state functions, and the kinds accepted by `func_8003970C` use another model range. The most frequent kind is `0x64` (4116 records) **[code][disc]** |
| 0x09 | u8 | flags | Bit 0: snap to the cell middle. Bit 1: queue in the world object's own list (`host+0x670`) instead of the global one. Bit 2: the object can be destroyed and brought back: it is created even when its power is below `0x80`, and destruction goes to state `0x23` instead of `0x19`. Bit 4 (`0x10`): a hit uses no light / medium reaction (only `bF`); set at run time in level `0x11`. Bit 5 (`0x20`): the energy limit for the damage tiers is `h16` (otherwise `h18`). Bit 6 (`0x40`): the height comes from the ceiling of the cell instead of the floor. Bit 7 (`0x80`): on a hit the script `bC` is started. Bit 3 (`0x08`) is set in 32 % of the records and is not read by the ported code **[code]** |
| 0x0A | u8 | type | **Behaviour**, 0..12. Selects the state function from the table at 0x800628E0 (see below). 0 in 59 %, 12 in 21 % **[code][disc]** |
| 0x0B | u8 | cond | Second argument of the filter `func_800A31C0(b14, b0B)`; 0xFF in 44 % **[code]** (meaning of the filter: [unknown]) |
| 0x0C | u8 | script | Script / event number started by the object when it is hit (flag bit 7), when the effect ends (`Fsm_EffectDone`) or at the first call of the state; valid when `0 < b < 0x80`, afterwards set to 0xFF when it was used. The type 4 state function (`func_80037F64`) also passes `b << 8` to `func_800A7834` (attached camera object). 0 in 80 % **[code]** |
| 0x0D | u8 | react1 | Reaction code for a **light hit** (damage below half of the energy limit) **[code]** |
| 0x0E | u8 | react2 | Reaction code for a **medium hit** (below 3/4 of the limit) **[code]** |
| 0x0F | u8 | react3 | Reaction code for a **heavy hit** **[code]** |
| 0x10 | u8 | arg10 | Type dependent: stored in the object (`obj+0x3C`, a model variant / flags word) at spawn; in the big enemy types `arg * 512` is a distance **[code]** |
| 0x11 | u8 | model | Model: `0xA0 + b` (the usual case), `0x1E0 + b` for the kinds accepted by `func_8003970C`, `b` for kind `0x58`. For the kinds `0x59` / `0x65` it is the height `b << 5`. 0xFF in 33 % **[code]** |
| 0x12 | u8 | facing | Facing in 32 steps: yaw = `((0x30 - b) & 0x1F) << 7` **[code]** |
| 0x13 | u8 | power | **Power**, `>= 0x80` = the object is present/powered. The scripts add to it, subtract from it or set it; crossing up creates the object (or sets state `0x1A` if it exists), going below `0x80` destroys it (state `0x19` / `0x23`). Initial values `0x80` (59 %), `0x7F` (26 %), `0x85`, `0x8A`; `0xFF` is not counted down by the state function that decrements the power per hit **[code][disc]** |
| 0x14 | u8 | cond2 | First argument of `func_800A31C0`; 0 in 99 % **[code]** |
| 0x15 | u8 | - | 0 in all records |
| 0x16 | u16 | energy | Current energy (hit points); decreased by hits (`p->h16 - amount`, floor 0) **[code]** |
| 0x18 | u16 | energy2 | Energy at the start / limit for the reaction tiers; identical to `h16` in all 10 920 records **[code][disc]** |
| 0x1A | s16 | arg1A | Type dependent: sound id (`func_80041E74`), script number started with `func_800A2130` by one state function, turn speed `x * 20` of the big enemy, `0xFF` / 0 = none; 0x29A (= 666) in 25 % of the records [unknown] **[code]** |

**Reaction code** (`react1/2/3`, `func_800351C4`): bits 0-5 = reaction state (index into the table at 0x8006280C; 0 = none), bit 6
(`0x40`) = the hit also lowers the energy, bit 7 (`0x80`) = play the hit effect (`func_80035184`). Frequent values in the data: `0xC4`,
`0xC0`, `0xC1`, `0xC2`, `0x84`, `0x91`, `0x8A`.

**Type -> state function** (table at 0x800628E0, 13 entries; names are not decided yet, addresses of the EXE functions):
`0` 0x80037EEC, `1` 0x8003853C, `2` 0x80035654 (moves with the distance to the player: wakes up closer than 0x2C00 units),
`3` 0x80037F14, `4` 0x80037F64 (timed movement object: runs for `2*bD+1` ticks per step, scripts and camera), `5` 0x800384BC,
`6` 0x800CB540 (overlay), `7` 0x80037F3C, `8` 0x800362A4, `9` / `10` / `12` 0x8003662C (big enemy with attack and drop),
`11` 0x80035654. Type 12 is only created in district 2 and in level 0x12 (`func_80038A30`).

### The 20-byte table at `H+0x28` (count `u16[0x5A]`)
5600 records; the debug function `func_80038930` receives it together with the 3D objects (it does nothing in the retail
build), so it belongs to them in some way, but no ported code reads it and the counts differ (equal in only 21 of 683 maps).
Bytes 0-3 are 0; bytes 4-7 look like two `(u8, u8)` coordinate pairs; byte 8 0..60, byte 9 0..3, byte 0x0A 0x7F / 0x80, byte 0x0C
0xFF in 97 %, byte 0x10 3..197, byte 0x12 0..162. **TODO** (probably read by the unported part of OVERLAY2).

## Light record (20 bytes, `H+0x3C`, count `u16[0x56]`)

12 666 records **[disc]**. Per-map setup `func_800B560C` (OVL2 asm, called from `func_8002F574`) walks the table; the script
commands `Light(n).Power +=/-=/=` (`func_800B56FC` and its relatives) change the power of record `n` **[asm]**.

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 3 x u8 | colourA | RGB colour (byte 3 is 0). Used when flag `0x40` of `+0x11` is set (`LoadAverageCol`, 0x800 weights) **[asm]** |
| 0x04 | 3 x u8 | colourB | RGB colour (byte 7 is 0), used when flag `0x80` of `+0x11` is set **[asm]** |
| 0x08 | u8 | b08 | 0..200, 0 in 63 % [unknown] |
| 0x0A | u8 | b0A | 0 in 99 % [unknown] |
| 0x0C | u8 | b0C | 0..90 [unknown] |
| 0x0E | u8 | b0E | 0..150 [unknown] |
| 0x10 | u8 | b10 | 0..7 [unknown] |
| 0x11 | u8 | flags | Bit 7 / bit 6: apply `colourB` / `colourA` to the map object's colour table entry. Values 0x03 (71 %), 0x43, 0x83, 0xC3 **[asm][disc]** |
| 0x12 | u16 | power | **Power**, `>= 0x80` = light on (10 750 records have `0x80`). Changed by the scripts; going from below to `>= 0x80` calls `func_800B540C(n)` (switch on), the per-map setup calls `func_800B5540` for the lights below `0x80` **[asm]** |

## Lift record (20 bytes, `H+0x30`, count `u16[0x60]`)

386 records in 54 of the 683 maps **[disc]**. A lift is a platform that moves between a lower and an upper height; it can
also be a ceiling (crusher). Creation: `func_800AA9A8` (0x800AA9A8), all lifts of a piece are created by `func_800AABA4` when the
piece is set up. The record index is the lift number in the script commands `Lift(n).Power +=/-=/=` (power byte),
`Force Lift(n) to p, spd(s)`, `Lift(n) goes to hgt(h), spd(s)`, `Kill if lift(n) not powered`, `Wait until Lift(n) stops` and
`Change lift model to m` (`func_800AAC24` .. `func_800AB088`). All in `ovl2_text_800A73C8.c`.

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u32 | slot | Run time: pointer to the file slot of the running lift (0 in all files) **[code][disc]** |
| 0x04 | u16 | x | Position of the **middle** of the lift inside the piece, 256 .. 32512, always a multiple of 256 **[code][disc]** |
| 0x06 | u16 | z | Same for z **[code][disc]** |
| 0x08 | u16 | lower | Lower stop height (world units, 0..6656, multiples of 32) **[code][disc]** |
| 0x0A | u16 | upper | Upper stop height (1024..8160); `lower <= upper` in all 386 records **[code][disc]** |
| 0x0C | u8 | width | Width of the footprint in cells (1..15). The footprint starts at `middle - width * 256` **[code]** |
| 0x0D | u8 | depth | Depth of the footprint in cells (1..15) **[code]** |
| 0x0E | u8 | push | Argument of `func_800C8E50(player, lift, b, 0xC)` that runs while the lift's flag bit 0 is set (the lift pressed against the player); 0 in 81 %, 0x0A, 0x23, 0x80 ... (probably the damage of being crushed [guess]) **[code]** |
| 0x0F | u8 | flags | Bit 2 (`0x04`) is set in all records [unknown]. **Bit 5 (`0x20`) = ceiling lift** (187 records): its footprint cells get cell flag bit 3 and the lift number in cell byte 5; otherwise (199 records) cell flag bit 2 and the number in byte 4. Run time bits: bit 0 = pressing on the player, bit 6 (`0x40`) = the player stands on it (carried along); both are cleared every frame (`&= 0xBE`) **[code]** |
| 0x10 | u8 | power | **Power**, `>= 0x80` = the lift is powered (357 records `0x80`, 19 `0x7F`) **[code][disc]** |
| 0x11 | u8 | model | Model number `b + 0x160` of the lift (its animations), `0xFF` = none (76 records) **[code]** |
| 0x12 | u8 | speed | Default speed index: with the speed kind 0 in a script command, the speed is `D_8008EA04[b]` per frame (table of 16 `s32`: 6, 12, 19, 25, 31, 38, 44, 51, 57, 63, 70, 76, 82, 89, 95, 102). Seen: 8 (197), 4 (122), 2, 0x80, 0xFF ... **[code]** |
| 0x13 | u8 | start | Start height `b << 5` (0..8160) **[code]** |

The speed kind `k` of the script commands: `0` = the record's speed byte, `1..16` = `D_8008EA04[k - 1]`, `0xFF` = jump to the target at once.
`Force Lift` targets: `0` = the lower height, `1` = the upper height, `0xFF` = toggle. `Lift goes to hgt` uses the point `rec[2] / 256` of the
way between lower and upper. State machine (`func_800AA59C`): 3 = init, `0x1B` = at rest, `0x1D` = start of a move (plays the model's
start animation), `0x1C` = moving; `func_800AA86C` adjusts the target height of the lift that is above or below an actor and sets its flag bit 0 / 6.
