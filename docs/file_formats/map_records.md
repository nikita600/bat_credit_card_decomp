[Index](README.md)

# Records in the body of a map (`MAP0`)

The tables of the body (header offsets `H+0x24` .. `H+0x44`, see [maps_and_levels.md](maps_and_levels.md)).
Evidence: **[code]** = read in the ported code, **[asm]** = read in the OVL2 assembly (the function is not ported yet),
**[disc]** = statistics over the 683 maps of the disc.

## Enemy record (36 bytes, `H+0x24`, count `u16[0x58]`)

2015 records in 320 of the 683 maps **[disc]**. The record index is the enemy number used by the script commands
`Enemy(n).Power += x`, `Enemy(n).Power = x`, `Give world position to enemy (n)`, `Wait until enemy n has property p`, ...
(handlers `func_800C626C`, `func_800C63F0`, `func_800C64CC` ... **[asm]**).

Spawning: `func_800C53B4` (0x800C53B4, `ovl2_enemies.c`) creates the enemy `idx` of a map piece. The record must be active
(flag 4 of the flags, or power >= 0x80) and the progress filter `func_800A31C0(b0B, h1C)` must allow it (see "Progress window" at the end). The new object keeps a pointer to the record
(`obj+0x34`), the record keeps a pointer to the object (the first word, 0 in the files).

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u32 | slot | Run time: pointer to the file slot of the running enemy (0 in all files) **[code]** |
| 0x04 | s16 | x | Position inside the piece, 0..32767 (214..32600 seen); added to the piece origin `(cell % 128) << 15`, then snapped to the middle of a 512 unit cell (`& ~0x1FF`, `+ 0x100`) **[code]** |
| 0x06 | s16 | z | Same for z (the origin is `(cell / 128) << 15`) **[code]** |
| 0x08 | u8 | class | **Enemy class** 0..27, index of a 12-byte record of the OVL2 table `D_800D1FB8`: byte 0 (0..5) selects one of six defeat effect routines (`func_800C0F28` -> `func_800CD2DC`; an object with flag `0x2000` uses 1), word 4 (400..500) is the reach used by the move code (`func_800C0F6C`, `func_80092024`), word 8 is stored in `D_800D0724` when the enemy engages the player (`func_8009CA30`, not in levels 2 and 9; probably a music cue [guess]) **[code][asm]** |
| 0x09 | u8 | power | **Power**, set and changed by the scripts. `>= 0x80` = the enemy is present: `Power +=` / `Power =` taking an absent enemy up to `0x80` or more spawns it (or, if its object still exists, sets state 0x1A); `Power =` below `0x80` on a present enemy puts it into state 0x19 (killed). Initial values: `0x7F` in 1957 records (absent until a script raises it), `0x80` in 33 (present from the start), `0x7E` in 24 **[asm][disc]** |
| 0x0A | u8 | facing | Facing in 32 steps: yaw = `((0x30 - b) & 0x1F) << 7` (12-bit angle, 0x80 per step), 0..31 **[code]** |
| 0x0B | u8 | from | Start of the **progress window** (`func_800A31C0(from, len)`); 0 (95 %), 1, 0xFF, 0x0E **[code][asm]** |
| 0x0C | u8 | event | Script / event number started by the state function `func_800C46B0` at its first call when `0 < b < 0x80` (`func_800A2130`); 0x3C, 0x7D, 0x3D, 0x3E, ... seen **[code]** |
| 0x0D | u8 | init | Argument of `func_80090448_2` at spawn; 5 in all records **[code][disc]** |
| 0x0E | u8 | b0E | 0x1C in 95 %, 0 / 0xAA / ... No reader found (EXE and all overlays scanned) [unknown] |
| 0x0F | u8 | b0F | 6..10, 7 in 95 %. No reader found [unknown] |
| 0x10 | u16 | h10 | Overwritten with `0x2800` when the enemy is set up (`func_800C6800`), so the file value (0 in 67 % of the low bytes) is not used **[asm]** |
| 0x12 | u16 | h12 | Overwritten with `0x400` at set-up, like `h10` **[asm]** |
| 0x14 | u16 | model | **Model number** (32..55, 19 distinct values) looked up with `Models_GetEntry`. The state functions also switch on it (0x31, 0x32, 0x33 are the three variants of one family in `func_800C512C`) **[code]** |
| 0x16 | u16 | flags | Bit 1 (`0x02`): the enemy gets an extra object (`func_8002747C`). Bit 2 (`0x04`): active whatever the power. Bit 6 (`0x40`): **large enemy**: set-up gives the object flag `0x40000` (its collision radius then comes from the model, `ovl2_text_8008FEA4.c`) and `obj+0xB2 = 0x800` **[asm]**. Bits 0 (`0x01`) and 7 (`0x80`): the state the enemy goes to when it is hit (`func_800C9C24`, OVL2: bit 7 -> state `0x54`, else bit 0 -> `0x18`, else `0x53`), and either bit makes it ignore the gadgets with the models 0x77..0x7A (`func_800B8558`) **[asm]**. Seen: 0x03 (1019), 0x02 (709), 0x82 (217), 0xC2 (41), 0x8A, 0x0B, 0x83, 0x42. Bit 3: no reader found [unknown] **[code]** |
| 0x18 | u16 | health | Hit points (20..1000, 28 distinct values). A comparison with the current power decides when the enemy is down; the debug message prints it as "health"; an enemy with exactly 1000 deals no damage (`func_800C8250` returns 0) **[code][asm]** |
| 0x1A | u16 | type | **Enemy type** 1..46 in the file. At level load `Asset_Load_Enemies` (0x800C5728) collects the distinct types of the level, copies their 210-byte type records from the sub file `NMES` of `INGAME.MCD` into a table (`D_800D2114`) and **replaces this field by the index in that table**; in the exterior the set-up subtracts 26 instead (see `NMES`). The state functions index the table with it (`func_800C1D9C(anim, type)`) **[code][asm]** |
| 0x1C | u16 | len | Length of the progress window; `0xFF` (86 %) = open ended, also 0xFE, 0x3C, 0x37, ... **[code][asm]** |
| 0x1E | u16 | weapon | Attack / weapon number: index of a 40-byte record of the OVL2 table `D_800D15B8` (the same table as the player's gadgets; an index from 0x18 up is reduced by 2). The "attack on sight" state (`func_800C40C4`) attacks only when the target is closer than the record's halfword +0x20 plus 0x200. 0xFF or 0x18..0x1F **[code]** |
| 0x20 | u16 | strength | **Damage in percent**: the hit value of the current attack animation (halfword +4 of the `N` chunk) is scaled by this byte / 100 (`func_800C8250`; 0 = 100 %). Only the low byte is read (`lbu`) **[asm]** |
| 0x22 | u16 | - | 0 in all records |

(Names are mine. For the "[unknown]" fields no reader was found in the EXE or any overlay, ported or not: the asm was scanned for
loads through the record pointer `obj+0x34`.)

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
  `0x834`) to the start of the table and does not rewrite the type field (the exterior pieces are loaded later, while the player drives
  around). Instead the enemy set-up `func_800C6800` (OVL2) **subtracts 26 from a type of 26 or more** in these three levels when the enemy
  is created, so the exterior types 26..34 become the indices 0..8 of the copied block **[code][asm]**.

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
**Who uses the tables.** An enemy's slot state number is the table id: while the state is `0x1D`..`0x28` the enemy update
(`func_800C76C8`, OVL2) calls `func_800C303C` with it and gets the next **action**. The action is an index into the table of 61
action functions at `0x800D1DF0` (`ovl2_enemies.c`); the function plays an animation slot of the type record (the `anims` array above)
and returns the next state **[code][asm]**:

| Action | Function | What it does |
|--------|----------|--------------|
| 0, 1, 2 | 0x800C3B64 / 3BE0 / 3C40 | Play animation slot 4 / 5 / 6 while turning to the target |
| 3 | 0x800C3CA0 | Wander: walk along the path graph to a random neighbour node (animation 0xE2) |
| 4 | 0x800C3EFC | Take animation slot 4 and turn to the target |
| 5..8 | 0x800C3F84.. | Walk along the path, animation mode 0, from heading side 0..3 (`func_800C3780(side, 0)`) |
| 9..12 | 0x800C4024.. | Same with animation mode 1 (`func_800C3780(side, 1)`) |
| 13 | 0x800C40C4 | Attack on sight: when the target is in reach of the weapon (`weapon` of the enemy record), animation slot 0x17 |
| 14..29 | 0x800C432C.. | **Attack** with animation slot 7..0x16 (`func_800C41EC(slot)`, action `n` uses slot `n - 7`) |
| 30 | 0x800C456C | Get hit (animation 0x19 / 0x1A) |
| 31 | 0x800C468C | Same as action 0 |
| 32 | 0x800C46B0 | Stunned; starts the record's script (`event`) once |
| 33 | 0x800C47F0 | Hit reaction; dies when the type has no hit points left |
| 34..38 | 0x800C49C0.. | Play animation slot 0x1E..0x22 to its end |
| 39 | 0x800C4A90 | Play animation slot 6 in a loop |
| 40 | 0x800C4ADC | Play animation 0x15C |
| 41, 44 | 0x800C4B20 / 4CC0 | Go to the state stored in the object (`obj+0x66`) |
| 42 | 0x800C4B38 | Face the player (animation 0x1A) |
| 43 | 0x800C4C2C | Random one of the animations 0x45 / 0x46 |
| 45 | 0x800C4CEC | Animation slot 0x1F |
| 46 | 0x800C4D40 | Get hit, variant of 30 |
| 47, 48 | 0x800C4E2C / 4E78 | Turn to the target, animation 0x45 / 0x46 |
| 49, 50 | 0x800C4FB8 / 4FDC | Walk to the player with animation slot 0 / 1 |
| 51 | 0x800C50E0 | Turn to the target, animation slot 2 |
| 52 | 0x800C4EC4 | Animation held in `obj+0x84` |
| 53..56 | 0x800C4F18.. | Animation 0x154 |
| 57 | 0x800C512C | Stalk the player |
| 58 | 0x800C530C | Animation 0x134 |
| 59, 60 | 0x800C5334 / 5374 | Animation 0x104 / 0x105 for model 0x20, else 0x7C / 0x7D |

(The short descriptions are taken from the ported functions; see their comments for details.) In the example of type 1 above, table
`0x1E` chooses mostly between attacks 14, 15, 16, 19 and 21.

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
| 0x09 | u8 | flags | Bit 0: snap to the cell middle. Bit 1: queue in the world object's own list (`host+0x670`) instead of the global one. Bit 2: the object can be destroyed and brought back: it is created even when its power is below `0x80`, and destruction goes to state `0x23` instead of `0x19`. Bit 3 (`0x08`, 32 % of the records): the hit test `func_800C9730` (OVL2) uses the box class asked for by the caller (low bits of its mask) instead of the fixed class 4 **[asm]**. Bit 4 (`0x10`): a hit uses no light / medium reaction (only `bF`); set at run time in level `0x11`. Bit 5 (`0x20`): the energy limit for the damage tiers is `h16` (otherwise `h18`). Bit 6 (`0x40`): the height comes from the ceiling of the cell instead of the floor. Bit 7 (`0x80`): on a hit the script `bC` is started **[code]** |
| 0x0A | u8 | type | **Behaviour**, 0..12. Selects the state function from the table at 0x800628E0 (see below). 0 in 59 %, 12 in 21 % **[code][disc]** |
| 0x0B | u8 | len | Length of the progress window `func_800A31C0(b14, b0B)`; 0xFF (44 %) = open ended **[code][asm]** |
| 0x0C | u8 | script | Script / event number started by the object when it is hit (flag bit 7), when the effect ends (`Fsm_EffectDone`) or at the first call of the state; valid when `0 < b < 0x80`, afterwards set to 0xFF when it was used. The type 4 state function (`func_80037F64`) also passes `b << 8` to `func_800A7834` (attached camera object). 0 in 80 % **[code]** |
| 0x0D | u8 | react1 | Reaction code for a **light hit** (damage below half of the energy limit) **[code]** |
| 0x0E | u8 | react2 | Reaction code for a **medium hit** (below 3/4 of the limit) **[code]** |
| 0x0F | u8 | react3 | Reaction code for a **heavy hit** **[code]** |
| 0x10 | u8 | arg10 | Type dependent: stored in the object (`obj+0x3C`, a model variant / flags word) at spawn; in the big enemy types `arg * 512` is a distance **[code]** |
| 0x11 | u8 | model | Model: `0xA0 + b` (the usual case), `0x1E0 + b` for the kinds accepted by `func_8003970C`, `b` for kind `0x58`. For the kinds `0x59` / `0x65` it is the height `b << 5`. 0xFF in 33 % **[code]** |
| 0x12 | u8 | facing | Facing in 32 steps: yaw = `((0x30 - b) & 0x1F) << 7` **[code]** |
| 0x13 | u8 | power | **Power**, `>= 0x80` = the object is present/powered. The scripts add to it, subtract from it or set it; crossing up creates the object (or sets state `0x1A` if it exists), going below `0x80` destroys it (state `0x19` / `0x23`). Initial values `0x80` (59 %), `0x7F` (26 %), `0x85`, `0x8A`; `0xFF` is not counted down by the state function that decrements the power per hit **[code][disc]** |
| 0x14 | u8 | from | Start of the progress window; 0 in 99 % **[code][asm]** |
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

## Pickup record (20 bytes, `H+0x28`, count `u16[0x5A]`)

5600 records **[disc]**. Items that lie in the level and are collected by walking over them: health, ability upgrades, gadgets, clues.
The record index is the number in the script commands `Pickup(n).Power +=/-=/=`, `Give world position To pickup (n)`, `Wait until pickup n
has property p` and `Kill if pickup n has property p` (`func_800B7E40` .. `func_800B82F4`, [map_scripts.md](map_scripts.md)). Spawning:
`func_800B7A40` (0x800B7A40, OVL2 `text_800B2F4C`), all pickups of a piece by `func_800B7C9C` when the piece is set up. Collection:
`func_800B7620` -> `func_800B754C` -> `func_800B67AC` **[asm][disc]**.

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u32 | slot | Run time: pointer to the running pickup's slot (0 in all files) |
| 0x04 | u16 | x | Position inside the piece, added to `(cell % 128) << 15` |
| 0x06 | u16 | z | Same for z, origin `(cell / 128) << 15`. The height is the floor of the cell (or the ceiling minus `0x500` with flag `0x40`) |
| 0x08 | u8 | preset | 0..60; follows the kind one to one (e.g. kind 0x10 -> 14, kind 0x51 -> 28, kind 0 -> 0 / 60 / 1 with the three health sizes). Not read by the code; probably the item template of the editor [guess] **[disc]** |
| 0x09 | u8 | behaviour | Index of the state function (table `0x8008EE78`): `0` lies still (`func_800B7620`), `1` floats up and down and spins (`func_800B784C`), `2` hidden: not created until a vehicle hands it out (`func_800B7D14`, called by the vehicle state `func_800ADB74` each time its counter `f120` passes another multiple of 600: the last pickup of the piece with behaviour 2 gets behaviour 0 and power `0x80` and appears at the vehicle's position), `3` falls to the floor, then floats (`func_800B7960`). Seen: 1 (2791), 0 (2070), 2 (641), 3 (98) |
| 0x0A | u8 | power | `>= 0x80` = present. Initial `0x7F` (3942) or `0x80` (1652). Raising it to `0x80` with a script creates the pickup |
| 0x0B | u8 | flags | Bit 6 (`0x40`): placed under the ceiling. 0 in 5568 records |
| 0x0C | u8 | script | Event script started when the pickup is collected (`func_800A2130`), `0xFF` = none (5460) |
| 0x0D | u8 | from | Start of the progress window (`func_800A31C0(b0D, b0E)`) |
| 0x0E | u8 | len | Length of the progress window, `0xFF` = open ended |
| 0x0F | u8 | kind | **What is collected**, 0..0x59 (the "collection behaviour" of the script command 0x7D), see below. At spawn `func_800B7448` replaces some kinds depending on the day (`Var(0x23)`) and the number of finished missions with kind 7 or 0x20 and amount 1 |
| 0x10 | u16 | model | Model number of the item (96..130; the gadget kinds use 130) |
| 0x12 | u16 | amount | "Data1": how much is given (health points, levels, items) |

**Kinds** (`func_800B67AC`, jump table at `0x8008EE88`; `def` is the player's character record, the `ActorDef` that is also saved,
see [save_slot.md](save_slot.md); the message number is the line of the level's `<LANG>0` text file shown at collection):

| Kind | Effect | Message |
|------|--------|---------|
| 0 | Health: `def+0x26 += amount` (10 counts double), at most 100 | 4 "health" |
| 1, 2, 3 | Ability levels `def+0x1C / 0x1D / 0x1E += amount`, at most 100 | 3 "increased abilities" |
| 4, 5, 6 | Temporary boost: `def+0x1F / 0x20 / 0x21 += level * amount / 100`, at most 150, with a 60 tick timer in the player object | 2 "temporarily improved" |
| 7 | `def+0x24 += amount * 60`, at most 360 | 5 "power cell" |
| 8 | `def+0x22 += amount`, at most 6 | - |
| 9 | Full restore: health 150, boosts back to the ability levels, player flag 8 | - |
| 0xA | Health and the three boosts set to 150, player flag 0x10 (flag 8 cleared) | - |
| 0xB | `def+0x23 += 1`, at most 6 | - |
| 0xC | Always taken, model 0x7B | 1 "gadget" |
| 0x10..0x1F, 0x22, 0x24, 0x25 | **Gadget** `kind - 0x10`: sets bit `kind - 0x10` of `def+0x28` and adds `amount` to the count `def[0x38 + kind - 0x10]` (at most 10; at most 1 for 0x1F and 0x22; 0x24 only for character 1, 0x25 not for character 0) | 1 "gadget" |
| 0x20, 0x21, 0x39 | Character dependent gadget: the index is chosen by the character `Var(0x28) & 3` (e.g. 0x20 -> index 8 / 12 / 10 for the characters 0 / 1 / 2) | 1 "gadget" |
| 0x30, 0x31, 0x33..0x38 | Second item set: bit `kind - 0x30` of `def+0x2C`, count `def[0x4E + kind - 0x30]` | 1 "gadget" |
| 0x50..0x59 | **Clue**: fires the next clue event of a kind (`func_800BF7F4`, `func_800BF954`, ... in `ovl2_text_800BED5C.c`); when there is none left, 5 health instead (not for 0x59) | 0 "clue" |
| other | Nothing | - |

## Texture animation record (12 bytes, `H+0x40`, count `u16[0x62]`)

16 290 records **[disc]**. Animated surfaces (screens, water, lights): a map polygon whose render flags have bit `0x1000` takes its uv
reference from the record named by the polygon's uv ref instead (`Render_GetUv`, `text_a1.c`). Script commands `Anim(n).Power +=/-=/=`,
`Start Anim n`, `Force Anim n`, `Reset Animation n` and the frame commands 0x6A / 0x6B (`func_800A1718` .. `func_800A1C64`, OVL2) **[code][asm][disc]**.

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | u16 | script | Number of the script that animates the record (128..), started by `func_800A20B8`; `0x100` or more = none (`0x17F` in 6845 records) |
| 0x02 | u16 | power | `>= 0x80` = running: crossing `0x80` upwards starts the script (or sets state `0x1A` of a running one), going below stops it. `0x7F` in 10 582 records, `0x80` in 3740 |
| 0x04 | u16 | base | uv reference at the start (`page << 13 | index`), copied to `cur` by `Reset Animation` |
| 0x06 | u16 | cur | Current uv reference; the script's frame commands write it. Equal to `base` in all files |
| 0x08 | u32 | slot | Run time: the running script's slot (0 in all files) |

## Colour index record (4 bytes, `H+0x44`, count `u16[0x68]`)

31 265 records, at most 128 per map **[disc]**. Used by the Gouraud quad handler `func_80020CCC` (`text_a1.c`): the low 7 bits of the
command's opcode byte select the record, and its four bytes are indices into the colour table of the piece (`obj+0x0C`, the light colours):
byte `k` is the colour of the command's vertex `v[k]` (values 0..120 seen) **[code][asm][disc]**. (Byte 0 goes to GPU vertex 2, byte 1 to 3,
byte 2 to 1, byte 3 to 0; the quad's GPU vertices are `v[3], v[2], v[0], v[1]`, see the primitive records in [models.md](models.md#primitive-records-render-commands).
An earlier version of this line had the order wrong.)

## Light record (20 bytes, `H+0x3C`, count `u16[0x56]`)

12 666 records, at most 79 per map **[disc]**. **Light `n` drives the colour word `n` of the piece's colour table** (`obj+0x0C + n * 4`, the
colours the polygons use): the light code copies `colourA` or `colourB` there, or a blend of the two. Per-map setup `func_800B560C` (OVL2,
called from `func_8002F574`), switching `func_800B540C` (on) / `func_800B5540` (off), per frame `func_800B58A0` for every loaded piece
(`func_800B5DAC`); the script commands `Light(n).Power +=/-=/=` (`func_800B56FC` and its relatives) change the power of record `n` **[asm]**.

| Offset | Size | Field | Description |
|--------|------|-------|-------------|
| 0x00 | 3 x u8 | colourA | RGB colour (byte 3 is 0), shown in state 1 |
| 0x04 | 3 x u8 | colourB | RGB colour (byte 7 is 0), shown in state 0 |
| 0x08 | s16 | t0 | Timing value 0, meaning depends on the mode (below) |
| 0x0A | s16 | t1 | Timing value 1 |
| 0x0C | s16 | t2 | Timing value 2 |
| 0x0E | s16 | t3 | Timing value 3 |
| 0x10 | u8 | mode | **Effect mode** 0..7 (bit 7 ignored), see below. Seen: 0 (7698), 6 (3445), 7 (922), 2 (344), 5 (194), 1 (62), 3 (1) |
| 0x11 | u8 | state | In the file: bits 0-1 set (`0x03`), bit 6 / bit 7 = at map set-up mix `colourA` / `colourB` half and half with the piece's `TINT` colour (`LoadAverageCol`, weights 0x800). At run time the byte becomes the current state: 1 = `colourA` shown, 0 = `colourB` |
| 0x12 | u16 | power | **Power**, `>= 0x80` = light on (10 750 records have `0x80`). Changed by the scripts; going from below to `>= 0x80` calls `func_800B540C(n)` (switch on), the per-map setup calls `func_800B5540` for the lights below `0x80` |

**Modes** (`func_800B58A0`, run every frame while the light is on; mode 0 runs while `t2 != 0`). `Var(0)` / `Var(1)` are the random
values the engine refreshes every frame (see [save_slot.md](save_slot.md)) **[asm][disc]**:

| Mode | Effect |
|------|--------|
| 0 | Fade: `t2` is the step (+ / -), `t3` the position; the colour is blended between A and B (`LoadAverageCol`), the fade towards B takes `t0` frames, towards A `t1`. Stops at the end. Most mode 0 lights have all four values 0 (static) |
| 1 | Blink `t0` times, switching every `Var(0) + 1` frames (`t1` counts down) |
| 2 | Random flicker: A for `Var(1)` frames, B for `Var(0)` frames (`t0` counts down) |
| 3 | Regular blink: A for `t0`, B for `t1` frames (`t2` counts down) |
| 4 | Static |
| 5 | Fast random flicker: like 2 with half the times |
| 6 | Pulse: `t1` counts frames modulo the period `t0`; from frame `t2` on for `t3` frames the colour fades to the other one and back |
| 7 | Periodic switch: period `t0`, colour B from frame `t2` for `t3` frames, A otherwise |

The switch functions set the start values of the counters for each mode (`jtbl_8008EE18`).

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

## Progress window (`func_800A31C0`)
Enemies, 3D objects and pickups carry a pair `from`, `len` that decides whether they appear: `func_800A31C0(from, len)` (OVL2) returns 1
when `from <= v <= from + len` **[asm]**. `v` is the **mission time** `Var(0x22)` (half minutes since the current mission started, see
[save_slot.md](save_slot.md)), replaced by `0` when the level is not the current mission and not yet done, and by `0xFF` when the level's
mission is done (flags bits 0 / 1 of `D_800D2A90`, built by `func_800A23E4`). So `from = 0, len = 0xFF` = always; `from = 0xFF` = only
after the mission is done; a small `len` = only in the first part of the mission.
