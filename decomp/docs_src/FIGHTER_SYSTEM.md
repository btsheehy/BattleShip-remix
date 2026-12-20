# Fighter system

How a fighter is represented, updated and drawn, and how its action states are defined and
extended. Read this before touching `decomp/src/ft/`.

## 1. The three layers

| Layer | Path | What lives there |
|---|---|---|
| Shell | `ft/*.c`, `ft/*.h` | `FTStruct`, the status machine (`ftMainSetStatus`), the motion-script interpreter, physics/map integration, damage resolution, CPU AI, display, shadows, per-character data tables |
| Common statuses | `ft/ftcommon/` | One file per shared action, plus `ftcommonstatus.h` (the `FTStatusDesc` tables) and `ftcommonfunctions.h` |
| Characters | `ft/ftchar/<name>/` | Per-fighter specials, status tables, headers and data |
| Remix | `ft/ftremix/` | Smash Remix's patches and extra fighters, ported to C |

## 2. `FTStruct` and `FTData`

`FTStruct` (`fttypes.h`) is one live fighter. Grouped:

- Identity and match data: `fighter_gobj`, `fkind`, `team`, `player`, `costume`, `shade`,
  `level`, `stock_count`, `player_num`, `pkind` (`FTPlayerKind`).
- Current action: `status_id`, `motion_id`, `status_total_tics`.
- Damage and combat state: `percent_damage`, `damage_resist`, `shield_health`, `hitlag_tics`,
  `lr`, `attack_colls[4]`, `damage_colls[11]`.
- Physics: `physics.vel_air`, `vel_damage_air`, `vel_ground`, `vel_damage_ground`,
  `vel_jostle_x/z`, plus `coll_data` (`MPCollData`).
- Scripts: `motion_scripts[2][2]` (`FTMotionScript`), double-buffered so events that must run after
  physics are copied from `[0]` to `[1]`.
- Model and data: `joints[37]`, `data` (`FTData*`), `attr` (`FTAttributes*`), `figatree`.
- Procs: `proc_update`, `proc_interrupt`, `proc_physics`, `proc_map`, `proc_slope`,
  `proc_status` (once, on the next status change), `proc_accessory`, `proc_damage`, `proc_hit`,
  `proc_shield`, `proc_passive`, `proc_lagupdate/lagstart/lagend`.
- Extensible state: `passive_vars` and `status_vars` unions, `motion_vars` (four raw u32 words the
  motion scripts write), `colanim`, `afterimage`, `hammer_tics`.

`FTData` is a fighter's file set: reloc file ids (`file_main_id`, `file_mainmotion_id`,
`file_model_id`, `file_special1..4_id`, ...), the loaded pointers (`p_file_*`), `o_attributes`
(offset of `FTAttributes` inside the main file) and the `mainmotion`/`submotion` descriptor arrays.
`FTAttributes` holds the physics tuning parsed from the main file (speeds, jump, gravity, terminal
velocity, weight, ECB size, cliff-catch box, SFX ids, shade colours, capability bitfields).

## 3. Creation

`ftManagerMakeFighter(FTDesc*)` (`ftmanager.c`) allocates a fighter `GObj`
(`gcMakeGObjSPAfter(nGCCommonKindFighter, ...)`), an `FTStruct`, resolves `FTData` through
`port_fighter_data` on the port (or `dFTManagerDataFiles[fkind]` on N64), reads `FTAttributes`,
then `ftManagerInitFighter` sets up the fighter parts, hurtboxes and the per-frame GObj processes.
Their priorities set the order inside `gcRunAll`:

| Priority | Process | Role |
|---|---|---|
| 5 | `ftMainProcUpdateInterrupt` | Input sampling, timers, animation events, `proc_update`, `proc_interrupt` |
| 4 | `ftMainProcPhysicsMapDefault` | Physics, map collision, slope, transforms, forward motion events |
| 3 | `ftMainProcPhysicsMapCapture` | Same, for a fighter being carried/grabbed |
| 2 | `ftMainProcSearchCatch` | Grab/capture search |
| 1 | `ftMainProcSearchHitAll` | Hitbox/hurtbox search and hit resolution |
| 0 | `ftMainProcParams` | Shield, damage, knockback, death/rebirth |

## 4. The status machine

`ftMainSetStatus(fighter_gobj, status_id, frame_begin, anim_speed, flags)` (`ftmain.c`) is the only
way to change action. It:

1. Applies Remix status remaps under `REGION_REMIX`.
2. Resets state not preserved by `flags` (`FTSTATUS_PRESERVE_*`, `ftdef.h`).
3. Stores `status_id`, runs any pending `proc_status`, then clears it.
4. Resolves the descriptor table by id range: `FTSTAT_CHARDATA_START` (0x20000) ->
   `FTSTAT_OPENING1_START` (0x1000F) -> `FTSTAT_OPENING2_START` (0x10000) ->
   `nFTCommonStatusSpecialStart` (per-fighter special table: `dFTMainSpecialStatusDescs[fkind]` on
   N64, `port_fighter_special_descs()` on the port) -> `nFTCommonStatusActionStart`
   (`dFTCommonActionStatusDescs`) -> `dFTCommonNullStatusDescs`.
5. Copies `mflags.motion_id`, loads that figatree from the character file (or the shield pose),
   attaches it, and initialises both motion scripts from `motion_desc->offset`.
6. Copies `proc_update/proc_interrupt/proc_physics/proc_map` from the `FTStatusDesc` into `fp`,
   and sets `proc_slope = mpCommonUpdateFighterSlopeContour`.

`FTStatusDesc` is `{mflags, sflags, proc_update, proc_interrupt, proc_physics, proc_map}`.

The per-frame contract:

- `proc_update` runs every frame outside hitlag (animation end handling, script logic, transitions).
- `proc_interrupt` runs after it and decides whether another action takes over
  (`*CheckInterruptCommon`). On the ground they are tried in a fixed priority order by the
  `ftCommonGroundCheckInterrupt` macro (`fighter.h`).
- `proc_physics` integrates velocity and friction; `proc_map` handles map contact, ledges and
  ground snapping; `proc_slope` follows slopes.

Status changes are usually a pair: `ftCommon<Name>SetStatus` (calls `ftMainSetStatus`) and
`ftCommon<Name>CheckInterruptCommon` (tests input and calls the setter).

## 5. Motion scripts (the fighter "events")

The animation file carries a script of commands next to the figatree. Each command is a u32:
6-bit opcode in bits 26-31, 26-bit payload in bits 0-25, built with `GC_FIELDSET` through the
`ftMotionCommand*` macros in `ftdef.h`.

- Opcodes: `FTMotionEvent` (`ftdef.h`) - `End`, `SyncWait`, `AsyncWait`, `MakeAttackColl`,
  `ClearAttackCollAll`, `PlayFGM`, `SetFlag0..3`, `LoopBegin/LoopEnd`, `Subroutine`, `Return`,
  `Goto`, `Effect`, `SetModelPartID`, `SetColAnim`, `SetAfterImage`, ...
- Payload structs: `FTMotionEvent*` in `fttypes.h`; a compound command spans several words
  (`ftMotionCommandMakeAttackColl` expands to 5 structs).
- Two interpreters: `ftMainUpdateMotionEventsAll` (main pass) and
  `ftMainUpdateMotionEventsForward` / `...ForwardEffect` (fast-forward of events that must not run
  before physics). `ftMainParseMotionEvent` is the opcode switch.
- MakeAttackColl events fill `fp->attack_colls[id]` (damage, size, offset, angle, knockback,
  element, shield damage, SFX level); the hit search then tests them against hurtboxes.
- On the port, `Goto`/`Subroutine` target words hold `0` placeholders and are re-linked at load;
  motion scripts encode N64 overlay addresses, not host pointers.

## 6. Hit resolution

`ftMainProcSearchHitAll` -> `ftMainSearchHitFighter/Item/Weapon/GroundHit` collect contacts into a
hit log (`sFTMainHitLogs[10]`). `ftMainProcessHitCollisionStatsMain` resolves each:
knockback (`ftParamGetCommonKnockback`), hitstun, damage, element, shield/reflector handling,
SFX and colanim. Attack/hurtbox geometry is recomputed every frame from joint transforms.

## 7. CPU AI

`ftComputerProcessAll` (`ftcomputer.c`) drives CPU fighters: traits -> behaviour -> objectives,
each objective a `ftComputerFollowObjective*` function. Inputs are produced as a virtual
controller state. CPU scripts are opcode streams (`FTCOMPUTER_EVENT_*` macros in `ftdef.h`).

## 8. Per-character fighters (`ft/ftchar/`)

One directory per fighter. Each holds:

- `<name>.h` / `<name>functions.h` - tuning macros and prototypes.
- `<name>.c` - fighter-specific data (file pointers, particle bank ids).
- `<name>status.h` - `FTStatusDesc dFT<Name>SpecialStatusDescs[]`, one row per special action id,
  each naming a motion id and the four procs.
- `<name>specialn.c`, `<name>specialhi.c`, `<name>speciallw.c` - the special moves, one proc per
  phase (`ProcUpdate`, `ProcInterrupt`, `ProcPhysics`, `ProcMap`, `ProcAccessory`) plus
  `InitStatusVars`, `SetStatus`, `SwitchStatus` helpers.
- Occasionally extra status files (`ftdonkeythrowf*.c`).

`ftchar.h` includes every character header; `fttypes.h` includes `ftchar.h` after its core structs
so character declarations see complete types.

## 8b. Fighter families

A fighter's `fkind` is an id, not a family. Clones (Young Link, J Link, E Link from Link) share
weapon files and shield/dair code paths. Do not compare `fkind` against a hand-written list: ask
the registry.

```c
if (port_fighter_family(fp->fkind) == PORT_FIGHTER_FAMILY_LINK) { /* Link and every clone */ }
```

`port_fighter_family()` (`port/fighter_registry.h`) walks the parent chain to the root fighter and
returns its family; a new family is one enum value plus one case there.

## 9. Extension recipes

### Add a common status

1. Add the member to `FTCommonStatus` (`ftdef.h`) inside the correct range (before
   `nFTCommonStatusSpecialStart`; keep the `*Start`/`*End` aliases consistent).
2. Add its motion id to `FTCommonMotion` (`ftdef.h`).
3. Create `ftcommon/ftcommon<name>.c` with `ftCommon<Name>ProcUpdate/ProcInterrupt/ProcPhysics/ProcMap`
   and `ftCommon<Name>SetStatus`, modelled on `ftcommonwait.c` / `ftcommonfall.c`.
4. Declare them in `ftcommon/ftcommonfunctions.h`.
5. Add the `FTStatusDesc` row at that id's index in `dFTCommonActionStatusDescs` (or the null table)
   in `ftcommon/ftcommonstatus.h`.
6. If it must be reachable from other states, write `ftCommon<Name>CheckInterruptCommon` and add it to
   `ftCommonGroundCheckInterrupt` (`fighter.h`) in priority order.
7. Put status-local state in a `FTCommon<Name>StatusVars` struct in `ftcommon.h` and add it to
   `union FTCommonStatusVars`.

No build-list edit is needed: `CMakeLists.txt` globs `decomp/src/ft/*.c`.

### Add a motion-script opcode

1. Add the enumerator to `FTMotionEvent` (`ftdef.h`).
2. Define the payload struct in `fttypes.h` and a typedef next to the other `FTMotionEvent*` ones.
3. Add the `ftMotionCommand<Name>` macro in `ftdef.h`.
4. Handle it in `ftMainParseMotionEvent` (`ftmain.c`), and in `ftMainUpdateMotionEventsForward`
   too if it has side effects that must not run before physics.

### Add a fighter

1. Create `ft/ftchar/ft<name>/` with header, functions header, status header and specials.
2. Add `#include <ft/ftchar/ft<name>/ft<name>.h>` to `ftchar.h`.
3. Add the kind to `FTKind` (`ftdef.h`) and a `dFTManagerDataFiles` row / registry entry.
4. Provide its file data in `yamls/<region>/reloc_fighters_main.yml` and the `ll` symbols.

## 10. Port and Remix conditionals

- `#ifdef PORT`: LP64 fixes and reloc tokens. Bitfield unions get `IS_BIG_ENDIAN`/LE variants
  (`FTAnimDesc`, `FTMotionFlags`), pointer fields inside file-layout structs become `u32` tokens
  resolved by `PORT_RESOLVE`, and `FTMotionScript.p_goto` is grown because the N64 aliasing of
  `p_goto`/`loop_count` breaks with 8-byte pointers.
- `#ifdef REGION_REMIX`: every place Smash Remix patched the assembly is reproduced with a hook
  call guarded by that macro (`ftRemix*` functions), so the `us`/`jp` builds compile unchanged.
  Details in `docs/remix/architecture.md` and `docs/remix/porting_guide.md`.

## 11. Gotchas

- Never compare a whole bitfield word against an N64 constant; build the expected word from the
  same fields.
- Many `unk_ft_0x..` fields exist, some documented as never used; keep them when offsets matter.
- Magic ids: `FTMOTION_SCRIPT_NULL` (0x80000000), motion id `-1`/`-2` = no script, `F32_MAX` =
  wait until the animation frame.
- `ftcollision.txt` is raw initialized data `#include`d inside `ftdisplaymain.c`.
- The shell is a matching decomp: keep original control flow, `goto`s and casts.
