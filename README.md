# MCMacro - Source Architects

Thank you for supporting the source tier. This folder contains the project-authored source, build automation, Minecraft integration layer, visualization scripts, and development references. It intentionally does **not** duplicate the executables, viewer, replays, schematics, worlds, or rendered videos in the `Prototypers` package. Source Architects should download and keep both folders together.

## Source map

### `Native/src/mcmacro.c`

The main C simulation engine. Major responsibilities include:

- CLI and configuration parsing
- Seed-manifest graph loading
- Event-driven Monte Carlo clocks
- Aggregate mob/resource populations
- Promotion of consequential blocks into persistent carriers
- Enderman movement, pickup, placement, and carrier transfer
- Snow-golem creation, routing, encounters, and survival
- TNT extraction, transport, staging, and ignition
- Stronghold route milestone state
- End transfer, clutter/routes, crystal destruction, and dragon damage
- RNG-help behavior
- TSV and rich JSONL replay output
- Multi-seed and multi-RNG process orchestration
- Best-run selection and world-export invocation

Start with `main`, the option/help block, simulation initialization, the hybrid-chain loop, replay writers, and batch runners. The file is intentionally large because simulation state transitions are kept close to the model they mutate.

### `Native/src/portal_scan_site.cpp`

The high-throughput 12-eye prefilter. It:

- Enumerates 48-bit structure seeds.
- Generates portal-room-capable stronghold layouts.
- Expands each structure seed through all 65,536 high world-seed bits.
- Executes the portal-eye Xoroshiro test on CPU or OpenCL.
- Supports elapsed-time and candidate-count stop conditions.
- Writes resumable JSONL plus a state cursor.

The output is only a prefilter. Exact Java verification is mandatory.

### `Native/src/portal_scan.c`

The slower native diagnostic scanner used to check assumptions with explicit chunk-radius probing. It is retained as a correctness/debugging comparison, not the recommended bulk path.

### `Minecraft Integration/java/mcmacro`

Six project-authored Java applications designed to live inside MCP-Reborn 1.21:

- `MCMacroStrongholdPortalScanner`: early heuristic/diagnostic scanning.
- `MCMacroStrongholdPortalDirectScanner`: direct generation probing.
- `MCMacroStrongholdPortalExactScanner`: authoritative portal verification.
- `MCMacroSeedManifestExporter`: adaptive seed-centered biome and structure graph.
- `MCMacroSeedManifestStructureVerifier`: validates real vanilla `StructureStart` instances.
- `MCMacroVanillaExporter`: exact terrain capture, Sponge schematics, replay mutations, route solving, entities, and playable world writing.

`Minecraft Integration/build.gradle` is the working MCP-Reborn build file containing the MCMacro Gradle task registrations. It is supplied as an integration reference, not as a standalone build: obtain a matching MCP-Reborn 1.21 workspace, copy the Java package into `src/main/java`, and merge the MCMacro tasks from the provided Gradle file.

### `Replay Viewer Source`

The viewer's HTML/CSS/JavaScript is already present in the Prototypers package because static browser applications necessarily ship their source. It is not duplicated here. `Viewer README.md` points to the corresponding files and documents the architecture.

### `Manim`

Python source for all rendered explainers and replay scenes:

- `sim_explainer.py`
- `wandering_explainer.py`
- `replay_visual.py`
- `end_accumulation_3d.py`
- `end_crystal_routes.py`
- `dragon_healthbar.py`
- `dragon_waiting_montage.py`

The Manim README lists each class and command. Several scenes load replay files using paths relative to the original workspace; update those constants or reproduce the adjacent folder layout before rendering.

### `Scripts`

Windows build, seed-search, public seed import, exact verification, seed-manifest, vanilla export, and world-export wrappers. `run_seed.cmd` is the normal seed-anchored entry point.

### `Third Party/gaider12eye`

A snapshot of the stronghold-generation source used while adapting the fast site-style scanner. It is not project-authored. See `THIRD_PARTY_NOTICE.md` and the upstream README. The checked-in snapshot does not contain an obvious license file, so confirm upstream redistribution terms before republishing this source outside the patron package.

The same small dependency snapshot is mirrored at `Native/gaider12eye_full/12-eye-main` because that is the relative path consumed by the original `build.bat`. The copy under `Third Party` is the clearly labeled reference; the copy under `Native` makes the preserved build layout work without manual rearrangement.

### `Docs`

- `PROJECT_README.md`: technical model and command reference.
- `DEVLOG_NOTES.md` is in the Prototypers package to avoid duplication.
- `SOURCE_FILE_GUIDE.md`: file-by-file ownership and build notes.
- `PACKAGE_MANIFEST.txt`: generated file inventory and hashes.

## Build requirements

### Native tools

- Windows x64
- Visual Studio Build Tools with MSVC C/C++
- OpenCL headers/import library supplied by the installed SDK/toolchain as expected by `build.bat`

```bat
cd /d "path\to\Source Architects\Native"
build.bat
```

### Java/Minecraft tools

- JDK 21
- A matching MCP-Reborn 1.21 workspace
- Gradle wrapper/dependencies supplied by that workspace

Copy `Minecraft Integration/java/mcmacro` to the MCP-Reborn `src/main/java/mcmacro` directory and merge the MCMacro task blocks from the supplied `build.gradle`. MCP-Reborn and Minecraft source are deliberately not redistributed in this package.

### Manim

- Python supported by the installed Manim Community release
- Manim and its native dependencies, including FFmpeg

See `Manim/README.md` for exact render commands.

## Reproducibility and generated data

The Source Architects folder contains source and automation. Large fixtures and observable outputs live in Prototypers:

- Use `Prototypers/Data/Seeds` as scanner/verifier fixtures.
- Use `Prototypers/Data/Replays` as simulator/viewer fixtures.
- Use `Prototypers/Schematics/Development Museum` for exporter regressions.
- Use `Prototypers/Worlds` for world-writer and route-solver validation.

## What is project-authored

The C simulation, C++/OpenCL wrapper/backend, Java MCMacro applications, PowerShell/batch automation, replay viewer, and Manim scripts are project work. Minecraft, MCP-Reborn, WorldEdit, Manim itself, and the adapted native stronghold generator are external dependencies or truth sources.

## Known limitations

- The Java source is coupled to mappings and internal APIs from the matching MCP-Reborn version.
- The native scanner's candidates must always pass exact Java verification.
- The browser replay reconstructs some between-event visuals deterministically because the ledger does not contain every local step.
- End clutter, dragon erosion, and route explosions are constrained reconstructions over exact vanilla terrain, not trillion-year tick-perfect block histories.
- Some scripts contain defaults based on the original `D:\thesi\Code\MCP` layout; use their named path parameters when installed elsewhere.

## Redistribution

This source package is provided for the patron's personal use. Review and preserve all upstream licenses and terms before redistributing binaries or derivative source.
