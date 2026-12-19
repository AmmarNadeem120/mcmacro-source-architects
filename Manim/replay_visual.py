from manim import *
from pathlib import Path
import json
import math
import os
import re


# Render from this folder:
#   manim -pqh replay_visual.py ReplayVisual
#
# Override the input file if needed:
#   $env:MCMACRO_REPLAY = "D:\path\to\another_replay.jsonl"
#   manim -pqh replay_visual.py ReplayVisual
#   manim -pqh replay_visual.py ReplayTimeline


class ReplayVisual(Scene):
    """A compact, data-driven visualization of an MCMacro JSONL replay."""

    BG = "#080B12"
    WHITE = "#F4F7FB"
    MUTED = "#718096"
    GOLD = "#FFCA58"
    RED = "#FF647C"
    CYAN = "#54D9FF"
    GREEN = "#75F0A0"
    PURPLE = "#B48CFA"
    MAX_GOLEM_EVENTS = 600
    GOLEM_WAVE_SIZE = 50

    BIOME_COLORS = {
        "ocean": "#2E607A",
        "forest": "#356747",
        "dark_oak_forest": "#274D38",
        "plains": "#78A963",
        "snowy_plains": "#D8E7ED",
        "desert": "#C9AD68",
        "swamp": "#566B4C",
        "mountains": "#6E7780",
        "cave": "#4A4554",
    }

    def construct(self):
        self.camera.background_color = self.BG
        self.load_replay()
        self.overworld_sequence()
        self.end_sequence()

    def load_replay(self):
        default = Path(__file__).resolve().parents[1] / "MCMacro" / "replay_updated.jsonl"
        self.replay_path = Path(os.environ.get("MCMACRO_REPLAY", default))
        if not self.replay_path.exists():
            raise FileNotFoundError(f"Replay not found: {self.replay_path}")

        with self.replay_path.open("r", encoding="utf-8") as handle:
            self.rows = [json.loads(line) for line in handle if line.strip()]

        self.manifest = next(row for row in self.rows if row.get("kind") == "world_manifest")
        self.major = [row for row in self.rows if row.get("kind") == "major_event"]
        self.resources = [row for row in self.rows if row.get("kind") == "resource_event"]
        self.keyframes = [row for row in self.rows if row.get("kind") == "counter_keyframe"]
        self.major_by_name = {}
        for row in self.major:
            self.major_by_name.setdefault(row["event"], []).append(row)

    # ------------------------------------------------------------------
    # OVERWORLD — macro map, aggregate traffic, stronghold route, portal.
    # ------------------------------------------------------------------
    def overworld_sequence(self):
        world, mapper = self.make_world_map()
        self.world_mapper = mapper

        seed_text = Text(
            f"SEED {self.manifest['seed']}",
            font="Consolas",
            font_size=17,
            color=self.MUTED,
        ).to_corner(UL, buff=0.35)
        year_tracker = ValueTracker(0)
        year = always_redraw(
            lambda: self.year_readout(year_tracker.get_value()).to_corner(UR, buff=0.35)
        )

        self.play(FadeIn(world, lag_ratio=0.0005), FadeIn(seed_text), FadeIn(year), run_time=0.9)

        first_pumpkin = self.major_by_name["first_carved_pumpkin_picked_up"][0]
        first_tnt = self.major_by_name["first_tnt_picked_up"][0]
        first_golem = self.major_by_name["first_snow_golem_created"][0]
        blast = self.major_by_name["first_stronghold_route_blast"][0]
        route_done = self.major_by_name["stronghold_route_completed"][0]
        entered_end = self.major_by_name["life_entered_end"][0]

        pumpkin = self.event_pin(first_pumpkin, "P", self.GOLD, mapper)
        tnt = self.event_pin(first_tnt, "T", self.RED, mapper)
        self.play(
            GrowFromCenter(pumpkin),
            year_tracker.animate.set_value(first_tnt["time_years"]),
            run_time=0.45,
            rate_func=linear,
        )
        self.play(GrowFromCenter(tnt), run_time=0.35)

        golem_pin = self.event_pin(first_golem, "G", self.CYAN, mapper, size=0.25)
        golem_label = self.small_label("FIRST SNOW GOLEM", golem_pin, self.CYAN)
        self.play(
            year_tracker.animate.set_value(first_golem["time_years"]),
            GrowFromCenter(golem_pin),
            FadeIn(golem_label, shift=UP * 0.1),
            run_time=0.55,
            rate_func=linear,
        )
        self.play(Flash(golem_pin, color=self.CYAN, flash_radius=0.5), run_time=0.35)

        # Follow the first success with several rapid waves drawn from actual
        # created_regional_snow_golem rows. Gold pumpkin squares travel from
        # recorded origin nodes, turn cyan at their destination, and burst.
        # Keep this cascade strictly before the first stronghold blast. There
        # are 513 qualifying events in this replay, so it still reads as a
        # massive swarm without advancing beyond a milestone shown afterward.
        golem_rows = sorted(
            [
                row for row in self.resources
                if row.get("event") == "created_regional_snow_golem"
                and row.get("from_node") in mapper["node_positions"]
                and row.get("to_node") in mapper["node_positions"]
                and row.get("time_years", 0) <= blast["time_years"]
            ],
            key=lambda row: row.get("time_years", 0),
        )[:self.MAX_GOLEM_EVENTS]
        self.play(FadeOut(golem_label), run_time=0.15)
        for wave_start in range(0, len(golem_rows), self.GOLEM_WAVE_SIZE):
            wave = golem_rows[wave_start:wave_start + self.GOLEM_WAVE_SIZE]
            pumpkins = VGroup()
            targets = []
            for row in wave:
                start = mapper["node_positions"][row["from_node"]]
                destination = mapper["node_positions"][row["to_node"]]
                pumpkin_dot = Square(
                    0.05,
                    fill_color=self.GOLD,
                    fill_opacity=1,
                    stroke_color=self.WHITE,
                    stroke_width=0.5,
                ).move_to(start)
                pumpkins.add(pumpkin_dot)
                targets.append(destination)

            self.play(
                LaggedStart(*[FadeIn(p, scale=0.2) for p in pumpkins], lag_ratio=0.015),
                run_time=0.09,
            )
            latest_time = wave[-1].get("time_years", first_golem["time_years"])
            self.play(
                *[pumpkin.animate.move_to(destination) for pumpkin, destination in zip(pumpkins, targets)],
                year_tracker.animate.set_value(latest_time),
                run_time=0.18,
                rate_func=linear,
            )
            cyan_targets = VGroup(*[
                Square(0.065, fill_color=self.CYAN, fill_opacity=1, stroke_color=self.WHITE, stroke_width=0.5).move_to(destination)
                for destination in targets
            ])
            self.play(
                *[Transform(pumpkin, target) for pumpkin, target in zip(pumpkins, cyan_targets)],
                run_time=0.09,
            )
            self.play(
                LaggedStart(*[Flash(p, color=self.CYAN, flash_radius=0.14, line_length=0.05) for p in pumpkins], lag_ratio=0.003),
                FadeOut(pumpkins),
                run_time=0.12,
            )

        stronghold_pos = mapper["point"](blast["x"], blast["z"])
        stronghold = self.stronghold_icon().move_to(stronghold_pos)
        self.play(FadeOut(golem_pin), FadeIn(stronghold, scale=0.5), run_time=0.35)

        segments = VGroup(*[
            Line(LEFT * 0.26, RIGHT * 0.26, color=self.MUTED, stroke_width=7)
            for _ in range(3)
        ]).arrange(DOWN, buff=0.12).next_to(stronghold, RIGHT, buff=0.16)
        self.play(FadeIn(segments), run_time=0.25)
        for index in range(3):
            target_time = blast["time_years"] if index == 0 else route_done["time_years"]
            burst = self.explosion(stronghold_pos + RIGHT * (index - 1) * 0.1)
            self.play(
                year_tracker.animate.set_value(target_time),
                FadeIn(burst, scale=0.2),
                segments[index].animate.set_color(self.GOLD),
                run_time=0.32,
                rate_func=linear,
            )
            self.play(FadeOut(burst, scale=1.5), run_time=0.16)

        portal = self.portal_icon().move_to(stronghold_pos).scale(0.75)
        self.play(
            year_tracker.animate.set_value(entered_end["time_years"]),
            Transform(stronghold, portal),
            FadeOut(segments),
            FadeOut(pumpkin),
            FadeOut(tnt),
            run_time=0.55,
            rate_func=linear,
        )
        self.play(
            world.animate.scale(0.04).move_to(stronghold_pos).set_opacity(0),
            FadeOut(seed_text),
            portal.animate.scale(7).move_to(ORIGIN),
            run_time=0.8,
        )
        self.play(FadeOut(portal), FadeOut(year), run_time=0.25)

    # ------------------------------------------------------------------
    # END — platform, towers, ten crystals, dragon health.
    # ------------------------------------------------------------------
    def end_sequence(self):
        end_bg = Circle(radius=3.25, fill_color="#171522", fill_opacity=1, stroke_color="#342B48", stroke_width=3)
        island = VGroup(*[
            Polygon(
                *[
                    np.array([
                        math.cos(angle) * radius,
                        math.sin(angle) * radius * 0.62,
                        0,
                    ])
                    for angle in np.linspace(0, TAU, 18, endpoint=False)
                ],
                fill_color="#5A5162",
                fill_opacity=1,
                stroke_color="#80728A",
                stroke_width=1.5,
            )
            for radius in [2.15, 1.82]
        ])
        island[1].set_fill("#71666F").shift(UP * 0.05)

        end_label = Text("THE END", font="Consolas", weight=BOLD, font_size=24, color=self.PURPLE).to_corner(UL, buff=0.4)
        year_tracker = ValueTracker(self.major_by_name["life_entered_end"][0]["time_years"])
        year = always_redraw(
            lambda: self.year_readout(year_tracker.get_value()).to_corner(UR, buff=0.35)
        )
        self.play(FadeIn(end_bg), FadeIn(island, scale=0.7), FadeIn(end_label), FadeIn(year), run_time=0.65)

        crystal_events = self.major_by_name["end_crystal_destroyed"]
        towers = VGroup()
        crystals = VGroup()
        for event in crystal_events:
            pos = np.array([event["x"] / 18.5, event["z"] / 27.0, 0])
            tower_height = 0.35 + (event["y"] - 82) / 55.0
            tower = RoundedRectangle(
                width=0.3,
                height=tower_height,
                corner_radius=0.04,
                fill_color="#282530",
                fill_opacity=1,
                stroke_color="#4E4757",
                stroke_width=1,
            ).move_to(pos)
            crystal = Square(
                side_length=0.22,
                fill_color=self.PURPLE,
                fill_opacity=1,
                stroke_color=self.WHITE,
                stroke_width=1.2,
            ).rotate(PI / 4)
            crystal.move_to(tower.get_top() + UP * 0.08)
            towers.add(tower)
            crystals.add(crystal)

        self.play(LaggedStart(*[GrowFromEdge(tower, DOWN) for tower in towers], lag_ratio=0.035), run_time=0.65)
        self.play(LaggedStart(*[GrowFromCenter(c) for c in crystals], lag_ratio=0.035), run_time=0.45)

        crystal_counter = Text("0 / 10", font="Consolas", weight=BOLD, font_size=24, color=self.PURPLE).to_edge(DOWN, buff=0.42)
        self.play(FadeIn(crystal_counter), run_time=0.2)

        for index, event in enumerate(crystal_events):
            route = DashedLine(ORIGIN, crystals[index].get_center(), dash_length=0.08, color=self.CYAN, stroke_width=2)
            next_counter = Text(f"{index + 1} / 10", font="Consolas", weight=BOLD, font_size=24, color=self.PURPLE).move_to(crystal_counter)
            self.play(
                Create(route),
                year_tracker.animate.set_value(event["time_years"]),
                run_time=0.14,
                rate_func=linear,
            )
            self.play(
                Flash(crystals[index], color=self.WHITE, flash_radius=0.32, line_length=0.12),
                FadeOut(crystals[index], scale=1.8),
                FadeOut(route),
                Transform(crystal_counter, next_counter),
                run_time=0.2,
            )

        self.play(FadeOut(crystal_counter), run_time=0.2)

        dragon = self.dragon_icon().move_to(UP * 0.15)
        bar_bg = RoundedRectangle(width=5.5, height=0.32, corner_radius=0.1, fill_color="#301A25", fill_opacity=1, stroke_width=0)
        bar = Rectangle(width=5.5, height=0.25, fill_color=self.RED, fill_opacity=1, stroke_width=0).align_to(bar_bg, LEFT).move_to(bar_bg)
        health = VGroup(bar_bg, bar).to_edge(DOWN, buff=0.42)
        self.play(FadeIn(dragon, scale=0.5), FadeIn(health), run_time=0.45)

        first_damage = self.major_by_name["first_dragon_damage"][0]
        killed = self.major_by_name["dragon_killed"][0]
        damage_keyframes = [row for row in self.keyframes if row.get("dragon_health", 200) < 200]
        sample_health = [196, 150, 100, 50, 0]
        sample_times = [first_damage["time_years"]]
        for target in sample_health[1:-1]:
            nearest = min(damage_keyframes, key=lambda row: abs(row.get("dragon_health", 200) - target), default=None)
            sample_times.append(nearest["time_years"] if nearest else killed["time_years"] * (200 - target) / 200)
        sample_times.append(killed["time_years"])

        for hp, event_time in zip(sample_health, sample_times):
            new_width = 5.5 * hp / 200
            if new_width > 0:
                new_bar = Rectangle(width=new_width, height=0.25, fill_color=self.RED, fill_opacity=1, stroke_width=0)
                new_bar.move_to(bar_bg.get_left() + RIGHT * new_width / 2)
                bar_animation = Transform(bar, new_bar)
            else:
                bar_animation = FadeOut(bar)
            burst = self.explosion(dragon.get_center()).scale(0.75)
            self.play(
                bar_animation,
                year_tracker.animate.set_value(event_time),
                FadeIn(burst, scale=0.2),
                dragon.animate.shift(RIGHT * 0.08 if hp % 100 else LEFT * 0.08),
                run_time=0.28,
                rate_func=linear,
            )
            self.play(FadeOut(burst, scale=1.5), run_time=0.12)

        final = VGroup(
            Text("DRAGON DEFEATED", font="Consolas", weight=BOLD, font_size=38, color=self.GOLD),
            Text(self.format_years(killed["time_years"]), font="Consolas", font_size=23, color=self.WHITE),
        ).arrange(DOWN, buff=0.18).move_to(ORIGIN)
        self.play(
            FadeOut(dragon, scale=1.5),
            FadeOut(health),
            FadeOut(towers),
            FadeOut(island),
            FadeOut(end_bg),
            FadeOut(end_label),
            FadeOut(year),
            FadeIn(final, scale=0.75),
            run_time=0.75,
        )
        self.wait(0.8)

    # ------------------------------------------------------------------
    # Drawing helpers
    # ------------------------------------------------------------------
    def make_world_map(self):
        nodes = [node for node in self.manifest["nodes"] if node.get("resolution") != "far"]
        min_x = min(node["x"] for node in nodes)
        max_x = max(node["x"] for node in nodes)
        min_z = min(node["z"] for node in nodes)
        max_z = max(node["z"] for node in nodes)
        # Preserve the replay coordinate system's native aspect ratio. The old
        # fixed 11.1x5.9 projection visibly stretched this nearly square world.
        x_range = max(1, max_x - min_x)
        z_range = max(1, max_z - min_z)
        map_scale = 6.0 / max(x_range, z_range)
        width = x_range * map_scale
        height = z_range * map_scale

        def point(x, z):
            px = -width / 2 + (x - min_x) * map_scale
            py = height / 2 - (z - min_z) * map_scale
            return np.array([px, py, 0])

        cells = VGroup()
        node_positions = {}
        for node in nodes:
            span = node.get("span_blocks", self.manifest.get("macro_node_span_blocks", 1000))
            side = max(0.012, min(0.22, span * map_scale))
            cell = Square(
                side_length=side,
                fill_color=self.BIOME_COLORS.get(node.get("type"), "#59636D"),
                fill_opacity=0.95,
                stroke_color="#111821",
                stroke_width=0.25,
            ).move_to(point(node["x"], node["z"]))
            cells.add(cell)
            node_positions[node["id"]] = cell.get_center()

        frame = RoundedRectangle(width=width + 0.25, height=height + 0.25, corner_radius=0.08, stroke_color="#344154", stroke_width=1.5)
        return VGroup(cells, frame), {"point": point, "node_positions": node_positions}

    def event_pin(self, event, symbol, color, mapper, size=0.22):
        pos = mapper["point"](event.get("x", 0), event.get("z", 0))
        pos[0] = np.clip(pos[0], -5.55, 5.55)
        pos[1] = np.clip(pos[1], -2.95, 2.95)
        body = Square(size, fill_color=color, fill_opacity=1, stroke_color=self.WHITE, stroke_width=1)
        text = Text(symbol, font="Consolas", weight=BOLD, font_size=max(10, int(size * 55)), color=self.BG).move_to(body)
        return VGroup(body, text).move_to(pos)

    def small_label(self, text, target, color):
        label = Text(text, font="Consolas", weight=BOLD, font_size=16, color=color)
        label.next_to(target, UP, buff=0.12)
        return label

    def year_readout(self, years):
        return Text(self.format_years(years), font="Consolas", weight=BOLD, font_size=20, color=self.WHITE)

    def format_years(self, years):
        if years < 1:
            return "< 1 YEAR"
        if years < 1_000:
            return f"{years:,.0f} YEARS"
        if years < 1_000_000:
            return f"{years / 1_000:.1f}K YEARS"
        if years < 1_000_000_000:
            return f"{years / 1_000_000:.1f}M YEARS"
        return f"{years / 1_000_000_000:.2f}B YEARS"

    def stronghold_icon(self):
        outer = Square(0.42, fill_color="#777C8A", fill_opacity=1, stroke_color=self.WHITE, stroke_width=1.2)
        inner = Square(0.18, fill_color=self.BG, fill_opacity=1, stroke_width=0)
        return VGroup(outer, inner)

    def portal_icon(self):
        outer = RoundedRectangle(width=0.8, height=0.55, corner_radius=0.08, fill_color="#25202E", fill_opacity=1, stroke_color=self.PURPLE, stroke_width=4)
        inner = Rectangle(width=0.54, height=0.3, fill_color="#17111F", fill_opacity=1, stroke_width=0)
        stars = VGroup(*[
            Dot(radius=0.018, color=self.PURPLE).move_to(inner.get_center() + np.array([math.cos(i) * 0.2, math.sin(i * 1.7) * 0.1, 0]))
            for i in range(7)
        ])
        return VGroup(outer, inner, stars)

    def explosion(self, center):
        rays = VGroup()
        for index in range(10):
            angle = TAU * index / 10
            ray = Line(
                center + np.array([math.cos(angle), math.sin(angle), 0]) * 0.08,
                center + np.array([math.cos(angle), math.sin(angle), 0]) * 0.38,
                color=self.GOLD if index % 2 else self.RED,
                stroke_width=4,
            )
            rays.add(ray)
        return rays

    def dragon_icon(self):
        body = Polygon(
            LEFT * 0.45,
            UP * 0.2,
            RIGHT * 0.45,
            DOWN * 0.18,
            fill_color="#231B2E",
            fill_opacity=1,
            stroke_color=self.PURPLE,
            stroke_width=2,
        )
        wings = VGroup(
            Polygon(LEFT * 0.15, LEFT * 1.0 + UP * 0.55, LEFT * 0.72 + DOWN * 0.05, fill_color="#39264B", fill_opacity=1, stroke_color=self.PURPLE),
            Polygon(RIGHT * 0.15, RIGHT * 1.0 + UP * 0.55, RIGHT * 0.72 + DOWN * 0.05, fill_color="#39264B", fill_opacity=1, stroke_color=self.PURPLE),
        )
        eyes = VGroup(Dot(radius=0.035, color=self.PURPLE).shift(LEFT * 0.12), Dot(radius=0.035, color=self.PURPLE).shift(RIGHT * 0.12))
        return VGroup(wings, body, eyes)


class ReplayTimeline(ReplayVisual):
    """A standalone progress bar of the major causal-chain milestones."""

    GROUP_WINDOW_YEARS = 300
    MILESTONE_HOLD_SECONDS = 0.55
    SHOW_TITLE = True
    PERSISTENT_REFERENCE = None
    LABEL_LANES = (1.55, -1.2, 2.45, -2.1)
    DISPLAY_YEAR_OVERRIDES = {
        "first_carved_pumpkin_picked_up": 1,
        "first_tnt_picked_up": 1,
    }

    EVENT_SPECS = (
        ("first_carved_pumpkin_picked_up", "First pumpkin pickup", "GOLD"),
        ("first_tnt_picked_up", "First TNT pickup", "RED"),
        ("first_snow_golem_created", "First snow golem", "CYAN"),
        ("life_entered_end", "End-side route opened", "PURPLE"),
        ("first_end_crystal_reachable", "First crystal reachable", "CYAN"),
        ("first_dragon_damage", "First dragon damage", "RED"),
        ("dragon_killed", "Dragon killed", "GREEN"),
    )

    def construct(self):
        self.camera.background_color = self.BG
        self.load_replay()
        milestones = self.timeline_milestones()
        if not milestones:
            raise ValueError("Replay contains no supported timeline milestones")

        title = None
        if self.SHOW_TITLE:
            title = Text(
                "SIMULATION TIMELINE",
                font="Consolas",
                weight=BOLD,
                font_size=28,
                color=self.WHITE,
            ).to_edge(UP, buff=0.45)

        left_x, right_x, bar_y = -6.1, 6.1, -0.15

        def event_x(years, visible_end_year):
            progress = max(0, years) / max(visible_end_year, 1)
            return interpolate(left_x, right_x, progress)

        track = Line(
            [left_x, bar_y, 0],
            [right_x, bar_y, 0],
            color="#303846",
            stroke_width=10,
        )
        completed = Line(
            [left_x, bar_y, 0],
            [left_x, bar_y, 0],
            color=self.GOLD,
            stroke_width=10,
        )
        cursor = Dot([left_x, bar_y, 0], radius=0.085, color=self.WHITE)
        start_year = Text("0 YEARS", font="Consolas", font_size=12, color=self.MUTED)
        start_year.next_to(track.get_start(), DOWN, buff=0.22).align_to(track, LEFT)
        end_year = Text(self.format_years(milestones[0][1]), font="Consolas", font_size=12, color=self.MUTED)
        end_year.next_to(track.get_end(), DOWN, buff=0.22).align_to(track, RIGHT)

        opening = [Create(track), FadeIn(start_year), FadeIn(end_year)]
        if title is not None:
            opening.insert(0, FadeIn(title))
        self.play(*opening, run_time=0.7)
        self.add(completed, cursor)

        lanes = self.LABEL_LANES
        displayed = []
        persistent_reference_added = False
        for index, (label, years, color) in enumerate(milestones):
            if index > 0:
                previous_year = milestones[index - 1][1]
                stretch_animations = []
                for entry in displayed:
                    new_x = event_x(entry["years"], years)
                    stem_end_y = entry["lane_y"] - 0.34 if entry["lane_y"] > bar_y else entry["lane_y"] + 0.34
                    target_stem = Line(
                        [new_x, bar_y, 0],
                        [new_x, stem_end_y, 0],
                        color=entry["color"],
                        stroke_width=1.5,
                    )
                    stretch_animations.extend([
                        entry["marker"].animate.move_to([new_x, bar_y, 0]),
                        Transform(entry["stem"], target_stem),
                        entry["annotation"].animate.move_to([
                            max(-5.9, min(5.9, new_x)),
                            entry["lane_y"],
                            0,
                        ]),
                    ])
                    entry["x"] = new_x

                reference_entry = None
                reference = self.PERSISTENT_REFERENCE
                if (
                    reference is not None
                    and not persistent_reference_added
                    and label == reference["trigger_label"]
                ):
                    reference_x = event_x(reference["years"], years)
                    reference_lane_y = reference["lane_y"]
                    reference_color = reference["color"]
                    reference_marker = Dot(
                        [reference_x, bar_y, 0], radius=0.09, color=reference_color
                    )
                    reference_stem = Line(
                        [reference_x, bar_y, 0],
                        [reference_x, reference_lane_y - 0.34, 0],
                        color=reference_color,
                        stroke_width=1.5,
                    )
                    reference_label = Text(
                        reference["label"].upper(), font="Consolas", weight=BOLD,
                        font_size=13, color=reference_color,
                    )
                    reference_year = Text(
                        self.format_years(reference["years"]), font="Consolas",
                        font_size=11, color=self.WHITE,
                    )
                    reference_annotation = VGroup(reference_label, reference_year).arrange(DOWN, buff=0.06)
                    if reference_annotation.width > 2.25:
                        reference_annotation.scale_to_fit_width(2.25)
                    reference_annotation.move_to([
                        max(-5.9, min(5.9, reference_x)), reference_lane_y, 0
                    ])
                    stretch_animations.extend([
                        FadeIn(reference_marker),
                        Create(reference_stem),
                        FadeIn(reference_annotation),
                    ])
                    reference_entry = {
                        "years": reference["years"],
                        "color": reference_color,
                        "lane_y": reference_lane_y,
                        "x": reference_x,
                        "marker": reference_marker,
                        "stem": reference_stem,
                        "annotation": reference_annotation,
                    }

                previous_x = event_x(previous_year, years)
                compressed_progress = Line(
                    [left_x, bar_y, 0],
                    [previous_x, bar_y, 0],
                    color=self.GOLD,
                    stroke_width=10,
                )
                next_end_year = Text(
                    self.format_years(years),
                    font="Consolas",
                    font_size=12,
                    color=self.MUTED,
                )
                next_end_year.next_to(track.get_end(), DOWN, buff=0.22).align_to(track, RIGHT)
                self.play(
                    *stretch_animations,
                    Transform(completed, compressed_progress),
                    cursor.animate.move_to([previous_x, bar_y, 0]),
                    Transform(end_year, next_end_year),
                    run_time=0.65,
                    rate_func=smooth,
                )
                if reference_entry is not None:
                    displayed.append(reference_entry)
                    persistent_reference_added = True

            x = right_x
            lane_y = lanes[index % len(lanes)]
            marker = Dot([x, bar_y, 0], radius=0.09, color=color)
            stem_end_y = lane_y - 0.34 if lane_y > bar_y else lane_y + 0.34
            stem = Line(
                [x, bar_y, 0],
                [x, stem_end_y, 0],
                color=color,
                stroke_width=1.5,
            )
            label_text = Text(label.upper(), font="Consolas", weight=BOLD, font_size=13, color=color)
            year_text = Text(self.format_years(years), font="Consolas", font_size=11, color=self.WHITE)
            annotation = VGroup(label_text, year_text).arrange(DOWN, buff=0.06)
            if annotation.width > 2.25:
                annotation.scale_to_fit_width(2.25)
            annotation.move_to([max(-5.9, min(5.9, x)), lane_y, 0])

            next_completed = Line(
                [left_x, bar_y, 0],
                [right_x, bar_y, 0],
                color=self.GOLD,
                stroke_width=10,
            )
            previous_year = milestones[index - 1][1] if index else 0
            interval_share = (years - previous_year) / max(years, 1)
            self.play(
                Transform(completed, next_completed),
                cursor.animate.move_to([right_x, bar_y, 0]),
                run_time=0.35 + 1.15 * interval_share,
                rate_func=smooth,
            )
            self.play(
                GrowFromCenter(marker),
                Create(stem),
                FadeIn(annotation, shift=DOWN * 0.08 if lane_y > bar_y else UP * 0.08),
                run_time=0.22,
            )
            self.play(
                Flash(
                    marker,
                    color=color,
                    flash_radius=0.34,
                    line_length=0.12,
                    num_lines=10,
                ),
                run_time=0.32,
            )
            self.wait(self.MILESTONE_HOLD_SECONDS)
            displayed.append({
                "years": years,
                "color": color,
                "lane_y": lane_y,
                "x": x,
                "marker": marker,
                "stem": stem,
                "annotation": annotation,
            })

        self.play(Flash(cursor, color=self.WHITE, flash_radius=0.32), run_time=0.35)
        self.wait(1.5)

    def timeline_milestones(self):
        milestones = []

        def add_major(event_name, label, color_name, occurrence="first"):
            rows = sorted(self.major_by_name.get(event_name, []), key=lambda row: row.get("time_years", 0))
            if not rows:
                return
            row = rows[-1] if occurrence == "last" else rows[0]
            display_year = self.DISPLAY_YEAR_OVERRIDES.get(
                event_name,
                float(row.get("time_years", 0)),
            )
            milestones.append((label, display_year, getattr(self, color_name)))

        for event_name, label, color_name in self.EVENT_SPECS[:3]:
            add_major(event_name, label, color_name)

        # Resource rows carry the exact timestamp for each useful explosion.
        # Some replays only emit a counter keyframe when the route reaches 3/3,
        # so counter transitions are strictly a compatibility fallback.
        route_events = sorted(
            [
                row for row in self.resources
                if int(row.get("route_segments_opened", 0) or 0) > 0
            ],
            key=lambda row: row.get("time_years", 0),
        )
        keyframes = sorted(self.keyframes, key=lambda row: row.get("time_years", 0))
        for segment in range(1, 4):
            row = next(
                (
                    event for event in route_events
                    if int(event.get("route_segments_opened", 0) or 0) == segment
                ),
                None,
            )
            if row is None:
                row = next(
                    (frame for frame in keyframes if frame.get("route_segments_opened", 0) >= segment),
                    None,
                )
            if row:
                milestones.append((f"Route explosion {segment}", float(row.get("time_years", 0)), self.GOLD))

        for event_name, label, color_name in self.EVENT_SPECS[3:5]:
            add_major(event_name, label, color_name)

        crystal_rows = sorted(self.major_by_name.get("end_crystal_destroyed", []), key=lambda row: row.get("time_years", 0))
        if crystal_rows:
            milestones.append(("First crystal broken", float(crystal_rows[0].get("time_years", 0)), self.PURPLE))
            if len(crystal_rows) > 1:
                milestones.append(("All crystals broken", float(crystal_rows[-1].get("time_years", 0)), self.PURPLE))

        for event_name, label, color_name in self.EVENT_SPECS[5:]:
            add_major(event_name, label, color_name)

        # Preserve causal order and collapse exact duplicate label/time rows.
        unique = {}
        for label, years, color in milestones:
            unique[(label, years)] = (label, years, color)
        ordered = sorted(unique.values(), key=lambda item: item[1])
        return self.group_nearby_milestones(ordered)

    def group_nearby_milestones(self, milestones):
        """Collapse tightly spaced events into one legible timeline marker."""
        groups = []
        for milestone in milestones:
            if not groups or milestone[1] - groups[-1][-1][1] > self.GROUP_WINDOW_YEARS:
                groups.append([milestone])
            else:
                groups[-1].append(milestone)

        collapsed = []
        for group in groups:
            if len(group) == 1:
                collapsed.append(group[0])
                continue

            labels = [item[0] for item in group]
            route_numbers = [
                label.removeprefix("Route explosion ")
                for label in labels
                if label.startswith("Route explosion ")
            ]
            if len(route_numbers) == len(labels):
                label = f"Route explosions {' + '.join(route_numbers)}"
            else:
                label = " + ".join(labels)

            # The marker represents the point at which every event in the
            # cluster has happened, so it uses the final event's timestamp.
            years = group[-1][1]
            colors = {item[2] for item in group}
            color = group[-1][2] if len(colors) == 1 else self.WHITE
            collapsed.append((label, years, color))

        return collapsed


class ReplayTimelineCompact(ReplayTimeline):
    """Title-free timeline with close labels and a route-pumpkin milestone."""

    SHOW_TITLE = False
    LABEL_LANES = (0.62, 1.08, 1.54, 2.00)
    PERSISTENT_REFERENCE = {
        "trigger_label": "Route explosion 1",
        "label": "Recorded Human History",
        "years": 5000.0,
        "color": ReplayVisual.CYAN,
        "lane_y": 0.35,
    }

    def timeline_milestones(self):
        milestones = super().timeline_milestones()
        milestones = [
            milestone for milestone in milestones
            if milestone[0] != "First snow golem"
        ]
        milestones.append(("First route pumpkin picked up", 34377.0, self.GOLD))
        return sorted(milestones, key=lambda item: item[1])


class HumanHistoryComparison(ReplayVisual):
    """Compare recorded human history with 34,777 simulated years."""

    HUMAN_HISTORY_YEARS = 5000
    SIM_YEARS = 34777

    def construct(self):
        self.camera.background_color = self.BG

        title = Text(
            "34,777 YEARS IN THE SIM",
            font="Consolas",
            weight=BOLD,
            font_size=38,
            color=self.WHITE,
        ).to_edge(UP, buff=0.52)
        subtitle = Text(
            "compared with recorded human history",
            font="Consolas",
            font_size=21,
            color=self.MUTED,
        ).next_to(title, DOWN, buff=0.14)

        left_x, right_x, y = -5.8, 5.8, -0.15
        full_width = right_x - left_x

        baseline = Line(
            [left_x, y, 0],
            [right_x, y, 0],
            color="#303846",
            stroke_width=14,
        )
        progress = Line(
            [left_x, y, 0],
            [left_x, y, 0],
            color=self.GOLD,
            stroke_width=14,
        )
        cursor = Dot([left_x, y, 0], radius=0.11, color=self.WHITE)

        zero = Text("0", font="Consolas", font_size=16, color=self.MUTED)
        zero.next_to(baseline.get_start(), DOWN, buff=0.28)
        sim_end = Text("34,777 YEARS", font="Consolas", weight=BOLD, font_size=18, color=self.GOLD)
        sim_end.next_to(baseline.get_end(), DOWN, buff=0.28)

        human_fraction = self.HUMAN_HISTORY_YEARS / self.SIM_YEARS
        human_x = left_x + full_width * human_fraction
        human_marker = Line(
            [right_x, y - 0.18, 0],
            [right_x, y + 0.62, 0],
            color=self.CYAN,
            stroke_width=4,
        )
        human_label = VGroup(
            Text("RECORDED HUMAN HISTORY", font="Consolas", weight=BOLD, font_size=20, color=self.CYAN),
            Text("~5,000 YEARS", font="Consolas", font_size=17, color=self.WHITE),
        ).arrange(DOWN, buff=0.08)
        human_label.next_to(human_marker, UP, buff=0.15).align_to(human_marker, RIGHT)

        year_tracker = ValueTracker(0)
        counter = always_redraw(
            lambda: Text(
                f"{int(year_tracker.get_value()):,} YEARS",
                font="Consolas",
                weight=BOLD,
                font_size=30,
                color=self.WHITE,
            ).next_to(baseline, DOWN, buff=0.9)
        )

        human_progress = Line(
            [left_x, y, 0],
            [right_x, y, 0],
            color=self.CYAN,
            stroke_width=14,
        )

        self.play(FadeIn(title), FadeIn(subtitle), run_time=0.55)
        history_end = Text("~5,000 YEARS", font="Consolas", weight=BOLD, font_size=18, color=self.CYAN)
        history_end.next_to(baseline.get_end(), DOWN, buff=0.28)
        self.play(Create(baseline), FadeIn(zero), FadeIn(history_end), FadeIn(counter), run_time=0.55)
        self.add(progress, cursor)

        self.play(
            Transform(progress, human_progress),
            cursor.animate.move_to([right_x, y, 0]),
            year_tracker.animate.set_value(self.HUMAN_HISTORY_YEARS),
            run_time=1.4,
            rate_func=smooth,
        )
        self.play(Create(human_marker), FadeIn(human_label, shift=UP * 0.1), run_time=0.45)
        self.wait(0.45)

        # Reveal the true scale only after recorded history has occupied the
        # whole frame: compress its span leftward while the endpoint expands.
        compressed_history = Line(
            [left_x, y, 0],
            [human_x, y, 0],
            color=self.CYAN,
            stroke_width=14,
        )
        compressed_marker = Line(
            [human_x, y - 0.18, 0],
            [human_x, y + 0.62, 0],
            color=self.CYAN,
            stroke_width=4,
        )
        compressed_label = human_label.copy()
        compressed_label.next_to(compressed_marker, UP, buff=0.15).align_to(compressed_marker, LEFT)
        self.play(
            Transform(progress, compressed_history),
            Transform(human_marker, compressed_marker),
            Transform(human_label, compressed_label),
            cursor.animate.move_to([human_x, y, 0]),
            ReplacementTransform(history_end, sim_end),
            run_time=1.0,
            rate_func=smooth,
        )

        final_progress = Line(
            [left_x, y, 0],
            [right_x, y, 0],
            color=self.GOLD,
            stroke_width=14,
        )
        self.play(
            Transform(progress, final_progress),
            cursor.animate.move_to([right_x, y, 0]),
            year_tracker.animate.set_value(self.SIM_YEARS),
            run_time=2.3,
            rate_func=smooth,
        )
        self.play(Flash(cursor, color=self.GOLD, flash_radius=0.42, line_length=0.14), run_time=0.4)

        comparison = Text(
            "≈ 7× RECORDED HUMAN HISTORY",
            font="Consolas",
            weight=BOLD,
            font_size=27,
            color=self.GOLD,
        ).next_to(counter, DOWN, buff=0.22)
        self.play(FadeIn(comparison, shift=UP * 0.12), run_time=0.45)
        self.wait(1.1)


class FirstRoutePumpkinJourney(ReplayVisual):
    """Narrative composite of the pumpkin behind the first route explosion."""

    def construct(self):
        self.camera.background_color = self.BG
        self.load_replay()

        route_event = min(
            (
                row for row in self.resources
                if row.get("event") == "golem_opened_stronghold_route"
                and int(row.get("route_segments_opened", 0)) == 1
            ),
            key=lambda row: row.get("time_years", float("inf")),
        )
        resource_id = route_event["resource_id"]
        creation_event = min(
            (
                row for row in self.resources
                if row.get("event") in ("created_regional_snow_golem", "created_stronghold_snow_golem")
                and row.get("resource_id") == resource_id
            ),
            key=lambda row: row.get("time_years", float("inf")),
        )

        pickup_year = creation_event["time_years"] - creation_event.get("elapsed_years", 0)
        pumpkin_path = creation_event.get("path_nodes", [])
        golem_path = route_event.get("path_nodes", [])
        relevant_ids = set(pumpkin_path + golem_path)

        title = Text(
            "THE FIRST MEANINGFUL PUMPKIN",
            font="Consolas",
            weight=BOLD,
            font_size=29,
            color=self.WHITE,
        ).to_edge(UP, buff=0.42)
        resource_label = Text(
            f"PUMPKIN #{resource_id}",
            font="Consolas",
            font_size=17,
            color=self.GOLD,
        ).next_to(title, DOWN, buff=0.1)

        # Use the same tiled macro-biome visual language as ReplayVisual, but
        # crop tightly around the recorded route so its movement is readable.
        map_group, mapper = self.make_zoomed_journey_world_map(relevant_ids)
        positions = mapper["node_positions"]
        year_tracker = ValueTracker(pickup_year)
        year = always_redraw(
            lambda: Text(
                f"{year_tracker.get_value():,.3f} YEARS",
                font="Consolas",
                weight=BOLD,
                font_size=22,
                color=self.WHITE,
            ).to_corner(UR, buff=0.35)
        )

        self.play(FadeIn(title), FadeIn(resource_label), FadeIn(map_group, lag_ratio=0.0005), FadeIn(year), run_time=0.85)

        outpost_anchor = positions[pumpkin_path[0]]
        outpost = self.pillager_outpost_icon().move_to(outpost_anchor + LEFT * 0.28 + UP * 0.23)
        outpost_label = Text(
            "PILLAGER OUTPOST",
            font="Consolas",
            weight=BOLD,
            font_size=15,
            color=self.GOLD,
        ).next_to(outpost, UP, buff=0.12)
        outpost_link = Line(outpost.get_bottom(), outpost_anchor, color=self.GOLD, stroke_width=1.5)
        self.play(FadeIn(outpost, scale=0.6), FadeIn(outpost_label), Create(outpost_link), run_time=0.35)

        stronghold_position = positions[golem_path[-1]]
        stronghold = self.stronghold_icon().scale(0.58).move_to(stronghold_position)
        stronghold_label = Text(
            "STRONGHOLD",
            font="Consolas",
            weight=BOLD,
            font_size=15,
            color=self.RED,
        ).next_to(stronghold, DOWN, buff=0.11)
        self.play(FadeIn(stronghold, scale=0.6), FadeIn(stronghold_label), run_time=0.35)

        start_node = pumpkin_path[0]
        pumpkin = self.resource_square_icon("P", self.GOLD).scale(0.72).move_to(positions[start_node])
        pumpkin.set_z_index(20)
        pickup_ring = Circle(radius=0.3, color=self.GOLD, stroke_width=3).move_to(pumpkin)
        pickup_text = Text("PICKED UP", font="Consolas", weight=BOLD, font_size=18, color=self.GOLD)
        pickup_text.next_to(pumpkin, UP, buff=0.2)
        self.play(GrowFromCenter(pickup_ring), GrowFromCenter(pumpkin), FadeIn(pickup_text), run_time=0.45)
        self.play(FadeOut(pickup_ring, scale=1.5), FadeOut(pickup_text), run_time=0.25)

        # Narrative composite: the replay stores only coarse macro transitions.
        # Generate a deterministic high-resolution walk through synthetic
        # 64-block cells to visualize the local strolling compressed by those
        # transitions. This path is illustrative, not additional replay data.
        # End the pumpkin journey exactly 200 modeled blocks from the marked
        # stronghold, on the approach from the preceding recorded node.
        approach = positions[golem_path[-2]] - stronghold_position
        approach /= max(np.linalg.norm(approach), 1e-9)
        formation_point = stronghold_position + approach * (200 * mapper["block_scale"])
        wander_points = self.expected_micro_wander_path(
            mapper,
            positions[pumpkin_path[0]],
            formation_point,
            seed=int(resource_id),
            steps=72,
        )
        wandering_years = route_event["time_years"] - pickup_year
        pumpkin_trace = VGroup()
        trace_batches = []
        segment_count = max(1, len(wander_points) - 1)
        batch_size = 8
        for batch_start in range(0, segment_count, batch_size):
            batch_end = min(segment_count, batch_start + batch_size)
            batch_segments = VGroup(*[
                Line(wander_points[i], wander_points[i + 1], color=self.GOLD, stroke_width=2.4)
                for i in range(batch_start, batch_end)
            ])
            batch_segments.set_z_index(5)
            pumpkin_trace.add(batch_segments)
            trace_batches.append(batch_segments)
            target_year = pickup_year + wandering_years * batch_end / segment_count
            aging = []
            for age, previous in enumerate(reversed(trace_batches[:-1]), start=1):
                fade = min(0.82, 0.18 + age * 0.11)
                aging.append(
                    previous.animate.set_color(self.mix_hex(self.GOLD, "#4A351C", fade))
                )
            self.play(
                *aging,
                LaggedStart(*[Create(segment) for segment in batch_segments], lag_ratio=0.06),
                MoveAlongPath(
                    pumpkin,
                    self.polyline_path(wander_points[batch_start:batch_end + 1]),
                ),
                Flash(
                    wander_points[batch_end],
                    color=self.GOLD,
                    flash_radius=0.14,
                    line_length=0.05,
                    num_lines=8,
                ),
                year_tracker.animate.set_value(target_year),
                run_time=0.58,
                rate_func=linear,
            )

        duration = Text(
            f"~{wandering_years:,.0f} YEARS WANDERING",
            font="Consolas",
            weight=BOLD,
            font_size=18,
            color=self.GOLD,
        ).to_edge(DOWN, buff=0.38)
        self.play(FadeIn(duration), run_time=0.25)
        self.play(
            Flash(pumpkin, color=self.GOLD, flash_radius=0.38, line_length=0.12),
            run_time=0.35,
        )
        self.wait(0.8)

    def make_zoomed_journey_world_map(self, focus_ids, padding_blocks=900):
        all_nodes = [node for node in self.manifest["nodes"] if node.get("resolution") != "far"]
        focus = [node for node in all_nodes if node["id"] in focus_ids]
        if not focus:
            raise ValueError("Journey route nodes are missing from the world manifest")

        crop_min_x = min(node["x"] for node in focus) - padding_blocks
        crop_max_x = max(node["x"] for node in focus) + padding_blocks
        crop_min_z = min(node["z"] for node in focus) - padding_blocks
        crop_max_z = max(node["z"] for node in focus) + padding_blocks
        nodes = [
            node for node in all_nodes
            if crop_min_x <= node["x"] <= crop_max_x
            and crop_min_z <= node["z"] <= crop_max_z
        ]

        x_range = max(1, crop_max_x - crop_min_x)
        z_range = max(1, crop_max_z - crop_min_z)
        scale = min(9.4 / x_range, 5.35 / z_range)
        width = x_range * scale
        height = z_range * scale

        def point(x, z):
            px = -width / 2 + (x - crop_min_x) * scale
            py = height / 2 - (z - crop_min_z) * scale - 0.18
            return np.array([px, py, 0])

        # Artificially refine the graph into expected 64-block visual cells.
        # Biome color is inherited from the nearest recorded manifest node.
        cells = VGroup()
        node_positions = {}
        micro_step = 64
        micro_centers = []
        x = crop_min_x + micro_step / 2
        while x <= crop_max_x:
            z = crop_min_z + micro_step / 2
            while z <= crop_max_z:
                nearest = min(nodes, key=lambda node: (node["x"] - x) ** 2 + (node["z"] - z) ** 2)
                micro_centers.append((x, z))
                color = self.BIOME_COLORS.get(nearest.get("type"), "#59636D")
                if nearest.get("type") == "snowy_plains":
                    # Deterministic, restrained snow/ice/shadow variation so a
                    # large snowy region does not render as a flat white wall.
                    snow_palette = ("#DCE9EE", "#C9DCE5", "#B9D1DD", "#E8F1F3", "#AFC8D6")
                    ix = int(round((x - crop_min_x) / micro_step))
                    iz = int(round((z - crop_min_z) / micro_step))
                    color = snow_palette[(ix * 7 + iz * 11 + ix * iz) % len(snow_palette)]
                side = micro_step * scale * 0.94
                cell = Square(
                    side_length=side,
                    fill_color=color,
                    fill_opacity=0.96,
                    stroke_color="#14202A",
                    stroke_width=0.35,
                ).move_to(point(x, z))
                cells.add(cell)
                z += micro_step
            x += micro_step

        for node in nodes:
            node_positions[node["id"]] = point(node["x"], node["z"])

        # Faint graph vertices make the increased resolution explicit without
        # overwhelming the biome grid.
        graph_nodes = VGroup(*[
            Dot(point(x, z), radius=0.012, color="#DCE7EC").set_opacity(0.34)
            for x, z in micro_centers
        ])

        frame = RoundedRectangle(
            width=width + 0.18,
            height=height + 0.18,
            corner_radius=0.08,
            stroke_color="#526076",
            stroke_width=1.5,
        ).move_to(DOWN * 0.18)
        return VGroup(cells, graph_nodes, frame), {
            "point": point,
            "node_positions": node_positions,
            "micro_centers": [point(x, z) for x, z in micro_centers],
            "micro_step_screen": micro_step * scale,
            "block_scale": scale,
            "bounds": (-width / 2, width / 2, -height / 2 - 0.18, height / 2 - 0.18),
        }

    def expected_micro_wander_path(self, mapper, start, end, seed, steps=72):
        """Create a deterministic illustrative random walk on the refined grid."""
        rng = np.random.default_rng(seed)
        spacing = mapper["micro_step_screen"]
        left, right, bottom, top = mapper["bounds"]
        current = np.array(start, dtype=float)
        points = [current.copy()]

        for index in range(steps - 1):
            remaining = steps - index
            delta = end - current
            choices = [
                np.array([spacing, 0, 0]),
                np.array([-spacing, 0, 0]),
                np.array([0, spacing, 0]),
                np.array([0, -spacing, 0]),
            ]
            weights = []
            for move in choices:
                candidate = current + move
                before = np.linalg.norm(delta)
                after = np.linalg.norm(end - candidate)
                progress = before - after
                # Mostly random early on; increasingly destination-biased near
                # the end so the reconstructed walk terminates correctly.
                urgency = (index / max(1, steps - 1)) ** 3
                weight = math.exp(progress / max(spacing, 1e-6) * (0.25 + 3.2 * urgency))
                if not (left <= candidate[0] <= right and bottom <= candidate[1] <= top):
                    weight *= 0.001
                weights.append(weight)
            weights = np.array(weights, dtype=float)
            weights /= weights.sum()
            current = current + choices[int(rng.choice(len(choices), p=weights))]
            points.append(current.copy())

        points.append(np.array(end, dtype=float))
        return points

    def polyline_path(self, points):
        path = VMobject()
        path.set_points_as_corners(points)
        return path

    @staticmethod
    def mix_hex(start, end, amount):
        """Interpolate two #RRGGBB strings without Manim-version color APIs."""
        amount = max(0.0, min(1.0, float(amount)))
        start_rgb = tuple(int(start[index:index + 2], 16) for index in (1, 3, 5))
        end_rgb = tuple(int(end[index:index + 2], 16) for index in (1, 3, 5))
        mixed = tuple(round(a + (b - a) * amount) for a, b in zip(start_rgb, end_rgb))
        return "#{:02X}{:02X}{:02X}".format(*mixed)

    def pillager_outpost_icon(self):
        marker = Square(
            side_length=0.18,
            fill_color="#72513B",
            fill_opacity=1,
            stroke_color=self.GOLD,
            stroke_width=1.5,
        )
        roof = Line(marker.get_corner(UL), marker.get_top() + UP * 0.07, color=self.GOLD, stroke_width=1.5)
        roof.add(Line(marker.get_top() + UP * 0.07, marker.get_corner(UR), color=self.GOLD, stroke_width=1.5))
        return VGroup(marker, roof)

    def make_journey_map(self, nodes):
        min_x = min(node["x"] for node in nodes.values())
        max_x = max(node["x"] for node in nodes.values())
        min_z = min(node["z"] for node in nodes.values())
        max_z = max(node["z"] for node in nodes.values())
        center_x = (min_x + max_x) / 2
        center_z = (min_z + max_z) / 2
        scale = min(8.0 / max(1, max_x - min_x), 4.0 / max(1, max_z - min_z))

        positions = {
            node_id: np.array([(node["x"] - center_x) * scale, -(node["z"] - center_z) * scale - 0.15, 0])
            for node_id, node in nodes.items()
        }
        cells = VGroup()
        for node_id, node in nodes.items():
            cell = RoundedRectangle(
                width=1.7,
                height=1.15,
                corner_radius=0.12,
                fill_color=self.BIOME_COLORS.get(node.get("type"), "#59636D"),
                fill_opacity=0.88,
                stroke_color="#AFC7D0" if node.get("type") == "snowy_plains" else self.MUTED,
                stroke_width=1.5,
            ).move_to(positions[node_id])
            number = Text(str(node_id), font="Consolas", font_size=14, color=self.BG).move_to(cell.get_corner(DR) + UL * 0.17)
            snow = VGroup(*[
                Dot(radius=0.025, color=self.WHITE).move_to(cell.get_center() + offset)
                for offset in (LEFT * 0.42 + UP * 0.23, RIGHT * 0.34 + UP * 0.14, LEFT * 0.08 + DOWN * 0.24)
            ])
            cells.add(VGroup(cell, number, snow))

        edges = VGroup()
        linked = set()
        all_paths = []
        route_event = min(
            (row for row in self.resources if row.get("event") == "golem_opened_stronghold_route" and int(row.get("route_segments_opened", 0)) == 1),
            key=lambda row: row.get("time_years", float("inf")),
        )
        creation = next(row for row in self.resources if row.get("resource_id") == route_event["resource_id"] and row.get("event") == "created_regional_snow_golem")
        all_paths.extend([creation.get("path_nodes", []), route_event.get("path_nodes", [])])
        for path in all_paths:
            for a, b in zip(path[:-1], path[1:]):
                edge_key = tuple(sorted((a, b)))
                if edge_key not in linked:
                    edges.add(Line(positions[a], positions[b], color="#3B4658", stroke_width=6))
                    linked.add(edge_key)
        return VGroup(edges, cells), positions

    def resource_square_icon(self, symbol, color):
        body = Square(0.28, fill_color=color, fill_opacity=1, stroke_color=self.WHITE, stroke_width=1.2)
        text = Text(symbol, font="Consolas", weight=BOLD, font_size=14, color=self.BG).move_to(body)
        return VGroup(body, text)

    def journey_golem_icon(self):
        lower = Circle(radius=0.19, fill_color="#E3F2F5", fill_opacity=1, stroke_color=self.CYAN, stroke_width=1)
        upper = Circle(radius=0.15, fill_color="#EFF9FA", fill_opacity=1, stroke_color=self.CYAN, stroke_width=1).shift(UP * 0.25)
        pumpkin = Square(0.19, fill_color=self.GOLD, fill_opacity=1, stroke_color=self.WHITE, stroke_width=0.8).shift(UP * 0.47)
        arms = Line(LEFT * 0.36 + UP * 0.21, RIGHT * 0.36 + UP * 0.21, color="#795437", stroke_width=3)
        return VGroup(arms, lower, upper, pumpkin)
