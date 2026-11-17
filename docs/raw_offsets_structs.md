# Draft structs for raw-offset accesses (not in the headers yet)

Kept out of `include/` while other work touches the same files. When the headers are free again, apply
`docs/raw_offsets_saveslot.patch` (`git apply --ignore-whitespace docs/raw_offsets_saveslot.patch`): it adds `SaveSlot`
and converts the users below. Verified at the time: HEAD vs patched machine code identical for all four C files
(`objdump -d`); difftest/mutation not re-run because the shared build dir was busy.

## SaveSlot (0x12E0 bytes)
Slot of the card buffer of OVERLAY6 (`D_80018AE8`, three slots) and the same layout the loader hands to
`func_800A6388` / `func_800BFFAC` / `func_8009AE70` (`D_80010000`).

```c
typedef struct SaveSlot {
    u16 used;                    /* 0x00: non-zero when the slot holds a game */
    u8 pad02[2];
    u8 actorDefs[3][0x40];       /* 0x04: kind records 0 / 2 / 1 (func_8009AD7C / func_8009AC88) */
    u8 evRecords[0xBB4 - 0x0C4]; /* 0x0C4: event records (0xAF0 bytes, D_800D2FE0, func_800BFF28); rest not mapped */
    u8 evGroups[0x258];          /* 0xBB4: event groups (D_800D3AD0) */
    u16 evCount0;                /* 0xE0C: D_800D1B98 */
    u16 evCount1;                /* 0xE0E: D_800D1B99 */
    u16 evCount2;                /* 0xE10: D_800D1B97 */
    u8 pad0E12[2];
    u8 evOrder[4];               /* 0xE14: D_800D1B9C */
    u8 pad0E18[0xE3B - 0xE18];
    u8 playDay;                  /* 0xE3B: shown as day + 1 */
    u8 playHour;                 /* 0xE3C: shown as (hour + 19) % 24 */
    u8 playMin;                  /* 0xE3D */
    u8 playSec;                  /* 0xE3E */
    u8 pad0E3F[0x12C8 - 0xE3F];
    u32 pos12C8, pos12CC, pos12D0;   /* 0x12C8: three words kept in D_800D12F0..F8 (func_800AB118/150) */
    u16 pos12D4;                 /* 0x12D4: D_800D12FC */
    u8 pad12D6[2];
    u16 optSfx;                  /* 0x12D8: func_80043030 (volume?) */
    u16 optMusic;                /* 0x12DA: func_80040160 (volume?) */
    u16 opt12DC;                 /* 0x12DC: func_8002CD74 */
    s8 opt12DE;                  /* 0x12DE: D_8006A078 */
    u8 opt12DF;                  /* 0x12DF: func_8003D4F0 */
} SaveSlot;                      /* 0x12E0 */
```

Users (raw access -> field):
- `ovl6_saveload.c` func_8001734C: `slot[0xE3B..0xE3E]`, `*(u16 *)slot`; func_80017A64 area: `*(u16 *)(D_80018AE8 + idx * SLOT_SIZE)`;
  func_8001790C: `D_80018AE8 + off` passed to the save helpers.
- `ovl2_text_800A6388.c` func_800A6388 / func_800A6474: `0x12D8 / 0x12DA / 0x12DC / 0x12DE / 0x12DF`.
- `ovl2_text_800A73C8.c` func_800AB118 / func_800AB150: `0x12C8 / 0x12CC / 0x12D0 / 0x12D4`.
- `ovl2_text_800BED5C.c` func_800BFF28 / func_800BFFAC: `0xC4`, `0xBB4`, `0xE14`, `0xE0C / 0xE0E / 0xE10`.
- Still unmapped: `0xC4..0xBB4` inner layout, `0xE18..0xE3B`, `0xE3F..0x12C8` (written by func_800A3E30 / func_8009AEC8).

## Next drafts
See `docs/raw_offsets_plan.md` for the candidate list. Add each new draft here as its own section; apply as a patch later.
