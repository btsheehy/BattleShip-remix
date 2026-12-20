# Decomp source modules

What each module of the decompiled game source under `decomp/src/` owns, its main types and
entry points, how to extend it, and what to watch out for. Per-module map for the whole tree.

## Contents

- [sys](#sys)
- [sc](#sc)
- [ft](#ft)
- [ft shell](#ft-shell)
- [ft/ftremix + ft/ftchar](#ftftremix--ftftchar)
- [mp](#mp)
- [it](#it)
- [wp](#wp)
- [gr](#gr)
- [ef](#ef)
- [lb](#lb)
- [mn](#mn)
- [if](#if)

## ft

The fighter tree is the largest part of the game and splits in three:

- **Shell** (`ft/*.c`, `ft/*.h`): the status machine, motion-script interpreter, physics, damage
  resolution, CPU AI, display. See *ft shell* below.
- **Common statuses** (`ft/ftcommon/`): one file per shared action plus `ftcommonstatus.h`.
- **Characters** (`ft/ftchar/<name>/`) and the Smash Remix layer (`ft/ftremix/`): see
  *ft/ftremix + ft/ftchar* below.

`FTStruct` (`fttypes.h`) is the fighter instance; `ftMainSetStatus` (`ftmain.c`) is the single
entry into the status machine. The full write-up is in [FIGHTER_SYSTEM.md](FIGHTER_SYSTEM.md).

---

## sys

# Inventory: `decomp/src/sys/` (engine core)

### 1. Purpose and responsibilities
Flat directory holding SSB64's engine-level ("sys") code: boot and OS threads (`main.c`), the per-scene task/frame loop (`taskman.c`), the RSP/RDP/VI task scheduler (`scheduler.c`), the object system (`objman.c`, `objanim.c`, `objdisplay.c`, `objscript.c`, `objhelper.c`), linear memory allocation (`malloc.c`), ROM/SRAM DMA + VPK0 decompression (`dma.c`), controller I/O (`controller.c`), the audio bridge to Nintendo's `n_audio` library (`audio.c`), video/VI setup and framebuffers (`video.c`, `framebuffer.c`, `zbuffer.c`), RDP state defaults (`rdp.c`), matrix/vector/trig/sine table/random (`matrix.c`, `vector.c`, `utils.c`, `sintable.c`), spline interpolation (`interp.c`), fault/debug console (`debug.c`, `develop.h`), and the port's netplay stack (`netinput.c`, `netsync.c`, `netpeer.c`, `netreplay.c`, `netsyncvars.inc`).

### 2. File layout
No subdirectories. 64 `.c/.h` files plus `netsyncvars.inc`, ~30,083 lines.
- Large: `objdisplay.c` 4087, `objanim.c` 3640, `objman.c` 2619, `audio.c` 1993, `netsync.c` 1951, `netpeer.c` 1428, `matrix.c` 1486, `taskman.c` 1575, `scheduler.c` 1369, `debug.c` 1100, `objtypes.h` 708.
- Medium: `controller.c` 590, `netinput.c` 592, `objhelper.c` 640, `netreplay.c` 539, `interp.c` 534, `dma.c` 452, `objdef.h` 425, `develop.h` 423, `utils.c` 401, `vector.c` 402.
- Small/leaf: `main.c` 287, `video.c` 174, `sintable.c` 176 (data table only), `rdp.c` 120, `objscript.c` 121, `malloc.c` 74, `unref.c` 9.
- Data-only stubs: `framebuffer.c` (`gSYFramebufferSets[3][230][320]`), `zbuffer.c` (`gSYZBuffer`), `maindevice.c` (`gSYControllerMain`), all 4 lines.
- Empty placeholders (0 lines): `sydef.h`, `system.h`, `sytypes.h`.

### 3. Core headers and types
`objtypes.h` is the hub (includes `utils.h`, `vector.h`, `taskman.h`, `objdef.h`):
- `GObj` — one gameplay object: `id`, `link_next/prev`, `link_id`, `dl_link_id`, `obj_kind` (0 null/1 DObj/2 SObj/3 CObj), `func_run`, `gobjproc_head/tail`, `proc_display`, `camera_mask`, `camera_tag`, `buffer_mask`, `gobjscripts[5]`, `obj`, `anim_frame`, `flags`, `func_anim`, `user_data`.
- `DObj` (draw node) — tree links (`sib_next/sib_prev/child/parent`), `GCTranslate/GCRotate/GCScale` (each wraps an `XObj*` + vector), `vec` (DObjVec), a `dv` union (`dl`, `dls`, `multi_list`, `dl_link`, `dist_dl`, `dist_dl_link`), `xobjs[5]`, `aobj`, `anim_joint`, `anim_wait/speed/frame`, `mobj`, `user_data`.
- `SObj` (sprite), `CObj` (camera: `Vp viewport`, `projection` union of `GCPersp/GCOrtho/GCFrustum`, `CObjVec vec`, `xobjs[2]`, `aobj`, `camanim_joint`, `flags`, `color`, `func_camera`), `MObj`/`MObjSub` (material + material animation), `AObj` (one animation track), `XObj` (matrix + kind), `GObjProcess`, `GObjThread`, `GObjStack`, `GObjThreadStack`, `GObjScript`, `GCSetup` (pool descriptor), `GCGfxLink`, `DObjDesc/DObjTraDesc/DObjMultiList/DObjDLLink/DObjDistDL/DObjDistDLLink`, `AObjEvent16/32` + `AObjScript`.
`objdef.h` holds the id spaces: `GObjKind` (`nGCCommonKindFighter=1000` … `nGCCommonKindSceneCamera=1025`), `GObjLinkID` (link 1 ground … 16 scene camera), `GObjProcessKind` (Thread/Func), `GObjObjKind`, `GObjEventKind`, `XObjTransformKind` (matrix op codes, 3…69), `AObjTrackKind` (joint 1-11, material 13-23, camera 25-35, material-sub 37-41), `AObjEvent16Kind`, `AObjEvent32Kind`, `AObjAnimKind`, `GCStatus`, `GCRunStatus`, plus `aobjEvent32*` command-building macros.
Other headers: `objman.h` (API + `gGCCommonLinks[33]`, `gGCCommonDLLinks[65]`), `taskman.h` (`SYTaskmanSetup`, `SYTaskmanSceneSetup`, `SYTaskmanDLBuffer`), `scheduler.h` (`SYTaskInfo`, `SYTaskGfx`, `SYTaskAudio`, `SYTaskVi`, `SYTaskFramebuffer`, `SYTaskRdpBuffer`, `SYTaskAddClient`, `SYTaskGfxEnd`, `SYClient`, enums `SYTaskType`, `SYTaskState`), `malloc.h` (`SYMallocRegion{id,start,end,ptr}`), `dma.h` (`SYOverlay`, `SYHuffmanNode`), `audio.h` (`SYAudioSettings`, `SYAudioConfig`, `SYAudioOsc`, `AMDMAState`), `controller.h` (`SYController`, `ControllerInfo`, `ControllerEvent` and subclasses, `Unk80045268`), `video.h` (`SYVideoSetup`), `netinput.h` (`SYNetInputFrame`, `SYNetInputReplayMetadata`), `netsync.h` (`SYNetSyncTickHash`, `SYNetSyncColumn`), `interp.h` (`SYInterpDesc`), `develop.h` (`db*` debug-menu structs).

Global naming convention: `g` = shared across modules, `s` = module-private, `d` = initialized data, followed by module prefix (`SY` system, `GC` object manager, `SC` scene, `FT`/`IT`/`WP`/`EF`/`LB`/`MV`/`IF` elsewhere), then the name. `D_8004xxxx` = unnamed global at that N64 address. Caveat: `s` is a convention only — e.g. `sGCProcessQueue` in `objman.c` is declared without `static`.

### 4. Control flow / entry points
Boot (`main.c`): `syMainLoop` → `osInitialize`, start Thread1 `syMainThread1Idle` → starts Thread5 `syMainThread5`, which creates Thread3 `sySchedulerThreadMain`, Thread4 `syAudioThreadMain`, Thread6 `syControllerThreadMain` (each acks on `gSYMainThreadingMesgQueue`), then `func_80006B80`, `syDmaLoadOverlay(&dSYMainSceneManagerOverlay)`, `scManagerRunLoop(0)`. `syMainVerifyStackProbes` checks canaries (`STACK_CANARY 0xFEDCBA98` at offset 7).

Scheduler (`scheduler.c`): `sySchedulerThreadMain` loop on `gSYSchedulerTaskMesgQueue` dispatches `INTR_VRETRACE`→`sySchedulerVRetrace`, `INTR_SP_TASK_DONE`→`sySchedulerSpTaskDone`, `INTR_DP_FULL_SYNC`→`sySchedulerDpFullSync`, `INTR_SOFT_RESET`→`sSYSchedulerFuncReset`; queued tasks run in `sySchedulerExecuteTasksAll` by priority with `osSpTaskStart`.

Scene start: a scene declares `SYVideoSetup` + `SYTaskmanSetup` (e.g. `src/sc/sccommon/scvsbattle.c:70,73`), calls `syVideoInit` then `scManagerFuncUpdate(&setup)` → `syTaskmanStartTask` (`taskman.c:1329`) → `syTaskmanMalloc` pools from `gSYTaskmanGeneralHeap` → `gcSetupObjman` → `syTaskmanLoadScene` (DL buffers, `gSYTaskmanGraphicsHeap`, RDP output buffer, controller callback, then `func_start()`) → `syTaskmanRunTask(&sSYTaskmanDefaultFunction)`.

Frame loop `syTaskmanRunTask` (`taskman.c:1025`): block on `sSYTaskmanGameTicMesgQueue`; `task_update` = `syTaskmanCommonTaskUpdate` → `sSYTaskmanFuncController()` then `scene_update`; every `sSYTaskmanFrameInterval` frames `syTaskmanSwitchContext` → `task_draw` = `syTaskmanCommonTaskDraw` → `syTaskmanResetGraphicsHeap`, `func_80004AB0`, `scene_draw` (usually `gcDrawAll`), `func_800053CC` (assembles `gSYTaskmanDLHeads[4]` into tasks), `syVideoApplySettingsNoBlock`, `func_80004EFC` (queue gfx task). On break: `gcEjectAll`, `func_80005BFC`.

Object lifecycle: `gcMakeGObjSPAfter/SPBefore/After/Before` → `gcInitGObjCommon` (allocate from free list) → attach payload `gcAddDObjForGObj` / `gcAddSObjForGObj` / `gcAddCameraForGObj` (+ `gcAddChildForDObj`/`gcAddSiblingForDObj` to build the DObj tree) → `gcAddAnimJointAll`/`gcAddMatAnimJointAll` for animation → `gcAddGObjDisplay(gobj, proc_display, dl_link, pri, camera_tag)` (→ `gcDLLinkGObjTail`) → `gcAddGObjProcess(gobj, proc, kind, pri)`. Convenience wrappers: `gcMakeModelGObj`, `gcMakeSpriteGObj`, `gcMakeCameraGObj`, `gcMakeDefaultCameraGObj` (`objhelper.c`).

Per frame: `gcRunAll` (`objman.c:2374`) walks `gGCCommonLinks[0..32]`, calling `gcRunGObj` → `gobj->func_run(gobj)`; then runs GObjProcess queues `sGCProcessQueue[6]` highest priority first via `gcRunGObjProcess` (thread kind: `osStartThread` + block on `gGCMesgQueue`; func kind: `exec.func(parent_gobj)`). Return codes in `sGCRunStatus` (`nGCRunStatusEnd/Eject`) let a proc end itself or eject its GObj afterwards. Drawing: `gcDrawAll` (`objman.c:2225`) walks `gGCCommonDLLinks[64]` backwards through `dl_link_next`, calling each visible GObj's `proc_display`; camera GObjs' display procs (`func_80017DBC` etc.) call `gcCaptureCameraGObj` → `gcCaptureTaggedGObjs`/`gcCaptureDoubleBufferGObjs`, which match `camera_tag` as mask or id (`COBJ_FLAG_IDENTIFIER`) and dispatch each child's `proc_display`, appending Gfx to `gSYTaskmanDLHeads[]`. Animation is applied by `gcPlayAnimAll` → `gcParseDObjAnimJoint`/`gcPlayDObjAnimJoint` (+ `gcParseMObjMatAnimJoint`/`gcPlayMObjMatAnim`).

### 5. How to extend it
- New object kind: add an enumerator to `GObjKind` (`objdef.h`, 1000+), reuse or add a `GObjLinkID`, create it in the scene start function via `gcMakeModelGObj`/`gcMakeSpriteGObj`/`gcMakeCameraGObj` (or `gcMakeGObjSPAfter` + `gcAdd*ForGObj`), register drawing with `gcAddGObjDisplay`, logic with `gcAddGObjProcess`. It is then run/drawn automatically by `gcRunAll`/`gcDrawAll`.
- New transform (XObj) kind: add to `XObjTransformKind` (`objdef.h`), add a `syMatrix*` routine in `matrix.c`/`matrix.h`, append it to the dispatch table `dLBCommonFuncMatrixList` (`src/lb/lbcommon.c:2414`, indexed by kind) and handle it in `gcAddXObjForDObjVar` (`objman.c:1011`) plus `gcAddDObj3TransformsKind`/`gcDecideDObj3TransformsKind` (`objanim.c`).
- New animation command: add to `AObjEvent32Kind` (`objdef.h`), add an `aobjEvent32…` builder macro next to the others, handle it in the `switch` in `gcParseDObjAnimJoint` (`objanim.c:402`) and/or `gcParseMObjMatAnimJoint` (`objanim.c:1111`); new tracks go in `AObjTrackKind` (keep the joint/material/camera ranges contiguous).
- New scheduler task type: add to `SYTaskType` (`scheduler.h`), define a struct whose first member is `SYTaskInfo`, handle it in `sySchedulerExecuteTask` (`scheduler.c:814`).
- New scene: define `SYVideoSetup` + `SYTaskmanSetup` in the scene file, call `syVideoInit` + `syTaskmanStartTask` (usually via `scManagerFuncUpdate`).
- New netplay sync column: append to `SYNetSyncColumn` (`netsync.h`, before `SYNETSYNC_COLUMN_NUM`), add a hash function in `netsync.c`, add the name to `sSYNetSyncColumnNames` and the call to `syNetSyncHashTick` (`netsync.c:1507`). Pointer-containing unions hashed by `netsyncvars.inc` are generated (see §7).
- Naming: `sy*` for sys functions, `gc*` for object-manager functions (rationale documented in `obj.h`), `port_*` for port hooks, `func_`/`unref_` for unnamed functions keyed to their N64 address.

### 6. Port conditionals
- `PORT` = PC build. `objtypes.h` replaces pointers inside ROM-file structs with 32-bit relocation tokens (`MObjSub.sprites/palettes`, `DObjDesc.dl`, `DObjDLLink.dl`, `DObjMultiList.dl1/dl2`, `DObjDistDL.dl`, `DObjDistDLLink.dl_link`, `AObjEvent32.p`, `SYInterpDesc.points/keyframes/quartics`) with `_Static_assert` size checks (`DObjDesc==44`, `MObjSub==0x78`, `AObjEvent32==4`, `SYInterpDesc==24`) so file data keeps its layout; access through `PORT_RESOLVE`/`PORT_REGISTER`.
- `taskman.c` PORT: the N64 linker-symbol arena is replaced by a recycled 16 MiB singleton heap (`gPortSceneHeap`), zeroed per scene, with `SSB64_SCENE_HEAP_FREE=1` sanitizer mode; also evicts port caches and (Remix) `ftRemixKirbyHatsClearCache`, `gmRemixModeSceneClear`, `itRemixClearActiveItems`.
- `dma.c`: `syDmaCopy` is a no-op on PORT (no cartridge; assets come from `.o2r`). `main.c`: RSP IMEM/DMEM probes are stubbed, Thread1 returns instead of spinning. `malloc.c`: `uintptr_t` arithmetic + power-of-two alignment check. `controller.h`: `Unk80045268.port_motor_evt`, because the N64 type-pun of `&unk04` as `ContMotorEvt*` breaks with 8-byte pointers. `audio.h`: widened `SYAudioConfig.unk_80026204_0x1C` and bigger `gSYAudioHeapBuffer` (PORT 1 MiB, Remix 4 MiB, vs N64 `0x56000`/`0x53000`). `objhelper.h`/`objscript.h`: callback params widened `u32`→`uintptr_t`.
- `REGION_REMIX` = Smash Remix variant; the port reproduces Remix's assembly patches: Stopwatch skip/double-run in `gcRunGObjProcess` (`Speed.asm`), Sonic target forget in `gcEjectGObj`, special-zoom skip in `gcRunAll`, Y-translate scale and Cloud scale in `gcPlayDObjAnimJoint` (`Slippy.asm`), env-map look-at in `func_8001663C` (`sysremixenvmap.c`), BGM "safe ids", dpad menu transform in `controller.c`, and an extra `gITRemixExtendedToggles` u32 in replay files (old replays rejected).

### 7. Gotchas
- Endianness: `AObjEvent32`/`AObjEvent16` bitfields are mirrored under `IS_BIG_ENDIAN`; IDO packs MSB-first, so build command words with `aobjEvent32(...)`/`GC_FIELDSET`, never raw hex. `interp.c` normalizes LE-loaded descriptors (`port_unhalfswap_block`, `port_fixup_interp_desc`), and `objanim.c` half-swaps fighter figatrees (`port_aobj_event32_unhalfswap_stream`).
- Token fields are not pointers: always `PORT_RESOLVE*`; storing a runtime pointer needs `PORT_REGISTER`.
- Sentinels/magic: `DOBJ_PARENT_NULL ((DObj*)1)`, `AOBJ_ANIM_NULL/CHANGED/END = F32_MIN, F32_MIN/2, F32_MIN/3`, `GOBJ_PRIORITY_DEFAULT S32_MIN`, `GC_COMMON_MAX_LINKS 33`, `GC_COMMON_MAX_DLLINKS 65`, `SYNETINPUT_HISTORY_LENGTH 720`, `SYNETINPUT_REPLAY_MAX_FRAMES 21600`, replay magic `0x53534E52` ("SSNR") version 1. `gcAddGObjProcess` hard-fails for `priority >= 6` (`sGCProcessQueue[6]`). `osGetCount()` deltas are divided by `2971` in `taskman.c` with an in-source "what is this constant?" comment.
- Sizes/dynamic layout: `GObjStack` ends in `stack[1]` (VLA); pools are carved with `offsetof(GObjStack, stack)` and per-scene `gobj_size`/`dobj_size`/`sobj_size`/`cobj_size` (`gcSetupObjman`).
- `malloc.c` and `syTaskmanMalloc` overflow by spinning forever (`while (TRUE)`), so heap-size mistakes hang rather than crash.
- Matching-oriented code: many "FAKE MATCH" pointer puns (`gcParseGObjScript` in `objscript.c`, guarded by `AVOID_UB`/`NON_MATCHING`), register-allocation workarounds and comments in `objdisplay.c` (`gcPrepDObjMatrix`), `goto set_display_list`, and `(ARRAY_COUNT(a)+ARRAY_COUNT(b))/2` loop bounds. Don't "clean these up" without checking the build.
- Unknown naming: `unk_` fields are concentrated in `develop.h` (~189), `controller.h` (~34), `audio.h` (~26), `objtypes.h` (~23). No `TODO`/`FIXME`/`XXX` markers exist anywhere in `sys`, so remaining unknowns are only visible as `unk_`, `func_8000xxxx` and `unref_8000xxxx` names.
- `netsyncvars.inc` is generated ("GENERATED by t1/gen_union_hashers.py - do not edit"); that script is not present in this checkout, so regenerating it is unclear.
- Debug/diagnostic hooks are environment-gated: `SSB64_NETPLAY*`, `SSB64_REPLAY_RECORD/PLAY/...`, `SSB64_SYNC_TRACE/VERIFY/DUMP_TICK`, `SSB64_RENDER_DIAG*`, `SSB64_SCENE_HEAP_FREE`, `SSB64_RIG_EXIT`.
- Known cross-scene stale-pointer bug family (issue #128) is tied to the recycled scene arena; see `docs/bugs/`.

## sc

# `decomp/src/sc/` — scene manager and scene tasks

### 1. Purpose and responsibilities
`sc` owns everything between the menus and the per-fighter logic: it holds the persistent session state (backup data, scene data, the three battle-state blocks), it dispatches one scene at a time, and it implements the scenes themselves (VS battle, 1P Game, Bonus, Training, Staff roll, How to Play, Auto-demo). Each scene is a self-contained "task" started through `scManagerFuncUpdate()`, which is a thin wrapper over `syTaskmanStartTask()` (`scmanager.c:1814`).

### 2. File layout
| Path | Contents | Lines |
|---|---|---|
| `scmanager.c/.h` | Scene dispatcher, overlay table, all global state | 2166 |
| `scdef.h` | `SCKind` + all `SC*` enums, bonus/gamerule masks | 578 |
| `sctypes.h` | `SCBattleState`, `SCPlayerData`, `SCCommonData`, training/staffroll/explain structs | 497 |
| `scoverlay.hpp` | 594 `extern uintptr_t ovlN_*` symbols (65 overlays × 9 segments) | 666 |
| `scfunctions.h`, `scene.h` | Umbrella includes | 26 / 8 |
| `scremixtournament.c/.h` | Tournament VS defaults (Remix) | 21 |
| `sccommon/` | Shared scenes: `scvsbattle.c` (799), `scstaffroll.c` (2481), `scexplain.c` (883), `scautodemo.c` (814), `scremixvsdemo.c` (157), `scremixscreens.c` (69), plus `*files.c` file-table setups | 5583 |
| `sc1pmode/` | 1P Game and sub-modes: `sc1pgame.c` (3790), `sc1pintro.c` (2808), `sc1ptrainingmode.c` (2507), `sc1pstageclear.c` (2429), `sc1pbonusstage.c` (1663), `sc1pgameboss.c` (1082), `sc1pmanager.c` (947), plus ~50 `*rules.[ch]` tuning files and the Remix modes (`sc1premix*`, `sc1ptrainingremix*`) | 23309 |
| `scsubsys/` | Per-fighter demo data (`scsubsysdata*.c`), light params, controller helpers, LP64 motion fixups | 2509 |

Totals: 117 `.c`, 87 `.h`, 33353 + 6337 lines.

### 3. Core headers and types
- **`SCKind`** (`scdef.h:132`): the scene id space, 62 entries. Two are `#if defined(REGION_US)`: `nSCKindStartup` and `nSCKindCongra` — **the ids shift by 2 between US and JP/Remix**, so never hardcode a numeric scene id.
- **`SCBattleState`** (`sctypes.h`): match settings. `game_type`, `game_rules` (bitmask), `time_limit`/`stocks`, `item_toggles`, `game_status` (`nSCBattleGameStatus*`), `time_remain`/`time_passed`, `players[GMCOMMON_PLAYERS_MAX]`.
- **`SCPlayerData`**: one slot per port. `pkind` (HMN/CPU/Not), `fkind`, `costume`, `team`/`player`/`color`/`tag`, `stock_count` (−1 = out), `fighter_gobj` (the only host pointer here), and stats (`score`, `falls`, `total_kos_players[]`, `combo_*`).
- **`SCCommonData`**: cross-scene scratch. `scene_curr`/`scene_prev`, `unlock_messages[]`, `challenger_fkind`, demo fields, `gkind`, `is_reset`/`is_continue`, `spgame_*` (1P progress: stage, score, time, bonuses), training and bonus selections. Port adds `coop_*` fields at the tail.
- **Globals** (`scmanager.c`): `gSCManagerBackupData` (save file image), `gSCManagerSceneData` (`SCCommonData`), three battle blocks `gSCManager1PGameBattleState`, `gSCManagerTransferBattleState`, `gSCManagerVSBattleState`, and `gSCManagerBattleState`, which *points* at whichever one the current scene owns. Prefixes: `g` global, `s` file-static, `d` initialized data, and `n` enum members.
- **`SC1PGame*` structs** (`sctypes.h`): `SC1PGameStage` (per-stage spawn table), `SC1PGameComputer` (levels/handicaps per difficulty), `SC1PGameBossMain/Wallpaper/Plan/Anim/Effect` (Master Hand stage).
- **`SYOverlay dSCManagerOverlays[]`** (`scmanager.c:94`): overlay load table built by `SCMANAGER_OVERLAY_DEFINE(n)`; index is the number passed to `syDmaLoadOverlay()`.

### 4. Control flow / entry points
`main.c:251` → `scManagerRunLoop(sb32)` (`scmanager.c:858`), an infinite loop:
1. One-time init: load overlays 0/2/1, reset backup + scene data + all battle states to defaults (`scRemixTournamentApplyVSDefaults` on Remix), wait for audio settings, apply backup options.
2. Per iteration: `portSCManagerConsumeReset()` → US `nSCKindStartup` redirect → scrub `fighter_gobj` in all three battle states → eject every GObj (`gcEjectGObj` over `gGCCommonLinks`) → zero `gGRCommonStruct`.
3. `switch (gSCManagerSceneData.scene_curr)`: `syDmaLoadOverlay(...)` for each overlay the scene needs, then one `*StartScene()` call.

Scene start functions follow one shape (e.g. `scVSBattleStartScene`, `scvsbattle.c:725`): set `gSCManagerBattleState`, `syVideoInit`, set `arena_size`/`func_start` on the scene's `SYTaskmanSetup`, call `scManagerFuncUpdate(&setup)` (→ `syTaskmanStartTask`), stop BGM, then write the next `scene_curr`/`scene_prev`.

The taskman setup carries the per-frame trio: `func_update` (e.g. `scVSBattleFuncUpdate`), `scManagerFuncDraw` (→ `gcDrawAll()`), and `func_start`. 1P is special: `nSCKind1PGame` calls `sc1PManagerUpdateScene()` (`sc1pmanager.c:345`), which loops over `spgame_stage` and calls sub-scene starts **directly** (`sc1PIntroStartScene`, `sc1PGameStartScene`, `sc1PBonusStageStartScene`, `mnPlayers1PGameContinueStartScene`, `sc1PStageClearStartScene`, `mvEndingStartScene`, `scStaffrollStartScene`, …) without returning to `scManagerRunLoop`.

### 5. How to extend
**New scene:** (1) add an `nSCKind*` member to `SCKind` in `scdef.h` (append at the end, or renumber everything downstream); (2) add `SCMANAGER_OVERLAY_DEFINE(n)` entries for any overlay it needs (must also add `ovlN_*` externs to `scoverlay.h` and the segment symbols to `port/stubs/segment_symbols.c`); (3) write `scXxxStartScene()` in `sccommon/` or `sc1pmode/` with the standard shape; (4) declare it in `scfunctions.h` (or the local header); (5) add a `case nSCKindXxx:` with its `syDmaLoadOverlay` calls to the switch in `scManagerRunLoop`; (6) route into it by writing `scene_prev`/`scene_curr` somewhere.

**New 1P stage/mode:** `sc1pmanager.c` dispatches on `gSCManagerSceneData.spgame_stage` (`nSC1PGameStage*`); add a case plus its tuning in a `*rules.[ch]` pair.

**Remix variants:** follow the `sc1premix*` pattern — a `rules` file for constants/tables, a mode file for logic, all guarded by `#if defined(PORT) && defined(REGION_REMIX)`.

Naming: `sc<Area><Noun><Verb>` for functions, `sSC…` for statics, `dSC…` for initialized data, `nSC…` for enums.

### 6. Port / region conditionals
- **`REGION_US`** (144 in `sc/`): JP vs US differences are mostly data (stage-clear text tables, overlay indices, `dSCManagerBuildDate`) and the two extra `SCKind` members. `scmanager.c` also indexes different overlays for US vs JP `nSCKindStaffroll`, `nSCKindSoundTest`, `nSCKindExplain`, `nSCKindAutoDemo`.
- **`REGION_REMIX`**: layered on top of the port. It adds Remix-only scenes and modes (`sc1premix*`, `sc1ptrainingremix*`, gallery, `gmRemix*`), and swaps whole flows, e.g. `scVSBattleStartScene` chooses `gmRemixGameEndSelectScene()` instead of `nSCKindVSResults`.
- **`PORT`**: LP64/reloc workarounds, not gameplay changes. Examples: `SC1PTrainingModeSprites.sprite` stays `u32` so the struct keeps its N64 stride (`sctypes.h`); `SCStaffrollMatrix` adds 4 bytes of filler to preserve the intended float offsets; `SCExplainArgs`/`SCExplainPhase` swap two `u8` fields for LE halfswap; `rl_setup.table_files_num = (u32)llRelocFileCount` (value vs address); `port_coroutine_yield()` replaces busy-waits; `portSCManagerRequestScene()` for reset-from-menu.

### 7. Gotchas
- **Scene ids are region-dependent** (see §3). The debug override `SSB64_START_SCENE` takes a raw number and grants all unlocks to survive landing in an unreachable scene.
- **LP64 pointer-in-struct traps**: any struct mirrored from a reloc file must keep its 32-bit layout. Existing fixes are commented in `sctypes.h`; read those comments before touching those structs. Use `PORT_RESOLVE()`/`PORT_RESOLVE_ARRAY()` (`sys/objtypes.h`) at access sites.
- **s32 motion script operands**: `scsubsysdata*.c` demo scripts hold Subroutine/Goto operands in `s32` slots; `scSubsysMotionLinkRelocTargets()` (`scsubsysportfix.c`) re-links them at scene init and validates each opcode against the compiled word. Adding a jump to a demo script means adding an entry to `sSCSubsysMotionLinks`.
- **Stale cross-scene pointers**: `fighter_gobj` is NULLed at the scene boundary, all GObjs are ejected, and `gGRCommonStruct` is zeroed. `sc1pmanager.c` repeats the scrub because it bypasses the run loop. Any new nested manager that dispatches scenes directly must do the same.
- **Arena sizing is N64-symbol based**: `arena_size = &gSYFramebufferSets - &ovlN_BSS_END`. On the port `syTaskmanStartTask` ignores it and uses a recycled 16 MiB arena (`taskman.c:1329`); the expression still has to compile per scene.
- **File-list buffers are fixed-size**: `sSCVSBattleStatusBuffer[100]` was raised to 1024 on Remix; `sSC1PGameStatusBuffer` 100 → 256. Too many loaded fighters/weapons overflows ("Status Buffer is full !!").
- **`unk_` fields**: 19 `unk*` members in `sctypes.h` alone (`unk_trainmenu_*`, `unk_gmcreditsmtx_*`, `gSCManagerUnkown0x800A50F0`), plus `nSCKindDebugUnknown`, `nSCKindUnknownMario`, `nSCKind1PScoreUnk`. Their meaning is unclear from the code.
- **No `TODO`/`FIXME` markers** exist anywhere in `sc/`; the one joke comment found is `if (tasks_remain > 0); // Bruh` (`sc1pbonusstage.c:1594`).
- **Magic numbers**: `0x7800` BGM volume, `SCBATTLE_TIMELIMIT_INFINITE 100`, `0x29A` backup signature, `SCBATTLE_BONUSGAME_TASK_MAX 10`.
- **`nSCKindStartup` handling on PC**: the port never shows the N64 logo; it redirects to `nSCKindOpeningRoom` (or `nSCKindCongra` on Remix, which uses `scene_prev == nSCKindStartup` to tell the splash from the 1P ending).

## ft shell

# Fighter shell (`decomp/src/ft/` top level) — inventory

### 1. Purpose and responsibilities
The shared fighter engine: it owns the `FTStruct` instance, the status state machine, the motion-script (event) interpreter, per-frame physics/map/animation/input/collision resolution, hitbox→hurtbox damage resolution, part/model/texture/colanim management, CPU AI, on-screen display and shadow, and the per-character data tables. Character-specific code lives under `ft/ftchar/`, Remix-specific under `ft/ftremix/`, common statuses under `ft/ftcommon/`.

### 2. File layout (lines)
Top level (`decomp/src/ft`, 43.4k lines total):
- Headers: `fttypes.h` (1790), `ftdef.h` (1396), `ftcommon.h` (806), `ftmain.h` (79), `ftparam.h` (118), `ftphysics.h` (106), `ftcomputer.h` (63), `ftcommondata.h` (43), `ftmanager.h` (36), `ftchar.h` (37), `fighter.h` (2984 B), `ftfunctions.h` (19), `ftpublic.h`, `ftanim.h`, `ftanimend.h`, `ftkey.h`, `ftshadow.h`, `fthammer.h`, `ftdisplaymain.h`, `ftdisplaylights.h`.
- Sources: `ftdata.c` (14514, per-character motion/FTData tables), `ftcomputer.c` (8531, CPU AI), `ftmain.c` (5783), `ftparam.c` (3215), `ftdisplaymain.c` (1648), `ftmanager.c` (1319), `ftanim.c` (791), `ftport.c` (568), `ftphysics.c` (528), `ftshadow.c` (502), `ftpublic.c` (462), `ftcommondata.c` (358), `fthammer.c` (159), `ftkey.c` (87), `ftdisplaylights.c` (70), `ftanimend.c` (42).
- Data blob: `ftcollision.c`-style `ftcollision.txt` (255 lines) is `#include`d by `ftdisplaymain.c:84` — a per-joint table of `0xFFFF`/`0x0040` fog/display flags.
- Subdirs: `ftcommon/` (85 files, 19756 lines; one file per common status plus `ftcommonstatus.h` 4414 lines of `FTStatusDesc` tables and `ftcommonfunctions.h` 703 lines of prototypes), `ftchar/` (27 dirs), `ftremix/` (353 files).

### 3. Core headers and types
- `FTStruct` (`fttypes.h:1419`): link list `next`; identity `fighter_gobj`, `fkind`, `team`, `player`, `detail_curr/base`, `costume`, `shade`, `handicap`, `level`, `stock_count`, `dl_link`, `player_num`, `pkind` (`FTPlayerKind`); status `status_total_tics`, `status_id`, `motion_id`; damage `percent_damage`, `damage_resist`, `shield_health`, `hitlag_tics`, `lr`; `struct FTPhysics physics` (`vel_air`, `vel_damage_air`, `vel_ground`, `vel_damage_ground`, `vel_jostle_x/z`); `MPCollData coll_data`; `jumps_used`, `ga` (ground/air); timers (`attack1_followup_frames`, `cliffcatch_wait`, `tics_since_last_z`, `acid_wait`, `twister_wait`, `tarucann_wait`, `damagefloor_wait`, `playertag_wait`); `union FTCommandVars motion_vars` (four raw `u32` command words used by motion scripts); a packed flag word (`is_attack_hit_active`, `is_reflect`, `is_shield`, `is_fastfall`, `is_hitstun`, `is_control_disable`, …); `anim_desc` (`FTAnimDesc`), `input` (`FTInputStruct`: `controller`, button masks, `FTPlayerInput pl`, `FTComputerInput cp`), `computer` (`FTComputer`), stick buffers (`tap_stick_x/y`, `hold_stick_x/y`), grab state (`catch_gobj`, `capture_gobj`, `proc_catch`, `proc_capture`, `throw_desc`), `attack_colls[4]` (`FTAttackColl`), `damage_colls[11]` (`FTDamageColl`), `motion_scripts[2][2]` (`FTMotionScript`), `joints[FTPARTS_JOINT_NUM_MAX]` (37), `data`/`attr`, `figatree`/`figatree_heap`, the proc pointers, `colanim`, `key` (`FTKey`), `afterimage`, `passive_vars` and `status_vars` unions, `hammer_tics`, `display_mode`.
- Proc quartet + extras (`fttypes.h:1708-1722`): `proc_update` (per-frame, no hitlag), `proc_interrupt` (per-frame, after update), `proc_physics`, `proc_map`, `proc_slope`, plus `proc_accessory`, `proc_status` (runs once on status change), `proc_damage`, `proc_trap`, `proc_shield`, `proc_hit`, `proc_passive`, `proc_lagupdate/lagstart/lagend`.
- `FTStatusDesc` (`fttypes.h:834`): `FTMotionFlags mflags` (motion_id, attack_id), `GMStatFlags sflags`, then `proc_update`, `proc_interrupt`, `proc_physics`, `proc_map`.
- `FTMotionScript` (`fttypes.h:292`): `script_wait`, `p_script` (`u32*`), `script_id`, `p_goto[]`, loop counters.
- `FTAttributes` (`fttypes.h:1243`): per-character physics (walk/dash/run speeds, jump, gravity, `tvel_base/fast`, `weight`, `jostle_width/x`, `map_coll`, `cliffcatch_coll`, SFX ids, `shade_color[3]`, capability bitfields).
- `FTData` (`fttypes.h:111`): reloc file ids (`file_main_id`, `file_mainmotion_id`, …), `p_file_*` pointers, `o_attributes`, `mainmotion`/`submotion` descriptor arrays, `file_anim_size`.
- ID spaces (`ftdef.h`): `FTKind` (0-11 playables, Boss, MMario, N-polygons 14-26, GDonkey, `nFTKindEnumCount`), `FTPlayerKind`, `FTCommonStatus` (0-219, with range markers `nFTCommonStatusActionStart`=6, `ControlStart`, `DamageStart`, `SpecialStart`), `FTDemoStatus` (0x10000+), `FTMotionEvent` (opcodes), `FTComputerCommandKind/InputKind/TraitKind/BehaviorKind/ObjectiveKind`, `FTKeyEventKind`, `FTStatusUpdateFlags`.
- Globals: `dFTMainSpecialStatusDescs[]` (`ftmain.c:118`, indexed by fkind), `dFTCommonNullStatusDescs` / `dFTCommonActionStatusDescs` (`ftcommon/ftcommonstatus.h`), `dFTManagerDataFiles[]`, `gFTManagerCommonFile`, `dFTCommonData*` tables (`ftcommondata.c`), `sFTMainHitLogs[10]` and `sFTMainHitLogID`, `gFTMainIsDamageDetect/AttackDetect[]`, `dFTCommonSpecialNStatusList[]` etc. Prefix meanings: `ft`/`FT` fighter, `d` data, `g` global, `s` static, `p_` pointer, `n` enum, `o_` offset, `unk_` unidentified.

### 4. Control flow / entry points
- Creation: `ftManagerMakeFighter(FTDesc*)` (`ftmanager.c:1004`) allocates a `GObj` (`gcMakeGObjSPAfter(nGCCommonKindFighter,…)`), a fighter DObj display (`gcAddGObjDisplay`), an `FTStruct` (`ftManagerGetNextStructAlloc`), `fp->data` via `port_fighter_data` (PORT) or `dFTManagerDataFiles`, `fp->attr` from the character file, then `ftManagerInitFighter` (`ftmanager.c:622`) which sets up parts, hurtboxes and registers the per-frame processes (`ftmanager.c:1250-1257`), sorted by priority:
  5 `ftMainProcUpdateInterrupt`, 4 `ftMainProcPhysicsMapDefault`, 3 `ftMainProcPhysicsMapCapture`, 2 `ftMainProcSearchCatch`, 1 `ftMainProcSearchHitAll`, 0 `ftMainProcParams` (demos use `scSubsysFighterProcUpdate` at 5 instead).
- Status lifecycle: `ftMainSetStatus(fighter_gobj, status_id, frame_begin, anim_speed, flags)` (`ftmain.c:5060`) is the only way in. It: runs Remix status remaps (REGION_REMIX), resets preserved-by-`flags` state (`FTSTATUS_PRESERVE_*` in `ftdef.h:39-54`), stores `status_id`, calls any pending `proc_status` then clears it, resolves the descriptor table by id range (`FTSTAT_CHARDATA_START` 0x20000 → opening1 0x1000F → opening2 0x10000 → `nFTCommonStatusSpecialStart` → `dFTMainSpecialStatusDescs[fkind]`/`port_fighter_special_descs` → `nFTCommonStatusActionStart` → `dFTCommonActionStatusDescs` → `dFTCommonNullStatusDescs`), looks up `motion_id` and loads the figatree from the character file (or `p_file_shieldpose`), attaches it with `lbCommonAddFighterPartsFigatree`, initializes both `motion_scripts[0/1][0]` from `motion_desc->offset` + file head, then copies `proc_update`, `proc_interrupt`, `proc_physics`, `proc_map` from `FTStatusDesc` into `fp` and sets `proc_slope = mpCommonUpdateFighterSlopeContour`. SetStatus functions (`ftCommon*SetStatus`) normally call it and are called from `*CheckInterruptCommon` helpers, e.g. `ftCommonWaitSetStatus`/`ftCommonWaitCheckInterruptCommon` in `ftcommon/ftcommonwait.c`, dispatched through the `ftCommonGroundCheckInterrupt(...)` macro (`fighter.h`) which ORs every ground interrupt check in a fixed priority order.
- Per frame: `ftMainProcUpdateInterrupt` (`ftmain.c:1458`) samples input (human controller, `ftComputerProcessAll`, or `ftKeyProcessKeyEvents`), updates stick buffers, decrements hitlag/invincibility/intangible/star timers, plays anim events (`ftMainPlayAnimEventsAll`), runs `proc_passive`, then (outside hitlag) `proc_update` and `proc_interrupt`, then jostling. `ftMainProcPhysicsMap*` (`ftmain.c:2277/2291`) gate on grab state, then `ftMainProcPhysicsMap` (`ftmain.c:2031`) runs `proc_physics`, integrates velocity, `proc_map`, `proc_slope`, updates parts transforms, advances the "forward" motion events (`ftMainUpdateMotionEventsForwardEffect`) and attack-collider interpolation. `ftMainProcSearchHitAll` (`ftmain.c:4347`) runs `ftMainSearchHitFighter/Item/Weapon/GroundHit` and then `ftMainProcessHitCollisionStatsMain` (`ftmain.c:3115`) when `sFTMainHitLogID != 0`, which computes knockback (`ftParamGetCommonKnockback`), spawns effects and applies damage/status. `ftMainProcParams` (`ftmain.c:4368`) handles shield healing/break, damage application, knockback → hitstun, and death/rebirth transitions.
- Motion scripts: `ftMainUpdateMotionEventsAll` (`ftmain.c:871`) walks `fp->motion_scripts[0][i]` consuming `script_wait` against the animation speed; `ftMainParseMotionEvent` (`ftmain.c:197`) is the opcode switch (make attack collider, throw, FGM/voice, flags, model/texture parts, loop/goto/subroutine/return/pause, parallel script, …). Events that must not run before physics are fast-forwarded by `ftMainUpdateMotionEventsForward` (`ftmain.c:948`), then copied from `[0][i]` to `[1][i]`; `[1]` is executed later in the physics/map phase (`ftMainUpdateMotionEventsForwardEffect`, `ftmain.c:1052`). `ftanim.c:ftAnimParseDObjFigatree` walks the animation (figatree) opcodes; `ftanimend.c` provides `ftAnimEndCheckSetStatus/SetWait/SetFall`.
- CPU: `ftComputerProcessAll` (`ftcomputer.c:8321`) → `ftComputerProcessTrait/Behavior/Objective` → `ftComputerUpdateInputs`; objectives are dispatched to `ftComputerFollowObjective*` functions. CPU scripts are opcode streams (`FTCOMPUTER_EVENT_*` macros, `ftdef.h`).
- Display/shadow/public: `ftDisplayMainProcDisplay` (`ftdisplaymain.c:1159`) draws parts, fog, afterimages; `ftShadowMakeShadow`/`ftShadowProcDisplay` (`ftshadow.c`); `ftPublicMakeActor`/`ftPublicProcUpdate` (`ftpublic.c`) drive crowd reactions.

### 5. How to extend
- **New common status**: (1) add the enum member to `FTCommonStatus` in `ftdef.h:505` inside the correct range (before `nFTCommonStatusSpecialStart`; note the range anchors and `*Start`/`*End` aliases), (2) add the matching `nFTCommonMotion*` script id to `FTCommonMotion` (`ftdef.h:296`), (3) create `ftcommon/ftcommon<name>.c` with `ftCommon<Name>ProcUpdate/ProcInterrupt/ProcPhysics/ProcMap` and `ftCommon<Name>SetStatus` (follow `ftcommon/ftcommonwait.c` / `ftcommonfall.c`), using `ftMainSetStatus(fighter_gobj, nFTCommonStatus<Name>, 0.0F, 1.0F, FTSTATUS_PRESERVE_*)`, (4) declare the functions in `ftcommon/ftcommonfunctions.h`, (5) add a `FTStatusDesc` entry at the id's index in `dFTCommonActionStatusDescs` (or the null table) in `ftcommon/ftcommonstatus.h` with motion id, attack id, kinetics, and the four procs, (6) add a `*CheckInterruptCommon` and wire it into the `ftCommonGroundCheckInterrupt` macro in `fighter.h` if it should be reachable from ground states, (7) add status-local variables to a new `ftCommon*StatusVars` struct in `ftcommon.h` and to `union FTCommonStatusVars` (`ftcommon.h:760`). Build picks up files by glob (`CMakeLists.txt:547`), so no build list edit is needed.
- **New motion-script opcode**: extend `FTMotionEvent` (`ftdef.h:941`), add a payload struct `FTMotionEvent<Name>` in `fttypes.h` and a `typedef` near line 1316, a `ftMotionCommand<Name>` macro in `ftdef.h`, a `case` in `ftMainParseMotionEvent` (`ftmain.c:197`), and a fast-forward `case` in `ftMainUpdateMotionEventsForward` (`ftmain.c:1052`) if it has side effects.
- **New fighter attribute/global**: lives in `FTAttributes` (`fttypes.h:1243`) read from the character file at `o_attributes`; shared tables go to `ftcommondata.c` + `ftcommondata.h`.
- **Naming**: `ft<Subsystem><Verb>` for functions, `FT<Thing>` for types, `nFT...` enum constants, `dFT...` data, `sFT...` statics, `unk_ft_0x...` unknown fields.

### 6. Port conditionals
Counts (`#ifdef PORT`-style / `REGION_REMIX`): `ftdata.c` 167/0, `ftcomputer.c` 88/87, `ftmain.c` 58/90, `ftparam.c` 27/47, `ftmanager.c` 24/19, `ftanim.c` 15/0, `ftdisplaymain.c` 11/31, `ftport.c` 1/9. Notable reasons:
- `fttypes.h`/`ftdef.h`: bitfield order is `#if IS_BIG_ENDIAN` vs LE, with `#ifdef PORT` plain-field fallbacks (e.g. `FTMotionFlags` → `s16 motion_id; u16 attack_id;` at `fttypes.h:271`), relocation tokens as `u32` instead of pointers (`FTCommonPart`, `FTAccessPart`), and `FTMotionScript.p_goto[4]` instead of `p_goto[1]` because LP64 pointers broke the p_goto/loop_count aliasing (`fttypes.h:292`).
- `ftmain.c`: PORT resolves descriptor tables through the fighter registry (`port_fighter_special_descs`, `port_fighter_opening_descs`) instead of `dFTMainSpecialStatusDescs`/`D_ovl1_80390D20`; motion-script offsets can be host pointers (threshold `> 0x100000`) instead of file offsets; `PORT_RESOLVE` on tokens; NULL guards for missing joints/DObjDescs; watchdog in `ftMainUpdateMotionEventsAll`; unmatched `LoopEnd` guard (`ftmain.c:602`).
- `ftdata.c`: on PORT the motion tables are three flat fields per row using `ll...FileID` values instead of pointers; `FTData` initializers use file ids rather than `&ll...FileID`.
- `ftanim.c`: PORT halfswapped AOJB/event parsing, `#if defined(PORT) && defined(SSB64_ANIM_DEBUG)` diagnostics, watchdog.
- `ftkey.c`: PORT `port_aobj_is_in_halfswapped_range` swap of the stick Vec2b (LE byte order) and debug logging.
- `ftport.c`: the port-only bridge that seeds the fighter registry from vanilla tables (`port_fighter_seed_vanilla`), creates synth fighters (`port_fighter_synth_ft_create`), extends motion arrays (`port_fighter_extend_mainmotion`).
- `REGION_REMIX` splits exist throughout to reproduce Smash Remix's assembly patches (each guarded block usually cites the `.asm` label and ROM address, e.g. `ftMainSetStatus` → `ftRemixDededeMapKirbyInhaleStatus`, `ftRemixCommandResetStatus`, `ftRemixStaminaKOStatus`; `ftMainProcPhysicsMap` → `ftRemixSizeApplyTopJointAndEcb`, stopwatch hitlag spoof).

### 7. Gotchas
- LP64/bitfield: N64 `FTStruct`, `FTAttributes`, `FTMotionFlags` and all event payload structs are bit-packed MSB-first; the port relies on `IS_BIG_ENDIAN`/`else` reversed declarations. Never compare a whole flag word with an N64 constant (`fttypes.h:1511` comment: build the expected word from the same fields).
- Motion-script data encodes N64 overlay addresses; on PORT `ftMotionCommandGotoS2`/`SubroutineS2` emit `0` placeholders (`ftdef.h`) and the interpreter resolves tokens with `PORT_RESOLVE`, with NULL-target diagnostics.
- Magic numbers everywhere: `0x80000000` (`FTMOTION_SCRIPT_NULL`), `-1`/`-2` motion ids meaning "no script" (`ftmain.c:5415`), `FTSTAT_CHARDATA_START` 0x20000 / opening 0x10000 / 0x1000F, `F32_MAX` as "wait until animation frame", `0x100000` mod-pointer threshold, shield health 55/30 (`ftmanager.c:631`, `ftmain.c:4379`), `0xA`/`0x9`/`0x4A`/`0x49` colanim ids checked inline, `6.75F`/`3.0F` jostle constants (`ftmain.c:1830`).
- `unk_` fields: 29 in `fttypes.h` alone (`unk_ft_0x38`, `unk_ft_0x3C`, `unk_ft_0x149`, `unk_ft_0x190_b5`, `unk_ft_0x7A0`, `unk_ft_0x7AC`, `unk_fthitmtx_0x0/0x44`, `unk_dobjtrans_*`), several documented as never used.
- Region-specific data: `ftcommondata.c` handicap table and `#if defined(REGION_US)` colanim ids differ per region (`ftmain.c` uses 0x4A vs 0x49 for star-KO colanim).
- `ftcollision.txt` is raw initialized data included inside a `.c`; editing it means editing a 255-entry table indexed by joint.
- No `TODO`/`FIXME` markers exist in these files; uncertainty is written as `???`, "Unclear", "Why?", or "What" comments (e.g. `is_catch_or_capture` "My brain stops working…", `nFTMotionEventSetParallelScript // What`).
- Several procs are effectively no-ops or dead code (e.g. `ftCommonWaitProcInterrupt` discards its check result: `!(ftCommonGroundCheckInterrupt(fighter_gobj));`), and `ftparam.c` still carries unnamed `func_ovl2_800EB...` helpers.
- Build: sources are globbed per directory (`CMakeLists.txt:547`), so a new `.c` under `ft/` or `ft/ftcommon/` is compiled automatically; but reloc/asset layout comes from `yamls/<region>/` and `tools/torch_extract_rev.txt` fingerprints, which do need updates when extracted data changes.

## ft/ftremix + ft/ftchar

# Remix hook layer inventory — `decomp/src/ft/ftremix/`

### 1. Purpose and responsibilities
The C side of Smash Remix's fighter patches. Remix (an N64 ASM hack of SSB64) patches vanilla routines and adds per-fighter
action arrays; the port re-implements those patches as named C functions and re-binds Remix's action arrays to port procs.
Three jobs: (a) **hook library** declared in `ftremixhooks.h`, called from vanilla decomp code under `#ifdef REGION_REMIX`
(e.g. `decomp/src/ft/ftmain.c`, `ftcommon/*`, `wp/*`, `it/*`, `gm/*`); (b) **action binder** (`ftremix.h`/`ftremixbind.c`)
that turns Remix's RAM action arrays into `FTStatusDesc` tables; (c) **per-fighter C ports** of Remix overlay routines
(subdirectories), registered as address→function tables.

### 2. File layout
- Top level: 324 `.c`/`.h` files, ~32,700 lines, flat (no subdirs of their own).
  - 212 `.c`, 112 `.h`; 55 `*rules.c` / 53 `*rules.h` pairs = pure (int/float only) logic split out for tests.
  - Largest: `ftremixhooks.h` 765, `ftremixvanillaprocs.c` 977, `ftremixdpad.c` 665, `ftremixentry.c` 513,
    `ftremixchargesmash.c` 457, `ftremixcommand.c` 449, `ftremixbind.c` 347, `ftremixmagichat.c` 190,
    `ftremixsandbag.c` 59, `ftremixmain.c` 35.
  - Generated (do not edit): `ftremixvanillaprocs.c`, `ftremixported.c`, `ftremixdemoscripts.c`
    (plus `port/remix/remix_symbols.h`, `port/remix/remix_roster_data.h`).
- 30 per-fighter subdirectories (`banjo`, `bowser`, `conker`, `crash`, `dedede`, `dragonking`, `dsamus`, `ebi`, `falco`,
  `goemon`, `jkirby`, `jpika`, `kirby`, `lanky`, `lucas`, `marina`, `marth`, `mewtwo`, `peach`, `peppy`, `piano`, `roy`,
  `sheik`, `slippy`, `sonic`, `ssonic`, `wario`, `wolf`, `younglink`): 25,507 lines total, 1–10 files each
  (`sonic/` 10 files/2662 lines is the largest; `falco/` is a single 188-line file).
- `ftremix.h` is the shared header (included by 71 per-fighter files); `ftremixhooks.h` by 104 files.
- Build: `CMakeLists.txt:694` excludes `decomp/src/(ft/ftremix|gr/grremix|it/itremix|credits/remix)/` from non-Remix builds;
  `tests/remix/CMakeLists.txt` links 61 `ftremix*rules.c` files into `remix_mode_tests` (`PORT=1 REGION_REMIX=1`).

### 3. Core headers and types
- `ftremix.h`: `FTRemixProcFn` = `void (*)(GObj*)`; `FTRemixProc {u32 addr; FTRemixProcFn proc;}`;
  `FTRemixProcTable {const FTRemixProc *procs; const s32 *procs_num;}`; `FTRemixScript {u32 addr; s32 *script;}`
  (vanilla demo/menu motion scripts). API: `ftRemixBindSpecials`, `ftRemixBindKirbyActions`, `ftRemixPowerData`,
  `ftRemixFindProc`, `ftRemixIsPortedProc`, `ftRemixFindDemoScript`. Also includes `remix/remix_roster_data.h`
  (`REMIX_ID_*`: a Remix id *is* the port fkind).
- `ftremixentry.h`: `FTRemixEntryEffect` enum (Mario pipe, Fox Arwing, DK barrel, Samus point, Link wave/beam, Yoshi egg,
  Kirby star, Captain car, DK barrel right); `FTRemixEntryOverride {fkind, effect, file_n, base_effect, o_dobjsetup,
  o_mobjsub, o_anim_joint, o_matanim_joint}`; `FTRemixEntryCarAnim`, `FTRemixEntryArwingAnim`. Sentinels
  `FTREMIX_ENTRY_SKIP/KEEP/SAME_BASE` all `-1`.
- `ftremixreflect.h`: `FTREMIX_REFLECT_TYPE_CUSTOM 3`; `FTRemixReflectResult {Original, Handled, Destroy}`; custom id lives
  in the high halfword of `FTSpecialColl.kind` (0 Franklin Badge, 1 Marina absorb, 2 Dedede absorb).
- `ftremixcommand.h`: Remix moveset commands `0xD0`–`0xFF` (`command.asm`); per-port override state for hitbox direction,
  hitbox FGM, translation multiplier, env colour.
- `ftremixswordtrail.h`: `FTRemixSwordTrail {fkind, model_part, axis, colour_1, colour_2, start_pos, end_pos}`,
  `FTRemixSwordTrailDraw`, `FTREMIX_SWORD_TRAIL_ANY_FKIND (-1)`; custom ids are `afterimage.is_itemswing` ≥ 2.
- `ftremixfields.h`: N64-offset accessors into the LP64 `FTStruct` (see §7).
- `ftremixmainrules.h`, `ftremixsandbag.h`, `ftremixhitrecoil.h`, `ftremixmagichat.h`, `ftremixtraining.h`,
  `ftremixstaminaaction.h`, `ftremixtestlog.h`: hook families, each with doc comments naming the asm routine + N64 address.
- Naming/prefix conventions: `ftRemix*` = hook function; `dFTRemix*` = const data table; `sFTRemix*` = file-static state;
  `FTREMIX_*`/`FTREMIXMAIN_*` = macros; `nFTRemix*` = enum constants; `REMIX_ID_*` = fighter ids; `REMIX_SYM_*` = N64
  addresses of Remix routines/data.

### 4. Control flow / entry points
Main chain, driven once per fighter at roster load from `port/remix/remix_roster.cpp`:
1. `bindSpecials()` (`remix_roster.cpp:290`) → `ftRemixBindSpecials(remixId, parentFkind, parentActionCount, &descriptor)`
   (`ftremixbind.c:309`), then `ftRemixBindDescriptorHooks(remixId, &descriptor)` (`:291`, `ftremixdeschooks.c`).
2. `ftRemixBindSpecials` reads `kRemixActionCounts[id]` and `REMIX_ACTION_ARRAY_TABLE` through
   `remix_ram_image_resolve`, mallocs `count * sizeof(FTStatusDesc)`, and for each action calls `ftRemixBindAction`
   (`ftremixbind.c`): entry word 0 → `mflags.motion_id` (`(s16)(word0>>16)>>6`), `mflags.attack_id` (`(word0>>16)&0x3F`),
   `sflags.halfword` (`word0 & 0xFFFF`); then 4 slots (update, interrupt, physics, map) at `entry + 4 + slot*4`.
3. `ftRemixResolveProc`: address `< 0x80400000` → `ftRemixFindVanillaProc` (binary search of sorted
   `dFTRemixVanillaProcs`, `ftremixvanillaprocs.c`); else `ftRemixFindProc` (linear over `dFTRemixPortedProcTables`,
   `ftremixported.c`). Unported → parent descriptor's slot, else `ftRemixGetGenericProc` (`ftAnimEndSetWait`, `NULL`,
   air/ground physics, air/ground map), with a `port_log` line.
4. `ftRemixBindHandlers`: special entry tables (`REMIX_SPECIAL_TABLE_{GROUND,AIR}_{NSP,USP,DSP}`) fill
   `descriptor->special_handler[PORT_FIGHTER_SPECIAL_*]`; Kirby copy NSP handlers come from
   `REMIX_SPECIAL_TABLE_KIRBY_{GROUND,AIR}_NSP`, first checked against `ftRemixFindKirbyCopyBeginProc`
   (`ftremixkirbycopybegin.c`).
5. Runtime: the `FTStatusDesc` procs run as ordinary fighter status procs. Action `i` maps to status
   `nFTCommonStatusSpecialStart + i` (statuses `0xDC + i`).
6. Vanilla hooks are plain calls inserted in vanilla functions (`ftMainSetStatus`, `ftMainProcUpdateInterrupt`,
   `ftMainParseMotionEvent`, `ftParamGetHitLag`, `ftParamGetCommonKnockback`, …), each a no-op for non-Remix fighters.
   Command 0xD0–0xFF dispatch: `ftRemixCommandCheckRun` from `ftmain.c:922/986/1090` (full runner and the two
   fast-forward runners).

### 5. How to extend it
**Port a new Remix routine** (per-fighter dir, e.g. `decomp/src/ft/ftremix/falco/ftremixfalco.c`):
1. Add a file `ftremix<fighter><special>.c` under the fighter dir, header comment naming the Remix source
   (`Falco/Phantasm.asm`) and the state variables used (`motion_vars.flags.flagN`, temp vars by N64 offset).
2. Write `static` proc functions with the port's own `GObj*` signature, reusing decomp helpers
   (`ftPhysicsApplyAirVelDrift`, `mpCommonCheckFighterPassCliff`, `ftParamClearAttackCollAll`, …).
3. Define `const FTRemixProc dFTRemix<Name>Procs[] = { { REMIX_SYM_<Remix routine>, <port fn> }, ... };` and
   `const s32 dFTRemix<Name>ProcsNum = ARRAY_COUNT(dFTRemix<Name>Procs);` (64 such tables exist). Use the
   `REMIX_SYM_*` token, never a literal address.
4. Re-run `tools/gen_remix_ported.py` (`.toolchain/host/venv/bin/python -I tools/gen_remix_ported.py`). It scans
   `*/*.c` for `^const FTRemixProc (dFTRemix\w+Procs)\[\]` and rewrites `ftremixported.c`; the regex is anchored, so
   the definition must start at column 0. Duplicate table names abort the generator.

**Add a hook into vanilla code:** declare it in `ftremixhooks.h` (with the asm routine + N64 address in the comment),
implement it in `ftremix<hook>.c` guarded by `#if defined(PORT) && defined(REGION_REMIX)`, put pure logic in a
`*rules.c`/`*rules.h` pair (int/float only) so it can be unit-tested, call it from the vanilla file inside `#ifdef
REGION_REMIX`, and add the `rules.c` to `tests/remix/CMakeLists.txt` with a `test_*_rules.c`.

**Add a moveset command:** extend `FTRemixCommandKind` in `ftremixcommand.c`, add a `case` in `ftRemixCommandRun`
returning its byte length, and add it to `ftRemixCommandCheckForwardSkip` if it must not repeat in fast-forward.

**Add a per-fighter table/entry:** `dFTRemixSwordTrails[]` in `ftremixswordtrail.c` (row = id − 2), `dFTRemixEntryOverrides`
in `ftremixentrydata.c`, or a `case REMIX_ID_*` in `ftRemixBindDescriptorHooks` (`ftremixdeschooks.c`) to attach a
`FighterDescriptor` callback (`entry_make_effect`, `shield_hitlag_skip`, `ecb_override`, `custom_capture_action`,
`custom_capture_dk_interrupt`, `skeleton_col_anim_base`).

### 6. Port conditionals
- 300 of 324 top-level files use `#if defined(PORT) && defined(REGION_REMIX)`; two (`ftremixreflect.c`,
  `ftremixenvcolor.c`) use plain `#ifdef REGION_REMIX`; eight use bare `#ifdef PORT` (`ftremixbind.c`,
  `ftremixported.c`, `ftremixvanillaprocs.c`, `ftremixdemoscripts.c`, `ftremixfields.c`, `ftremixdeschooks.c`,
  `ftremixcaptureinterrupt.c/.h`) because they are pure port-side code with no N64 counterpart.
- Call sites in shared vanilla files use `#ifdef REGION_REMIX` (the vanilla us/jp builds compile the same file without
  them); 733 files outside `ft/ftremix` mention `REGION_REMIX`.
- `CMakeLists.txt:827`: Remix is a US-region game, so `REGION_US=1 VERSION_US=1` are forced and `REGION_REMIX` only
  selects the file table and asset pipeline. `PORT` is the generic PC-port switch (LP64, libultraship).
- Per-fighter files are `#ifdef PORT` only, relying on the CMake directory exclusion for non-Remix builds.

### 7. Gotchas
- **LP64 struct offsets.** Remix code addresses `FTStruct` by N64 offset (`sw t0, 0x0B18(a0)`). Use
  `ftRemixFighterWord/Float` (`ftremixfields.c`) which map `0x0ADC–0x0B13` → `passive_vars` and `0x0B18–0x0B4B` →
  `status_vars`, and `ftRemixFighterKirbyHat` → `modelpart_status[2].modelpart_id_base` (`0x0980`). An unmapped or
  unaligned offset calls `port_exit_process(1)` after a `port_log` message.
- **Pointer-sized fields:** `FTRemixEntryOverride` offsets are `intptr_t`, not `s32`.
- **Two address spaces:** `< 0x80400000` = vanilla overlay/main code (`dFTRemixVanillaProcs`); `>= 0x80400000` = Remix code
  (`dFTRemixPortedProcTables`). The tables must stay sorted only for the vanilla binary search.
- **RAM image reads:** `remix_ram_image_resolve` returns `NULL` for unmapped addresses; callers substitute 0
  (`ftRemixReadWord`) or a sentinel (`ftRemixCommandReadHalf` returns `0xFFFF`). Halfword reads depend on endianness
  (`(addr & 2) ? low : high`).
- **Magic numbers:** N64 addresses, `0xB8` ThrownDK, `0xA9` ThrowF, DK cargo `0xEB–0xF5`, Marina cargo `0xEB–0xFB`,
  `0x27` Waddle Doo beam, float bit patterns (`0x3F800000`, `0x3FCD0000`) with their decimal equivalents in comments.
- **Generated files:** `ftremixvanillaprocs.c`, `ftremixported.c`, `ftremixdemoscripts.c`, `remix_symbols.h`,
  `remix_roster_data.h` are script output; edit the generator or the fighter source, not them.
- **`unk_` fields still referenced:** `fp->unk_ft_0x7A0` (`ftremixzcancel.c:131`), `parts->unk_dobjtrans_0x9C`
  (`ftremixparry.c:104`); `ftremixaiweight.c:106` comments that port `hitlag_tics` sits at N64 `0x40`.
- **Local status enums:** per-fighter files redefine action ids locally (e.g. `nFTRemixMarinaStatusNSPGround 0xE1`) because
  some per-fighter headers cannot be included without `FTStatusDesc` (`ftremixstaminaaction.c` comment).
- No `TODO`/`FIXME` markers remain in the top-level files; gaps are tracked as `docs/remix/patch_audit.md` open items and
  as `port_log` fallback messages at runtime.

**Falco example** (`falco/ftremixfalco.c`, 188 lines): Phantasm ported from `Falco/Phantasm.asm`. It defines speed/lag
constants, two state enums (`PHANTASM_GROUND_*`, `PHANTASM_AIR_*`), a static per-port one-frame button buffer
`sFTRemixFalcoButtonPressBuffer[MAXCONTROLLERS]`, four static procs (ground interrupt, air interrupt, air physics, air
collision) driven by `fp->motion_vars.flags.flag2`, and the 4-entry `dFTRemixFalcoProcs[]` table keyed by
`REMIX_SYM_Phantasm__*`. Its procs run because Remix's action array for Falco's Phantasm rows points at those addresses.

## mp

# `decomp/src/mp/` — map/collision inventory

### 1. Purpose and responsibilities
`mp` owns every stage map query: loading a stage's collision geometry (`mpCollisionInitGroundData`), turning its vertices/lines into fast lookup tables, exposing per-line queries (floor/ceiling/left/right wall distance, angle, flags, edges, neighbours), and running the per-object collision solver (`mpProcess*`) used by fighters, items and weapons. It also owns map objects (spawn points, scale, bumpers…), moving stage parts ("yakumono"), camera/map bounds, stage BGM and light colour.

### 2. File layout
Flat directory, no subdirectories (`decomp/src/mp/`):

| File | Lines | Role |
|---|---|---|
| `mptypes.h` | 239 | All map data structs (`MPVertexInfo`, `MPGeometryData`, `MPCollData`, `MPGroundData`…) |
| `mpdef.h` | 176 | Flag macros, `MPMaterial`/`MPLineType`/`MPMapObjKind`/`MPYakumonoStatus` enums, forward typedefs |
| `map.h` | 29 | `extern` declarations of the `gMPCollision*` globals + `dMPCollisionMaterialFrictions` |
| `mpcollision.h` | 110 | ~80 public query/getter/edge/init prototypes |
| `mpcommon.h` | 53 | Fighter/item/weapon-level entry points |
| `mpprocess.h` | 47 | Low-level solver steps per collision side |
| `mpfunctions.h` | 8 | Umbrella include of the three above |
| `mpcollision.c` | 4523 | Data tables + all geometry queries + init pipeline |
| `mpprocess.c` | 2177 | Per-side collision tests and adjustments |
| `mpcommon.c` | 1012 | Fighter/item/weapon orchestration on top of `mpprocess` |

Total 8374 lines of C/headers.

### 3. Core headers and types (`mptypes.h`)
Data hierarchy, as stated at the top of `mptypes.h`: **Room = collection of groups, Group = collection of lines, Line = collection of vertices.**

- `MPGeometryData` — root of a stage's collision blob: `yakumono_count`, then pointers to `vertex_data`, `vertex_id`, `vertex_links`, `line_info`, plus `mapobj_count`/`mapobjs`. Under `PORT` every pointer is a `u32` token instead of a `void*`.
- `MPVertexData { Vec2h pos; u16 vertex_flags; }` — a map vertex; upper 8 bits of `vertex_flags` = surface flags (pass-through/cliff), lower 8 = material (`MAP_VERTEX_COLL_BITS` / `MAP_VERTEX_MAT_BITS` in `mpdef.h`).
- `MPVertexArray { u16 vertex_id[1]; }`, `MPVertexLinks { u16 vertex1, vertex2; }` — line `i` spans `vertex1 .. vertex1+vertex2-1` in the vertex-id array.
- `MPVertexInfo` — per-line scratch computed at load: `yakumono_id`, `line_type`, `coll_pos_next/prev` (min/max extent), `edge_next_line_id`, `edge_prev_line_id`.
- `MPLineInfo { u16 yakumono_id; MPLineData line_data[4]; }` and `MPLineData { u16 group_id, line_count; }` — one entry per moving part, one `MPLineData` per `MPLineType`.
- `MPMapObjData { u16 mapobj_kind; Vec2h pos; }` + `MPMapObjContainer` — spawn/marker points.
- `MPLineGroup { u16 line_count, *line_id; }` — per-type index list built at load.
- `MPCollData` (the per-object collision state, ~40 fields) — key members: `p_translate` (object position), `p_lr` (facing), `pos_prev`/`pos_diff`, `vel_speed`/`vel_push`, `map_coll` + `p_map_coll` (diamond `top/center/bottom/width`), `cliffcatch_coll`, `mask_prev/mask_curr/mask_unk/mask_stat`, `update_tic`, `is_coll_end`, `floor_line_id/floor_dist/floor_flags/floor_angle`, same for `ceil_`, `lwall_`, `rwall_`, `cliff_id`, `ignore_line_id`.
- `MPGroundData` — the stage record: `MPGroundDesc gr_desc[4]` (dobjdesc, anim joints, mobjsubs, matanim joints), `map_geometry`, `layer_mask`, `wallpaper`, fog colour, emblem colours, light angle, camera/map bounds (normal + "team" variant), `bgm_id`, `map_nodes`, `item_weights`, `alt_warning`, `zoom_start/zoom_end`.
- `MPBounds`/`MPAllBounds` — `start`, `stop`, `current`, `diff` bounds of the outermost vertices.
- `MPObjectColl` (diamond box), `MPItemWeights`, `MPYakumonoDObj`.

Globals (all `gMPCollision*`, declared in `map.h`, defined in `mpcollision.c`): `gMPCollisionGroundData`, `gMPCollisionGeometry`, `gMPCollisionVertexData/IDs/Links/Info`, `gMPCollisionLineGroups[nMPLineKindEnumCount]`, `gMPCollisionMapObjs`, `gMPCollisionYakumonoDObjs`, `gMPCollisionSpeeds`, `gMPCollisionBounds`, `gMPCollisionLinesNum`, `gMPCollisionYakumonosNum`, `gMPCollisionUpdateTic`, `gMPCollisionLightColor/AngleX/AngleY`, `gMPCollisionBGMCurrent/Default`. `dMPCollisionMaterialFrictions[]` (16 floats, indexed by `floor_flags & MAP_VERTEX_MAT_MASK`) is the friction table read by `ftphysics.c:179`, `ftmain.c:2104`, `ftkirbyspeciallw.c:243`, `grremixsurface.c:70`.

### 4. Control flow / entry points
Load chain (called from scenes, e.g. `scvsbattle.c:318/624`, `sc1pbonusstage.c:1362`, `mvopening*.c`):
`mpCollisionInitGroundData()` → locate the stage file via `dMPCollisionGroundFileInfos[gSCManagerBattleState->gkind]` → `mpCollisionAllocLinesGetCountTotal()` → `mpCollisionInitLineIDsAll()` → `mpCollisionAllocVertexInfo()` → `func_ovl2_800FB554()` (= `func_ovl2_800FB04C` extents + `mpCollisionInitLineTypesAll` + `func_ovl2_800FB31C` edge neighbour links) → `mpCollisionAllocYakumono()` → `mpCollisionFixGroundDataLayout()`.
Then `grcommonsetup.c` calls `mpCollisionClearYakumonoAll()` and `mpCollisionInitYakumonoAll()` (bounds). Per frame, `grdisplay.c:28` runs `mpCollisionPlayYakumonoAnim` and `grdisplay.c:236` runs `mpCollisionAdvanceUpdateTic` (which bumps `gMPCollisionUpdateTic`).

Per-object solver: `mpProcessUpdateMain()` (mpprocess.c:399) splits the frame's displacement into up to 10 sub-steps (250-unit threshold) and re-runs the caller's proc until `is_coll_end`. Two callbacks are passed in: `mpCommonRunFighterAllCollisions` (via `mpCommonCheckFighterOnFloor`), `mpCommonRunFighterSpecialCollisions` (via `mpCommonCheckFighterLanding`), `mpCommonProcFighterDamage` (via `mpCommonCheckFighterDamageCollision`). Items and weapons enter through `mpCommonRunItemCollisionDefault` / `mpCommonRunWeaponCollisionDefault` → `mpCommonRunDefaultCollision`.

How an object queries the map: `MPCollData.p_translate` is its position; `mpProcessCheckTest*Collision` scans lines of the relevant `MPLineGroup`, then `mpCollisionGetFCCommonFloor/Ceil` or `mpCollisionGetLRCommonLWall/RWall` compute distance/flags/angle; `mpProcessRun*Collision*` pushes the object out; `mpProcessSetLandingFloor` / `mpProcessSetCollideFloor` snap it onto the floor. Airborne projection uses `mpCollisionCheckProjectFloor/Ceil/RWall/LWall`.

### 5. How to extend it
- **New stage**: add a `GRFileInfo` row in `dMPCollisionGroundFileInfos` (`mpcollision.c:142`) with `llGR<Name>MapFileID` / `llGR<Name>MapMapHeader` from `include/reloc_data.h`, and a `nGRKind*` enum value in `gr/grdef.h` (row order = `gkind`). The actual geometry comes from the ROM asset (`yamls/us/reloc_stages.yml`), not source. For a port-only stage, also add a `MPCollisionPortVSMapObjContainer` table and a `case nGRKind*` in the VS override switch (`mpcollision.c` ~4173-4222).
- **New map object kind**: append to `MPMapObjKind` in `mpdef.h` (values are consumed by stage code via `mpCollisionGetMapObjCountKind` / `GetMapObjIDsKind` / `GetMapObjPositionID`).
- **New collision material**: append to `MPMaterial` and add the matching friction in `dMPCollisionMaterialFrictions`.
- **New per-object behaviour**: write a `sb32 proc(MPCollData*, GObj*, u32)` in `mpcommon.c` and call it through `mpProcessUpdateMain`; add a `MAP_PROC_TYPE_*` flag in `mpdef.h` if it needs a new mode.
- Naming: `mpCollision<Verb><Noun>` for map queries, `mpProcessCheckTest*` / `mpProcessRun*` for the test/apply pair, `mpCommon*Fighter*` for fighter glue; declare in the matching `.h` (`mpcollision.h`, `mpprocess.h`, `mpcommon.h`).

### 6. Port conditionals
- `mptypes.h`: pointer fields in `MPGeometryData`, `MPGroundDesc`, `MPGroundData` become `u32` tokens under `PORT` (resolved with `PORT_RESOLVE`/`PORT_REGISTER` from `sys/objtypes.h:450`).
- `mpcollision.c` (`#ifdef PORT`): `dMPCollisionLastVSMapObjs`, `dMPCollisionMetalVSMapObjs`, `dMPCollisionZakoVSMapObjs`, `dMPCollisionPortVSItemWeights` and the `dMPCollisionLastVSItemWeights` alias; `mpCollisionFixGroundDataLayout` (un-byteswaps u16/packed byte fields after the asset pipeline's word-wise BSWAP32); field-by-field `portFixupStructU16/U32` calls in `mpCollisionInitGroundData`; VS spawn overrides.
- `mpcollision.c` (`#ifdef REGION_REMIX`): stage file lookup through `grRemixIsCustomKind`/`grRemixGetGroundFileInfo`, `grRemixGetStageBGM`, `grRemixSpawnRespawnPointOverride`, and `gmRemixBgmSwapNoteStageSongPlayed` (inside `PORT && REGION_REMIX`).
- `mpcommon.c` (`REGION_REMIX`): `ftRemixLedgeTrumpSkipsHolder`, `ftRemixPeachLandingSetLedgeFlag`, ledge-grab stat counting, `ftRemixFootStoolPreservesJumps`.
- `mpprocess.c` has **no** port/region conditionals.

### 7. Gotchas
- **Endianness/word-swap is the big one.** u16 structs loaded from the asset are byte-swapped in u32 words; every field must be explicitly fixed up (`portFixupStructU16`) or it silently reads garbage. The `MPGroundData.emblem_colors` comment in `mpCollisionFixGroundDataLayout` documents a real bug (issue #6, CPU emblem icon turned cyan) caused by the `unused` field not being included in the fixup.
- **LP64**: pointers stored as `u32` tokens under `PORT`; `Vec2h`/`Vec3h` are `s16`-based. Non-`PORT` code assumes 32-bit pointers.
- Magic `-1`/`-2` line IDs: `-1` = no ground found, `-2` = "???", both trigger an infinite `syDebugPrintf` + `scManagerRunPrintGObjStatus` loop in getters such as `mpCollisionGetFCCommon` (mpcollision.c:302) and `mpCollisionGetVertexCountLineID` (3179). This is a debug trap, not error recovery.
- Many `unk_`/`???` fields: `MPCollData.mask_unk`, `p_map_coll`, `MPMaterial1..6`, `MPVertexInfo` comments. `nMPMaterial3` is guessed to be ice.
- `dMPCollisionUnusedFloats` (mpcollision.c:188) is 120 floats whose purpose the original author could not determine; do not assume it is dead.
- The `MPBounds` member names do not match their observed purpose (`mpCollisionInitYakumonoAll` carries an explicit warning comment).
- `mpCollisionCheckExistLineID` treats `-2` as "no collision" but `-1` as a fatal trap.
- `sMPProcessMultiWallCollideLineIDs[5]` caps simultaneous wall collisions at 5 (mpprocess.c:17).
- `mpCommon.c` has a stray line/format oddity in `mpCommonRunFighterSpecialCollisions` (the `is_collide =` assignment is split across many lines) and a `goto next_gobj` loop labelled "Bruh" — decompiler artefacts, not intentional style.
- `MPLineInfo.line_data` is assumed to contain exactly 4 entries (`nMPLineKindEnumCount`); loops use `ARRAY_COUNT` so the assumption is enforced by the array declaration.

## it

# `decomp/src/it/` — items and item managers

### 1. Purpose and responsibilities
Everything that is not a fighter or a fighter weapon: throwable items, containers, fighter-spawned items (Ness PK Fire, Link bomb), stage hazards and stage Pokémon, and Poké Ball summons. It owns spawning (`itManagerMakeItem`), per-frame physics/animation/collision driving (`itProcessProcItemMain`), hitbox↔hurtbox interaction with fighters, weapons and other items (`itprocess.c`), map collision and bouncing (`itmap.c`), rendering (`itdisplay.c`), holding/throwing/dropping from a fighter (`itMainSetFighter*`), and destruction/recycling (`itMainDestroyItem`).

### 2. File layout
| Path | Contents | ~size |
|---|---|---|
| `itdef.h` `ittypes.h` `itvars.h` `item.h` | core types, tunables, per-item state structs | 205 + 538 + 725 + 81 lines |
| `itmain.c/.h` | shared item logic, drop/throw/hold dispatch tables, container drop, Pokémon roll | 947 lines |
| `itmanager.c/.h` | allocation pool, item creation, global spawner, weighted tables | 889 lines |
| `itprocess.c/.h` | per-frame proc + hit/damage interaction | 1207 lines |
| `itdisplay.c/.h`, `itvisuals.c/.h` | DObj/ColAnim rendering, spin | 430 + 30 lines |
| `itmap.c/.h` | floor/wall/ceiling collision helpers | 479 lines |
| `itcommon/` | 20 items (containers + usable items) | ~9089 lines with headers |
| `itfighter/` | `itnesspkfire.c`, `itlinkbomb.c` | ~1065 lines |
| `itground/` | stage hazards/Pokémon (PowerBlock, Pakkun, Marumine, ...) | ~2564 lines |
| `itmonster/` | Poké Ball Pokémon (13 .c) | ~5245 lines |
| `itremix/` | 51 .c / 47 .h, Remix custom items + rules shims | ~16583 lines |

Each item is a pair `<name>.c` + `<name>.h`; headers only declare `extern` procs and `MakeItem`.

### 3. Core headers and types
- `ITStruct` (`ittypes.h`) — the per-item instance; allocated from a 16-slot pool (`ITEM_ALLOC_MAX`, `itdef.h:7`). Key fields: `item_gobj`, `owner_gobj`, `kind`, `type`, `team/player/handicap/player_num`, `physics.vel_air/vel_ground`, `coll_data` (`MPCollData`), `attack_coll` (`ITAttackColl` hitbox), `damage_coll` (`ITDamageColl` hurtbox), damage-bookkeeping fields (`hit_normal_damage`, `damage_queue`, `damage_lag`, `reflect_gobj`), `lifetime`, `vel_scale`, sfx ids, bitfields (`is_allow_pickup`, `is_hold`, `times_thrown`, `pickup_wait`, `is_thrown`, `is_static_damage`), `attr`, `colanim`, `multi`, `event_id:4`, `spin_step`, `arrow_gobj`, `item_vars` union, and the nine proc pointers `proc_update/map/hit/shield/hop/setoff/reflector/damage/dead`.
- `ITAttributes` (`ittypes.h`) — ROM item data (72 bytes, `_Static_assert` under `PORT`), accessed via `ip->attr`. Holds reloc tokens, display flags, hurtbox/hitbox geometry, damage/knockback/element bitfields, sfx.
- `ITDesc` / `ITStatusDesc` (`ittypes.h`) — descriptor and status row, both holding the eight procs (plus `kind`, `p_file`, `o_attributes`, `transform_types`, `attack_state` in `ITDesc`).
- `ITAttackEvent`, `ITMonsterEvent`, `ITAttackColl`, `ITAttackPos`, `ITDamageColl`, `ITRandomWeights`, `ITAppearActor`, `ITMonsterData`.
- Enums/ID spaces in `itdef.h`: `ITKind` (one flat id space with start/end markers: common → fighter → ground → Poké Ball), `ITType`, `ITWeight`, plus tunables. Per-item status enums are file-local (e.g. `enum itTaruStatus` in `itcommon/ittaru.c:138`).
- Globals (`item.h`): `gITManagerCommonData` (loaded common item file), `gITManagerMonsterData`, `gITManagerAppearActor` (spawn points + weights), `gITManagerStructsAllocFree` (pool head), `gITManagerRandomWeights` (container drops), `gITManagerDisplayMode`, `gITManagerParticleBankID`, `dITManagerForceMonsterKind`. Prefixes: `g` = global, `d` = initialized data, `s` = static file-scope, `l`/`ll` = linker symbols.

### 4. Control flow / entry points
- Setup: `itManagerInitItems()` (called from `grcommonsetup.c:37` path via `itManagerMakeAppearActor`; also many `mv*` files) allocates the pool, loads `llITCommonDataFileID`, builds container weights and monster vars.
- Spawn: `itManagerMakeItem(parent, ITDesc*, pos, vel, flags)` → allocates `ITStruct`, creates GObj, resolves `ITAttributes` from `p_file`/`o_attributes`, builds DObjs, adds three GObj procs, copies procs from `ITDesc`.
- Entry wrappers: `itManagerMakeItemSetupCommon` (contains Remix dispatch), `itManagerMakeItemKind`, and per-item `<Name>MakeItem`.
- Per-frame: `itProcessProcItemMain` (hitlag, `proc_update`, pickup timer/flash/despawn, velocity integration, map bounds, `proc_map`, attack position/record update, ColAnim), `itProcessProcSearchHitAll` (fighter/item/weapon hit search), `itProcessProcHitCollisions` (dispatches `proc_damage/hit/hop/shield/setoff/reflector`).
- Held/thrown: `itMainSetFighterHold`, `itMainSetFighterThrow`, `itMainSetFighterDrop` → `itMainSetFighterRelease`; dispatched through `dITMainProcHoldList`, `dITMainProcThrownList`, `dITMainProcDroppedList` (`itmain.c:42/74/106`).
- Monster spawn: `itMBall*` (`itcommon/itmball.c`) → `itMainMakeMonster` → `itManagerMakeItemKind`.
- Destroy: `itMainDestroyItem` returns `ITStruct` to the free list and ejects the GObj.

### 5. How to extend it
**New vanilla-style item** (the descriptor pattern):
1. Add an id inside the right range of `ITKind` in `itdef.h` (and keep the `*End` markers consistent).
2. Add tunables (`#define IT<NAME>_GRAVITY`, `_TVEL`, `_MAP_REBOUND_COMMON`) to `itvars.h` and, if it needs state, a `ITCommonItemVars<Name>` struct there plus a member in the `item_vars` union in `ittypes.h`.
3. Create `itcommon/it<name>.c` + `.h` with `ITDesc dIT<Name>ItemDesc` (kind, `&gITManagerCommonData`, `llITCommonData<Name>ItemAttributes` under PORT, transform types, attack state, procs), `ITStatusDesc dIT<Name>StatusDescs[]`, a file-local `enum it<Name>Status`, per-status procs, `*SetStatus` wrappers, and `GObj* it<Name>MakeItem(...)` calling `itManagerMakeItem`.
4. Register: add the MakeItem to `dITManagerProcMakeList` (`itmanager.c:57`), set-status entries to `dITMainProcDroppedList/ThrownList/HoldList` (`itmain.c`), include the header in `itfunctions.h` (vanilla) and, for Remix, in `itremix.h`'s include set. No CMake edit is needed: `CMakeLists.txt:551` globs `decomp/src/it/*.c/*.h` recursively.

**New Remix custom item** (`itremix/itremix.h:14`): kind ≥ `ITREMIX_KIND_START` (0x2D); the id is also the port `fkind`. Create `itremix/itremix<name>.c` exporting `const ITRemixItemDesc dITRemix<Name>ItemDesc` (`kind`, `proc_make`, `is_show_spawn_gfx`, `proc_hold`, `proc_consume`, `proc_dropped`, `proc_thrown`, `proc_touch`), port from the asm and name each routine's Remix label in its doc comment. Run `tools/gen_remix_items.py` to regenerate `itremixitems.c`. Toggles/weights for the 13 "standard" items live in `itremixspawn.c` (`ITREMIX_STANDARD_ITEMS_NUM`, `gITRemixExtendedToggles`).

Pure-logic helpers go into `*rules.c` files (ints only, testable headless), e.g. `itremixbasketballrules.c`.

### 6. Port conditionals
212 `#ifdef PORT`, 123 `REGION_REMIX`, 35 `REGION_US`, 9 `IS_BIG_ENDIAN` blocks.
- `PORT` (`itmain.c` most): relocation-token→pointer (`PORT_RESOLVE` in `itGetPData`/`itGetMonsterAnimNode`, `item.h`), `llITCommonData...` symbols without `&`, LE bitfield sign-extension (`BITFIELD_SEXT10/16/8` in `itmanager.c`), `portFixupStructU16(attr, 0x14, 8)`, `spawn_serial`, defensive logging in `itMainDestroyItem`, and `memcpy` for `GMStatFlags` in `itMainSetFighterRelease`.
- `REGION_REMIX`: hooks that replace vanilla tables with Remix's extended ones — custom item dispatch in `itManagerMakeItemSetupCommon`/`itManagerMakeItemKind`, item toggles/weights, `itRemixPickupSkipIsActive`, `dFTRemixYoungLinkBombchuStatusDescs` substitution in `itMainSetStatus`, basketball bounce and conveyor push in `itmap.c`/`itprocess.c`, Pokémon picker in place of `gITManagerMonsterData`.
- `REGION_US`: Japanese-vs-US differences such as `ITEM_REFLECT_MUL_DEFAULT` (1.8F vs 1.5F), `reflect_stat_flags/stat_count` fields, XObj id `0x52` vs `0x51`, per-item constants.

### 7. Gotchas
- LP64 pointer truncation: `item.h:8` documents `ifCommonItemArrowMakeInterface` returning a 64-bit GObj in a file where `-Wimplicit-function-declaration` is silenced; `itMainDestroyItem` (`itmain.c:314`) still carries a workaround that logs and leaks `arrow_gobj` when it looks truncated ("root cause still under investigation").
- Endianness/bitfields: `ITAttributes` and `ITAttackEvent`/`ITMonsterEvent` have hand-written LE mirrors; do **not** call `portFixupStructU16(&ev[i], 0x04, 1)` on `ITAttackEvent` (breaks `size`), while `ITMonsterEvent`'s `fgm_id` at 0x20 does need it.
- `itMainSearchRandomWeight` is recursive and originally relied on `$v0` for its return value; explicit `return`s were added under PORT.
- Size fields are radii stored doubled: hitbox `attr->size * 0.5F`, hurtbox `damage_coll_size * 0.5F`.
- Magic numbers everywhere in Remix files, usually annotated with the asm hex (e.g. `ITREMIX_BASKETBALL_MAX_SPEED 270.0F /* 0x43870000; the asm comment says 280 */`) and sometimes disagreeing with the asm comment.
- `unk_` fields: `unk_0x354` (x7), `unk_ithitpos_0x18/0x5C` (x3 each), `unk_atca_0x3C_b6/b7`, `unk_b6/unk_b7`. Only two TODOs exist: `itmonster/itstarmie.c:280` and `itmonster/itsawamura.c:231`, both `// TODO: regswap` (decomp matching notes).
- The item pool is a fixed 16 structs (`ITEM_ALLOC_MAX`); a container that spawns items while the pool is exhausted silently gets `NULL` from `itManagerMakeItem`.
- `itManagerMakeAppearActor` spins forever printing "Item positions are over %d!" if a stage has more than 30 item spawn points.

## wp

# `decomp/src/wp/` — Weapons / projectiles inventory

### 1. Purpose and responsibilities
Owns every projectile entity in the game: fighter special-move projectiles (Mario fireball, Fox blaster, Samus charge shot/bomb, Pikachu thunder jolt/thunder, Ness PK Fire/PK Thunder, Kirby cutter, Yoshi egg/star, Link boomerang/spin attack), item-launched weapons (Star Rod, Fire Flower, L-Gun, Pokémon monsters), and boss bullets. It provides the shared weapon GObj/managers, hitbox bookkeeping, hit resolution (hit/shield/hop/setoff/reflect/absorb), map collision, and debug display. Fighters, items and Remix fighters all spawn projectiles through `wpManagerMakeWeapon` (`decomp/src/wp/wpmanager.c`).

### 2. File layout (48 files, 7958 lines)
Top level (15 files, 2618 lines): `wpmanager.c` (380), `wpprocess.c` (617), `wpmain.c` (215), `wpmap.c` (250), `wpdisplay.c` (263) + the shared headers `weapon.h`, `wpdef.h`, `wptypes.h`, `wpvars.h`, `wpfunctions.h`, `wpmain.h`, `wpmanager.h`, `wpprocess.h`, `wpmap.h`, `wpdisplay.h`.
Per-owner subdirectories, one `wp<owner><weapon>.c/.h` per weapon:

| Dir | Files/lines | Contents |
|---|---|---|
| `wpfox/` | 4 / 212 | blaster, `wpfoxremixblaster.c` (Remix file override) |
| `wpmario/` | 5 / 581 | fireball, `wpmarioremixfireball.c`, `wpmarioremixfireballrules.c` (pure rules for unit tests) |
| `wpsamus/` | 4 / 612 | charge shot, bomb |
| `wppikachu/` | 4 / 1121 | thunder jolt, thunder head/trail |
| `wpness/` | 4 / 1001 | PK Fire, PK Thunder head/trail (+ reflected descs) |
| `wpkirby/` | 2 / 189 | cutter |
| `wpyoshi/` | 4 / 556 | egg throw, star |
| `wplink/` | 4 / 852 | boomerang, spin attack |
| `wpboss/` | 2 / 216 | `wpbossbullet.c` (Master Hand/Yubi bullets) |

`decomp/src/wp/` contains no items weapons (Star Rod etc. live in `decomp/src/it/`), no build list: `CMakeLists.txt:558` globs `decomp/src/wp/*.c/*.h`.

### 3. Core headers and types
- `weapon.h` — umbrella include of `wptypes.h` + `wpfunctions.h`; defines `wpGetStruct(weapon_gobj)` = `(WPStruct*)(weapon_gobj)->user_data.p`.
- `wpdef.h` — tuning macros and `WPKind` enum. `nWPKindFireball` (0x00) … `nWPKindStarRodStar` (0x16), then `nWPKindMonsterStart` = `nWPKindIwarkRock` (0x17) … `nWPKindMonsterEnd` = `nWPKindFushigibanaRazor` (0x1F). Remix extends past 0x1F (`wpmain.c`: `WP_REMIX_SONIC_SPRING_KIND 0x20`; see `ftremix/sonic/ftremixsonicusp.c`).
- `wptypes.h`:
  - `WPDesc` (the weapon "blueprint"): `flags` (u8: `WEAPON_FLAG_DOBJDESC` 0x1, `WEAPON_FLAG_DOBJLINKS` 0x2, `WEAPON_FLAG_COLLPROJECT` 1<<31), `kind`, `void **p_weapon` (character file pointer), `intptr_t o_attributes`, `DObjTransformTypes transform_types` (tk1/tk2/tk3, `sys/objtypes.h:390`), then 8 procs `proc_update, proc_map, proc_hit, proc_shield, proc_hop, proc_setoff, proc_reflector, proc_absorb`.
  - `WPAttributes` (per-weapon ROM data): `data` (DObjDesc* or display list), `p_mobjsubs`, `anim_joints`, `p_matanim_joints`, `attack_offsets[2]` (Vec3h), `map_coll_top/center/bottom/width`, `size` (hitbox diameter; halved at spawn), bitfield words for `angle`, `knockback_scale`, `damage`, `element`, `knockback_weight`, `shield_damage`, `attack_count`, `can_setoff`, `sfx`, `priority`, `can_rehit_item/fighter`, `can_hop/reflect/absorb/shield`, `knockback_base`.
  - `WPAttackPos` (per-hitbox): `pos_curr`, `pos_prev`, `unk_wphitpos_0x18`, `Mtx44f mtx`, `unk_wphitpos_0x5C`.
  - `WPAttackColl`: `attack_state` (`nGMAttackStateOff/New/Transfer/Interpolate`, `gm/gmdef.h:217`), `damage`, `stale`, `element`, `offsets[2]`, `size`, `angle`, knockback fields, `shield_damage`, `priority`, `interact_mask` (`GMHITCOLLISION_FLAG_FIGHTER/WEAPON/ITEM`), `fgm_id`, rehit/reflect/absorb bits, `motion_attack_id:6`, `motion_count`, `stat_flags/count`, `attack_count`, `attack_pos[2]` (`WEAPON_ATKCOLL_NUM_MAX`), `attack_records[4]` (`GMATTACKREC_NUM_MAX`).
  - `WPStruct` (per live weapon, `wp->`): free-list `next`, PORT `spawn_serial`, `weapon_gobj`, `owner_gobj`, `kind`, `team/player/handicap/player_num/lr`, `physics{vel_ground, Vec3f vel_air}`, `MPCollData coll_data`, `ga` (ground/air), `attack_coll`, hit damage accumulators (`hit_normal_damage`, `hit_refresh_damage`, `hit_attack_damage`, `hit_shield_damage`), `shield_collide_angle/dir`, `reflect_gobj`, (`REGION_US` `reflect_stat_flags/count`), `absorb_gobj`, hitlag bits, `group_id`, `lifetime`, `is_camera_follow`, `is_static_damage`, `p_sfx`, `sfx_id`, copies of all desc procs plus `proc_dead`, union `weapon_vars`, `display_mode`.
- `wpvars.h` — per-weapon constants (`WPBLASTER_*`, `WPPKTHUNDER_*`, `WPBOOMERANG_*`, …), enums (`wpPikachuThunderJoltStatus`, `wpNessPKThunderCollide`, `wpPikachuThunderCollide`) and the `weapon_vars` payload structs (`wpMarioFireballAttributes`, `wpNessWeaponVarsPKThunder`, `wpLinkWeaponVarsBoomerang`, …).
- Globals (`wpmanager.c`): `sWPManagerStructsAllocFree` (freelist head), `sWPManagerGroupID`, `sWPManagerDisplayMode`, `sWPManagerPad0x8018CFFC[52]`. Prefixes: `wp` functions, `dWP…` initialized descriptor/attribute tables, `sWP…` module statics, `nWP…` enum values, `ll…` reloc link offsets.

### 4. Control flow / entry points
- Init: `wpManagerAllocWeapons()` (from movie/scene code, e.g. `mv/mvopening/mvopeningyoshi.c:527`) carves `WEAPON_ALLOC_MAX` (32) `WPStruct`s from `syTaskmanMalloc` into a freelist and sets `sWPManagerDisplayMode = nDBDisplayModeMaster`.
- Spawn: `wpManagerMakeWeapon(parent_gobj, WPDesc*, Vec3f *spawn_pos, u32 flags)` (`wpmanager.c:98`) → `wpManagerGetNextStructAlloc()` → `gcMakeGObjSPAfter(nGCCommonKindWeapon, NULL, nGCCommonLinkIDWeapon, …)` → `lbRelocGetFileData(WPAttributes*, *wp_desc->p_weapon, wp_desc->o_attributes)` → copy owner fields per `flags & WEAPON_MASK_PARENT` (`WEAPON_FLAG_PARENT_FIGHTER/GROUND/WEAPON/ITEM`) → copy attribute hitbox values → set up DObj/MObj/anim/collision → register three GObj processes, then callers set `weapon_vars`, velocity, lifetime.
- Per frame, process priorities in `wpmanager.c:338-340`:
  1. `wpProcessProcHitCollisions` (0) → dispatches `proc_hit`, `proc_hop`/`proc_shield` (shield + `can_hop` + air + `shield_collide_angle < WEAPON_HOP_ANGLE_DEFAULT`), `proc_setoff`, `proc_reflector`, `proc_absorb`; applies reflect damage multiplier and resets hit accumulators.
  2. `wpProcessProcSearchHitWeapon` (1) → weapon-vs-weapon hitbox tests, links records through `group_id`.
  3. `wpProcessProcWeaponMain` (3) → `gcPlayAnimAll`, `proc_update` (TRUE ⇒ `wpMainDestroyWeapon`), integrate `vel_air`, map speed line, blast-zone check (`proc_dead`), `proc_map` (after resetting `mask_prev/curr`, `is_coll_end`), `wpProcessUpdateHitPositions`, `wpProcessUpdateAttackRecords`.
- Fighter-vs-weapon hit tests live outside the module (`ft/ftmain.c` `ftMainSearchHitWeapon`), as do item/1P-mode uses of `gGCCommonLinks[nGCCommonLinkIDWeapon]`.
- Destroy: `wpMainDestroyWeapon` → `wpMainStopFGM` → `wpManagerSetPrevStructAlloc` → `gcEjectGObj`.
- Map helpers `wpMapTest*` all wrap `mpProcessUpdateMain(&wp->coll_data, wpMapProc*, weapon_gobj, 0)` (`mp/mpprocess.c:399`).

### 5. How to extend it — adding a weapon
1. Add a kind to `WPKind` in `wpdef.h` (vanilla ids are a shared table; Remix ids go past `nWPKindMonsterEnd`).
2. Add a payload struct in `wpvars.h` and a member to `union wpStatusVars` in `wptypes.h` if it needs per-instance state.
3. Create `decomp/src/wp/wp<owner>/wp<owner><weapon>.c/.h` (header includes `<ssb_types.h>`, `<sys/objdef.h>`, `<wp/wpdef.h>`).
4. Define attribute data and a `WPDesc dWP<Owner><Weapon>WeaponDesc` with `kind`, `p_weapon` = `&gFTData<Owner><Main|Special1>`, `o_attributes` = `ll…WeaponAttributes`, transform types, and the 8 procs (reuse one proc for several slots as Mario does: `wpMarioFireballProcHit` for hit/shield/setoff/absorb).
5. Write `GObj* wp<Owner><Weapon>MakeWeapon(GObj *fighter_gobj, Vec3f *pos)`: call `wpManagerMakeWeapon(..., WEAPON_FLAG_COLLPROJECT | WEAPON_FLAG_PARENT_FIGHTER)`, then fill `wp->weapon_vars`, `wp->lifetime`, `wp->physics.vel_air`, optionally `wp->proc_dead` (it is always `NULL` after spawn, `wpmanager.c:350`).
6. Include the new header in `wpfunctions.h`; call the MakeWeapon from the fighter/item special.
7. Register ROM symbols: add the file entry to `yamls/us/reloc_fighters_main.yml` and the `ll…` symbol to `tools/reloc_data_symbols.us.txt` (and `.jp.txt`); `decomp/include/reloc_data.h` is generated by `tools/generate_reloc_stubs.py`. No CMake edit is needed (glob).
Naming: `dWP<Owner><Weapon>WeaponDesc`, `dWP<Owner><Weapon>WeaponAttributes[]`, `wp<Owner><Weapon>Proc<Event>`, `wp<Owner><Weapon>MakeWeapon`, `wp<Owner>WeaponVars<Name>`.

### 6. Port conditionals
- `wptypes.h` (`WPAttributes`): under `PORT` the four pointer fields become `u32` relocation tokens (`PORT_RESOLVE()` at use), `angle` becomes raw `u16 _angle_raw`, LE bitfield orders are hand-reversed under `IS_BIG_ENDIAN`, and `_Static_assert(sizeof(WPAttributes) == 0x34)` guards ROM layout. Comments document the IDO BE packing evidence.
- `wpmanager.c`: `portFixupStructU16(attr, 0x10, 6)` byte-swaps `Vec3h[2]+s16[4]+u16+pad`; angle read as `((s16)attr->_angle_raw) >> 6`; `BITFIELD_SEXT8(attr->shield_damage)`; `wp->spawn_serial = syNetSyncNextSpawnSerial()` for state-trace identity (`gobj->id` is only the kind).
- Descriptor `o_attributes`: everywhere `#ifdef PORT llX #else &llX` because the port's reloc stubs expand to `((intptr_t)value)`.
- `REGION_US`: reflect multiplier `1.8F` vs `1.5F` (`wpdef.h`), Pikachu jolt lifetime/terminal velocity, Luigi fireball lifetime, `reflect_stat_flags/count` fields.
- `REGION_REMIX`: display overrides in `wpdisplay.c` (`ftRemixHitboxDisplay*`), reflect hooks in `wpprocess.c` (`ftRemixReflectWeapon`, `ftRemixPerfectShieldWeapon`, `ftRemixVariantTuneRulesReflectSpeedMul`, `ftRemixJapanFixReflectMul`), boomerang double-destroy fix (`wplinkboomerang.c:333`), Mario fireball clone table (`wpmariofireball.c:64-101`), J Kirby checks, Sonic spring facing rule (`wpmain.c:108`).

### 7. Gotchas
- IDO bitfield packing: never read `WPAttributes` fields naively on LE; `angle` occupies bits 15-6 of the u16 at 0x26 (`docs/debug_ido_bitfield_layout.md`).
- `o_attributes` is `intptr_t`; on PORT it already holds an absolute offset, so `&ll…` would be wrong.
- `wpManagerGetGroupID()` is deliberately declared `()` not `(void)`; PK Thunder passes unused args (`wpnesspkthunder.c:484`).
- Pool is fixed (`WEAPON_ALLOC_MAX 32`); exhaustion returns `NULL` from `wpManagerMakeWeapon`.
- `proc_dead` is not part of `WPDesc`; set it on the instance after spawn (boomerang, spin attack, thunder, charge shot, egg throw, PK Thunder).
- Some weapons spawn with `attack_state = nGMAttackStateOff` and enable the hitbox later (`wpyoshieggthrow.c`, `wppikachuthunder.c:195`, `wpsamuschargeshot.c:319`) — hit tests skip them until then.
- `wp->attack_coll.size = attr->size * 0.5F`: attribute size is a diameter.
- `attack_records[i].victim_flags.group_id = 7` is a "no group" sentinel; `group_id == 0` means ungrouped.
- `lr` is documented as -1/0/+1 plus 2/3 for wall contact (Thunder Jolt only).
- `unk_wphitpos_0x18`, `unk_wphitpos_0x5C`, `wpIwarkWeaponVarsRock unk_0x0/0x8/0xC`, `wpKamexWeaponVarsHydro unk_0x0/0x4` are set but unread; `weapon.h` has no TODO/FIXME markers (grep found none).
- Magic numbers: `14` in `gcAddGObjDisplay` (display kind/priority), `0x12` parent-walk depth limit in `func_ovl3_8016830C` (`wpmain.c:168`), `±20000.0F` Z blast bounds in `wpprocess.c`, `0.999F` stale bonus in `wpMainGetStaledDamage`.
- Open bug handoffs: `docs/mario_fireball_passthrough_2026-04-19.md` and `docs/bugs/samus_charge_shot_hit_detection_2026-04-13.md` both point at `wpProcessUpdateHitPositions` / `pos_prev` initialization.

## gr

# `decomp/src/gr/` — Stage / ground system inventory

### 1. Purpose and responsibilities
Builds and drives every stage's *ground*: geometry layers, stage-specific hazards (Whispy's wind, Arwing, acid, twister, barrel cannons, gates, POW block, clouds, bumper), wallpaper/background, and (in Remix) the hazard setups of ~175 stages. It owns the per-stage state union `gGRCommonStruct` and the stage-kind enum `GRKind`. It does **not** own collision math (that is `decomp/src/mp/`) or the ground-hit damage resolution (`decomp/src/ft/ftmain.c`).

### 2. File layout (161 files, ~15.7k lines)
| Location | Contents | Size |
|---|---|---|
| `decomp/src/gr/*.c/h` | Setup + display + wallpaper: `grcommonsetup`, `grmainsetup`, `grmodelsetup`, `grdisplay`, `grwallpaper` | 5 `.c`, 10 `.h`, ~1414 lines |
| `decomp/src/gr/grcommon/` | Vanilla stage implementations, one file per stage (`grcastle 86`, `grjungle 321`, `gryoster 333`, `grzebes 339`, `gryamabuki 343`, `grhyrule 487`, `grinishie 673`, `grpupupu 835`, `grsector 1228`) | 9 `.c`, 9 `.h`, ~4898 lines |
| `decomp/src/gr/grbonus/` | `grbonus3.c/h` (Race to the Finish: bumpers, TaruBomb, finish line) | 1 `.c`, 1 `.h`, 158 lines |
| `decomp/src/gr/grremix/` | Remix port layer: stage tables, hazard setups, per-stage hazard code, pure "rules" modules | 73 `.c`, 53 `.h`, ~9200 lines |
| `decomp/src/relocData/` (not in gr, but owned by it) | Per-stage asset data units `NNN_GR<Stage>Map.c/.reloc` (32 files: `GRPupupuMap`, `GRSectorMap`, `GRZebesMap`, `GRInishieMap`, …) | — |

`grremix/` header groups: `grremixids.h` (generated stage-id enum), `grremixstage.h` (table readers + dispatch), `grremixhazards.h` + 17 `grremixhazards_<group>.c` dispatchers, ~30 `grremix<stage>.c` per-stage hazard files, and 9 `*rules.h` modules (`grremixstagerules`, `grremixplatformrules`, `grremixsurfacerules`, `grremixwallpaperrules`, `grremixhazardtimerrules`, `grremixbarrelrules`, `grremixbonusrules`, `grremixcrashbonusrules`, `grremixsaffronrules`).

### 3. Core headers and types
- `grdef.h` — `GRKind` enum (stage ids, aliased ranges: `nGRKindCommonStart`…`nGRKindCommonEnd`, `nGRKindBonusStageStart`/`End`), plus forward typedefs `GRDisplayDesc`, `GRAttackColl`, `GRObstacle`, `GRHazard`, `GRFileInfo`, `GRStruct`.
- `grtypes.h`:
  - `GRDisplayDesc { void *pri_proc_display; void *sec_proc_display; u8 dl_link; void *proc_update; }` — one per render layer.
  - `GRAttackColl { kind, damage, angle, knockback_scale, knockback_weight, knockback_base, element }` — the knockback struct a hazard hands the fighter system (mirrors `ftmain.c`'s `dFTMainGroundHitCollisionAttributes`).
  - `GRObstacle { GObj *gobj; sb32 (*proc_update)(GObj*, GObj*, s32*); }` and `GRHazard { GObj *gobj; sb32 (*proc_update)(GObj*, GObj*, GRAttackColl**, s32*); }` — registered from stages into `sFTMainGroundObstacles[]` / `sFTMainGroundHazards[]` in `ftmain.c`.
  - `GRFileInfo { intptr_t file_id, offset; }` — stage file location.
  - `union GRStruct` = one member per stage var blob (`pupupu`, `sector`, `zebes`, `yoster`, `inishie`, `jungle`, `hyrule`, `yamabuki`, `castle`, `bonus1/2/3`).
- `grvars.h` (285 lines) — every per-stage struct (`GRCommonGroundVarsPupupu`, `…Sector`, `…Zebes`, `…Yoster`, `…Inishie`, `…Jungle`, `…Hyrule`, `…Yamabuki`, `…Castle`, `GRBonusGroundVarsBonus1/2/3`) plus tuning constants (`GRPUPUPU_WHISPY_*`, `GRYAMABUKI_MONSTER_WEAPON_*`).
- `ground.h` — just `extern GRStruct gGRCommonStruct;` + includes (83 files include it).
- `grfunctions.h` — umbrella that includes the setup headers and every stage header.
- Globals: `gGRCommonStruct` (defined in `grcommonsetup.c`), `gGRCommonLayerGObjs[4]` (one GObj per geometry layer), `sGRWallpaperGObj` / `sGRWallpaperIsPausePerspUpdate` (in `grwallpaper.c`). `gMPCollisionGroundData` (`mp/mptypes.h`) is the external stage descriptor the module reads everywhere.

### 4. Control flow / entry points
Main chain (VS battle path, `sc/sc/sccommon/scvsbattle.c`):
1. Scene setup calls `mpCollisionInitGroundData()` (`mp/mpcollision.c`), which loads the stage file from `dMPCollisionGroundFileInfos[gkind]` (or `grRemixGetGroundFileInfo` on Remix) into `gMPCollisionGroundData`.
2. `grWallpaperMakeDecideKind()` (`grwallpaper.c`) picks wallpaper by kind (`grWallpaperMakeCommon/Static/Sector/Bonus3`, Remix: `grRemixWallpaperMake`).
3. `grCommonSetupInitAll()` (`grcommonsetup.c`): `grDisplayMakeGeometryLayer()` ×4 (layers 0–3 from `gMPCollisionGroundData->gr_desc[i]`), `mpCollisionClearYakumonoAll()`, `grMainSetupMakeGround()`, `mpCollisionInitYakumonoAll()`, `itManagerMakeAppearActor()`, `efGroundMakeAppearActor()`.
4. `grMainSetupMakeGround()` (`grmainsetup.c`) dispatches on `gSCManagerBattleState->gkind` through `dGRMainSetupProcMakeList[]` (index 0..8 → `grCastleMakeGround` … `grInishieMakeGround`), else `grBonus3MakeGround`, else bonus1/bonus2 scene inits.
5. Each stage `gr<X>MakeGround()` (e.g. `grPupupuMakeGround`) creates a ground GObj, adds a per-frame proc (`grPupupuProcUpdate`, `grZebesProcUpdate`, `grSectorProcUpdate`, …) and calls `gr<X>InitAll()`, which fills `gGRCommonStruct.<stage>` and spawns hazard GObjs.
6. Hazard GObjs register with `ftMainCheckAddGroundObstacle` / `ftMainCheckAddGroundHazard` (e.g. `grjungle.c:152`, `grhyrule.c:179`, `grinishie.c:577`, `grzebes.c:308`); `ftMainSearchHitHazard` in `ftmain.c` polls them per fighter.

The union is zeroed once per scene transition (`sc/scmanager.c:1295`), so all cached GObj slots start NULL.

### 5. How to extend it
**New vanilla-style stage:** add a `grXxxMakeGround()` in `grcommon/grxxx.c` + declaration in `grxxx.h`, include the header from `grfunctions.h`, add the id to `GRKind` in `grdef.h`, add a struct to `grvars.h` and a member to `union GRStruct` in `grtypes.h`, append the maker to `dGRMainSetupProcMakeList[]` in `grmainsetup.c` (order must match the enum), add wallpaper cases in `grWallpaperMakeDecideKind`, and provide `relocData/NNN_GRXxxMap.c` data + `dMPCollisionGroundFileInfos` entry in `mp`. Naming: `gr<Stage><Subsystem><Verb>` (e.g. `grYosterUpdateCloudSolid`, `grZebesAcidSetLevelStep`); enums `nGR<Stage><Thing>Status`.
**New Remix stage hazard:** add the stage id to the generated `grremixids.h` (via `tools/gen_remix_stage_ids.py` from `Stages.asm scope id`); write `grremix/grremix<stage>.c`; write `grremix/grremixhazards_<group>.c` with `sb32 grRemixHazard<Group>(s32 gkind, u32 function)` that compares `function != REMIX_SYM_Hazards__<label>` (from `port/remix/remix_symbols.h`, generated by `tools/gen_remix_actions.py`) and returns TRUE; declare it in `grremixhazards.h` and add it to the `||` chain in `grRemixHazardsMakeGround()` (`grremixhazards.c`). Sources are picked up by `file(GLOB_RECURSE …)` in `CMakeLists.txt`, so no explicit registration is needed. If the logic is pure, split it into a `*rules.c` and add both the test and the `.c` to `tests/remix/CMakeLists.txt` (see `test_stage_class_rules.c` + `grremixstagerules.c`).

### 6. Port conditionals
- `PORT` (163 sites in gr, 98 files) — mostly pointer/token splits: `#ifdef PORT` uses bare `llGR…` symbols (macro-expanded int offsets) and `PORT_RESOLVE(...)` on relocation tokens; `#else` uses `&llGR…` addresses. Example `grpupupu.c:783-791`, `grcastle.c:39-55`, `grmodelsetup.c`. Other uses: `grsector.c:168` (`REGION_US` laser data), extern FGM helper `func_800269C0_275C0` (`gryoster.c:7-9`, `grpupupu.c:19`), particle bank loading (`grpupupu.c:819`).
- `REGION_REMIX` (90 sites, 52 files) — selects Remix tables/dispatch and gates vanilla hazards: `grmainsetup.c:39-49` (`grRemixMakeGround`, `ifRemixAnnouncerSetup`), `grdisplay.c` platform-movement gate, `grhyrule.c:367`, `gryoster.c:240/300`, `grpupupu.c:770`, `grinishie.c:112/434`. `GRREMIX_MK_OFFSET` (`grremixhardcoding.h`) picks a Remix file offset on MK Remix only.
- `REGION_US` (`grvars.h:18`, `grsector.c:168`) — US/JP tuning differences; Remix is US-region.

### 7. Gotchas
- **Token vs pointer**: on LP64 structs that mirror ROM data keep `u32` tokens instead of pointers (`MPGroundDesc` in `mp/mptypes.h:178`, `GRSectorDesc` in `grvars.h:65-85`) so field offsets match the file; always `PORT_RESOLVE()` before dereferencing. Mixing `&llGR…` addresses into arithmetic breaks the port.
- **`map_head` idiom**: `map_head = PORT_RESOLVE(gMPCollisionGroundData->map_nodes) - llGR…MapMapHead` turns an absolute pointer into a file-relative base; all `llGR…` offsets are then added to it.
- **`gGRCommonStruct` is a union**: all stage structs overlap, so a stale field from another stage can be read as the current stage's data. It is only memset at scene transition (`scmanager.c:1295`).
- **`unk_` fields**: `unk_sectordesc_0x20/0x28`, `unk_sector_0x4C/4D/4E/52`, `unk_bonus1_0x0/0x8`, `unk_bonus2_0x0/0x8` (`grvars.h`) — purpose unclear.
- **Magic numbers everywhere**: file offsets (`0x158`, `0x830`, `0x968`, `0x628`), stage-hazard offsets (`0xE0`, `0x7E8` in `grRemixHazardsItemFileTop`), hardcoded maker addresses (`GRREMIX_FUNC_*` in `grremixstage.c`).
- **`gkind` is a `u8`** (`sc/sctypes.h`), so Remix ids up to 0xD7 fit but `nGRRemixStage_RANDOM = 0xDE` must never be used as a table index.
- **Unported hazards are silent at runtime**: `grremixstage.c:277` logs `[remix-stage] gkind=… is not ported` and does nothing.
- Remix table reads go through `remix_ram_image_resolve()` (`port/remix/remix_ram_image.cpp:108`), which returns NULL for addresses outside the image; `grRemixReadWord` then yields 0, so a missing image silently gives zeroed stage data rather than a crash.

## ef

# Survey: `decomp/src/ef/` (effects / particles)

### 1. Purpose and responsibilities
Owns every visual effect in the game: damage/impact sparks, dust, flames, shields, character-specific effects (Kirby cutter/star, Ness PK, Yoshi egg, Falcon kick…), stock/HUD particles, screen quake, plus the stage "ground actor" that spawns ambient stage sprites (Lakitu, clouds…). It allocates and recycles `EFStruct` records, wraps libultraship particles (`LBParticle`, `LBGenerator`, `LBTransform`), creates effect GObjs/DObjs and registers display callbacks. No gameplay logic; fighters/weapons/stages call *MakeEffect functions.

### 2. File layout (flat, 21 files, ~10,430 lines)
| File | Lines | Role |
|---|---|---|
| `efmanager.c` | 6666 | All effect descriptors (`EFDesc`) + every `efManager*MakeEffect`, allocator, quake, dead explode |
| `efground.c` | 1850 | Stage ground-effect tables (`EFGroundDesc/Param/Data`) and the ambient actor |
| `efremixgroundrules.c` | 496 | Pure data: Remix stage bg-sprite tables (27 stages) |
| `efmanager.h` | 190 | Public API of efmanager |
| `efvars.h` | 271 | Per-effect variable structs + tuning macros |
| `efremixground.c/.h`, `efremixgroundrules.h`, `efremixpuffsing.c/.h`, `efremixscreenshake.c`, `efremixblastzone.c` | 37–898 | Remix-only additions (all guarded) |
| `efparticle.c/.h` | 135/19 | Particle bank allocation & skip flags |
| `efdisplay.c/.h` | 122/22 | Display-list setup callbacks for CLD/XLU layers |
| `efdef.h`, `eftypes.h`, `effect.h`, `effunctions.h`, `efground.h` | headers | Flags, `efKind` enum, `EFStruct`/`EFDesc`/ground types |

### 3. Core headers and types
- **`EFDesc`** (`eftypes.h`): `flags`, `dl_link`, `file_head` (pointer to a `void*` holding the asset base), `transform_types1/2` (`DObjTransformTypes`), `proc_update`, `proc_display`, `o_dobjsetup`, `o_mobjsub`, `o_anim_joint`, `o_matanim_joint` (all `intptr_t` offsets relative to the file base).
- **`EFStruct`** (`eftypes.h`): per-effect record. `next` (free list), `fighter_gobj`, `bank_id`, `xf` (`LBTransform*`), `is_pause_effect:1`, `proc_update`, and `union efEffectVars effect_vars` (23 variants: `common`, `dust_light`, `impact_wave`, `quake`, `pkthunder`, `ground_effect` …). Accessed via `efGetStruct(gobj)` macro in `effect.h` (reads `gobj->user_data.p`).
- **Ground types** (`eftypes.h`): `EFGroundParam {effect_id, make_queue, lr, effect_weight}`; `EFGroundDesc {alt_high, alt_low, pos_z, scale, effect_status, proc_groundeffect, effect_desc}`; `EFGroundData {params_num, effect_params, o_data, effect_descs}`; `EFGroundActor {make_wait, effect_id, make_queue, effect_count, effect_ids, lr, file_head, effect_data}`.
- **`efKind`** enum (`efdef.h`): effect *ids* used by fighters/items/stages in motion scripts (`nEFKindDamageNormal`, `nEFKindQuakeMag0..2`, …). Not consumed inside `src/ef/`; used by `ft/ftparam.h`, `ft/ftremix/ftremixeffects.h`, `gr/grvars.h`, `it/itvars.h` and `relocData/*Motion.c`.
- **Flags** (`efdef.h`): `EFFECT_FLAG_USERDATA 0x2` (has `EFStruct` + update proc), `EFFECT_FLAG_SPECIALLINK 0x8` (link id 8 instead of 6); bit `0x1` = "set up DObj tree via flags path", bit `0x4` = "tree DObjs"; `EFFECT_ALLOC_NUM 38`, `EFFECT_ALLOC_ALIGN 0x8`.
- **Globals:** `gEFManagerFiles[3]` (the 3 effect asset files, `effect.h`), `gEFManagerParticleBankID`, `sEFManagerStructsAllocFree`/`sEFManagerStructsFreeNum` (`efmanager.c`), `sEFGroundActor` and `sEFGroundPad0x80131AD0[40]` (`efground.c:1354-1360`), `gEFParticleStructsGObj`/`gEFParticleGeneratorsGObj`/`sEFParticleScriptBanks[7]` (`efparticle.c`). Prefix meanings: `d` = data, `s` = static, `g` = global, `l` = linker-symbol bank bound, `ll` = reloc file offset.

### 4. Control flow / entry points
- **Scene setup:** scenes call `efParticleInitAll()` then `efManagerInitEffects()` (e.g. `sc/sccommon/scvsbattle.c:316`, `mn/mnplayers/mnplayersvs.c:7992`). `efManagerInitEffects` builds the `EFStruct` free list, `efDisplayMakeCLD/XLU`, loads the 3 files, `efDisplayInitAll()` (registers display GObjs and loads the particle bank).
- **Particles:** `efParticleInitAll` → `lbParticleAllocStructs(112)`, `lbParticleAllocGenerators(24)`, `lbParticleAllocTransforms(80)`. Bank loading via `efParticleGetLoadBankID`.
- **Making an effect:** caller → `efManagerXxxMakeEffect()` → `efManagerMakeEffect(&dEFManagerXxxEffectDesc, is_force)` → `efManagerGetNextStructAlloc` (refuses when <5 free unless forced) → `gcMakeGObjSPAfter(nGCCommonKindEffect, efManagerFuncRun, …)` → DObj/MObj/anim setup from the descriptor → `efManagerFuncRun` installs `ep->proc_update` as a per-frame process. Effects die by `gcEjectGObj` + `efManagerSetPrevStructAlloc` (returning the `EFStruct` to the pool), usually in their own proc or via `xf->proc_dead`.
- **Ground actor:** `gr/grcommonsetup.c:38` calls `efGroundMakeAppearActor()`, which creates a GObj with `EFGroundActorProcUpdate`; it counts down `make_wait`, picks a param by weighted random (`efGroundSetupRandomWeights`), and calls `efGroundMakeEffectID` → `efGroundMakeEffect` → `efGroundUpdatePhysics`.
- **Quake:** `efManagerQuakeMakeEffect(magnitude)` → `efManagerQuakeFuncRun` with priority `3 - magnitude`; `efManagerQuakeProcUpdate` calls `gmCameraSetVelAt`.

### 5. How to extend it
**A new effect (EFDesc pattern):**
1. Add a variant struct to `efvars.h` if the effect needs state, and add it to the `efEffectVars` union in `eftypes.h`.
2. Declare `EFDesc dEFManagerMyEffectDesc` near its siblings in `efmanager.c` (initialized-data section, grouped by asset file `gEFManagerFiles[0..2]`).
3. Fill it: `flags` (`0x4 | EFFECT_FLAG_USERDATA [| 0x1]`), `dl_link`, `&gEFManagerFiles[n]`, transform types (`nGCMatrixKindTraRotRpyRSca` etc.), `proc_update` (often `efManagerHaveStructProcUpdate` or a custom `…ProcUpdate`), `proc_display` (`gcDrawDObjTreeForGObj`, `gcDrawDObjTreeDLLinksForGObj`, …), and the four reloc offsets (`ll…DObjDesc/MObjSub/AnimJoint/MatAnimJoint`).
4. Write `efManagerMyEffectMakeEffect(Vec3f *pos, …)` following `efManagerDamageNormalLightMakeEffect` (`efmanager.c:2251`): get `EFStruct`, make GObj, optionally make `LBParticle`, add transform, set `xf->effect_gobj`, `xf->proc_dead`, init vars, fill DObj fields.
5. Declare it in `efmanager.h` and call it from the owner (fighter/weapon/item/stage). Naming: `efManager<Name>MakeEffect`, procs `…ProcUpdate/ProcDisplay/ProcDead`, descriptors `dEFManager<Name>EffectDesc`.

**A new stage ground effect:** append `EFGroundDesc` rows to the stage's `dEFGround…EffectDescs[]`, `EFGroundParam` rows to `dEFGround…Params[]`, and wire them in `dEFGroundDatas[]` (`efground.c:1169`) indexed by `gkind`. For a Remix stage, add a `{ gkind, o_data, params, sprites }` row to `dEFRemixGroundStages[]` in `efremixgroundrules.c` (no other registration; `efRemixGroundGetData` looks it up). Tests live in `tests/remix/test_ground_bganim_rules.c`.

### 6. Port conditionals
- `#ifdef PORT` dominates `efground.c` (42 blocks): pointer tokens in descriptors are `PORT_RESOLVE(dobjdesc->dl)` instead of raw pointers (`efGroundSetupEffectDObjs`), and `ll…MapDataStart` symbols are used directly rather than their address.
- `efmanager.c` PORT blocks: defensive `*file_head == NULL` bail + one-shot log in `efManagerMakeEffect`; stale/garbage `xf` pointer validation in `efManagerDefaultProcUpdate`; HUD widescreen undo for score particles; per-player table clamp in `efManagerDamageNormalLightMakeEffect`; and u32-token reads instead of `void**` for M-Ball / Kirby-star reloc slots (`efManagerMBallThrownMakeEffect`, `efManagerCaptureKirbyStarMakeEffect`, `efManagerLoseKirbyStarMakeEffect`) because the PORT reloc writes 4-byte tokens.
- `efparticle.c`: PORT branch skips `syDmaReadRom` and loads banks through `portParticleLoadBank`.
- `REGION_REMIX` (55 uses in `efmanager.c`): descriptor procs swapped for Remix-size variants (`ftRemixSizeGroundGfxProcUpdate`, `ftRemixSizeFalconKickProcUpdate`, `efRemixPurinSingProcUpdate`…), quake routed through `efRemixQuakeSeverity`, blast-zone scaling, plus an extra impact-wave color index (`LBREMIXGFX_GROUND_EFFECT_INDEX`).
- Whole Remix files (`efremixground.c`, `efremixgroundrules.c` via callers, `efremixpuffsing.c`, `efremixscreenshake.c`, `efremixblastzone.c`) are `#if defined(PORT) && defined(REGION_REMIX)`.
- `DAIRANTOU_OPT0` (`efmanager.c:2940`): drops redundant random/cos/sin calls and uses constant env colors.

### 7. Gotchas
- **LP64/tokens:** `EFDesc` offsets are `intptr_t`; on PORT some reloc slots hold 4-byte tokens, not 8-byte pointers (see the `p_file`/`p_addr` u32 pattern above) — reading them as `void**` produces garbage pointers. `PORT_RESOLVE` is defined in `sys/objtypes.h`.
- **Union aliasing:** `effect_vars` overlaps variants; reading `common.xf` when the union holds `damage_normal_heavy.size` gives an invalid pointer (the PORT guard in `efManagerDefaultProcUpdate` exists for this).
- **Magic numbers:** flags `0x1/0x4/0x2/0x8` are partly named; matrix kinds (`0x2A`, `0x2E`, `0x46`, `0x48`), DL links and many constants in descriptors are raw hex. `effect_status` is `-1` in every ground desc.
- **`unk_` / `???` fields:** `EFGroundData.o_data`, `transform_types*.tk3`, `EFGroundParam.lr` ("0 = random, -3 or 3 = ???", meaning only `±1` is kept in `efGroundMakeEffectID`), `EFCommonEffectVarsContainer.unk_ef_0x1C`, `EFCommonEffectVarsUnknown1.efvars_unk1_0x0`, `EFGroundEffectVarsCommon` (`pos`, `scale_step` are the only ones documented).
- `sEFGroundPad0x80131AD0[40]` (`efground.c:1354`) is a named padding array, not real data.
- `dEFGroundDatas[]` is indexed by stage id; the PORT adds a 9th entry (Mushroom Kingdom) because the trailing bytes of the N64 array looked like a valid `effect_params` pointer (`efground.c:1265-1280`).
- On Remix stages the asm `lr` 0xF is deliberately kept as vanilla -1/-3 (comment in `efremixgroundrules.c:4-6`, `docs/remix/deviations.md`).
- Effects run with only 38 `EFStruct` slots; `efManagerGetNextStructAlloc` returns NULL below 5 free unless forced, so new effects silently fail to spawn when many are alive.
- `func_ovl2_800FD5D0` and `func_ovl2_800FDBFC` are empty stubs; several `func_ovl2_…` names are still undiscovered.
- No TODO/FIXME markers in the directory; open questions are inline `???` comments.

## lb

# Survey: `decomp/src/lb/` (library utilities)

### 1. Purpose and responsibilities

`lb/` is the shared "library" layer used by every overlay: math/trig helpers, DObj-tree and sprite/matrix helpers, the particle system, screen fade/transition actors, the relocatable-file manager, and SRAM save data. 19 files, 9,349 lines total. It owns no game mode and is driven by scenes (`sc/`, `mn/`, `mv/`, `ef/`, `ft/`, `gr/`).

### 2. File layout (flat, no subdirectories)

| File | Lines | Contents |
|---|---|---|
| `lbcommon.c/.h` | 3362 / 153 | 77 functions: sin table lookup, 2D/3D vector math, fixed-point matrix builders, DObj tree setup/anim, sprite (SObj) decode + draw, camera init |
| `lbparticle.c/.h` | 3132 / 91 | particle/generator/transform pools, bytecode interpreter, texture drawing |
| `lbreloc.c/.h` | 455 / 82 | relocatable ROM file manager (`#ifndef PORT` only) |
| `lbtransition.c/.h` | 420 / 22 | scene-transition actors + descriptor table |
| `lbremixgfx.c/.h` | 394 / 43 | Remix-only extension of the common particle bank |
| `lbtypes.h` | 317 | all struct/enum definitions |
| `lbbackup.c/.h` | 293 / 24 | SRAM save read/write/clear |
| `lbdef.h` | 227 | particle flags/opcodes, backup masks, enums |
| `lbparticle_script.h` | 205 | macros for hand-writing particle bytecode |
| `lbfade.c/.h` | 90 / 12 | full-screen fade actor |
| `library.h` | 16 | umbrella header + `lbRelocGetFileData` macro |
| `lbfunctions.h` | 11 | includes the public headers |

### 3. Core headers and types

- `lbtypes.h` is the single source of struct definitions; `lbdef.h` holds constants/enums; `library.h` is the include entry point.

**Reloc manager** (`lbtypes.h`):
- `LBTableEntry` — ROM file table row: `is_compressed:1`, `data_offset:31`, `reloc_intern_offset`, `compressed_size`, `reloc_extern_offset`, `decompressed_size` (all word units).
- `LBRelocDesc` (`union`) — a relocation slot: `info.reloc` (next slot index, `0xFFFF` = end) and `info.words_num`; the union also exposes it as `void *p`.
- `LBRelocSetup` — caller-provided config: `table_addr` (ROM address of the table), `table_files_num`, `file_heap`/`file_heap_size`, `status_buffer`/`force_status_buffer` + sizes.
- `LBInternBuffer` — runtime state: ROM table bounds, heap cursor, and the two "status buffers" (id → RAM address registries).
- `LBFileNode` = `{ u32 id; void *addr; }` (a status-buffer entry).

**Particle**:
- `LBScript` (`lbtypes.h:85`) — a particle template: `kind`, `texture_id`, `generator_lifetime`, `particle_lifetime`, `flags`, `gravity`, `friction`, `vel`, `update_rate`, `size`, then `u8 bytecode[1]`. Two `unk_` fields: `unk_script_0x20`, `unk_script_0x24`.
- `LBTexture` — `count`, `fmt`, `siz`, `width`, `height`, `flags` (bit 0 = one shared palette), `data[1]` (image entries then palette entries).
- `LBGenerator` — per-spawn state machine: linked-list `next`, `generator_id`, `flags`, `kind`, `bank_id`, `bytecode`, `pos`/`vel`, `gravity`, `friction`, `size`, `update_rate`, `frame`, `dobj`, `xf`, `generator_vars` (union of `rotate`, `move`, `vortex`), plus `unk_gn_0x38`/`unk_gn_0x3C`.
- `LBParticle` — one live particle: pool `next`, `generator_id`, `flags`, `bank_id`, `loop_count`, `texture_id`, `frame_id`, `bytecode_timer`, `bytecode_csr`/`return_ptr`/`loop_ptr`, LERP lengths, `lifetime` (ends at 1), `pos`/`vel`, colour targets, pointers to its `LBGenerator` and `LBTransform`.
- `LBTransform` — shared transform: `translate`/`rotate`/`scale`, `users_num`, `affine`/`projection`, `proc_dead`, `effect_gobj`.

**Save data** (`lbtypes.h:224-317`):
- `LBBackupVSRecord` — per fighter: `ko_count[GMCOMMON_FIGHTERS_SAVE_NUM]`, `time_used`, `damage_given`, `damage_taken`, `unk`, `selfdestructs`, `games_played`, `player_count_tally`, `player_count_tallies[]`, `played_against[]`.
- `LBBackup1PRecord` — per fighter: 1P score/continues/bonuses/difficulty, `bonus1_*` (Break the Targets), `bonus2_*` (Board the Platforms), `is_spgame_complete`; under `PORT && REGION_REMIX` also `hrc_distance`, `multiman_kos`, `cruel_kos`, `bonus3_time`, `bonus3_remix_time`, `remix_1p` and `allstar` (both `LBBackup1PScore`).
- `LBBackupData` (the whole save) field order: `vs_records[GMCOMMON_FIGHTERS_SAVE_NUM]`, `is_allow_screenflash`, `sound_mono_or_stereo`, `screen_adjust_h`/`_v`, `characters_fkind`, `unlock_mask`, `fighter_mask`, `spgame_difficulty`, `spgame_stock_count`, `spgame_records[...]`, `remix_bonus[33][fighter][2]` (Remix only), `ground_mask`, `vs_itemswitch_battles`, `vs_total_battles`, `error_flags`, `boot`, `signature`, `checksum`.
- Two instances, both in `decomp/src/sc/scmanager.c`: `gSCManagerBackupData` (line 58) and `dSCManagerDefaultBackupData` (line 166), declared in `sc/scmanager.h:23`.

**Enums / id spaces** (`lbdef.h`): `LBBackupUnlock` (Luigi, Ness, Captain, Purin, Inishie, SoundTest, ItemSwitch), `LBBackupErrors`, `LBFileLocation` (Extern, Default, Force), `LBParticleKind`. Plus flag/opcode constants `LBPARTICLE_FLAG_*` / `LBPARTICLE_OPCODE_*`, and masks `LBBACKUP_MASK_FIGHTER/STAGE`, `LBBACKUP_UNLOCK_MASK_*`, `LBBACKUP_CHARACTER_MASK_*`, `LBBACKUP_GROUND_MASK_ALL`.

**Globals and prefixes**: `g` = game global (`gLBParticleStructsUsedNum`, `gLBCommonScale`, `gSCManagerBackupData`), `d` = initialized data/table (`dLBCommonFuncMatrixList`, `dLBTransitionDescs`, `dSCManagerDefaultBackupData`, `dLBParticleColorDitherMode`), `s` = static (`sLBParticleScriptBanks`, `sLBRelocInternBuffer`, `sLBFadeAlphaMax`), `l` = linker symbol (`lLBRelocTableAddr`, `llLBTransition*` file ids/offsets).

### 4. Control flow / entry points

- **Boot**: `sc/scmanager.c:918` calls `lbBackupIsSramValid()` → `lbBackupApplyOptions()` (reads SRAM into `gSCManagerBackupData`, validates, applies audio/video options). `port/gameloop.cpp:707` calls `lbBackupApplyCheats()`.
- **Saving**: `lbBackupWrite()` is called from menus/results (`mn/mnoption/mnoption.c`, `mn/mncommon/mntitle.c:1606`, `mn/mnvsmode/mnvsresults.c:338`, `sc/sc1pmode/sc1pmanager.c:316`, …). `lbBackupCorrectErrors()` runs from `mn/mnoption/mnbackupclear.c:558`.
- **Reloc**: scenes fill `LBRelocSetup` with `&lLBRelocTableAddr` (e.g. `mv/mvending/mvending.c:574`) and call `lbRelocInitSetup()`; then `lbRelocLoadFilesExtern/Intern` or the `lbRelocLoadFilesListed` macro load assets. `lbParticleSetupBankID` uses `lbRelocGetFileData` to turn file-relative offsets into pointers.
- **Particles** (`ef/efparticle.c:36`): `lbParticleAllocStructs(112)` creates the pools and GObj; `efmanager.c` calls `lbParticleMakeScriptID`/`lbParticleMakeCommon` to spawn. Per-frame: `lbParticleGeneratorFuncRun` (spawns from generators) → `lbParticleStructFuncRun` → `lbParticleUpdateStruct` (bytecode interpreter) and `lbParticleDrawTextures`.
- **Fade**: `lbFadeMakeActor()` (called from `mn/mncommon/mnstartup.c:142`, `sc/sccommon/scvsbattle.c:407`, …) adds a GObj with `lbFadeProcUpdate` (per-frame) and `lbFadeProcDisplay`.
- **Transition**: `lbTransitionSetupTransition()` (from `mn/mnvsmode/mnvsresults.c:3948`) allocates heaps; `lbTransitionMakeCamera()` (line 3949) and `lbTransitionMakeTransition()` (line 3950, random descriptor) build the actors that play `lbTransitionProcUpdate`/`lbTransitionProcDisplay`.
- `lbCommonFuncUpdate()` is just `gcRunAll()` (no caller found in the tree → unclear who uses it).

### 5. How to extend it

**Adding a save field** (recipe from `docs/bugs/remix_save_signature_reset_2026-11-13.md`):
1. Add the member to the right record struct in `lbtypes.h` (`LBBackupData`, `LBBackup1PRecord`, `LBBackupVSRecord`, …), preferably before `signature`/`checksum`, and wrap it in the same `#if defined(PORT) && defined(REGION_REMIX)` style guard if it is platform-specific.
2. Add the matching positional initializer in `dSCManagerDefaultBackupData` (`sc/scmanager.c:166`) **in the same position** — a missing entry silently shifts every later field into the wrong member and leaves `signature` 0, so every boot rejects the save.
3. If the field has a "clear" action, reset it in the matching `lbBackupClear*` in `lbbackup.c` (`ClearNewcomers`, `Clear1PHighScore`, `ClearVSRecord`, `ClearBonusStageTime`, `ClearPrize`, `ClearAllData`).
4. Read/write it through `gSCManagerBackupData`; the checksum (`lbBackupCreateChecksum`) covers everything before `checksum`, so no extra step is needed.
5. Anything that reads it must tolerate a rejected/old save (`lbBackupIsSramValid` falls back to defaults and rewrites).

**Adding a particle script / effect**: append the script and texture data to the bank file, then index it by id; for Remix's common bank, add an entry to `sLBRemixGfxBaseIDs` in `lbremixgfx.c` (index = id − `0x5C`) and the corresponding script in the Remix image map. Naming: `lbParticle*`, `LBGenerator`, `LBParticle`; opcodes `LBPARTICLE_OPCODE_*`.

**Adding a transition**: append an `LBTransitionDesc` (`file_id`, `o_dobjdesc`, `o_anim_joint`, `unk`) to `dLBTransitionDescs` in `lbtransition.c` and bump `LB_TRANSITION_DESC_COUNT` (`lbtransition.h`).

### 6. Port conditionals

- `lbreloc.c`: the whole file is `#ifndef PORT`; on PC `port/bridge/lbreloc_bridge.cpp` replaces it, backed by the LUS ResourceManager and the token table (`PORT_REGISTER`/`PORT_RESOLVE`, defined in `sys/objtypes.h:450-464`).
- `lbtypes.h`: `LBScriptDesc.scripts[]`, `LBTextureDesc.textures[]` and `LBTexture.data[]` become `u32` token arrays under `PORT` (raw pointers on N64), with `_Static_assert`s on struct sizes.
- `lbparticle.c`: bank arrays are `u32*` under `PORT` (vs `LBScript**`/`LBTexture**`); every lookup is wrapped in `PORT_RESOLVE`; `lbParticleSetupBankID` pointerizes script/texture offsets through `PORT_REGISTER`.
- `lbcommon.c`: the sound-pan balance formula differs (`balance = 64 ± balance`), and `lbCommonMakePositionFGM` writes the pan through the `siz34` layout explicitly because `alSoundEffect.balance` at offset 0x3F overlaps `siz34`'s `unk_0x28` pointer high byte on LP64.
- `lbtransition.c`: descriptor entries are `&ll…` on N64 but plain `ll…` values under `PORT` (linker-symbol addresses become values); `lbTransitionSetupTransition` replaces the framebuffer photocopy with `port_capture_register_fb_for_subrect` (issue #81) because the framebuffer never reaches RDRAM.
- `lbbackup.c`: `lbBackupFighterIsLocked` replaces the `1 << fkind` shift (undefined for synthetic fighters ≥ 32) under `PORT`.
- `REGION_REMIX` splits: extended `LBBackupData` fields, `remix_bonus`, the 4 extra transitions, Remix stage sound-pan override, Remix charge-smash shuffle offsets, `lbRemixGfx*`.

### 7. Gotchas

- **LP64**: `LBBackupData` offsets matter (`signature` at 0x1CB50, second SRAM copy at +0x1CB60 in a 117,592-byte layout); pointer widening in `siz34`/`alSoundEffect` broke the pan write; token arrays keep descriptor structs at N64 size via `_Static_assert`.
- **Endianness**: particle bytecode is big-endian; `lbParticleReadFloatBigEnd`/`lbParticleReadUShort` decode it (and `lbParticleReadUShort` returns value+1 — `lbparticle_script.h` documents that the `LBP_USHORT_*` macros compensate). `lbRemixGfxCopyBytes` re-swaps Remix image words back to big-endian.
- **Fixed-point magic numbers**: `651.8986206F` (radians → 4096-step sin index) and `0x400` quadrant offsets in `lbCommonMatrixRotSca`; the sin table `gSYSinTable` has 0x800 entries and sign is applied from bit 0x800.
- **`unk_` fields**: `LBScript.unk_script_0x20/0x24`, `LBGenerator.unk_gn_0x38/0x3C`, `LBTransitionDesc.unk_lbtransition_0xC`, `LBBackupVSRecord.unk`.
- **Never actually written**: `LBBackupData.signature` is documented as "expected to be 0x29A, never actually written", yet `lbBackupIsChecksumValid` requires `signature == 666` (`:otstare:` comment) — the default initializer supplies it.
- **`is_allow_screenflash`** is "always toggled ON, even after clearing save data" and likely tied to an unused option.
- **`LBParticle.lifetime` ends at 1, not 0**.
- **`LBPARTICLE_FLAG_VORTEX`** comment says the description may be wrong (Hyrule tornado particles).
- **NONMATCHING (behaviorally equivalent)**: `func_ovl0_800CA194` (`lbcommon.c:2957`), `lbParticleUpdateStruct` (`lbparticle.c:787`), `lbParticleDrawTextures` (1530), `lbParticleGeneratorFuncRun` (2396).
- `lbBackupClearBonusStageTime` only resets `bonus1/2` records; the Remix `remix_bonus` table is `memset` to 0, while `dSCManagerDefaultBackupData` leaves it zero-initialized.
- `func_ovl0_800D4C90` (`lbbackup.c:257`) is an unused no-op stub.

## mn

# `decomp/src/mn/` — Menus and UI screens

### 1. Purpose and responsibilities
Every non-battle menu screen of SSB64 and Smash Remix: title, mode select, 1P, VS, option, data, stage select, character select (CSS), results/records, sound test, congratulations and messages. Each screen is a *scene* (`nSCKind*` in `decomp/src/sc/scdef.h:137-210`) that loads its overlay, sets up video/task manager, builds GObj/SObj trees and polls the controller until it sets the next scene. Under Remix it also carries most of the Remix UI (about 2/3 of the files are Remix-only), so it is both a vanilla decomp module and the largest Remix feature area.

### 2. File layout
`decomp/src/mn/` total: 110 `.c`, 109 `.h`, 1 `.inc`, ≈62.6 k lines of `.c` (69.4 k files incl. headers). No `decomp/include/mn/`: headers live next to sources and are included as `<mn/...>` because `decomp/src` is an include root (`CMakeLists.txt:919`).

| Dir | Files | Lines | Contents |
|---|---|---|---|
| root | 4 | 594 | `menu.h` (umbrella), `mnfunctions.h` (includes every screen header), `mntypes.h` (shared structs), `mndef.h` (enums, input macros) |
| `mn1pmode/` | 6 | 2,830 | 1P menu, 1P continue, Remix 1P pages |
| `mncommon/` | 30 | 6,273 | title, mode select, message, congra, startup, no-controller, gallery, splash, timeouts, title version |
| `mndata/` | 15 | 9,256 | data menu, characters, VS record, sound test, Remix gallery/sound-test data |
| `mnmaps/` | 27 | 5,395 | stage select + Remix stage grid, pager, panel, variants, roulette, tournament |
| `mnoption/` | 6 | 2,699 | options, screen adjust, backup clear |
| `mnplayers/` | 97 | 30,572 | VS/1P/training/bonus CSS (8,150 lines in `mnplayersvs.c` alone) and all Remix CSS subsystems |
| `mnvsmode/` | 35 | 11,937 | VS mode, VS options, item switch, results, stats, stamina, records |

### 3. Core headers and types
Prefixes follow `docs/c_conventions.md:24-30`: `mn` functions, `MN` types, `nMN` enums, `g/s/d` globals/statics/data.

- **`mntypes.h`** (owns all shared menu structs): `MNPlayersSlot1PGame`, `MNPlayersSlotTraining`, `MNPlayersSlotVS`, `MNPlayersSlotBonus` — per-port CSS slot state (`cursor`, `puck`, `player`, `panel`, `figatree_heap`, `fkind`, `costume`, `shade`, `cursor_status`, `is_selected`, recall fields `recall_start_x`…`recall_tics`, `holder_player`/`held_player`, `pkind`, `is_fighter_selected`, `is_status_selected`); `MNCharactersMotion`/`MNCharactersSpecialMotion` (status id, anim length, flags); `MNVSResultsScore`; `MNTitleSpriteDesc` (`pos`, relocation `offset`); `MNCongraPicture`. Macro `IS_BETWEEN`.
- **`mndef.h`**: option enums per screen (`MNModeSelectOptions`, `MN1PModeOptions`, `MNOptionOptions`, `MNDataOptions`, `MNVSModeOptions`, `MNVSOptionsOptions`, `MNVSRecordKind`, `MNVSResultsKind`, `MNPlayersSelectButton`, `nMNPlayersCursorStatus`, `MNOptionTabStatus`, `MNCharactersMotionKind`, `MNTitleLayout`/`MNTitleSpriteKind`); input-hold macros `mnCommonCheckGetOptionButtonInput`, `mnCommonCheckGetOptionStickInputUD/LR`, `mnCommonSetOptionChangeWaitP/N` (all built on a `wait` counter).
- **`menu.h`** only includes `mntypes.h` + `mnfunctions.h`; `mnfunctions.h` includes each screen header (the module's registry of public headers).
- Remix-local types: `MNRemixPanelMenuState`/`MNRemixPanelMenuPanel` (`mnremixcsspanelmenustate.h`), `MNRemixPanelMenuPanelInfo`, `MNRemix1PModeRow` (`mnremix1pmode.h`), `MNRemixCharactersEmblem` (`mnremixcharacters.h`).

### 4. Control flow / entry points
- **Dispatch:** `scManagerFuncLoadScene` in `decomp/src/sc/scmanager.c` matches `gSCManagerSceneData.scene_curr` (e.g. `:1346` `nSCKindModeSelect`), calls `syDmaLoadOverlay(&dSCManagerOverlays[N])` for the overlay plus shared ones, then `mn*StartScene()`.
- **Scene creation pattern** (every screen): `mnXxxStartScene()` fills `dMNXxxVideoSetup.zbuffer = SYVIDEO_ZBUFFER_START(320, 240, 0, 10, u16)`, calls `syVideoInit`, computes `dMNXxxTaskmanSetup.scene_setup.arena_size = (size_t)((uintptr_t)&ovl1_VRAM - (uintptr_t)&ovlN_BSS_END)`, then `syTaskmanStartTask(&dMNXxxTaskmanSetup)` (or `scManagerFuncUpdate`, e.g. `mnmaps.c:3411`, `mnplayersvs.c:8149`). The `SYTaskmanSetup` points at `mnXxxFuncStart` (task start), `mnXxxFuncLights` (pre-render), `gcRunAll`/`gcDrawAll`.
- **Run loop:** `mnXxxFuncStart` sets up reloc (`LBRelocSetup`, `lbRelocInitSetup`, `lbRelocLoadFilesListed(dMNXxxFileIDs, sMNXxxFiles)`), creates `gcMakeGObjSPAfter(0, mnXxxFuncRun, 0, GOBJ_PRIORITY_DEFAULT)`, a camera, builds sprites, then `mnXxxFuncRun(GObj*)` runs per frame: increments `sMNXxxTotalTimeTics`, handles idle return (`I_MIN_TO_TICS(5)`), reads the controller, changes `sMNXxxOption`, ejects/rebuilds option GObjs, and on confirm writes `gSCManagerSceneData.scene_prev/scene_curr` + `syTaskmanSetLoadScene()`.
- Non-selectable screens are just GObj trees (`mnnocontroller.c:124` `mnNoControllerFuncStart`), no state machine.

### 5. How to extend it
**Add a Remix CSS item to the panel menu** (`mnremixcsspanelmenu*`): 1) add an enum value to `MNRemixPanelMenuItem` in `mnremixcsspanelmenurules.h` *and* to `RemixPanelOption` in `port/remix/remix_player_panel.h` (both are ordered as the asm `add_menu_item`, see the header comment); 2) give it min/max/default in `mnRemixPanelMenuRulesItemMin/Max/Default` (`mnremixcsspanelmenurules.c`); 3) list it in `mnRemixPanelMenuRulesListItems` for the right `MNRemixPanelMenuMode` (VS/1P/Training/Bonus/All-Star); 4) text in `mnremixcsspanelmenutext.c` (`mnRemixPanelMenuGetValueText`), input in `mnremixcsspanelmenuinput.c`; 5) update `tests/remix/test_css_panel_menu_rules.c`.
**Add a CSS menu mode**: extend `MNRemixPanelMenuMode`, then call `mnRemixPanelMenuStart(mode, images_file, arrows_file)` from the screen's `FuncStart` (e.g. `mnplayersvs.c:8043`, `mnplayers1ptraining.c:3858`, `mnplayers1pbonus.c:3510`, `mnplayers1pgame.c:4134`), `mnRemixPanelMenuSetPanel(index, &info)` every frame (`mnplayersvs.c:7319`), and route A presses through `mnRemixPanelMenuPress(...)` (`:5568`).
**Add a 1P menu button**: add a `MNRemix1PModeRow` to `dMNRemix1PModePage1/2` in `mnremix1pmode.c` (scene, mode, box/text coords, text offset), keep `MNREMIX_1PMODE_PAGE_*_LAST` in sync, handle it in `mnRemix1PModeSelect`.
**Vanilla path**: add an enum in `mndef.h`, a `nMNOptionTabStatus` state, a `mnXxxMakeYyy`/`mnXxxEjectOptions` pair, and a `case` in the run function's confirm switch; declare the header in `mnfunctions.h` and the scene in `scdef.h` + `scmanager.c`.
Build registration is automatic: `CMakeLists.txt:553` globs `decomp/src/mn/*.c`, and non-Remix builds filter out `[a-z]*remix*.c` (`CMakeLists.txt:693-696`).

### 6. Port conditionals
736 conditional blocks total; 583 mention `REGION_REMIX`, 407 `PORT`. Common shapes:
- `#if defined(PORT) && defined(REGION_REMIX)` guards whole Remix files (162 Remix-named files, e.g. `mnremixcss.c`, panel menu, stage grid).
- `#ifdef PORT` around `lbRelocGetFileData(Sprite*, f, &llX)` → `... , llX)`: the reloc symbols become values instead of addresses (434 `&ll` uses remain, mostly in the `#else` halves, e.g. `mnmodeselect.c:177`).
- `#ifdef PORT` around `(u32)&llRelocFileCount` → `(u32)llRelocFileCount` and `{ &llMNCommonFileID, ... }` → `{ llMNCommonFileID, ... }` (`mnmodeselect.c:50,978-980`).
- File-ID arrays extended under `#ifdef PORT` / `#ifdef REGION_REMIX` (`mnplayersvs.c:95-118`, adds `[7]` difficulty, `[8]` Remix portraits, `[9]` results, `[10]` digits, `[11]` CSS images).
- `mndef.h` `MNVSModeRule` adds Stamina/Stamina Team under `PORT && REGION_REMIX` with `nMNVSModeRuleLast` macros; `REGION_US` switches `MNTitleSpriteKind` values.
- `mnremixtimeouts.c`: under `REGION_REMIX` the idle-return branch is `return FALSE` (Remix `timeouts.asm` replaced the branch with `b`, so the 5-minute title return never fires).
- `CMakeLists.txt:829` defines `REGION_US` for Remix ("Remix is a US-region game"), so `#if REGION_US` branches stay active under `REGION_REMIX`.

### 7. Gotchas
- **Relocation tokens:** sprite/file ids are `intptr_t` tokens in the decomp; on the port they are pointers/ints depending on build. Always fetch with `lbRelocGetFileData(..., <id>)` and resolve sprite fields with `PORT_RESOLVE` (`decomp/src/sys/objtypes.h`, `include/PR/sp.h:46,86,104` comment "Relocation token"). Casting a token to `u32` or indexing an array with a raw file id is the classic bug.
- **LP64:** `libultraship` structures share 32-bit fields; `include/PR/gbi.h` `Mtx_t` was fixed to `int[4][4]` under `PORT && !_MSC_VER` (`docs/build_and_tooling.md:46-62`). Menu structs use `GObj*`/`intptr_t` fields so they are safe, but arrays of reloc ids (`u32 dMNXxxFileIDs[]`) hold `&llX` on N64 and `llX` on port.
- **`unk_` fields:** `mntypes.h` has 7 (`unk_0x44`, `unk_0xAE`, `unk_0xB4`, `unk_0x80` per slot struct) with no documented meaning; `mnremixcsspanelmenu*` also has opaque layout constants (`MNREMIX_PANELMENU_GOBJ_LINK 22`, `DL_LINK 28`, `CONTROLLER_LINK 32`, sprite offsets `0x1208`, `0x1828`) keyed to GObj link order — drawing/hiding depends on the controller process running *after* the CSS processes.
- **Magic numbers from the asm:** asm line numbers, ROM offsets and float constants are copied verbatim in comments (e.g. `mnremix1pmode.c` text offsets `0x00002A28`, `mnremixcssrules.h` `MNREMIX_CSS_BOOKEND_X 24`); `mnremixstagerandomtable.inc` is generated by `tools/gen_remix_actions.py` ("do not edit").
- **Region/version splits:** `mncongra.c` and `mnstartup.c` are excluded from the JP build (`CMakeLists.txt:702-704`); JP-only branches appear inline (`mnmodeselect.c:188`, `#if defined(REGION_JP)`).
- **No TODOs** left in the module (`grep TODO|FIXME|HACK` = 0); deferred work lives in `docs/remix/patch_audit.md` instead.
- Everything Remix is read at runtime from the RAM image (`remix_ram_image.h`, `remix_symbols.h`, used in 14 menu files) or from `port/remix/*` data tables, so a table change in `port/remix` can silently change menu behaviour without touching `decomp/src/mn/`.

## if

### `decomp/src/if/` - HUD / interface system

### 1. Purpose
Owns the in-battle heads-up display and the screens layered over it: per-player damage %, stock icons (multi/single/steal), off-screen player arrows, item arrows, player tags, the countdown stoplight, the timer, GO/TIME UP/SUDDEN DEATH/GAME SET/WIN banners, the pause menu screen (player zoom, decals, player-number blocks), and the end-of-match/bonus interface state machine. It also owns the Remix HUD layer written on top of it (combo meter, Dragon King HUD, Input Display, text layers, sprites, rectangles, announcer, stamina, countdown sounds).

### 2. File layout
Flat directory, no subdirectories: 25 `.c` + 26 `.h` = 51 files, ~8,960 lines.
- `ifcommon.c` (4,091 lines) + `ifcommon.h` (139): the whole vanilla HUD and pause interface.
- `iftypes.h` (86), `ifdef.h` (38), `interface.h`, `iffunctions.h` (7): the owned headers (`interface.h` includes `iftypes.h` + `iffunctions.h`; `iffunctions.h` only re-includes `ifcommon.h` and `ifscreenflash.h`).
- `ifscreenflash.c` (81): full-screen colour flash, shared.
- 22 Remix files `ifremix*.c/.h`, 1,700-odd lines total, largest `ifremixcombometer.c` (479), `ifremixannouncer.c` (381), `ifremixannouncertables.c` (369), `ifremixpauselegend.c` (303), `ifremixinputdisplay.c` (282), `ifremixtextlayer.c` (220).
- Six `*rules.c/.h` pairs hold pure logic split out for the headless tests in `tests/remix`: `ifremixcountdownrules`, `ifremixinputdisplayrules`, `ifremixspriterules`, `ifremixdragonkinghudrules`, `ifremixannouncerrules` (+ `ifremixannouncertables.c`).

### 3. Core headers and types
`iftypes.h` (structs), `ifdef.h` (enums, typedefs, macros):
- `IFPlayerCommon` — global HUD layout: `player_pos_x` (`s32*` per port), `player_pos_y` (`u16`, subtracted from centre Y), magnify fields, `arrows_flags`/`arrows_left_status`/`arrows_right_status`.
- `IFPlayerDamage` — one per port: `damage`, `pos_adjust_wait`, `flash_reset_wait`, `scale`, `chars[4]` (`IFDCharacter`), `interface_gobj`, `color_id` (== `GMCOMMON_PLAYERS_MAX` means the white "primitive colour" path), `is_update_anim`, `char_display_count`, `break_anim_frame`, `dead_stopupdate_wait`, `is_show_interface`.
- `IFDCharacter` (damage digit): `pos`, `vel` (`Vec2f`), `image_id` (`0xA` = `%`), `is_lock_movement`.
- `IFACharacter` (announcer text glyph): `pos` (`Vec2h`), `offset` (`intptr_t`).
- `IFPlayerSteal` (stock steal anim targets), `IFPlayerMagnify` (`Vp viewport`, `color_id`), `IFTraffic` (countdown lamp colour only), `IFPauseDecal` (`intptr_t offset`, `pos`, `SYColorRGBPair colors`).
- Enums: `IFPauseKind` (`nIFPauseKindPlayerNA/Default/Bonus`), `IFPlayerTagKind` (`1P..4P`, `CP`, `Heart`).
- Macros: `IFCOMMON_PLAYERARROWS_MASK_LEFT/RIGHT` (`1<<0`, `1<<1`).
- `interface.h` accessors over `GObj::user_data`: `ifGetPlayer/ifSetPlayer` (`.s`), `ifGetSObj/ifSetSObj`, `ifGetProc/ifSetProc` (`.p`); global `gIFCommonPlayerInterface`.
- Naming prefixes follow `docs/c_conventions.md`: `g` global instance, `s` file-scope state (`sIFCommonBattlePlace`, `sIFCommonTimerStamp`), `d` data tables (`dIFCommonPlayerDamageDigitWidths`, `dIFCommonTrafficSpriteData`), `ll` linker labels (`llIFCommonPlayerDamageDigit0Sprite`), `ifCommon*` / `ifRemix*` functions.
- Remix-side types of note: `IFRemixComboMeter` (`ifremixcombometer.h`, includes `highest_combo_vs[GMCOMMON_PLAYERS_MAX]`), `IFRemixAnnouncement` and `IFRemixAnnouncerCall` (`ifremixannouncerrules.h`), `IFRemixSpriteId` (`ifremixspriterules.h`), `IFRemixCountdownStep/Sounds`, `IFRemixInputDisplayScreen/Mode/Layout`.

### 4. Control flow / entry points
External drivers:
- Per frame: `ifCommonBattleUpdateInterfaceAll()` (ifcommon.c:3860), called from `src/sc/sccommon/scvsbattle.c:132`, `src/sc/sc1pmode/sc1pgame.c:940`, `src/sc/sc1pmode/sc1pbonusstage.c:387`. It dispatches on `gSCManagerBattleState->game_status`: `Wait`→`gcRunAll()`; `Go`→`ifCommonBattleGoUpdateInterface()`; `Pause`→`ifCommonBattlePauseUpdateInterface()`; `Unpause`→`ifCommonBattlePauseRestoreInterfaceAll()`; `End`→`ifCommonBattleEndUpdateInterface()` then fallthrough to `ifCommonBattleBossDefeatUpdateInterface()`; `BossDefeat`; `Set`→`ifCommonBattleSetUpdateInterface()`; finally `ifCommonSetMaxNumGObj()`.
- Start-up, from the scenes (`scvsbattle.c`, `scautodemo.c`, `scexplain.c`, `sc1ptrainingmode.c`, `sc1pgame.c`, `sc1pbonusstage.c`): `ifCommonPlayerDamageInitInterface()`, `ifCommonPlayerStockInitInterface()`, `ifCommonPlayerArrowsInitInterface()`, `ifCommonBattleInitPlacement()`, timer/announce/banner makers (`ifCommonTimerMakeInterface`, `ifCommonAnnounceGoMakeInterface`, `ifCommonAnnounceGameSetMakeInterface`, ...).
- Pause: `ifCommonBattleGoUpdateInterface()` polls START per port, chooses `sIFCommonBattlePauseKindInterface`, zooms the camera and calls `ifCommonBattlePauseInitInterface(player)` → `ifCommonBattlePauseMakeInterface(player)`. `ifCommonBattleSetInterface(proc_update, proc_set, sfx_id, restore_wait)` (ifcommon.c:3990) swaps the two function pointers `sIFCommonBattleInterfaceProcUpdate/Set`.

Per-frame interface task pattern (the one to copy):
1. `interface_gobj = gcMakeGObjSPAfter(nGCCommonKindInterface, NULL, nGCCommonLinkIDInterface, GOBJ_PRIORITY_DEFAULT)` (`src/sys/objdef.h`: kind interface, link 11 = "HUD elements object").
2. Attach SObjs with `lbCommonMakeSObjForGObj(interface_gobj, sprite)` or `gcAddSObjForGObj`.
3. Draw: `gcAddGObjDisplay(interface_gobj, proc_display, 23, GOBJ_PRIORITY_DEFAULT, ~0)` (23 = interface camera; pause uses 24, arrows 8, screen flash 22).
4. Update: `gcAddGObjProcess(interface_gobj, proc_update, nGCProcessKindFunc, priority)` (e.g. ifcommon.c:1238, 2120, 1601).
5. Store per-object state in `user_data` via `ifSetPlayer`/`ifSetSObj`/`ifSetProc`, or in a static slot array indexed by port (`sIFCommonPlayerDamageInterface[player]`).

Remix pieces hang off the same inits, e.g. `ifRemixInputDisplayMake()` at the end of `ifCommonPlayerDamageInitInterface` (ifcommon.c:1242), `ifRemixPlayerTagMakeBattleLayer()` and `ifRemixPauseLegendMakeLayer()` in `ifCommonPlayerTagMakeInterface` (2327-2328), `ifRemixComboMeterHideForScore` in `ifCommonPlayerScoreMakeEffect` (3940).

### 5. How to extend it
Adding a new HUD element:
1. New pair `src/if/ifremixfoo.c/.h`, whole file wrapped in `#if defined(PORT) && defined(REGION_REMIX)`. No build registration is needed for the file itself: `CMakeLists.txt:550` globs `decomp/src/if/*.c`/`*.h` (`file(GLOB_RECURSE SSB64_SRC_IF ...)`); re-run CMake configure.
2. Declare externs in the owning header (`ifcommon.h` if the core calls it; otherwise its own header included from `ifcommon.c`).
3. Build the GObj as above; for a Remix-style piece prefer the existing helpers: `ifRemixTextLayerMake(gobj_link, dl_link, priority)` + `ifRemixTextLayerBindLabels/Rects/Bars`, `ifRemixSpriteMake(id, gobj_link, dl_link, x, y, tint_rgba, palette_rgba, scale)`, `ifRemixRectangleMake(ulx, uly, w, h, color_rgba)`.
4. Put pure decisions in `ifremixfoorules.c/.h` and add a test under `tests/remix` (pattern of `test_dragonkinghud_rules.c`, `test_hud_layer_rules.c`, `test_announcer_rules.c`).
5. Register a static reset for scene changes if you cache file data or slots (`ifRemixSpriteSceneReset()`, `ifRemixRectangleResetAll()`).
6. Call the maker from the matching `ifCommon*InitInterface` at the point where the objects it sorts against already exist.

Adding a new announcer call: add the enum value to `IFRemixAnnouncerCall` (`ifremixannouncerrules.h`, order = asm table order), its table entry in `ifremixannouncertables.c`, then play it through `ifRemixAnnouncerPlayCall`.

### 6. Port conditionals
45 of the 51 files are entirely inside `#if defined(PORT) && defined(REGION_REMIX)`; only `ifcommon.c`, `ifcommon.h`, `ifscreenflash.c`, `iftypes.h`, `ifdef.h`, `interface.h`, `iffunctions.h` are not. In `ifcommon.c` (dozens of `#ifdef PORT` blocks, 64 lines mentioning `REGION_REMIX`):
- `PORT` only: byte-order fixups for reloc-file sprites (`ifCommonPortFixupSpriteFull`, ifcommon.c:90-110) because the file data is big-endian; `PORT_RESOLVE(...)` on every pointer read out of reloc data (e.g. `fp->attr->sprites`, `stock_luts`, `stock_sprite`); `port_enhancement_is_hud_disabled()` early-outs in the display procs (969, 1279, 1480, 1951); widescreen magnify handling (1970); `uintptr_t` instead of `u32` for the GObj process arguments (`ifcommon.h:95-99`, `ifcommon.c:3161/3169`).
- `REGION_REMIX` only: calls into `ifRemix*`/`gmRemix*`/`ftRemix*` (Dragon King digit offsets and Y, stamina value and damage ratio, pause-legend/gentlemen's-reset hooks, announcer FGM and delay, speed-run frame counting instead of `gcRunAll()`, 12-Character Battle pause port count). `ifRemixBattlePlace()` exports `sIFCommonBattlePlace` because `SpecialZoom.asm` reads that RAM address.

### 7. Gotchas
- Sprites copied out of reloc files are big-endian: if you bypass `lbCommonMakeSObjForGObj`, run `portFixupSprite` / `portFixupBitmapArray` / `portFixupSpriteBitmapData` yourself (comment at ifcommon.c:1093: only digit 0 goes through the normal path).
- LP64: `intptr_t` fields in `IFACharacter`/`IFPauseDecal`, `intptr_t dIFCommonTimerDigitSpriteOffsets[]`, `uintptr_t` process arguments, `s32* player_pos_x`. Don't assume 32-bit pointer arithmetic.
- Hard-coded resource ids and links: display links 23 (HUD), 24 (pause), 8 (arrows), 22 (screen flash); GObj links 11 (HUD), 10 (`nGCCommonLinkIDInterfaceActor`, traffic lamp); Remix file ids `0x9A6` combo, `0xA15` font, `0xC5` buttons, `0xA06` CSS images, `0x14F3` KOTH; sprite attr `0x0201`; GObj ids `0x3FE` (combo), `0x3F2` (announcer).
- Fixed capacities: `IFREMIX_SPRITE_FILES_MAX 8`, `IFREMIX_RECTANGLE_SLOTS_MAX 4`; overflowing returns NULL silently (logged).
- `gIFCommonPlayerInterface.player_pos_x` is a pointer array and `player_pos_y` a single `u16` centre offset (`// subtracted from center Y-position?` in `iftypes.h`) — the layout is not obvious.
- `dIFCommonPlayerDamageDigitColors*` carries the comment `// Hope the padding works here`; `sIFCommonPad0x801317F8`/`0x80131804`/`0x80131834` are named padding kept for the original layout.
- `ifCommonBattleGoUpdateInterface` has `// WARNING: GMCOMMON_PLAYERS_MAX and MAX_CONTROLLERS should be identical`.
- Two HUD-hide mechanisms coexist: `port_enhancement_is_hud_disabled()` (port enhancement) and `ifRemixHudDisabledAll()` (Remix toggle `0x0002`, also read by Camera.asm and Training.asm).
- Text layers must be created after the scene's own objects of that display link (equal priorities draw newest last) and the link must be drawn by a sprite camera clipping to at most 10..310 x 10..230 (`ifremixtextlayer.h`).
- No `unk_` fields and no `TODO`/`FIXME` markers exist in `src/if/`; unresolved items are written as comments (e.g. `// Unused?` above `func_ovl2_80113744`).
