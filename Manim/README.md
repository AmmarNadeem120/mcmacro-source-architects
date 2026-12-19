# The sim — narration visual

This folder contains a Manim visual for:

> The sim is a Monte Carlo, discrete-event model of playerless Minecraft. It
> compresses billions of ordinary ticks into statistically sampled waiting
> times, while explicitly tracking the rare events and physical resources that
> can advance or destroy the chain.

The scene is approximately 11–12 seconds long. The tick-compression section
uses only the short “billions of ticks” and “event” labels; the map scene
retains its small landmark labels.

## Render

From this directory:

```powershell
manim -pqh sim_explainer.py SimExplainer
```

Use `-pql` for a quick preview or `-pqk` for 4K. Manim writes generated files
under this folder's `media/` directory by default.

The intended narration beats are:

| Time | Narration / visual |
| --- | --- |
| 0:00–0:05.7 | “The sim compresses billions of ordinary ticks into statistically sampled waiting times…” A labeled dense multi-row tick field morphs directly into one row of eligible ticks and identical chance dots. The first sampled success defines an unlabeled gold wait bracket. The complete tick line and bracket remain visible while the clock jumps across that interval directly to the event. |
| 0:05.7–0:12 | “…while explicitly tracking the rare events and physical resources that can advance or destroy the chain.” Small resource squares move simultaneously across a large colored-cell macro map. Alternate histories end in useful and irrelevant regions. |

The final half-second hold is the safest place to trim or extend for narration.

## 3D End accumulation

`end_accumulation_3d.py` ports the replay viewer's seeded End reconstruction
into a rotating Manim `ThreeDScene`: the radial noisy End island, ten tower
positions and heights, exit fountain, arrival platform, deterministic debris
mounds, and curled useful-block routes. Route requirements and times are read
from `replay_updated.jsonl`.

```powershell
manim -pql end_accumulation_3d.py EndAccumulation3D
manim -pqh end_accumulation_3d.py EndAccumulation3D
```

The viewer models 34,000 clutter placements. To keep Manim render times
reasonable, the scene displays a spatially representative sample of 950 debris
cubes while its counter reports the full modeled block total. Change
`CLUTTER_VISUAL_SAMPLES` near the top of the class to trade render speed for
density.

## Wandering compression explainer

`wandering_explainer.py` visualizes the approximately 72.7-second narration
section explaining how vanilla Enderman wandering becomes regional,
continuous-time Monte Carlo movement. It shows local target selection, the
world resolving into terrain regions, many explicit random walks collapsing
into one sampled boundary crossing, terrain-dependent waiting, unguided macro
movement versus placement, and the final `MOVE / PLACE` event process.

```powershell
manim -pqh wandering_explainer.py WanderCompressionExplainer
```

Use `-pql` for a quick timing preview. The scene is paced against the section
beginning near `05:04` in `MinecraftSimulation.txt` and contains no embedded
audio, so it can be placed directly under the edited narration.

## Replay visualization

`replay_visual.py` reads `../MCMacro/replay_updated.jsonl` at render time and
turns its recorded milestones into a compact cinematic replay: Overworld
resource traffic, snow-golem formation, the three stronghold route blasts,
portal entry, all ten End crystals, and the dragon health sequence.

```powershell
manim -pqh replay_visual.py ReplayVisual
```

For a standalone logarithmic progress bar annotated with the simulated year
of each major event, render the `ReplayTimeline` scene:

```powershell
manim -pqh replay_visual.py ReplayTimeline
```

This includes the first pumpkin and TNT pickups, first snow golem, each of the
three route-opening explosions, End entry, crystal progress, first dragon
damage, and dragon death. Incomplete replays show only milestones actually
present in the JSONL file.

To render another compatible JSONL replay, set `MCMACRO_REPLAY` to its full
path before running Manim. The scene uses actual world nodes, coordinates,
event years, crystal positions, milestone order, and dragon-health keyframes
from the selected file. Dense low-level resource activity is deliberately
shown in rapid waves rather than as a thousands-of-rows text log. By default,
the visualization plays up to 600 recorded regional snow-golem events in waves
of 50. Events in this Overworld cascade are chronologically sorted and capped
at the first stronghold blast, preventing the year display from advancing past
a milestone and then moving backward. This replay contains 513 qualifying
pre-blast events. Adjust `MAX_GOLEM_EVENTS` and `GOLEM_WAVE_SIZE` at the top of
the scene if you want a different density. The simulated-year display
interpolates smoothly during event travel and every major milestone transition.

The compact timeline variant removes the title, places every annotation in a
close lane above the timeline, and replaces “First snow golem” with “First
route pumpkin picked up” at 34,377 years:

```powershell
manim -pqh replay_visual.py ReplayTimelineCompact
```

The full-screen scale comparison shows approximately 5,000 years of recorded
human history against 34,777 years in the sim:

```powershell
manim -pqh replay_visual.py HumanHistoryComparison
```

The focused provenance scene follows pumpkin `112950`, the exact recorded
resource that became the snow golem responsible for the first stronghold route
explosion:

```powershell
manim -pqh replay_visual.py FirstRoutePumpkinJourney
```

Its pickup time is inferred as the recorded golem-creation timestamp minus the
carrier's recorded elapsed time because this resource has no separate pickup
row in the JSONL. For narrative continuity, the animation keeps the resource
visually as a pumpkin across both its recorded carrier path and its subsequent
recorded golem path—about 2,033 years total—then shows golem formation directly
before the explosion. The journey is drawn over a close crop of the same tiled
macro-biome map used by `ReplayVisual`, retaining surrounding biome cells while
making the highlighted route and travel trace large enough to read. For this
narrative visualization, each recorded macro region is artificially refined
into expected 64-block cells and pumpkin `112950` follows a deterministic
synthetic random walk through them. A clearly marked pillager outpost anchors
the start, and the stronghold is marked at the destination. Snowy cells use
subtle deterministic blue-gray variation for visual depth. The pumpkin's trail
ages from bright gold to dark amber, clarifying its direction. The animation
ends with the pumpkin stopped exactly 200 modeled blocks from the stronghold;
it does not show the subsequent golem transformation, final approach, or
explosion. These added micro-nodes and detailed strolls are illustrative, not
extra replay evidence. Literally, the JSONL says it became a golem at node 126
after 0.101109 years and wandered nodes 126 → 127 → 144 in golem form.

The rotating 3D End scene reconstructs the replay viewer's noisy radial island,
ten obsidian towers, route geometry, and deterministic debris distribution from
`replay_updated.jsonl`, then builds the debris up in chronological waves:

```powershell
manim -pql end_accumulation_3d.py EndAccumulation3D
manim -pqh end_accumulation_3d.py EndAccumulation3D
```

For render performance, 950 visible debris cubes spatially sample the viewer's
34,000 deterministic clutter placements; the on-screen counter retains the
full modeled block count. Set `MCMACRO_REPLAY` to render a different replay.

### One down, nine to go — golem routes through dense End debris

```powershell
manim -pqh end_crystal_routes.py EndCrystalRoutes
manim -ql -s end_crystal_routes.py EndCrystalRoutesPreview
```

An 18-second, title-free orbit for the narration from “One down, nine to go”
through “once in a while, a shot connected.” It begins with one crystal gone,
shows 21 golem arrivals on the End platform, highlights their supported rubble
routes, and mixes missed shots with seven further crystal destructions. Two
crystals remain for the next narrative beat. The small counter counts destroyed
crystals, not crystals remaining.

The island's dense deposits are an illustrative aggregation of the schematic
exporter's scatter/mound/deep-drift composition (26,000 scatter attempts, 900
mounds, 130 drifts), not the previous 950-cube sample. Grounded 4x4-block columns
merge internal faces and omit hidden side faces. Synthetic routes, arrival
times, and six-shot vignettes are cinematic compression, not a literal replay,
exact schematic export, or estimate of the probability of a shot connecting.

### Transparent Ender Dragon health overlay

```powershell
manim -pqh -t dragon_healthbar.py DragonHealthbar
```

This title-free overlay reduces the boss bar from 200/200 to 196/200 and briefly
floats a red `-4`. It is positioned at the top of a normal 16:9 frame and is
designed to be composited over footage using the rendered alpha channel.

### The waiting started again — dragon damage montage

```powershell
manim -pqh dragon_waiting_montage.py DragonWaitingMontage
```

This 29.5-second sequence covers the narration from “the waiting started again”
through “Eventually, only three health remained.” It uses the replay's exact
damage events from 226.1 million through 1.959 billion years. The established
one-billion-year beat remains at 21.25 seconds with 104/200 health; the timeline
then continues to the recorded `3 / 200` hit and holds there for one second. A
simple purple cube marked `D` holds the dragon's vulnerable
position above the exit fountain;
the compressed timeline does not invent flight between closely spaced hits. A
five-and-a-half-second rotating 3D macro-Overworld cutaway uses roughly 3,100 small region
cells to span repeated snowy plains, forests, plains, mountains, a river, swamp,
savanna, and desert areas while randomly distributed pumpkins disappear across
the entire eligible map. An unnumbered `TOTAL PUMPKINS` gauge drains with them;
the same time and health indicators remain onscreen. The depletion
composition is symbolic and does not assert an unrecorded remaining-pumpkin
count. The world is composed only from separated terrain faces—there is no large
backing slab for Cairo to depth-sort over distant tiles during the camera orbit.
Render `DragonWaitingWorldPreview` for a fast map-layout still.
