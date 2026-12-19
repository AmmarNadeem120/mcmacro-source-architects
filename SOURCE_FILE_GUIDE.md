# Source file guide

## Native

| File | Ownership | Purpose |
| --- | --- | --- |
| `Native/src/mcmacro.c` | MCMacro | Main event-driven simulation and process orchestration |
| `Native/src/portal_scan_site.cpp` | MCMacro integration/backend | Fast structure-layout and OpenCL world-seed prefilter |
| `Native/src/portal_scan.c` | MCMacro | Slow native diagnostic scanner |
| `Native/build.bat` | MCMacro | MSVC build for all native executables |
| `Native/diagnose.bat` | MCMacro | Compiler/toolchain diagnostics |
| `Native/Makefile` | MCMacro | Alternate Unix-like native build entry point |
| `Native/gaider12eye_full/12-eye-main/src` | Third party | Build-local mirror of the adapted stronghold generator expected by `build.bat` |

## Java/Minecraft integration

| File | Purpose |
| --- | --- |
| `MCMacroStrongholdPortalScanner.java` | Early heuristic scanner and diagnostics |
| `MCMacroStrongholdPortalDirectScanner.java` | Direct stronghold/portal generation probe |
| `MCMacroStrongholdPortalExactScanner.java` | Exact MCP-Reborn verification and snowy-surface metadata |
| `MCMacroSeedManifestExporter.java` | Verified portal-centered adaptive regional graph |
| `MCMacroSeedManifestStructureVerifier.java` | Full vanilla structure-start validation |
| `MCMacroVanillaExporter.java` | Headless vanilla world generation, schematics, entities, mutations, route solver, and world writer |
| `build.gradle` | Reference MCP-Reborn build with MCMacro JavaExec tasks |

## Scripts

| File | Purpose |
| --- | --- |
| `run_seed.cmd` | Generates/caches a verified manifest and launches the simulator |
| `export_vanilla_world.cmd/.ps1` | Runs exact schematic and playable-world export |
| `scan_12_eye_site.ps1` | Builds/runs GPU prefilter and exact verifier |
| `scan_12_eye_native.ps1` | Slower native diagnostic scan |
| `scan_12_eye_shards.ps1` | Historical multicore exact Java sharding |
| `import_seed_finder_12_eye.ps1` | Imports and version-filters a public seed catalog |
| `scan_seed_finder_snowy_12_eye.ps1` | Exact verification plus surface snowy-biome test |
| `run_end_schem_export_quick.cmd` | Quick End exporter regression |

## Replay viewer

Located in the Prototypers package:

| File | Purpose |
| --- | --- |
| `index.html` | Application shell and controls |
| `styles.css` | Responsive application layout and visual system |
| `app.js` | JSONL parsing, replay state, map/End rendering, playback, focus, counters, and stories |
| `README.md` | Viewer usage and event interpretation |

## Manim

| File | Primary classes |
| --- | --- |
| `sim_explainer.py` | `SimExplainer` |
| `wandering_explainer.py` | `WanderCompressionExplainer` |
| `replay_visual.py` | `ReplayVisual`, `ReplayTimeline`, `ReplayTimelineCompact`, `HumanHistoryComparison`, `FirstRoutePumpkinJourney` |
| `end_accumulation_3d.py` | `EndAccumulation3D` |
| `end_crystal_routes.py` | `EndCrystalRoutes`, preview class |
| `dragon_healthbar.py` | `DragonHealthbar` |
| `dragon_waiting_montage.py` | `DragonWaitingMontage`, preview class |

## Data contracts

- Seed manifests are JSONL records describing metadata, adaptive nodes, edges, resources, and verified structure features.
- Replays use a compact TSV timeline and a richer JSONL provenance ledger.
- Scanner candidate/verified files are JSONL so work can append and resume.
- `.state` files record the next structure-seed cursor.
- Sponge v3 `.schem` files contain block palettes, packed block data, offsets, block entities, and entities.
- World folders are ordinary Minecraft Java saves with replay mutations applied.
