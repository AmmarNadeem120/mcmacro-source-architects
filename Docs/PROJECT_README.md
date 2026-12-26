# MCMacro

MCMacro is a fast, event-driven C simulator for the "Minecraft beats itself"
thought experiment.

It does not simulate every Minecraft tick. Instead, it generates an abstract
Minecraft-like world, conditions it on a rare self-beatable seed, and jumps
between the causal events that matter:

```text
wandering -> Endermen move blocks -> snow golem -> hostile mobs
-> explosions -> stronghold route -> completed End portal -> End
-> crystal destruction -> dragon death
```

The simulator records a replay log of major events while separately tracking
the huge amount of compressed background activity: mobs born, blocks moved,
explosions, equivalent events processed, failed branches, and elapsed years.

## Build

From the `Native/` directory:

```bat
cd Native
build.bat
```

If the build fails on Windows, run:

```bat
diagnose.bat
```

With a Unix-like C toolchain (from `Native/`):

```sh
cc -O3 -march=native -flto -std=c11 src/mcmacro.c -lm -o mcmacro
```

With MSVC (from `Native/`):

```bat
cl /O2 /std:c11 src\mcmacro.c /Fe:mcmacro.exe
```

MSVC needs the Windows SDK / UCRT headers installed. In the Visual Studio
Installer, include "Desktop development with C++" and a Windows 10 or 11 SDK.

## Run

Preferred seed-anchored run, with vanilla-verified structures generated
automatically:

```bat
run_seed.cmd -535646876083114041 --runtime-seconds 10 --quiet
```

`run_seed.cmd` caches a verified manifest in `seed_manifests/`, then runs
`mcmacro.exe` with the correct `--seed-manifest` path. Use
`--refresh-manifest` after the seed exporter changes.

```bat
mcmacro.exe --seed 42 --replay replay.tsv
```

With no mode flag, `mcmacro.exe` runs the coupled hybrid logistics chain.
The old milestone scheduler is no longer the default; use
`--legacy-scheduler` only if you need to compare against that older prototype.

Useful options:

```text
--seed N          World-generation seed for biomes and structures.
                  For real seed-anchored worlds, prefer Scripts/run_seed.cmd SEED.
--rng-seed N      Event RNG seed. Default: randomized each run.
--quiet           Print only the final summary.
--runtime-seconds N
                  Use about N real wall-clock seconds as a search budget
                  and print whatever progress was reached. Fractional values
                  are allowed, for example 0.5. The run can still end earlier
                  if the modeled chain reaches a terminal state.
--seed-manifest PATH
                  Load a vanilla seed manifest exported by MCP-Reborn.
--rng-help N      Favorable-RNG assist from 0 to 100. Default: 0.
--world-radius N  Effective generated-world radius represented by far nodes.
                  Default: 60000000.
--structure-scale local|realistic
                  `local` uses only structures attached to explicit nodes.
                  `realistic` adds eight far-world nodes (N, S, W, E, NW, NE,
                  SW, SE) representing the world outside the explicit graph.
                  Default: realistic.
--replay PATH     Write replay TSV. Default: replay.tsv.
--replay-jsonl PATH
                  Write rich JSONL replay provenance ledger. Default: replay.jsonl.
--schem-dir DIR   Write lazy local-voxel .schem milestone snapshots. Default: schems/schem.
--no-schems       Disable schematic snapshot export.
--world-svg PATH  Write an SVG map of the generated macro-biome world.
--world-only      Write requested world outputs, then exit without simulating.
--export-world    After the run, invoke vanilla schematic and Minecraft world export.
--world-export-name NAME
                  Folder name for --export-world.
--export-example-schems
                  Write legacy illustrative schematic arenas and exit.
--seed-count N    Run N seeds, starting at --seed and incrementing by 1.
--seed-list PATH  Run seeds from a scanner JSONL file or a plain seed list.
                  The parent copies only the best replay/schems back to the
                  requested output paths.
--rng-count N     Run N event-RNG histories on the same --seed and keep the best.
--jobs N          Number of simultaneous child processes, max 1000.
                  By itself, this runs N event-RNG histories on the same seed.
                  With --seed-list, it is only the parallel worker count.
--batch-dir DIR   Directory for multi-seed logs and artifacts.
                  Default: batch_runs.
--calibration-report
                  Print derived pickup-wait calibration math and exit.
--hybrid-pumpkin  Run the v2 pumpkin logistics test instead of the dragon chain.
--hybrid-tnt      Run the v2 mansion TNT logistics test instead of the dragon chain.
--hybrid-chain    Same as no mode; kept for script compatibility.
--hybrid-carriers N
                  Carrier recycling window for hybrid modes. In the full
                  chain, reaching this count compacts unresolved carrier
                  bookkeeping instead of stopping the run. The default
                  full-chain window is 50,000,000.
--hybrid-tnt-target N
                  TNT blocks to stage in hybrid TNT mode. Default: 34 for
                  standalone TNT logistics, 80 for the default chain.
--abstract-endgame
                  Continue through the older sampled End crystal / dragon
                  placeholder. Off by default so dragon kills are not reported
                  as physically proven.
--legacy-scheduler
                  Run the old milestone-scheduler prototype for comparison.
--max-events N    Legacy scheduler event queue cap. Default: 1000000.
--branches N      Legacy scheduler milestone branching factor. Default: 1.
--boost X         Legacy scheduler importance-sampling speed boost. Default: 1.
```

Useful full-chain runs:

```bat
rem Run until terminal success or resource exhaustion.
mcmacro.exe --seed 42 --quiet

rem Spend up to about 10 real seconds searching, then report progress.
mcmacro.exe --seed 42 --quiet --runtime-seconds 10

rem Use the default Minecraft-scale far-world nodes around the explicit graph.
mcmacro.exe --seed 42 --quiet --runtime-seconds 10

rem Force only the local macro graph if you want a smaller test world.
mcmacro.exe --seed 42 --quiet --runtime-seconds 10 --structure-scale local

rem Write a visual map of the seed's macro world and exit.
mcmacro.exe --seed 42 --world-only --world-svg world_seed_42.svg

rem Give the chain both a larger carrier recycling window and a real-time cap.
mcmacro.exe --seed 42 --quiet --hybrid-carriers 100000000 --runtime-seconds 30

rem Also export local voxel snapshots for WorldEdit.
mcmacro.exe --seed 42 --hybrid-carriers 20000000 --schem-dir schems/schem_hybrid_chain

rem Run four seeds at once, two simulations at a time.
mcmacro.exe --seed 42 --seed-count 4 --jobs 2 --batch-dir batch_42_45 --quiet --runtime-seconds 30

rem Run the simulator over a 12-eye-portal candidate list, keeping only the best run.
mcmacro.exe --seed-list stronghold_12_eye_candidates.jsonl --jobs 8 --batch-dir portal_seed_runs --quiet --runtime-seconds 30
```

Multi-seed runs are process-based. The parent launches separate `mcmacro.exe`
children so each seed has isolated RNG state and output files. For seed 42 in
`--batch-dir batch_42_45`, the child writes:

```text
batch_42_45/seed_42/run.log
batch_42_45/seed_42/replay.tsv
batch_42_45/seed_42/world.svg      if --world-svg or --world-only was requested
batch_42_45/seed_42/schem/*.schem  if --schem-dir was requested
```

The replay file is intentionally small and cinematic. It contains only
important events, not every failed attempt. Capped or failed hybrid-chain runs
still write a replay TSV, though it may contain only the header if no replay
milestone occurred before the stop.

Schematic export is lazy and local. The simulator does not export the whole
macro world. It builds small voxel arenas only for moments where block geometry
matters, then writes WorldEdit `.schem` snapshots such as outpost pumpkin
pickup, snow-golem formation, stronghold route blasts, End crystal towers, and
End TNT/dragon moments. `--schem-dir DIR` enables these exports.

Those local `.schem` snapshots are fast illustrative replay arenas, not vanilla
world generation. For faithful Minecraft terrain and structures, use the MCP
Reborn exporter from the repo root:

```bat
cd ..\MCP-Reborn-1.21
gradlew.bat exportMCMacroVanillaExamples -PmcmacroSeed=12345 -PmcmacroOut=../MCMacro/schems/vanilla_examples
```

You can export one context at a time while iterating:

```bat
gradlew.bat exportMCMacroVanillaExamples -PmcmacroSeed=12345 -PmcmacroOnly=outpost
gradlew.bat exportMCMacroVanillaExamples -PmcmacroSeed=12345 -PmcmacroOnly=mansion
gradlew.bat exportMCMacroVanillaExamples -PmcmacroSeed=12345 -PmcmacroOnly=snowfield
gradlew.bat exportMCMacroVanillaExamples -PmcmacroSeed=12345 -PmcmacroOnly=stronghold
gradlew.bat exportMCMacroVanillaExamples -PmcmacroSeed=12345 -PmcmacroOnly=end
```

The MCP exporter boots a headless vanilla server, locates real generated
structures, forces the surrounding chunks to generate, and captures each volume
as both an exact vanilla `StructureTemplate` `.nbt` and a WorldEdit-compatible
Sponge `.schem`. It then writes replay-specific mutation schems over those
same vanilla captures:

- `replay_01_first_carved_pumpkin_picked_up.schem`
- `replay_02_first_tnt_picked_up.schem`
- `replay_03_first_snow_golem_created.schem`
- `replay_04_stronghold_creeper_route_blast.schem`
- `replay_05_stronghold_tnt_route_blast.schem`
- `replay_06_first_end_crystal_broken.schem`
- `replay_07_all_end_crystals_broken.schem`
- `replay_08_end_tnt_dragon_damage.schem`

Those replay schems preserve the vanilla terrain/structure capture and only
overlay the simulated local changes: removed carried blocks, consumed snow
golem construction blocks, dead combat mobs, explosion damage, messy Enderman
block placements, TNT scatter, and End/dragon actors. `vanilla_manifest.json`
lists the clean captures and replay mutations with source dimension,
coordinates, output paths, and a short replay summary. This is the accuracy
path; the C exporter remains useful only for quick replay prototypes.

The final summary reports both simulated time and real compute time, plus
milestone progress that is useful for failed or capped runs: route segments,
TNT logistics, crystal routes, crystals destroyed, dragon damage, and the
current next blocker.

## Stronghold 12-Eye Seed Filter

The fastest way to avoid wasting simulation time on impossible worlds is to
search for worlds that actually have a naturally completed End portal before
running the logistics chain.

The exact MCP-Reborn verifier is the source of truth. The recommended fast
search path is the site-style prefilter followed by the exact verifier:

```powershell
cd <path-to-repo>\Scripts
powershell.exe -ExecutionPolicy Bypass -File .\scan_12_eye_site.ps1 `
  -Count 999999999 `
  -Batch 4096 `
  -Progress 50000 `
  -Gpu opencl `
  -MaxSeconds 3600 `
  -StopCandidates 3
```

This builds and runs `portal_scan_site.exe`, the fast public-site-style
prefilter: scan 48-bit structure seeds, generate candidate portal-room chunks,
then test all `2^16` high world-seed bits with the modern Xoroshiro portal-eye
RNG. The default `-Gpu auto` uses OpenCL when available. It writes candidates,
then verifies them with the local MCP-Reborn exact scanner:

```text
MCMacro\stronghold_12_eye_site_prefilter.jsonl
MCMacro\stronghold_12_eye_site_prefilter.jsonl.state
MCMacro\stronghold_12_eye_verified.jsonl
```

The state file stores `next_structure_seed`, so repeated runs continue from the
first structure seed not yet checked. Add `-Reset` only when you intentionally
want to clear the candidate file and restart the range.

Candidate rows are not final proof. The wrapper runs the exact MCP-Reborn
verifier by default, and `stronghold_12_eye_verified.jsonl` is the file to
trust. A verified row means MCP-Reborn generated the stronghold and portal room
with vanilla 1.21 mechanics and replayed the portal-frame eye rolls.

Useful native knobs:

```text
-StartStructureSeed N  starts at a specific 48-bit structure seed
-Count N               number of structure seeds to scan
-Batch N               structure seeds per layout batch
-Strongholds N         first N strongholds to candidate-check; default 1
-Threads N             CPU worker threads for layout generation and CPU scan; default all cores
-Gpu auto|opencl|cpu   GPU backend selection; default auto
-McpRebornDir PATH     Optional override for MCP-Reborn-1.21 workspace location
-SnowyRadius N         radius around the exact portal center for snowy metadata
-SnowyStep N           sample spacing for snowy metadata
-MaxSeconds S          stop the prefilter after about S real seconds
-StopCandidates N      stop the prefilter after at least N raw candidates
-SkipVerify            writes candidates only; does not run MCP-Reborn verifier
```

The realtime and candidate stops are checked between batches. With the default
`-Batch 4096`, the scanner may run one batch past the exact second or candidate
limit, then it writes the checkpoint and verifies whatever raw candidates were
found.

The slower `scan_12_eye_native.ps1` chunk-radius scanner is kept as a fallback
diagnostic path. It is useful for checking RNG assumptions, but it is not the
recommended bulk search path because it scans many chunks per seed.

The exact verifier lives in the MCP-Reborn project. It uses vanilla stronghold
ring placement, vanilla stronghold piece generation, and a direct replay of the
relevant vanilla structure placement. Verified rows are meant to be consumed by
MCMacro.

From the repo root:

```bat
cd MCP-Reborn-1.21
gradlew.bat scanMCMacroStrongholdPortalsExact ^
  "-PmcmacroScanSeedList=../MCMacro/stronghold_12_eye_site_prefilter.jsonl" ^
  "-PmcmacroScanOut=../MCMacro/stronghold_12_eye_verified.jsonl" ^
  "-PmcmacroScanProgress=1" ^
  --console=plain
```

You can still run the verifier over a raw seed range by using
`-PmcmacroScanCount=N` without `-PmcmacroScanSeedList`. That path is slow, but
it is exact.

You can also start from the public catalog at
`https://minecraft-seed-finder.vercel.app/` and keep only imported 12-eye seeds
whose verified portal lies directly or nearly directly under a snowy biome:

```powershell
cd <path-to-repo>\Scripts
powershell.exe -ExecutionPolicy Bypass -File .\scan_seed_finder_snowy_12_eye.ps1 `
  -Radius 64 `
  -Step 16 `
  -Threads 1 `
  -Reset
```

This writes:

```text
MCMacro\seed_finder_12_eye_candidates.jsonl
MCMacro\seed_finder_12_eye_snowy_verified.jsonl
```

The first file is only the imported website list. By default it includes only
site entries marked Java `1.21+` or newer; pass `-AllJavaVersions` only if you
intentionally want the older mixed-version catalog. The second file is the
useful one: every row has passed the local MCP-Reborn exact 12-eye replay and
the snowy-biome filter. Increase `-Radius` if "almost directly under snow" can
mean a wider area around the portal room; decrease `-Step` for denser biome
sampling.
The filter samples vanilla worldgen surface height for each checked X/Z column,
then tests the biome at that surface Y. You can pass `-Y N` only when you
intentionally want the older fixed-height debug behavior.

Verified seed rows include the seed, stronghold index, vanilla stronghold chunk,
portal room center, portal room bounding box, frame count, eye count, and
generated End portal block count. They now always include
`snowy_biome_nearby`. When a snowy biome is found in the configured radius, the
row also includes `snowy_biome`, `snowy_distance_blocks`, `snowy_sample_pos`,
and `snowy_filter_radius`. Feed only verified seed rows into MCMacro:

```bat
cd ..\MCMacro
mcmacro.exe --seed-list stronghold_12_eye_verified.jsonl --jobs 12 --batch-dir portal_seed_runs --quiet --runtime-seconds 30
```

Important: a 12-eye portal is roughly one seed in billions. The practical
routes are the fast site-style prefilter plus MCP-Reborn verification, an
imported 1.21+ public seed list plus MCP-Reborn verification, or the slow exact
verifier range scan. The older `scan_12_eye_shards.ps1` process-shard launcher
is kept as a fallback exact scanner.

## Hybrid Pumpkin Mode

`--hybrid-pumpkin` is the first physically credible logistics slice. It does
not run the dragon chain. Instead it tests only this sequence:

```text
aggregate Enderman traffic at an outpost feature
-> a real carved pumpkin pickup creates a tracked carrier
-> the carrier performs unguided random movement on a region graph
-> it may die or place the pumpkin uselessly
-> if it reaches a snowfield arena and randomly places the pumpkin correctly
   a voxel pattern check creates a snow golem
```

Example:

```bat
mcmacro.exe --hybrid-pumpkin --seed 42 --schem-dir schems/schem_hybrid
```

The summary includes failed carriers, deaths, useless placements, snowfield
entries, voxel pattern checks, and the winning carrier's region path when one
succeeds.

## Hybrid Chain Mode

The default chain stitches the credible logistics slices into a full run:

```text
outpost pumpkin pickup
-> tracked pumpkin carrier random walk
-> voxel snow golem pattern
-> mansion TNT extraction
-> tracked TNT carrier random walks across a generated macro-biome graph
-> coordinate-based stronghold TNT staging
-> snow-golem/hostile-mob TNT ignition encounters
-> explosion-opened route segments
-> completed End portal transfer
-> End crystal destruction
-> End TNT ignition encounters
-> dragon TNT damage only after all crystals are gone and the dragon is vulnerable
```

Example:

```bat
mcmacro.exe --seed 42 --schem-dir schems/schem_hybrid_chain --hybrid-carriers 500000
```

The current TNT logistics model is intentionally stricter than the earlier
prototype. Woodland mansion TNT carriers now leave the room into a generated
192x192 explicit macro-biome graph plus eight far-world boundary nodes (N, S, W, E, NW, NE, SW, SE). Each
explicit node represents about a 1000x1000 block area, so the playable graph
spans about 192k by 192k blocks. The far nodes represent the rest of the
configured world radius. The mansion and stronghold attach to distant biome
nodes, so a carrier can wander into unrelated forests, deserts, caves, oceans,
mountains, swamps, or the far world and can place the TNT uselessly long before
reaching the stronghold region.

With seed 42, the enlarged macro graph places the mansion and stronghold about
261k blocks apart. Woodland mansion TNT is finite: each generated mansion
source has exactly 2 extractable TNT. Useless TNT placements persist on their
macro-biome node instead of disappearing. Later Endermen can re-pick those
loose TNT blocks, usually much more often than local snow-golem /
flame-bow-skeleton or creeper encounters can trigger them. Loose TNT no longer
has a broad generic detonation shortcut; outside of an extremely rare
rogue-fire tail, it needs a snow golem and hostile-mob encounter in the same
macro-biome node. This makes TNT diffuse through the biome graph over many
carrier generations rather than requiring one perfect carrier.

By default, structure resources are explicit graph resources plus far-node
resources. Each generated explicit outpost source contributes 3 carved
pumpkins, and each explicit woodland mansion source contributes 2 TNT. In
`--structure-scale realistic` mode, the remaining 60M-radius world is
compressed into the eight far nodes: far-node resources can be picked up there,
but the carrier must wander back into the explicit graph through a boundary
return event. These resources are finite counters, not free scripted pickups:
the simulator samples how many ordinary legal block choices happen before an
Enderman chooses a carved pumpkin or TNT. A
stronghold-area creeper blast now requires a local stronghold snow golem. The
stronghold surface is treated as a conditioned cold approach in hybrid-chain
mode, but snow-golem placement odds are now uniform: any carved pumpkin
placement in the stronghold cold approach or another snowy biome has a 10%
chance to complete a local snow-golem placement. A failed placement leaves the
pumpkin loose and available for re-pickup.

Stronghold TNT placement, TNT re-pickup, pumpkin re-pickup, snow-golem
creation, rogue snow-golem wandering, creeper digging, and TNT ignition are
coupled in the same loop. TNT placed near the stronghold remains available for
Endermen to pick up again unless a snow-golem/hostile-mob encounter detonates
it first. Snow golems created in other snowy biomes are tracked as regional
pools: they can wander to adjacent macro-biome nodes, but hostile encounters
usually kill them before they get far. Creepers aggroed by local stronghold
snow golems can open route segments without TNT, and can chain into nearby
staged TNT if any is present. Skeleton encounters usually just kill the golem
or fail to matter; only a small flame-bow/projectile geometry tail ignites TNT.

Stronghold explosions are not globally favored. Loose TNT away from the
stronghold can only be detonated by a co-located rogue snow-golem hostile
encounter, apart from the extremely rare rogue-fire tail. A
snow-golem/hostile-mob encounter near the stronghold also has to pass a local
route-geometry check before it can affect the stronghold route; most local
encounters are treated as irrelevant to excavation. When a stronghold golem is
actually involved in a creeper blast or TNT chain detonation, it is killed with
99.9% probability.

On the current seed 42 run, the chain opens all 3 stronghold route segments,
enters the End, and runs the physical End-side logistics. End crystals are no
longer reachable merely because a counter fills. Aggregate Enderman block
traffic carries dirt/grass/sand-like blocks through the portal in batches, and
only a fraction of random End placements contribute to the current tower route.
These generic block carriers are counted as equivalent carriers but do not
consume the tracked-carrier recycling window. A crystal can be attacked only after that
route has enough useful placements and an End snow golem plus skeleton are
present. Skeletons do not need flame bows to destroy End crystals; the flame
requirement only applies to TNT ignition. The dragon stays at 200 / 200 health until all crystals are gone, TNT
has been carried into the End, that loose TNT has been randomly staged near a
dragon blast opportunity, and a local snow-golem/hostile-mob ignition occurs
during a vulnerable dragon phase.

With realistic structure scale, the final report separates loose TNT in the
End from TNT staged for the dragon. It also reports special-block competition
stats such as non-pumpkin/non-TNT pickups skipped and average simulated years
per special pickup. This is intentional: an Enderman carrying TNT through the
portal is only a resource transfer, not an automatic dragon-damage setup.

`--calibration-report` prints the pickup-wait math used by the hybrid chain.
The calibration uses the MCP Enderman AI timing: an empty Enderman can attempt
block pickup at `1 / 20` eligible ticks and samples a nearby `4x3x4` volume;
a carrying Enderman can attempt placement at `1 / 2000` eligible ticks. The
sim still intentionally extends the thought experiment by treating carved
pumpkins and TNT as Enderman-carryable resources. For each pickup source, the
report shows macro-node area, finite target blocks, legal holdable competitor
blocks, effective Enderman traffic, target-choice probability, ordinary pickup
interval, and mean target wait. Normal runs print sampled pickup wait years
beside calibrated mean years, so a run can show whether it was lucky or unlucky
relative to its own assumptions.

Macro wandering is calibrated separately. Vanilla Endermen use a random-stroll
goal rather than choosing faraway destinations, so the hybrid chain treats a
biome-node transition as many compressed local strolls. The boundary-crossing
rate starts from the MCP-style random-stroll interval of `1 / 120` eligible
ticks, uses an about-8-block effective local step against the 1000x1000 block
macro-node area, then applies terrain/navigation factors. Far-world nodes use
the same stroll model scaled by the ratio between explicit boundary area and
the outside-world area they represent, so returning from far wandering is
possible but slow. Normal summaries
print both macro boundary crossings and compressed local strolls, making it
clear how much vanilla-like wandering is being summarized by the graph.

TNT activation requires local snow-golem/hostile-mob encounters once TNT is
actually staged: either a flame-bow skeleton retaliation shot crosses staged
TNT, or a provoked creeper detonates close enough to chain into TNT. End TNT
can also detonate while the dragon is not vulnerable, wasting the resource.
End creeper TNT detonations have an additional blast-alignment check, because
even a valid creeper-triggered explosion can occur in the wrong part of the
dragon-fight space.
The golem involved in an End TNT ignition is killed with 99.9% probability.
For stronghold excavation, only explosions within 100 blocks of the stronghold
node center can improve the route to the portal; other explosions in the same
1000x1000 node are counted as real but irrelevant terrain damage.
Skeleton-based End TNT ignition is intentionally rare compared with ordinary
golem loss.

`--hybrid-tnt` is the next logistics slice:

```text
aggregate Enderman traffic in woodland mansion secret rooms
-> TNT pickup creates tracked carriers
-> carriers random-walk through mansion/forest/cave/stronghold graph
-> carriers may die or place TNT uselessly
-> TNT counts as staged only when randomly placed inside the stronghold
   staging pad in a local voxel arena
```

Example:

```bat
mcmacro.exe --hybrid-tnt --seed 42 --schem-dir schems/schem_hybrid_tnt --hybrid-tnt-target 34
```

The source is calibrated from `Resources/woodland_mansion/1x2_s2.nbt`, which
contains 2 TNT in the secret room.

## Lazy Voxel Snapshots

The main simulation remains abstract and event-driven. When `--schem-dir` is
set, MCMacro briefly creates small local block grids only for milestones where
physical Minecraft block patterns matter, then exports them as Sponge
schematic `.schem` files for WorldEdit.

Current snapshots:

```text
01_outpost_scarecrow_pumpkin_removed.schem
02_snow_golem_pattern_assembled.schem
03_snow_golem_spawned.schem
chain_02_tnt_staged.schem
chain_03_route_blast_segment_01.schem
chain_03_route_blast_segment_02.schem
chain_03_route_blast_segment_03.schem
chain_03_stronghold_route_opened.schem
chain_04_crystal_01_route_ready.schem ... chain_04_crystal_10_route_ready.schem
chain_04_crystal_01_destroyed.schem ... chain_04_crystal_10_destroyed.schem
chain_04_end_tnt_ignition.schem
chain_05_end_tnt_miss.schem
chain_06_dragon_tnt_hit.schem
```

These are not full-world exports. They are local voxel evidence for the
causal chain: an Enderman removes a carved pumpkin from a pillager-outpost
scarecrow-like feature, the pumpkin reaches a snowfield, the vanilla
snow-golem pattern is assembled, explosions open stronghold route geometry,
Enderman block placements form crystal-tower routes, crystals are destroyed,
and End-side TNT either misses or damages the dragon. Stronghold route blasts
now carve a local voxel grid and only advance the route when air connectivity
exists after the explosion.

This MCP checkout currently contains the Java outpost pool registration
(`PillagerOutpostPools.java`) but not the vanilla `pillager_outpost/*.nbt`
structure templates. The outpost snapshot is therefore a compact local
reconstruction of the relevant scarecrow/pumpkin feature.

When `../Resources` is present, the current model is calibrated from the
provided structure templates:

- `pillager_outpost/feature_targets.nbt`: the sim treats each qualifying
  scarecrow/outpost source as 3 carved pumpkins.
- `woodland_mansion/1x2_s2.nbt`: 2 TNT and 1 trapped chest.
- `DesertPyramidPiece.java`: a procedural 3x3 TNT layer, 9 TNT, beneath a
  stone pressure plate.

TNT is finite. The simulator no longer invents a large mansion cache; it
stages TNT from discovered mansion TNT rooms and exposed desert temples.
Desert temple TNT starts sealed behind the procedural sandstone/trap geometry,
so Endermen cannot simply grab it. In the default model, desert temple breach
attempts are treated as destructive trap activations, not useful TNT sources.
The sim therefore conditions a self-beatable world on enough woodland mansion
TNT rooms rather than relying on clean desert-temple breaches.

The C executable currently has a minimal NBT reader and can parse raw or
store-compressed NBT, but it does not link a full DEFLATE inflater. Vanilla
Minecraft structure `.nbt` files are usually gzip+DEFLATE, so those files fall
back to small distilled arenas derived from the resource contents above. The
simulator prints that provenance in hybrid mode summaries. Adding a tiny
inflater or resource pre-conversion step is the next step if we want direct
template import inside the executable.

## Design Notes

- World cells are abstract regions with terrain, biome, resources, mobs, and
  flags.
- Ordinary activity is aggregated statistically.
- Rare successes are sampled directly from exponential clocks.
- Physical logistics still matter: pumpkins, snow, TNT, End blocks, and useful
  placements are tracked as resources and projects.
- The End fight is simplified into crystal projects and TNT opportunities
  against a dragon health bar.
