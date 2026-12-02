# difftest failures against the original code

State of 2026-12-01, commit `7563136`: **51 functions** differ from the original in `tools/difftest.py` (12 in the main EXE, 39 in OVERLAY2). All of them also failed at `ef20385`, before the PC port changes.

A failure means "the C and the original behaved differently on some random input". It can be a bug in the C, a limit of the test or a bad test setup. **None of these have been analysed yet.** Both PS1 test images (including the one with everything from C) run in DuckStation, but how many of these functions that play reached is unknown.

## Progress (2026-12-02): all resolved

A full `-n 300` run of all seven modules has no failure. The 9 graphics entries were no bugs of the C: the inner helpers of the
render core use registers of their own (they are now tested from `RenderPolyCommands`, which runs the whole core), difftest had no
COP2 (now emulated on the software GTE of the PC port, `tools/difftest_gte.py`) and the inputs were random garbage.
`DispatchSubdivision` is unused and stays unverified.

Real bugs found on this day: `MuzzleFlashState` (an extra store of `velX`; a muzzle offset of `z / 3` instead of `z / 6`).

Limits of what "passes" means: random inputs are not a proof; the GTE model is the same for both sides, so it shows that the C
drives the GTE like the original, not that the model is exact; `config/verification/port_verified.txt` still lists far from every
function (those have no mutation check).

**Unicorn trap:** a memory hook that fires on a store in a branch delay slot makes Unicorn run the first instruction of the branch
target twice. Use MMIO regions, or stop the run at the first hit.

## Progress (2026-12-01): 42 resolved, 9 left

The tables below still describe the state of `7563136`; remove nothing from them without updating this section. The resolved
functions pass `difftest.py -m ovl2 -n 1500 --no-sym`; no mutation checks were done. Setups: `tools/difftest_cases/ovl2_misc.py`.

**Bugs of the C code (they affected the PC build too):**

| Function | Bug |
|---|---|
| `CleanupBossHelper` | stored the result of `GetBossCounter` instead of `GetBossValue` |
| `ApplyAreaDamage` | passed 0 instead of the damage to `SetHitReactionSpeeds` for the player |
| `TestEnemyAttackOnPlayer`, `TestPlayerAttackOnEnemies` | passed no "skip" slot to `FindObjectByBodyCapsules`, so the attacker could be hit |
| `FindObjectByBodyCapsules` | returned the index of the last capsule, not of the nearest one (selects the hit reaction) |
| `TestWeaponSwingHit` | the object found by the wall probe (code 5) took no hit; the two hurt sounds were swapped |
| `SpawnProjectile` | start speed x came from the wrong field of the kind record (`id` instead of `velX`, twice); homing was switched off by bits of the address of a function instead of the record flags `0x18`; the launch sound came from `effect` instead of `launchSound` |
| `EnemyHitState` | the hit animation was never stored (`curAnim` got 1 instead of the result of `GetKindRecordHalfword`, twice) |
| `InitEnemyObject` | the enemy's y was set to the constant `0x800` instead of the result of `GetMessageVerticalOffset` |
| `BigEnemyState` | the result of `TryIncrementEffectCounter` was compared with 1 in 32 bits, the original masks it to 16 |

**Smaller differences, fixed in the C:** `CollectDoorDirections` (count not truncated), `AddPlayerStatusEffect` and
`GetShotDamageIndex` (`s16` parameter not extended by the callee), `ScaleDamageByLevelRecord` (read the record on a path that
does not).

**Test only, the C was right:** `ApplyHit`, `ComputeDamageFalloff` (division by zero), `FindByteInBuffer` (endless loop for
counts above 127), `CopyParticleColour`, `EmptyDebugFunc3` (the asm falls through into the next symbol).

**Map lights and particles (12 more):** the C was right except for one harmless value (`SmokeEmitterState` stored 1 instead of
the object pointer in a field that is only tested against zero). The failures came from random data: `StepLightRecords`,
`SwitchOffMapLight`, `UpdatePieceLights`, `UpdateMapLights`, `StartCellLightFlashes`, `AllocActorParticle`,
`ParticleExpandingRing`, `InitParticleFromEmitter`, `CreateDebrisParticle`, `SpawnDebrisCloud`, `SmokeEmitterState`,
`DrawFlareSpiral`.

**The other non-graphics functions (15):** only the four bugs above were in the C (`EnemyHitState`, `InitEnemyObject`,
`SpawnProjectile`, `BigEnemyState`); the rest were test noise. `FinishSceneSetup` (the wait loop never ended because the
`RunSlotList` stub ignores a `rets` hook; use `@list_poke`), `WalkRay` (ray start outside the 3x3 cells read a random cell),
`BouncingThrownObjectState` / `...2`, `CreateHelperObject`, `DrawGadgetCarousel`, `FillObjectVertexCache`,
`InitWorldAfterLoad`, `MakeNodeGraphSymmetric`, `ResetActorMotion`, `SpawnBossProjectileEffect`.

Test limits to remember: a NATIVE stub in `tools/difftest.py` wins over a setup's `rets` hook; `STACK_ARGS` is per callee for
the whole run, so `RotateVectorByAngles` (input vector skipped by another setup) cannot see a wrong input: the `vel[0]` fix of
`SpawnProjectile` was checked in the asm only, the other three `SpawnProjectile` fixes were checked by mutation.

**Left (9, all graphics):** `GetMinMaxZ`, `DispatchSubdivision`, `SubdivideClosePrimitive`, `ClassifyScreenPoint`,
`IsQuadOffScreen`, `RenderPolyHandlerColourIndexed`, `RenderPolyHandlerSubdivided`, `SetDrawAreaFromRecord`,
`MultiplyMatricesGte`. They use the render core's own register conventions or the GTE; the test emulator cannot judge them.

Reproduce (WSL), with 60 random cases and seed 1 as here:

```
make reimpl reimpl-ovl2
python3 tools/difftest.py -m <main|ovl2> -n 60 --no-sym --no-cache <function>
```

Columns: **Fails** = failing cases out of 60 (a small number points to a rare branch or edge value). **CC1PSX** = how the original compiler builds the C (`tools/analysis/match_sdk.py`; the percentage is the share of instruction kinds in the same order). **First difference** = from the first failing case; numbers are test values.

Where a run "ends with damaged saved registers", something in that run wrote over its own stack frame, probably a test stub filling a local buffer further than the real function would. Suspect the test setup there first.

| Group | Functions |
|---|---:|
| Graphics code marked UNVERIFIED | 9 |
| Same instructions with the original compiler | 6 |
| Different return value | 2 |
| Different calls or call arguments | 21 |
| Different memory only | 13 |

## Graphics code marked UNVERIFIED (9)

The render core and other GTE code. The test emulator has no GTE, so a failure here says little either way. The test image `b-original-render` puts the original code back for these.

| Function | Module | Fails | CC1PSX | First difference |
|---|---|---:|---|---|
| [`GetMinMaxZ`](../src/reimpl/core/render.c#L177) | main | 59 | not built | returns 0, C returns 65536 |
| [`DispatchSubdivision`](../src/reimpl/core/render.c#L194) | main | 48 | not built | call 0: original `SubdividePolyC(0x80077B7C, 0x80073CC8, 0x10000)`, C no call; only the C faults |
| [`SubdivideClosePrimitive`](../src/reimpl/core/render.c#L209) | main | 57 | not built | call 0: original `SubdividePolyC(0x80077B7C, 0x80073CC8, 2)`, C no call; only the C faults |
| [`ClassifyScreenPoint`](../src/reimpl/core/render.c#L240) | main | 51 | not built | returns 0, C returns 3 |
| [`IsQuadOffScreen`](../src/reimpl/core/render.c#L263) | main | 7 | not built | returns 0, C returns 2 |
| [`RenderPolyHandlerColourIndexed`](../src/reimpl/core/render.c#L644) | main | 24 | not built | call 0: original no call, C `RenderPolyHandlerQuad(0x8006AFCC, local buffer, 0xFFFFFFFF)`; only the original faults |
| [`RenderPolyHandlerSubdivided`](../src/reimpl/core/render.c#L662) | main | 60 | not built | call 0: original `GetRandomNumber()`, C no call |
| [`SetDrawAreaFromRecord`](../src/reimpl/core/render.c#L700) | main | 60 | not built | call 0: original `SetTexWindow(0x90BD6B5C, 0x80020EC8)`, C `SetTexWindow(0x90BD6B5C, local buffer)`; memory 0x80020ECC: original 255, C unchanged |
| [`MultiplyMatricesGte`](../src/reimpl/mocap/mocap.c#L1392) | main | 60 | different 8% | only the original faults; memory 0x80076EAC: original unchanged, C 0 |

## Same instructions with the original compiler (6)

`CC1PSX` builds these into the original instructions (or differs only in registers), so the C is probably right and the cause is the test, the modern compiler or a wrong data address. Check these first: they are likely cheap.

| Function | Module | Fails | CC1PSX | First difference |
|---|---|---:|---|---|
| [`FinishSceneSetup`](../src/reimpl/main.c#L47) | main | 24 | match | call 8690: `RunSlotList` or its arguments differ; each run ends with damaged saved registers |
| [`AllocActorParticle`](../src/reimpl/overlay2/actorfx.c#L31) | ovl2 | 9 | match | memory 0x80000019: original 128, C unchanged |
| [`AddPlayerStatusEffect`](../src/reimpl/overlay2/actorfx.c#L254) | ovl2 | 36 | match | call 0: original `AddStatusEffect(1, 8570, 40, 56)`, C `AddStatusEffect(1, 0x49CC217A, 40, 56)` |
| [`ComputeDamageFalloff`](../src/reimpl/overlay2/damage.c#L100) | ovl2 | 6 | registers | only the original faults |
| [`GetShotDamageIndex`](../src/reimpl/overlay2/pickups.c#L1155) | ovl2 | 30 | match | only the C faults |
| [`ResetActorMotion`](../src/reimpl/overlay2/player.c#L1427) | ovl2 | 17 | match | memory 0x8006D830: original 0, C unchanged |

## Different return value (2)

| Function | Module | Fails | CC1PSX | First difference |
|---|---|---:|---|---|
| [`ScaleDamageByLevelRecord`](../src/reimpl/overlay2/enemyqueries.c#L332) | ovl2 | 2 | different 50% | only the C faults |
| [`FindByteInBuffer`](../src/reimpl/overlay2/objhelp.c#L193) | ovl2 | 13 | different 76% | returns 239, C returns 31 |

## Different calls or call arguments (21)

| Function | Module | Fails | CC1PSX | First difference |
|---|---|---:|---|---|
| [`BigEnemyState`](../src/reimpl/core/objmotion.c#L137) | main | 1 | different 83% | call 3: original `SetRandomWaitTime(0x80078040, 0x800780A0)`, C `GetRandomNumber()`; memory 0x80078080: original unchanged, C 35 |
| [`SpawnProjectile`](../src/reimpl/mocap/mocap.c#L74) | ovl2 | 1 | different 76% | call 0: original `AllocFileSlot(0, 0xFFFFFFFF)`, C `AllocFileSlot(0x14460005, 0xFFFFFFFF)` |
| [`FillObjectVertexCache`](../src/reimpl/overlay2/cape.c#L16) | ovl2 | 60 | different 58% | call 0: `GetPlayerModelTables` gets different buffer contents |
| [`ApplyAreaDamage`](../src/reimpl/overlay2/damage.c#L118) | ovl2 | 6 | close 92% | call 4: original `SetHitReactionSpeeds(0, 0, 0, 0xFFFFFFFF, 1, 14)`, C `SetHitReactionSpeeds(0, 0, 0, 0xFFFFFFFF, 0, 14)` |
| [`TestWeaponSwingHit`](../src/reimpl/overlay2/damage.c#L478) | ovl2 | 8 | close 89% | call 0: `FindObjectByBodyCapsules` gets different buffer contents |
| [`TestEnemyAttackOnPlayer`](../src/reimpl/overlay2/damage.c#L581) | ovl2 | 4 | close 94% | call 0: original `FindObjectByBodyCapsules(0x8007E6E8, 0, 256, local buffer, 0x8006B298, local buffer)`, C `FindObjectByBodyCapsules(0x8007E6E8, 0, 256, local buffer, 0, local buffer)` |
| [`TestPlayerAttackOnEnemies`](../src/reimpl/overlay2/damage.c#L629) | ovl2 | 4 | close 95% | call 0: original `FindObjectByBodyCapsules(0x8007E6E8, 0, 1280, local buffer, 0x8006B298, local buffer)`, C `FindObjectByBodyCapsules(0x8007E6E8, 0, 1280, local buffer, 0, local buffer)` |
| [`EnemyHitState`](../src/reimpl/overlay2/enemies2.c#L124) | ovl2 | 13 | close 90% | call 0: original `IsBossType(0x80068054)`, C no call |
| [`DrawGadgetCarousel`](../src/reimpl/overlay2/gadgetmenu.c#L28) | ovl2 | 14 | different 83% | call 2: `DrawModelAtScreenPos` or its arguments differ; the original run ends with damaged saved registers |
| [`EmptyDebugFunc3`](../src/reimpl/overlay2/gamep1.c#L1000) | ovl2 | 60 | different 0% | call 0: original `EmptyPlayerFunc()`, C no call |
| [`CollectDoorDirections`](../src/reimpl/overlay2/objhelp.c#L212) | ovl2 | 1 | different 61% | call 3: original `AppendByteToBuffer(0x8006719C, 2, 3, 4)`, C `AppendByteToBuffer(0x8006719C, 2, 0xB8510A03, 4)` |
| [`CreateDebrisParticle`](../src/reimpl/overlay2/particlekinds.c#L830) | ovl2 | 8 | close 86% | call 1: `ApplyRotMatrix` gets different buffer contents |
| [`SpawnDebrisCloud`](../src/reimpl/overlay2/particlekinds.c#L875) | ovl2 | 1 | close 93% | call 2985: `CreateDebrisParticle` or its arguments differ; each run ends with damaged saved registers |
| [`CopyParticleColour`](../src/reimpl/overlay2/particles.c#L314) | ovl2 | 60 | close 86% | call 0: original `SetColourBlue(255)`, C no call |
| [`UpdatePieceLights`](../src/reimpl/overlay2/triggers_lights.c#L253) | ovl2 | 8 | close 96% | call 5707: `SwitchOffMapLight` or its arguments differ; memory 0x8001C3CA: original unchanged, C 255 |
| [`StepLightRecords`](../src/reimpl/overlay2/triggers_lights.c#L333) | ovl2 | 27 | different 55% | call 7: original no call, C `LoadAverageCol(0x8006B564, 0x8006B568, 4096, 0, 92)`; only the original faults |
| [`UpdateMapLights`](../src/reimpl/overlay2/triggers_lights.c#L542) | ovl2 | 32 | different 76% | call 20: original `StepLightRecords(0x24020001, 0x8009AD0C, 0)`, C `StepLightRecords(0x24500200, 0x8008FFFC, 0)` |
| [`StartCellLightFlashes`](../src/reimpl/overlay2/triggers_lights.c#L721) | ovl2 | 2 | close 91% | call 2455: `ApproxDistance3D` or its arguments differ; memory 0x800140D7: original unchanged, C 128 |
| [`DrawFlareSpiral`](../src/reimpl/overlay2/weaponfx.c#L59) | ovl2 | 26 | close 86% | call 2: `DrawScreenQuad` gets different buffer contents |
| [`MakeNodeGraphSymmetric`](../src/reimpl/overlay2/worldgraph.c#L40) | ovl2 | 13 | different 71% | call 4812: `AddGraphNeighbour` or its arguments differ; each run ends with damaged saved registers |
| [`InitWorldAfterLoad`](../src/reimpl/overlay2/worldgraph.c#L65) | ovl2 | 1 | close 91% | call 4000: `CreateEnemyFromChunk` or its arguments differ; each run ends with damaged saved registers |

## Different memory only (13)

| Function | Module | Fails | CC1PSX | First difference |
|---|---|---:|---|---|
| [`WalkRay`](../src/reimpl/core/RayCone.c#L123) | main | 1 | different 45% | memory 0x800272E9: original 0, C unchanged |
| [`BouncingThrownObjectState`](../src/reimpl/overlay2/actorfx.c#L1688) | ovl2 | 1 | different 84% | memory 0x800799F6: original unchanged, C 3 |
| [`BouncingThrownObjectState2`](../src/reimpl/overlay2/actorfx.c#L1820) | ovl2 | 1 | close 90% | memory 0x800799F6: original unchanged, C 3 |
| [`ApplyHit`](../src/reimpl/overlay2/damage.c#L24) | ovl2 | 13 | different 77% | memory 0x80097AE8: original 255, C unchanged |
| [`FindObjectByBodyCapsules`](../src/reimpl/overlay2/damage.c#L415) | ovl2 | 1 | close 86% | memory 0x80062C20: original 16, C 18 |
| [`InitEnemyObject`](../src/reimpl/overlay2/enemies2.c#L22) | ovl2 | 42 | close 95% | memory 0x80077C98: original 2, C unchanged |
| [`CleanupBossHelper`](../src/reimpl/overlay2/enemies2.c#L437) | ovl2 | 4 | close 90% | memory 0x8000001A: original 1, C unchanged |
| [`SpawnBossProjectileEffect`](../src/reimpl/overlay2/enemyqueries.c#L16) | ovl2 | 21 | different 74% | memory 0x8000000C: original 128, C unchanged |
| [`CreateHelperObject`](../src/reimpl/overlay2/objhelp.c#L364) | ovl2 | 1 | close 92% | memory 0x80000039: original 11, C unchanged |
| [`SmokeEmitterState`](../src/reimpl/overlay2/particlekinds.c#L580) | ovl2 | 1 | different 84% | memory 0x8007BF84: original 56, C 1 |
| [`InitParticleFromEmitter`](../src/reimpl/overlay2/particlepool.c#L108) | ovl2 | 3 | different 83% | memory 0x80070ED2: original 176, C 1 |
| [`ParticleExpandingRing`](../src/reimpl/overlay2/particles.c#L185) | ovl2 | 1 | close 94% | only the original faults; memory 0x80073428: original unchanged, C 0 |
| [`SwitchOffMapLight`](../src/reimpl/overlay2/triggers_lights.c#L215) | ovl2 | 9 | different 72% | memory 0x800B627C: original 0, C unchanged |

## What the functions do

The start of each function's comment.

* `AddPlayerStatusEffect`: Calls AddStatusEffect (step 1) for the id x with the flag word and the counter byte block (+0x28 / +0x38) of the player record (field 0x64 of the current scene object ...
* `AllocActorParticle`: Allocates a particle of the actor particle list (AllocParticle, arguments passed through) and initialises it: colour grey 0x80, position, angles and velocities zero, ...
* `ApplyAreaDamage`: Area damage around the object `vo` (source slot `vs`) with the radius `radius` and the damage `dmg`: first the visual CheckEdgeModelRecords, then every target within the ...
* `ApplyHit`: Applies a hit of `amount` to the slot `target` from the slot `src` (probably): the target must be in a state of at least 0x14.
* `BigEnemyState`: State function of the big enemy (types 9/10/12): by the state 3 (alive/dead dispatch), 0x1A/0x24 (wait until the player is close, then the attack 0x25), 0x25/0x26 ...
* `BouncingThrownObjectState`: State function of a bouncing thrown object (probably): state 3 starts the particle list (CreateOrbitingSparks for class 0x1200) and a countdown of 0x50 + rand & 0x1F; ...
* `BouncingThrownObjectState2`: State function of a bouncing thrown object, variant of BouncingThrownObjectState without the class hook and the id check: state 3 sets a countdown of 0x14 (state 0x1B), ...
* `ClassifyScreenPoint`: Where is the point (x = low half, y = high half)? 0 on screen, 1 left, 3 above, 2 right of maxX, 4 below maxY.
* `CleanupBossHelper`: Marks the cleanup of the boss helper: when `o` is the object BossObject points to (GetBossObject) and the counter BossCounter is 1 it resets the three globals and ...
* `CollectDoorDirections`: Collects the directions (0, 2, 4, 6) in which IsCellTypeInDirection finds a door block next to the position into the buffer (at most 4); returns how many.
* `ComputeDamageFalloff`: Damage falloff: amount * (1 - dist / (2 * radius)), at least 1.
* `CopyParticleColour`: Copies the colour ParticleBaseColourR..8A to the particle colour ParticleColourR..86 (the last store is in the following fragment SetColourBlue of the original, which is ...
* `CreateDebrisParticle`: Creates a debris particle (AllocParticle for the actor/list given) from the model face `face` (four vertex indices in halfwords 0..6, flag bit 0 of byte 0xB = triangle): ...
* `CreateHelperObject`: Creates the helper object slot (state function ClothHelperState, 0x65C bytes) as a copy of the given actor's placement: position, angles (0x10, 0x12, 0x14), halfword ...
* `DispatchSubdivision`: Unused: like SubdivideClosePrimitive's subdivision path, with the routine picked by `kind` (0, 4, 8, 12).
* `DrawFlareSpiral`: Screen space spiral effect around the centre (0xA0, 0x78) of the screen: for the point `v` (x, y halfwords; ignored outside -0x20 ..
* `DrawGadgetCarousel`: Draws the gadget carousel of a HUD pane: first the large model of the selected item (matrix from the spinning angles SpinAngle0, scaled by 0x5DC, drawn with ...
* `EmptyDebugFunc3`: Empty function.
* `EnemyHitState`: State routine of an enemy that was hit (probably): pops two values from the state stack (the damage `s4` and the follow-up state `s6`), accounts the damage into the ...
* `FillObjectVertexCache`: Fills the model vertex cache of an object (halfwords from 0x38 on, 4 values per vertex, 8 bytes each) from the player's model tables (t1: x / y pairs, t2: z values, ...
* `FindByteInBuffer`: Looks the byte key up in the first n bytes of the buffer; returns its index or -1.
* `FindObjectByBodyCapsules`: Finds the object of class `cls` (0x100 or 0x500) in the list `list` (not `skip`) whose body capsules (six 16 byte sphere records at +0x1158 of its record) are nearest to ...
* `FinishSceneSetup`: Initialises the overlay area, waits until the loading progress of the scene object reaches 5 (feeding the loader in the meantime) and finishes the scene setup.
* `GetMinMaxZ`: Maximum (low word) and minimum (high word) of three depths.
* `GetShotDamageIndex`: Halfword 0 of the 40 byte record idx of the table ShotDamageRecords.
* `InitEnemyObject`: Initialises the enemy object `o` from its record (+0x34) when it is created (probably): clears its flag word and counters, sets the flags 0x1 / 0x100, and by the game ...
* `InitParticleFromEmitter`: Initialises the particle `p` from the emitter descriptor `e` and the texture table `tex` (16 byte records): texture index e[0], the u0 / v0 pair (+6) chosen by the ...
* `InitWorldAfterLoad`: Sets up the world object after loading: builds the symmetric node graph (MakeNodeGraphSymmetric), clears SharedBossHitPoints / LastNumberedGraph, runs UpdateLevelState, ...
* `IsQuadOffScreen`: Is the quad completely outside the 320x240 screen? 0 no, 1 all left, 3 all above, 2 all right, 4 all below.
* `MakeNodeGraphSymmetric`: Makes the node graph of a world object symmetric: every neighbour link a -> b is mirrored as b -> a (AddGraphNeighbour) for the nodes 0..
* `MultiplyMatricesGte`: UNVERIFIED: not verified by difftest (the original runs on the GTE and Unicorn has no COP2; this is plain integer arithmetic with the same rounding and saturation, ...
* `ParticleExpandingRing`: Particle update, expanding ring: moves with half the camera movement and sets the size to 0x200 / (0x10 - life).
* `RenderPolyHandlerColourIndexed`: Handler: Gouraud quad whose four colours come from the colour index table (four bytes per command).
* `RenderPolyHandlerSubdivided`: Handler: Gouraud quad with random brightness (flicker) and the vertices' y moved by a wave table.
* `ResetActorMotion`: Resets an actor's motion state: clears the velocity / angle / timer fields, drops the bits of the flag word that belong to an action, clears bit 4 of its flag halfword, ...
* `ScaleDamageByLevelRecord`: Scales the damage `amount` for the enemy slot by the level record (EnemyRecordTable + 210 * record halfword 0x1A): the byte 0, 1 or 2 (by `mode` 0, 1, 2; other modes 0) ...
* `SetDrawAreaFromRecord`: Sets the texture window of the DR_TWIN at s7 to the box of the uv record `rec` (u0/v0 ..
* `SmokeEmitterState`: State function of a smoke / dust emitter object (probably): descriptor SmokeEmitterDescriptors + 8 * halfword 0x34 (+0 particle function, +4 repeat count, +5 interval, ...
* `SpawnBossProjectileEffect`: Spawns the boss projectile effect 0x21 at the position `pos` lowered by 0x200 below the ground (GetMessageOffset): with the kind 0x2A / 0x2C / 0x30 first sets the ...
* `SpawnDebrisCloud`: Breaks the model record `m` of the actor `a` into debris: creates the cloud object (DebrisCloudState), copies the actor position, stores the particle function `fn` in ...
* `SpawnProjectile`: (no description)
* `StartCellLightFlashes`: Starts light flashes on the map cell around the position: looks up the cell's piece (GetMapObjectAtPos), walks the list of light spots of the cell block and for every ...
* `StepLightRecords`: Steps n light colour records (20 bytes each: colours A at +0 and B at +4, halfwords 8, 0xA, 0xC, 0xE as timers, mode in byte 0x10, state in byte 0x11, power in halfword ...
* `SubdivideClosePrimitive`: Finishes a built primitive: `kind` (0 FT4, 4 FT3, 8 GT4) selects the subdivision routine, `minZ` is the nearest depth.
* `SwitchOffMapLight`: Map light colour animation, switching off: for a record whose state is not 1 mode 0 either sets state 1 (halfword 0xA zero) or starts the fade (0xC = -1, saves 0xA in ...
* `TestEnemyAttackOnPlayer`: Hit test of an attack made by an enemy against the player (probably): for the six weapon points set in the halfword 0x11B8 of the block of the slot, it looks for a ...
* `TestPlayerAttackOnEnemies`: Hit test of a player attack without damage numbers (probably): for the six points set in 0x11B8 it looks for an enemy capsule hit (FindObjectByBodyCapsules, class ...
* `TestWeaponSwingHit`: Weapon swing hit test of the player object `o` (probably): for the six weapon points whose bit is set in the halfword 0x11B8 of the record (+0x68) - first the points as ...
* `UpdateMapLights`: Per frame light update of the whole map: steps the light colour records of every loaded map piece (WorldObjects) that is not hidden (halfwords 4 and 6 zero) with ...
* `UpdatePieceLights`: Per frame update of the map piece's light records: fades the colours of the records with the state bits 0x80 (colour B) and 0x40 (colour A) towards the piece's ambient ...
* `WalkRay`: Walks a ray from `pos` in direction `angle` over the 32 x 32 tiles of the cells (1024 units each), `len` units long (scaled by the major axis), and adds the model of ...
