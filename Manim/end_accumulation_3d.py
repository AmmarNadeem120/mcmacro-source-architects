from manim import *
from pathlib import Path
import json
import math
import os
import numpy as np


# Render:
#   manim -pqh end_accumulation_3d.py EndAccumulation3D
#
# A quick preview is strongly recommended first:
#   manim -pql end_accumulation_3d.py EndAccumulation3D
#
# Override the replay input with:
#   $env:MCMACRO_REPLAY = "D:\path\to\replay.jsonl"


class EndAccumulation3D(ThreeDScene):
    """Rotating 3D reconstruction of the replay viewer's End accumulation."""

    BG = "#070609"
    END_STONE = "#D8CF91"
    END_STONE_DARK = "#A69B67"
    OBSIDIAN = "#21162B"
    BEDROCK = "#58525B"
    CRYSTAL = "#E8A7FF"
    ROUTE = "#D9C77E"
    TEXT = "#F4EFE2"
    MUTED = "#A69CB0"

    # The replay viewer generates 34,000 clutter placements. Rendering that
    # many individual Manim cubes is impractical, so these cubes are a spatially
    # faithful representative sample while the counter reports the full total.
    CLUTTER_VISUAL_SAMPLES = 950
    CLUTTER_SOURCE_COUNT = 34000
    WORLD_SCALE = 0.052
    HEIGHT_SCALE = 0.040
    BASE_Y = 54

    TOWERS = (
        (42, 0, 82), (32, 27, 89), (13, 40, 96), (-13, 40, 103),
        (-32, 27, 110), (-42, 0, 82), (-32, -27, 89), (-13, -40, 96),
        (13, -40, 103), (32, -27, 110),
    )

    CLUTTER_COLORS = ("#76543A", "#4D6F3E", "#6F6C67", "#C2AB6F", "#684B33")

    def construct(self):
        self.camera.background_color = self.BG
        self.load_replay()
        self.build_replay_model()

        self.set_camera_orientation(phi=66 * DEGREES, theta=-48 * DEGREES, zoom=1.08)

        year_tracker = ValueTracker(self.open_time)
        placed_tracker = ValueTracker(0)
        route_tracker = ValueTracker(0)
        status = always_redraw(
            lambda: VGroup(
                Text(
                    self.format_years(year_tracker.get_value()),
                    font="Consolas",
                    weight=BOLD,
                    font_size=19,
                    color=self.TEXT,
                ),
                Text(
                    f"{int(placed_tracker.get_value()):,} BLOCKS PLACED",
                    font="Consolas",
                    font_size=16,
                    color=self.MUTED,
                ),
                Text(
                    f"CRYSTAL ROUTES  {int(route_tracker.get_value())} / 10",
                    font="Consolas",
                    font_size=16,
                    color=self.CRYSTAL,
                ),
            ).arrange(DOWN, aligned_edge=RIGHT, buff=0.05).to_corner(UR, buff=0.28)
        )
        self.add_fixed_in_frame_mobjects(status)

        island = self.make_end_island()
        towers, crystals = self.make_towers()
        fountain = self.make_exit_fountain()
        arrival = self.make_arrival_platform()

        self.play(FadeIn(island), run_time=1.0)
        self.play(
            LaggedStart(*[GrowFromEdge(tower, OUT) for tower in towers], lag_ratio=0.045),
            FadeIn(fountain),
            FadeIn(arrival),
            run_time=1.1,
        )
        self.play(LaggedStart(*[GrowFromCenter(crystal) for crystal in crystals], lag_ratio=0.045), run_time=0.65)

        # Camera motion continues throughout accumulation, giving the viewer
        # enough parallax to read mound height and tower routes.
        self.begin_ambient_camera_rotation(rate=0.055)

        clutter_cubes = self.make_clutter_cubes()
        clutter_cursor = 0
        first_route_clutter = round(len(clutter_cubes) * 26000 / 34000)
        route_blocks = [self.make_route_blocks(i, route["required"]) for i, route in enumerate(self.routes)]

        for route_index, route in enumerate(self.routes):
            if route_index == 0:
                clutter_end = first_route_clutter
            else:
                remaining = len(clutter_cubes) - first_route_clutter
                clutter_end = first_route_clutter + round(remaining * route_index / 9)
                if route_index == 9:
                    clutter_end = len(clutter_cubes)

            new_clutter = clutter_cubes[clutter_cursor:clutter_end]
            clutter_cursor = clutter_end
            route_group = route_blocks[route_index]

            # Split each stage into small waves so the buildup reads as a
            # continuing process instead of one giant pop-in.
            wave_count = 5 if route_index == 0 else 3
            clutter_waves = self.partition(new_clutter, wave_count)
            route_waves = self.partition(list(route_group), wave_count)
            start_time = route["startTime"]
            end_time = max(start_time + 1, route["readyTime"])
            start_placed = 26000 if route_index > 0 else 0
            if route_index > 0:
                start_placed += round(8000 * (route_index - 1) / 9)
            end_placed = 26000 if route_index == 0 else 26000 + round(8000 * route_index / 9)

            for wave_index in range(wave_count):
                fraction = (wave_index + 1) / wave_count
                animations = []
                if clutter_waves[wave_index]:
                    animations.append(
                        LaggedStart(
                            *[FadeIn(block, shift=OUT * 0.08, scale=0.2) for block in clutter_waves[wave_index]],
                            lag_ratio=0.008,
                        )
                    )
                if route_waves[wave_index]:
                    animations.append(
                        LaggedStart(
                            *[FadeIn(block, shift=OUT * 0.1, scale=0.2) for block in route_waves[wave_index]],
                            lag_ratio=0.035,
                        )
                    )
                self.play(
                    *animations,
                    year_tracker.animate.set_value(interpolate(start_time, end_time, fraction)),
                    placed_tracker.animate.set_value(interpolate(start_placed, end_placed, fraction)),
                    run_time=0.38 if route_index else 0.46,
                    rate_func=linear,
                )

            self.play(
                Flash(crystals[route_index], color=self.CRYSTAL, flash_radius=0.32),
                route_tracker.animate.set_value(route_index + 1),
                run_time=0.28,
            )

        self.stop_ambient_camera_rotation()
        self.move_camera(phi=58 * DEGREES, theta=38 * DEGREES, zoom=1.22, run_time=1.4)
        self.wait(1.0)

    # ------------------------------------------------------------------
    # Replay model: ports the replay viewer's buildEndReplayCache logic.
    # ------------------------------------------------------------------
    def load_replay(self):
        default = Path(__file__).resolve().parents[1] / "MCMacro" / "replay_updated.jsonl"
        self.replay_path = Path(os.environ.get("MCMACRO_REPLAY", default))
        if not self.replay_path.exists():
            raise FileNotFoundError(f"Replay not found: {self.replay_path}")
        with self.replay_path.open("r", encoding="utf-8") as handle:
            self.rows = [json.loads(line) for line in handle if line.strip()]
        self.manifest = next(row for row in self.rows if row.get("kind") == "world_manifest")
        self.seed = int(self.manifest.get("seed", 0))

    def build_replay_model(self):
        end_open = next(
            (row for row in self.rows if row.get("event") == "end_platform_egress_opened" or row.get("stage") == "end_platform_egress_open"),
            None,
        )
        enter_end = next(
            (row for row in self.rows if row.get("event") == "life_entered_end" or row.get("stage") == "enter_end"),
            None,
        )
        self.open_time = float((end_open or enter_end or {}).get("time_years", 0))

        ready_frames = sorted(
            [row for row in self.rows if row.get("kind") == "counter_keyframe" and row.get("stage") == "crystal_route_ready"],
            key=lambda row: row.get("time_years", 0),
        )
        completions = sorted(
            [row for row in self.rows if row.get("event") == "crystal_route_completed"],
            key=lambda row: row.get("time_years", 0),
        )
        destroyed = sorted(
            [row for row in self.rows if row.get("kind") == "major_event" and row.get("event") == "end_crystal_destroyed"],
            key=lambda row: row.get("time_years", 0),
        )

        self.routes = []
        for index in range(10):
            ready = next((row for row in ready_frames if int(row.get("crystals_destroyed", -1)) == index), None)
            if ready is None and index < len(ready_frames):
                ready = ready_frames[index]
            completion = next((row for row in completions if int(row.get("value_a", 0)) == index + 1), None)
            if completion is None and index < len(completions):
                completion = completions[index]
            start_time = self.open_time if index == 0 else float(destroyed[index - 1].get("time_years", self.open_time))
            destroyed_time = float(destroyed[index].get("time_years", start_time)) if index < len(destroyed) else start_time
            inferred_ready = start_time + (destroyed_time - start_time) * 0.72
            required = max(24, int((completion or {}).get("value_b", 0) or self.route_requirement_from_note(index) or 40))
            ready_time = max(start_time, float((ready or {}).get("time_years", inferred_ready)))
            self.routes.append({"required": required, "startTime": start_time, "readyTime": ready_time})

        self.clutter_data = self.generate_viewer_clutter()

    def route_requirement_from_note(self, index):
        crystal_rows = sorted(
            [row for row in self.rows if row.get("kind") == "major_event" and row.get("event") == "end_crystal_destroyed"],
            key=lambda row: row.get("time_years", 0),
        )
        if index >= len(crystal_rows):
            return 0
        note = str(crystal_rows[index].get("note", ""))
        marker = "route_blocks="
        if marker not in note:
            return 0
        try:
            return int(note.split(marker, 1)[1].split(";", 1)[0])
        except ValueError:
            return 0

    def generate_viewer_clutter(self):
        mound_centers = []
        for i in range(900):
            angle = self.hash_unit(self.seed ^ self.imul(i + 301, 0x45D9F3B)) * TAU
            radius = 10 + math.sqrt(self.hash_unit(self.seed ^ self.imul(i + 701, 0x27D4EB2D))) * 80
            mound_centers.append((math.cos(angle) * radius, math.sin(angle) * radius))

        # Evenly sample source indices so the representative point cloud spans
        # the same deterministic 34,000-placement sequence as the viewer.
        source_indices = np.linspace(0, self.CLUTTER_SOURCE_COUNT - 1, self.CLUTTER_VISUAL_SAMPLES, dtype=int)
        clutter = []
        for source_index in source_indices:
            # np.linspace returns numpy integer scalars. Convert immediately:
            # combining one with a 64-bit Minecraft seed can otherwise force
            # NumPy into a fixed-width conversion and raise OverflowError.
            i = int(source_index)
            clustered = i % 4 == 0
            center = mound_centers[(i // 4) % len(mound_centers)] if clustered else (0, 0)
            angle = self.hash_unit(self.seed ^ self.imul(i + 1, 0x45D9F3B)) * TAU
            radius = (
                self.hash_unit(self.seed ^ self.imul(i + 17, 0x27D4EB2D)) ** 1.8 * 8
                if clustered
                else 9 + math.sqrt(self.hash_unit(self.seed ^ self.imul(i + 17, 0x27D4EB2D))) * 82
            )
            x = center[0] + math.cos(angle) * radius if clustered else math.cos(angle) * radius
            z = center[1] + math.sin(angle) * radius if clustered else math.sin(angle) * radius
            if math.hypot(x - 100, z) < 9 or math.hypot(x, z) < 8:
                continue
            h_roll = self.hash_unit(self.seed ^ self.imul(i + 101, 0x165667B1))
            height = (
                max(1, round((1 - radius / 9) * (2 + self.hash_unit(i * 313 + self.seed) * 6)))
                if clustered
                else 3 if h_roll > 0.992 else 2 if h_roll > 0.90 else 1
            )
            palette = self.hash_unit(self.seed ^ self.imul(i + 211, 0x9E3779B1))
            clutter.append((x, z, height, palette))
        return clutter

    # ------------------------------------------------------------------
    # 3D geometry
    # ------------------------------------------------------------------
    def make_end_island(self):
        # A polar Surface has a degenerate center: under Cairo's 3D depth sort,
        # those collapsed faces can become giant screen-spanning triangles.
        # Square terrain prisms are stable and more closely resemble the tiled
        # island used by the replay viewer anyway.
        terrain = VGroup()
        tile_blocks = 7
        tile_size = tile_blocks * self.WORLD_SCALE * 1.04
        terrain_colors = ("#D8CF91", "#CEC584", "#E0D79A", "#C5BA78")
        for x in range(-91, 92, tile_blocks):
            for z in range(-91, 92, tile_blocks):
                radius = math.hypot(x, z)
                theta = math.atan2(z, x)
                if radius > self.island_edge_radius(theta):
                    continue
                color_roll = self.hash_unit(x * 928371 + z * 364479 + self.seed)
                color = terrain_colors[min(3, int(color_roll * len(terrain_colors)))]
                top = (self.end_surface_height(x, z) - self.BASE_Y) * self.HEIGHT_SCALE
                tile_height = 0.12 + max(0, (91 - radius) / 91) * 0.05
                tile = Prism(
                    dimensions=[tile_size, tile_size, tile_height],
                    fill_color=color,
                    fill_opacity=1,
                    stroke_color=self.END_STONE_DARK,
                    stroke_width=0.18,
                ).move_to([
                    x * self.WORLD_SCALE,
                    z * self.WORLD_SCALE,
                    top - tile_height / 2,
                ])
                terrain.add(tile)
        return terrain

    def make_towers(self):
        towers = VGroup()
        crystals = VGroup()
        for x, z, y in self.TOWERS:
            surface_y = self.end_surface_height(x, z)
            height = max(0.35, (y - surface_y) * self.HEIGHT_SCALE)
            tower_x = x * self.WORLD_SCALE
            tower_y = z * self.WORLD_SCALE
            tower_base_z = (surface_y - self.BASE_Y) * self.HEIGHT_SCALE
            tower_top_z = tower_base_z + height
            tower = Prism(
                dimensions=[0.38, 0.38, height],
                fill_color=self.OBSIDIAN,
                fill_opacity=1,
                stroke_color="#49335B",
                stroke_width=0.6,
            ).move_to([
                tower_x,
                tower_y,
                tower_base_z + height / 2,
            ])
            cap = Prism(
                dimensions=[0.46, 0.46, 0.08],
                fill_color=self.BEDROCK,
                fill_opacity=1,
                stroke_width=0.3,
            ).move_to([tower_x, tower_y, tower_top_z + 0.04])
            # A tilted cube gives the crystal silhouette without depending on
            # optional polyhedra classes that vary across Manim releases.
            crystal = Cube(
                side_length=0.16,
                fill_color=self.CRYSTAL,
                fill_opacity=0.95,
                stroke_color=WHITE,
                stroke_width=0.5,
            ).rotate(PI / 4, axis=UP).rotate(PI / 4, axis=RIGHT)
            crystal.move_to([tower_x, tower_y, tower_top_z + 0.22])
            towers.add(VGroup(tower, cap))
            crystals.add(crystal)
        return towers, crystals

    def make_exit_fountain(self):
        ring = Torus(
            major_radius=0.34,
            minor_radius=0.07,
            color=self.BEDROCK,
            fill_color=self.BEDROCK,
            checkerboard_colors=[self.BEDROCK, self.BEDROCK],
        )
        ring.shift(OUT * ((self.end_surface_height(0, 0) - self.BASE_Y) * self.HEIGHT_SCALE + 0.06))
        return ring

    def make_arrival_platform(self):
        return Prism(
            dimensions=[0.55, 0.55, 0.12],
            fill_color=self.OBSIDIAN,
            fill_opacity=1,
            stroke_color="#584861",
            stroke_width=0.5,
        ).move_to([100 * self.WORLD_SCALE, 0, 0.06])

    def make_clutter_cubes(self):
        placements = []
        column_heights = {}
        voxel_size = self.WORLD_SCALE * 0.92
        for x, z, height, palette in self.clutter_data:
            # Endermen place blocks on Minecraft's integer voxel lattice. Each
            # replay-viewer placement is snapped to a column, then laid on top
            # of whatever this animation has already placed in that column.
            grid_x = int(round(x))
            grid_z = int(round(z))
            column = (grid_x, grid_z)
            stack_base = column_heights.get(column, 0)
            color_index = 0 if palette < 0.575 else 1 if palette < 0.765 else 2 if palette < 0.8725 else 3 if palette < 0.9475 else 4
            terrain_top = self.terrain_visual_top(grid_x, grid_z)
            placed_voxels = VGroup()
            for level in range(max(1, int(height))):
                cube = Cube(
                    side_length=voxel_size,
                    fill_color=self.CLUTTER_COLORS[color_index],
                    fill_opacity=1,
                    stroke_color="#2C261F",
                    stroke_width=0.12,
                ).move_to([
                    grid_x * self.WORLD_SCALE,
                    grid_z * self.WORLD_SCALE,
                    terrain_top + (stack_base + level + 0.5) * voxel_size,
                ])
                placed_voxels.add(cube)
            column_heights[column] = stack_base + len(placed_voxels)
            placements.append(placed_voxels)
        return placements

    def make_route_blocks(self, tower_index, required):
        x, z, tower_y = self.TOWERS[tower_index]
        angle = math.atan2(z, x)
        blocks = VGroup()
        for i in range(required):
            t = (i + 1) / required
            curl = math.sin((i + tower_index * 7) * 1.73) * (2.8 - t * 1.4)
            distance = 24 * (1 - t)
            bx = x - math.cos(angle) * distance - math.sin(angle) * curl
            bz = z - math.sin(angle) * distance + math.cos(angle) * curl
            bx = int(round(bx))
            bz = int(round(bz))
            visual_height = 1 + math.floor(t * max(3, (tower_y - 74) / 5))
            cube = Cube(side_length=self.WORLD_SCALE * 0.94, fill_color=self.ROUTE, fill_opacity=1, stroke_color="#8B7A46", stroke_width=0.2)
            cube.move_to([
                bx * self.WORLD_SCALE,
                bz * self.WORLD_SCALE,
                self.terrain_visual_top(bx, bz) + (visual_height + 0.5) * self.WORLD_SCALE,
            ])
            blocks.add(cube)
        return blocks

    # ------------------------------------------------------------------
    # Deterministic replay-viewer helpers
    # ------------------------------------------------------------------
    def end_surface_height(self, x, z):
        radius = math.hypot(x, z)
        rough = (self.hash_unit(int((x + 173) * 73856093) ^ int((z - 91) * 19349663) ^ self.seed) - 0.5) * 7
        broad = math.sin((x + (self.seed & 31)) * 0.075) * 4 + math.cos((z - (self.seed & 63)) * 0.061) * 3
        return 78 - radius * 0.20 + broad + rough

    def island_edge_radius(self, theta):
        # The viewer tests integer cells against 91 blocks plus deterministic
        # radial noise. Sampling the same field around the rim preserves that
        # irregular silhouette without constructing thousands of tile meshes.
        x = round(math.cos(theta) * 91)
        z = round(math.sin(theta) * 91)
        noise = (self.hash_unit(x * 928371 + z * 364479 + self.seed) - 0.5) * 14
        return 91 + noise

    def terrain_visual_top(self, x, z):
        """Height of the rendered seven-block terrain tile below a voxel."""
        tile_blocks = 7
        tile_x = -91 + round((x + 91) / tile_blocks) * tile_blocks
        tile_z = -91 + round((z + 91) / tile_blocks) * tile_blocks
        return (self.end_surface_height(tile_x, tile_z) - self.BASE_Y) * self.HEIGHT_SCALE

    @staticmethod
    def imul(a, b):
        value = (int(a) * int(b)) & 0xFFFFFFFF
        return value - 0x100000000 if value & 0x80000000 else value

    @staticmethod
    def hash_unit(value):
        # Exact unsigned 32-bit port of the replay viewer's hashUnit().
        x = int(value) & 0xFFFFFFFF
        x ^= x >> 16
        x = (x * 0x7FEB352D) & 0xFFFFFFFF
        x ^= x >> 15
        x = (x * 0x846CA68B) & 0xFFFFFFFF
        x ^= x >> 16
        return x / 0xFFFFFFFF

    @staticmethod
    def partition(items, count):
        items = list(items)
        return [items[round(len(items) * i / count):round(len(items) * (i + 1) / count)] for i in range(count)]

    @staticmethod
    def format_years(years):
        if years < 1_000:
            return f"{years:,.0f} YEARS"
        if years < 1_000_000:
            return f"{years / 1_000:.1f}K YEARS"
        if years < 1_000_000_000:
            return f"{years / 1_000_000:.1f}M YEARS"
        return f"{years / 1_000_000_000:.2f}B YEARS"
