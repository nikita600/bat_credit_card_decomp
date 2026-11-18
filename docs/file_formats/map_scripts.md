[Index](README.md)

# Map scripts (script section of `MAP0`)

The script section of a map body (header offset `H+0x38`, see [maps_and_levels.md](maps_and_levels.md)) holds the event and
animation scripts of the piece. Evidence: **[code]** = ported C, **[asm]** = OVL2 assembly, **[disc]** = all 683 maps.

## Layout **[code][disc]**
Repeated `u16[0x66]` times: `u16 n; u16 reserved (always 0); n x command`. A command is 4 bytes `{u8 opcode, u8 a, u8 b, u8 c}`.
`Map_MapAssetSetup` builds a table of pointers to the scripts (`obj+0x25C`). Walking the scripts one after another reaches `H[0x3C]`
exactly in all 683 maps.

- **Script numbers 0..127** are event scripts. They are started by script commands (`Start event`, `Goto event`), by the map records
  (the `script` byte of enemies, 3D objects and pickups) and by the mission logic: `func_800A2328(n)` starts script `n` in every
  loaded piece; it is called with `2` when a new mission starts (`func_800A2778`) and with `4` when the mission is due
  (`func_800A2A68`) **[asm]**.
- **Script numbers 128+** are the loops of the texture animations (`Anim(n)`, the 12-byte table at `H+0x40`, see
  [map_records.md](map_records.md)). A record whose script number is `0x100` or more has no script (`0x17F` in 6845 of the 16 290 records).

## Interpreter **[asm]**
`HandleGameCommands` (0x800A1CAC, OVL2) runs a script: for each command it calls `handler[opcode]` from the table at `0x800D0D78` (130 entries,
opcodes `0x00`..`0x81`; a larger opcode is reported with a debug message and skipped). The handler gets the command and the script's
slot. The low 4 bits of its return value decide what happens next:

| Code | Meaning |
|------|---------|
| 0 | The handler changed the line itself (goto); continue with the new line |
| 1 | Wait: run the same command again in the next frame |
| 2 | Terminate the script |
| 3 | Go to the next command and continue in this frame |
| 4 | Go to the next command, continue in the next frame |

A script ends after its last command.

`goto line n` (`EV_GOTO_LINE`, used by 0x37-0x3A) counts lines from 0 (line `n` is the command at `base + n * 4 + 4`). A line past the number of
commands is **not taken** (the handler returns 3 and the script goes on); a line equal to the number of commands ends the script **[asm]**.
Compare operator of 0x32, 0x33, 0x3B (`func_800A0BE0`, byte `b`): 0 `=`, 1 `<>`, 2 `>`, 3 `<` (the first operand against the second); any other
value never holds. `Flag(a) = b` (0x34, 0x35): `b = 1` means the flag is set, any other value means clear. `Loop (0xFF)` never ends. "Wait until ..." commands return 1 until the condition holds, "Terminate if ..." return 2.

## Commands
The names are the debug format strings of the game (table of pointers at `0x800D0B70`, one per opcode); `a`, `b`, `c` are the three
argument bytes in order. Opcodes whose handler is the "illegal" stub `0x800A0C5C` are left out (0x07-0x09, 0x10-0x13, 0x1B, 0x1D,
0x26-0x31, 0x42, 0x49-0x4B, 0x69, 0x6C, 0x71-0x77). Three opcodes print `Illegal %d` but have a real handler; their meaning is
read from the code.

| Opcode | Debug text / meaning | Handler |
|--------|----------------------|---------|
| `0x00` | `Enemy(%d).Power += %d` | 0x800C626C |
| `0x01` | `Enemy(%d).Power -= %d` | 0x800C6340 |
| `0x02` | `Enemy(%d).Power = %d` | 0x800C63F0 |
| `0x03` | `Give world position To enemy (%d)` | 0x800C64CC |
| `0x04` | `Wait until enemy %d has property %d` | 0x800C65FC |
| `0x05` | `Kill if enemy %d has property %d` | 0x800C6688 |
| `0x06` | `Kill all enemies` | 0x800C6714 |
| `0x0A` | `Pickup(%d).Power += %d` | 0x800B7E40 |
| `0x0B` | `Pickup(%d).Power -= %d` | 0x800B7F14 |
| `0x0C` | `Pickup(%d).Power = %d` | 0x800B7FC4 |
| `0x0D` | `Give world position To pickup (%d)` | 0x800B80A0 |
| `0x0E` | `Wait until pickup %d has property %d` | 0x800B8268 |
| `0x0F` | `Kill if pickup %d has property %d` | 0x800B82F4 |
| `0x14` | `3DObject(%d).Power += %d` | 0x80038FE4 |
| `0x15` | `3DObject(%d).Power -= %d` | 0x800390B8 |
| `0x16` | `3DObject(%d).Power = %d` | 0x8003917C |
| `0x17` | `Give world position To 3DObject (%d)` | 0x800392F8 |
| `0x18` | `Is Object %d Powered up` | 0x80039270 |
| `0x19` | `Damage object %d, behaviour %d, -%d Hit pts` | 0x800394E0 |
| `0x1A` | `Wait until object %d has property %d` | 0x800393B4 |
| `0x1C` | `Use object %d as camera for %d 1/10th secs, flags=%d` | 0x800395A0 |
| `0x1E` | `Lift(%d).Power += %d` | 0x800AAC24 |
| `0x1F` | `Lift(%d).Power -= %d` | 0x800AAC88 |
| `0x20` | `Lift(%d).Power = %d` | 0x800AACEC |
| `0x21` | `Force Lift(%d) to %d, spd(%d)` | 0x800AAEB4 |
| `0x22` | `Kill if lift(%d) not powered` | 0x800AAD44 |
| `0x23` | `Lift(%d) goes to hgt(%d), spd(%d)` | 0x800AAFB8 |
| `0x24` | `Wait until Lift(%d) stops` | 0x800AADAC |
| `0x25` | `Change lift model to %d` | 0x800AB088 |
| `0x32` | `Wait until Var(%d) [%d] %d` | 0x800A0C8C |
| `0x33` | `Terminate if Var(%d) [%d] %d` | 0x800A0CD8 |
| `0x34` | `Wait until Flag(%d) = %d` | 0x800A0D8C |
| `0x35` | `Terminate if Flag(%d) = %d` | 0x800A0DF4 |
| `0x36` | `Goto if Flag(%d) = %d, event %d` | 0x800A1688 |
| `0x37` | `if Var(%d) = %d, goto line %d` | 0x800A1470 |
| `0x38` | `if Var(%d) <> %d, goto line %d` | 0x800A14E8 |
| `0x39` | `if Flag(%d) = SET, goto line %d` | 0x800A1568 |
| `0x3A` | `if Flag(%d) = CLEAR, goto line %d` | 0x800A15FC |
| `0x3B` | `Terminate if Var(%d) [%d] Var(%d)` | 0x800A0D24 |
| `0x3C` | `Var(%d) += %d` | 0x800A1058 |
| `0x3D` | `Var(%d) -= %d` | 0x800A1118 |
| `0x3E` | `Var(%d) = %d` | 0x800A1144 |
| `0x3F` | `Var(%d) -> Var(%d)` | 0x800A1160 |
| `0x40` | `Var(%d) = Random(0 -> %d)` | 0x800A10BC |
| `0x41` | `Var(%d) = Var(%d) + Var(%d)` | 0x800A1084 |
| `0x43` | `Toggle Flag(%d)` | 0x800A11FC |
| `0x44` | `Set Flag(%d)` | 0x800A1188 |
| `0x45` | `Clear Flag(%d)` | 0x800A11C0 |
| `0x46` | `Debug Marker (%d)` | 0x800A0C64 |
| `0x47` | `Press a key...` | 0x800A0C6C |
| `0x48` | `Turn on full debugging` | 0x800A1C98 |
| `0x4C` | (debug text `Illegal %d`) **wait until level `a` is the current, unfinished mission** (`func_800A23E4(a) & 0x41 == 0x41`) | 0x800A39E8 |
| `0x4D` | `Set user defined camera attribute %d to be camera type %d` | 0x800AA308 |
| `0x4E` | `Use load buffer, type %d, flags %d` | 0x80032E68 |
| `0x4F` | `Wait For mocap slot to be free` | 0x800293C0 |
| `0x50` | `Wait (%d * 1/10sec)` | 0x800A0F6C |
| `0x51` | `Wait (%d frames)` | 0x800A100C |
| `0x52` | `Wait (%d seconds)` | 0x800A0FB8 |
| `0x53` | `Set trigger %d timer to %d` | 0x800B53CC |
| `0x54` | `User Attribute %d = %d` | 0x80032E28 |
| `0x55` | `Play CDDA track %d, Vol` | 0x80042EAC |
| `0x56` | `SFX %d, Vol %d` | 0x80041C1C |
| `0x57` | `--End of day--` | 0x800A39A0 |
| `0x58` | `Display hint message %d for %d 1/10ths of a sec.` | 0x8002D1A8 |
| `0x59` | `Kill if not chunk (X:%d, Y:%d in chunkmap)` | 0x8009A1A8 |
| `0x5A` | `Goto event (%d)` | 0x800A144C |
| `0x5B` | `Start event (%d)` | 0x800A1278 |
| `0x5C` | `Stop event (%d)` | 0x800A12D8 |
| `0x5D` | `Never run event (%d)` | 0x800A12B0 |
| `0x5E` | `Loop (%d) {` | 0x800A0E5C |
| `0x5F` | `} EndLoop` | 0x800A0EAC |
| `0x60` | `Cheat %d = %d (1=on, 0=off)` | 0x800B83F4 |
| `0x61` | (debug text `Illegal %d`) during the attract-mode replay (`Core_State == 0xC`) sets `D_80069D8A = 1`; no effect otherwise | 0x800A5AE4 |
| `0x62` | (debug text `Illegal %d`) **terminate unless the player stands in a cell whose zone byte 7 is `a`** | 0x8009A31C |
| `0x63` | `Loose game` | 0x800A39C0 |
| `0x64` | `Anim(%d).Power += %d` | 0x800A1838 |
| `0x65` | `Anim(%d).Power -= %d` | 0x800A18D4 |
| `0x66` | `Anim(%d).Power = %d` | 0x800A1A24 |
| `0x67` | `Start Anim %d` | 0x800A1718 |
| `0x68` | `Force Anim %d` | 0x800A1774 |
| `0x6A` | `Frame L:%d, H:%d, wait(%d)` | 0x800A17D0 |
| `0x6B` | `Frame L:%d, H:%d, wait(Random(%d))` | 0x800A1B80 |
| `0x6D` | `Reset Animation %d` | 0x800A1C64 |
| `0x6E` | `Light(%d).Power += %d` | 0x800B56FC |
| `0x6F` | `Light(%d).Power -= %d` | 0x800B5774 |
| `0x70` | `Light(%d).Power = %d` | 0x800B57EC |
| `0x78` | `Teleport to X=%d,Y=%d, Flag=%d` | 0x80099C58 |
| `0x79` | `Change player to character %d` | 0x80099E64 |
| `0x7A` | `Swimming function (1=on,0=off) %d` | 0x80099E88 |
| `0x7B` | `Change level to %d` | 0x8009A120 |
| `0x7C` | `Enable (1) Disable (0) player = %d` | 0x8009A144 |
| `0x7D` | `Give pickup, collection behav %d, Data1 %d` | 0x800B8388 |
| `0x7E` | `Player in car` | 0x8009A17C |
| `0x7F` | `Player into duct, direction %d` | 0x8009A034 |
| `0x80` | `Player out of duct, direction %d` | 0x8009A0A8 |
| `0x81` | `Start player combo %d` | 0x8009A210 |

Notes on the arguments (from the handlers, **[asm]** unless marked):
- `Enemy(n)`, `Pickup(n)`, `3DObject(n)`, `Lift(n)`, `Light(n)`, `Anim(n)`: `n` is the record index in the table of the piece that runs
  the script (enemy `H+0x24`, pickup `H+0x28`, 3D object `H+0x2C`, lift `H+0x30`, light `H+0x3C`, animation `H+0x40`). `Power += / -= / =`
  change the record's power byte; crossing `0x80` upwards creates / switches on the thing, crossing it downwards removes / switches it off.
- `Var(n)` is the byte `D_800D28A0[n]`, `Flag(n)` bit `n` of the words at `D_800D29A8` (see [save_slot.md](save_slot.md) for the indices the
  engine itself uses).
- `Frame L:a, H:b, wait(c)` (0x6A) writes `a | b << 8` as the current uv reference of the animation record the script belongs to and waits
  `c` frames; 0x6B waits a random time instead. `Reset Animation n` copies the record's base uv reference back.
- `Give pickup, collection behav a, Data1 b` (0x7D) runs the pickup collection code (`func_800B67AC`) for the player with kind `a` and
  amount `b`, as if a pickup of that kind had been collected.

## Seen on the disc **[disc]**
- Opcode `0x49` (illegal stub, does nothing) occurs 4 times; no other stub opcode is used.
- 17 commands have an opcode past `0x81` (`0xDF`, `0xFB`..`0xFE`), always with `a = b = c = 0`, always in script number 78 of the piece (in 17 pieces
  of `IB`, `IP`, `EA`, `EC`, `EP`, `ER`, `ES`); the game reports such an opcode and skips it.
- 169 of the 7981 `goto line` commands name a line past the end of their script (never taken).
