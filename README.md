# MCMacro

Event-driven stochastic simulation engine for investigating whether emergent vanilla Minecraft mechanics can defeat the Ender Dragon without player intervention.

Built in C, C++, OpenCL, Java (MCP-Reborn 1.21), PowerShell/Batch, and Python (Manim), MCMacro compresses billions of routine game ticks into continuous-time exponential waiting times while explicitly tracking the rare events, finite resources, spatial transport, and failure states that govern the end-to-end chain:

```text
12-eye portal seed discovery -> Enderman pumpkin & TNT transport -> snow golem creation
-> hostile-mob excavation -> End portal transfer -> End crystal destruction -> dragon death
```

## Repository map

### `Native/src/mcmacro.c`

Main event-driven Monte Carlo simulator in C11. Major subsystems:

- CLI configuration and RNG/seed management
- Adaptive seed-manifest graph loading (192x192 explicit macro-biome grid plus 8 far-world boundary nodes)
- Continuous-time exponential clocks and calibrated pickup/placement competition models
- Promotion of consequential blocks (carved pumpkins, TNT) into tracked persistent carriers
- Enderman random walks, pickups, placements, and multi-generation loose-block diffusion
- Snow-golem creation, regional wandering, hostile-mob encounters, and survival
- Stronghold route excavation, voxel-connectivity checks, and Sponge v3 `.schem` milestone snapshots
- End transfer, clutter accumulation, crystal-tower routes, and dragon vulnerability/damage mechanics
- Compact TSV and rich JSONL replay provenance ledgers
- Multi-seed and multi-RNG parallel batch orchestration (`--seed-list`, `--seed-count`, `--rng-count`, `--jobs`) and vanilla world export invocation

Start with `main`, `parse_args`, `macro_generate_graph`, `run_hybrid_chain_mode`, the replay writers, and the batch runners.

### `Native/src/portal_scan_site.cpp`

High-throughput 12-eye stronghold portal prefilter in C++20 with dynamic OpenCL GPU acceleration:

- Enumerates 48-bit structure seeds and generates candidate portal-room stronghold layouts
- Expands each structure seed across all 65,536 upper world-seed bits
- Evaluates the vanilla 1.21 Xoroshiro128++ portal-eye rolls using a precomputed branchless 4-bit nibble GF(2) state-skip table on OpenCL or multithreaded CPU (`--threads N`)
- Supports wall-clock and candidate-count stop limits with resumable JSONL output and `.state` cursor checkpoints

Output rows are prefilter candidates only; exact vanilla Java verification is mandatory.

### `Native/src/portal_scan.c`

Slower diagnostic C scanner using explicit chunk-radius probing, retained as a reference for checking RNG assumptions rather than bulk search.

### `Minecraft Integration/java/mcmacro`

Six Java applications targeting an MCP-Reborn 1.21 workspace:

- `MCMacroStrongholdPortalScanner`: fast heuristic ring/layout scanner (no terrain generation).
- `MCMacroStrongholdPortalDirectScanner`: authoritative exact portal verifier wired to the `scanMCMacroStrongholdPortalsExact` Gradle task, including vanilla surface-height snowy-biome filtering.
- `MCMacroStrongholdPortalExactScanner`: full headless-server portal verification variant.
- `MCMacroSeedManifestExporter`: adaptive portal-centered biome and structure graph exporter.
- `MCMacroSeedManifestStructureVerifier`: validates candidate manifest entries against real vanilla `StructureStart` instances.
- `MCMacroVanillaExporter`: headless vanilla terrain capture, Sponge v3 `.schem` export, replay-mutation overlays, route solving, entities, and playable Minecraft Java world writing.

`Minecraft Integration/build.gradle` contains the Gradle `JavaExec` task definitions for an MCP-Reborn 1.21 workspace. Copy `Minecraft Integration/java/mcmacro` into the MCP-Reborn `src/main/java/mcmacro` directory and merge the MCMacro task blocks into its `build.gradle`.

### `Manim`

Python Manim Community scenes for explaining the statistical model and visualizing recorded JSONL replays:

- `sim_explainer.py`: tick-compression and macro-map overview
- `wandering_explainer.py`: regional random-walk compression explainer
- `replay_visual.py`: data-driven 2D replay, timelines, scale comparison, and single-pumpkin provenance
- `end_accumulation_3d.py`: rotating 3D End debris and tower-route accumulation
- `end_crystal_routes.py`: End golem routing and crystal-destruction sequence
- `dragon_healthbar.py`: transparent boss-bar damage overlay
- `dragon_waiting_montage.py`: multi-million-year dragon damage timeline and cutaway

See [Manim/README.md](Manim/README.md) for scene classes and render commands. Override the default replay path with the `MCMACRO_REPLAY` environment variable.

### `Scripts`

Windows Batch and PowerShell wrappers for seed-anchored runs (`run_seed.cmd`), GPU prefilter + Java verification (`scan_12_eye_site.ps1`), public seed catalog import and snowy-biome filtering (`import_seed_finder_12_eye.ps1`, `scan_seed_finder_snowy_12_eye.ps1`), diagnostic scans (`scan_12_eye_native.ps1`, `scan_12_eye_shards.ps1`), and vanilla world/schematic export (`export_vanilla_world.cmd/.ps1`, `run_end_schem_export_quick.cmd`).

### `Third Party/gaider12eye`

Upstream stronghold-layout generator snapshot (`Gaider10/12-eye`) consumed directly by `Native/src/portal_scan_site.cpp`, `Native/build.bat`, and `Native/Makefile`. See [THIRD_PARTY_NOTICE.md](THIRD_PARTY_NOTICE.md) and the upstream README.

### `Docs`

- [Docs/PROJECT_README.md](Docs/PROJECT_README.md): full simulation model, calibration notes, seed-filtering workflow, and CLI reference.
- [Docs/Viewer README.md](Docs/Viewer%20README.md): notes on the local browser JSONL replay viewer interface.
- [SOURCE_FILE_GUIDE.md](SOURCE_FILE_GUIDE.md): file-by-file ownership and data contract summary.
- [THIRD_PARTY_NOTICE.md](THIRD_PARTY_NOTICE.md): external dependency and license notes.
- [PACKAGE_MANIFEST.txt](PACKAGE_MANIFEST.txt): SHA-256 inventory of tracked repository files.

## Build requirements

### Native tools

- Windows x64 with Visual Studio Build Tools (MSVC C11 / C++20) or GCC/Clang
- OpenCL runtime (`OpenCL.dll` on Windows, `libOpenCL.so.1` on Linux) for GPU prefiltering in `portal_scan_site` (loaded dynamically at runtime; falls back to multithreaded CPU if unavailable)

```bat
cd Native
build.bat
```

On Unix-like toolchains, `Native/Makefile` builds `mcmacro`, `portal_scan`, and `portal_scan_site`:

```sh
cd Native
make
```

### Java / Minecraft integration

- JDK 21
- Matching MCP-Reborn 1.21 workspace (Minecraft and MCP-Reborn source are not redistributed in this repository)

Copy `Minecraft Integration/java/mcmacro` into `<MCP-Reborn-1.21>/src/main/java/mcmacro` and merge the MCMacro tasks from `Minecraft Integration/build.gradle`.

### Manim visualizations

- Python 3.10+ with Manim Community and FFmpeg installed

See [Manim/README.md](Manim/README.md) for render commands.

## Known limitations

- **MCP-Reborn path discovery**: Scripts under `Scripts/` look for `MCP-Reborn-1.21` beside the repository root by default; override with `-McpRebornDir <path>` (PowerShell) or the `MCMACRO_MCP_REBORN_DIR` environment variable.
- **Platform coverage**: Parallel batch orchestration (`--seed-list`, `--seed-count`, `--rng-count`) and `--export-world` in `mcmacro.c` are currently implemented for Windows (`_WIN32`).
- **Java mapping coupling**: The Java tools depend on Minecraft 1.21 internals exposed through MCP-Reborn.
- **Prefilter vs. truth**: Output from `portal_scan_site.exe` and `portal_scan.exe` must always pass exact Java verification (`scanMCMacroStrongholdPortalsExact`).
- **Replay & End reconstructions**: End clutter, dragon erosion, and local route explosions are constrained reconstructions over exact vanilla terrain, not tick-by-tick histories.
- **Gzipped NBT templates**: `mcmacro.c` parses raw or store-compressed NBT without a full DEFLATE inflater, falling back to distilled structure arenas when vanilla gzipped `.nbt` templates are provided.
- **Third-party licensing**: Confirm upstream license terms for `Gaider10/12-eye` before public redistribution (see [THIRD_PARTY_NOTICE.md](THIRD_PARTY_NOTICE.md)).
