# Port integration

How the decompiled game code in `decomp/` runs on a modern PC through the `port/` layer.

## 1. Layers

```
decomp/src   game logic, written as the N64 game (C, big-endian assumptions, 32-bit pointers)
port/        host layer (C++ and C): resource loading, relocation bridge, input, audio, hooks, mods
libultraship / Torch   submodules: rendering/audio/resource framework and the ROM asset extractor
```

## 2. The relocation bridge (the core idea)

N64 file data is full of 4-byte pointer slots. On a 64-bit host a pointer does not fit there, so
the port never writes host pointers into file data. Instead:

- `port/bridge/lbreloc_bridge.cpp` replaces the N64 `lb/lbreloc.c` file loader.
- For each relocated slot it computes the real 64-bit pointer and registers it in
  `port/resource/RelocPointerTable`, which returns a 32-bit **token** (generation + index).
- Game code resolves a token back to a pointer with `PORT_RESOLVE()` / `RELOC_RESOLVE()`.
  Token 0 is NULL; stale tokens from an earlier scene fail to decode instead of dereferencing
  freed memory.

This is why ROM-layout structs declare pointer fields as `u32` under `PORT`, with
`_Static_assert`s keeping their N64 size.

## 3. Memory

`syTaskmanStartTask` (`decomp/src/sys/taskman.c`) replaces the N64 linker-symbol arena with one
16 MiB heap (`gPortSceneHeap`) allocated at boot and recycled (zeroed) for every scene.

## 4. Rendering, audio, input

- Rendering: the game builds N64 display lists; libultraship's Fast3D translates them to
  OpenGL/D3D/Metal/Vulkan.
- Audio: the decompiled Nintendo audio library (`decomp/src/libultra/n_audio/`) is bridged to
  libultraship by `port/bridge/audio_bridge.cpp` and `port/audio/`.
- Input: libultraship's ControlDeck maps keyboard/gamepad to the N64 `OSContPad` the game reads
  (`decomp/src/sys/controller.c`).

## 5. Extending from the port side

| To ... | Use |
|---|---|
| React to an engine moment | Event listeners (`port/hooks/Events.h`) |
| Replace an engine function | Function detours through the export table |
| Add per-fighter dispatch | `port/fighter_registry.h`: a `FighterDescriptor` per fkind |
| Add a native mod | `workspace/template/` |

## 6. Gotchas

- Never include `decomp/include` from `port/` C++ (it shadows system headers); the bridge
  duplicates the few ABI types it needs in `port/bridge/port_types.h`.
- Anything stored in ROM-layout data must stay 4 bytes: use tokens, not pointers.
- Extracted data is byte-swapped (LE); IDO's MSB-first bitfields are mirrored by hand under
  `IS_BIG_ENDIAN`.
- Per-fkind tables sized for 27 vanilla fighters must be indexed through the registry when a
  synthetic fighter can be passed in.
- Logs: `port_log()` always, `port_trace()` only when `SSB64_TRACE` is set; each log file holds
  only the last run.
