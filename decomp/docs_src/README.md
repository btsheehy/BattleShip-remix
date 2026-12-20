# Decomp source documentation

Reference notes for reading and extending the decompiled game source under `decomp/src/`. They
complement the repository-level docs (`docs/architecture.md`, `docs/c_conventions.md`,
`docs/modding.md`, `docs/remix/`) and the decomp's own `CLAUDE.md` and `relocData.md`.

| Doc | Read it for |
|---|---|
| [DECOMP_MODULES.md](DECOMP_MODULES.md) | What every module under `decomp/src/` owns: file layout, core types, entry points, extension recipes, port conditionals, gotchas. |
| [FIGHTER_SYSTEM.md](FIGHTER_SYSTEM.md) | `FTStruct`, the status machine (`ftMainSetStatus`), motion scripts, hit resolution, CPU AI, per-character fighters and how to add a status, an opcode or a fighter. |
| [PORT_INTEGRATION.md](PORT_INTEGRATION.md) | How the N64 code runs on the host: the relocation token bridge, scene arena, rendering, audio, input and the port-layer extension points. |
| [MODDING.md](MODDING.md) | Where a change goes (which layer), the rebuild loop, conventions, native C mods, Remix extension and a submission checklist. |

Related, already in the repository:

- `decomp/relocData.md` - the relocData asset pipeline and editing workflows.
- `docs/c_conventions.md` - types, naming prefixes, macros.
- `docs/n64_reference.md` - N64 hardware concepts the code assumes.
- `docs/remix/architecture.md`, `docs/remix/porting_guide.md` - the Smash Remix port.
- `docs/bugs/` - resolved bug write-ups, indexed in `docs/bugs/README.md`.
