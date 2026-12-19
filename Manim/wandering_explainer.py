from manim import *
import numpy as np


# Render:
#   manim -pqh wandering_explainer.py WanderCompressionExplainer
#
# Timed for the narration section beginning near 05:04 in
# MinecraftSimulation.txt. Target duration: approximately 73 seconds.


class WanderCompressionExplainer(Scene):
    BG = "#080B12"
    WHITE = "#F4F7FB"
    MUTED = "#718096"
    GRID = "#263247"
    CYAN = "#54D9FF"
    GOLD = "#FFCA58"
    RED = "#FF647C"
    GREEN = "#75F0A0"
    PURPLE = "#B48CFA"

    REGION_COLORS = (
        "#477B50",  # forest
        "#83AD69",  # plains
        "#D5E5EB",  # snow
        "#315F78",  # water
        "#756A58",  # rough terrain
        "#315B3E",  # dark forest
    )

    def construct(self):
        self.camera.background_color = self.BG
        self.vanilla_cadence()          # 0:00 - 0:05
        self.regionalize_world()        # 0:05 - 0:14
        self.local_random_walks()       # 0:14 - 0:25
        self.compress_to_macro_move()   # 0:25 - 0:43
        self.random_macro_outcomes()    # 0:43 - 1:04
        self.event_time_summary()       # 1:04 - 1:23

    # ------------------------------------------------------------------
    # Vanilla cadence: repeated local target selection and short walks.
    # ------------------------------------------------------------------
    def vanilla_cadence(self):
        ground = NumberPlane(
            x_range=[-7, 7, 1],
            y_range=[-4, 4, 1],
            background_line_style={
                "stroke_color": self.GRID,
                "stroke_width": 1,
                "stroke_opacity": 0.45,
            },
            axis_config={"stroke_opacity": 0},
        )
        enderman = self.enderman_icon().move_to(LEFT * 4.7 + DOWN * 0.45)
        clock = self.clock_icon().to_corner(UR, buff=0.5)

        targets = [
            np.array([-2.8, 1.05, 0]),
            np.array([-1.3, -0.9, 0]),
            np.array([0.5, 0.45, 0]),
            np.array([2.1, -0.35, 0]),
        ]
        self.play(FadeIn(ground), FadeIn(enderman), FadeIn(clock), run_time=0.8)
        traces = VGroup()
        for target in targets:
            target_dot = Dot(target, radius=0.075, color=self.GOLD)
            route = self.jagged_path(enderman.get_center(), target, seed=int((target[0] + 5) * 31), steps=8)
            trace = route.copy().set_stroke(self.CYAN, 2, opacity=0.4)
            traces.add(trace)
            self.play(GrowFromCenter(target_dot), Rotate(clock[1], -PI * 0.75, about_point=clock[0].get_center()), run_time=0.25)
            self.play(MoveAlongPath(enderman, route), Create(trace), run_time=0.7, rate_func=linear)
            self.play(FadeOut(target_dot), run_time=0.15)
        self.wait(0.25)

        self.local_ground = ground
        self.local_enderman = enderman
        self.local_clock = clock
        self.local_traces = traces

    # ------------------------------------------------------------------
    # The same world becomes a variable terrain region graph.
    # ------------------------------------------------------------------
    def regionalize_world(self):
        rows, cols = 6, 10
        cells, lookup = self.make_region_map(rows, cols, 1.08)
        region_borders = self.make_region_borders(lookup)

        self.play(
            FadeOut(self.local_clock),
            FadeOut(self.local_enderman),
            FadeOut(self.local_traces),
            ReplacementTransform(self.local_ground, cells),
            run_time=1.3,
        )
        self.play(LaggedStart(*[Create(border) for border in region_borders], lag_ratio=0.05), run_time=1.5)

        node_centers = [lookup[(1, 1)].get_center(), lookup[(4, 1)].get_center(), lookup[(7, 1)].get_center(),
                        lookup[(2, 4)].get_center(), lookup[(5, 4)].get_center(), lookup[(8, 4)].get_center()]
        nodes = VGroup(*[Dot(point, radius=0.09, color=self.WHITE) for point in node_centers])
        edges = VGroup(
            *[Line(node_centers[a], node_centers[b], color=self.MUTED, stroke_width=2)
              for a, b in ((0, 1), (1, 2), (0, 3), (1, 4), (2, 5), (3, 4), (4, 5))]
        )
        self.play(FadeIn(edges), GrowFromCenter(nodes), run_time=1.0)
        self.wait(2.0)

        self.region_cells = cells
        self.region_lookup = lookup
        self.region_borders = region_borders
        self.region_nodes = nodes
        self.region_edges = edges

    # ------------------------------------------------------------------
    # Zoom into one node and show many explicit random walks.
    # ------------------------------------------------------------------
    def local_random_walks(self):
        focus = SurroundingRectangle(self.region_lookup[(4, 1)], color=self.GOLD, buff=0.03, stroke_width=4)
        self.play(Create(focus), run_time=0.45)

        local_box = RoundedRectangle(
            width=10.8,
            height=5.5,
            corner_radius=0.08,
            fill_color="#18231B",
            fill_opacity=1,
            stroke_color=self.GOLD,
            stroke_width=3,
        )
        self.play(
            FadeOut(self.region_edges), FadeOut(self.region_nodes), FadeOut(self.region_borders),
            Transform(self.region_cells, local_box), FadeOut(focus), run_time=1.2,
        )

        start = LEFT * 3.9 + DOWN * 0.2
        boundary = DashedLine(UP * 2.6 + RIGHT * 4.15, DOWN * 2.6 + RIGHT * 4.15,
                              dash_length=0.14, color=self.WHITE, stroke_width=2)
        enderman = self.enderman_icon().scale(0.72).move_to(start)
        self.play(FadeIn(boundary), FadeIn(enderman), run_time=0.45)

        rng = np.random.default_rng(481)
        trails = VGroup()
        walker = enderman.copy()
        self.add(walker)
        self.remove(enderman)
        point = start.copy()
        for wave in range(5):
            points = [point.copy()]
            for _ in range(18):
                delta = rng.normal(size=2)
                delta /= max(np.linalg.norm(delta), 0.001)
                point = point + np.array([delta[0], delta[1], 0]) * 0.23
                point[0] = np.clip(point[0], -4.7, 3.8)
                point[1] = np.clip(point[1], -2.25, 2.25)
                points.append(point.copy())
            path = VMobject().set_points_as_corners(points).set_stroke(self.CYAN, 1.8, opacity=0.5)
            trails.add(path)
            self.play(Create(path), MoveAlongPath(walker, path), run_time=1.05, rate_func=linear)

        # Thousands of alternate walks rapidly accumulate behind the one
        # representative agent.
        cloud = VGroup()
        for index in range(85):
            trail = self.random_walk_path(start, seed=900 + index, steps=24, bounds=(-4.7, 4.15, -2.25, 2.25))
            trail.set_stroke(self.CYAN, 1.0, opacity=0.12)
            cloud.add(trail)
        self.play(LaggedStart(*[Create(path) for path in cloud], lag_ratio=0.004), run_time=2.6)
        self.wait(2.7)

        self.walk_box = self.region_cells
        self.walk_boundary = boundary
        self.walker = walker
        self.walk_trails = VGroup(trails, cloud)

    # ------------------------------------------------------------------
    # Replace explicit paths with one sampled macro transition and clock jump.
    # ------------------------------------------------------------------
    def compress_to_macro_move(self):
        trial_ticks = VGroup(*[
            Line(DOWN * 0.13, UP * 0.13, color=self.MUTED, stroke_width=1.4)
            .move_to(LEFT * 5.3 + RIGHT * index * 0.18 + DOWN * 2.9)
            for index in range(60)
        ])
        event_tick = trial_ticks[50].copy().set_color(self.GOLD).set_stroke(width=4)

        self.play(
            self.walk_trails.animate.set_opacity(0.05),
            LaggedStart(*[FadeIn(tick) for tick in trial_ticks], lag_ratio=0.003),
            run_time=1.2,
        )
        self.play(
            FadeOut(self.walk_trails),
            GrowFromCenter(event_tick),
            FadeOut(trial_ticks),
            run_time=1.1,
        )

        left_region = RoundedRectangle(width=4.4, height=4.7, corner_radius=0.08,
                                       fill_color="#477B50", fill_opacity=1,
                                       stroke_color=self.WHITE, stroke_width=2).shift(LEFT * 2.5)
        right_region = RoundedRectangle(width=4.4, height=4.7, corner_radius=0.08,
                                        fill_color="#756A58", fill_opacity=1,
                                        stroke_color=self.WHITE, stroke_width=2).shift(RIGHT * 2.5)
        macro_regions = VGroup(left_region, right_region)
        start = left_region.get_center()
        destination = right_region.get_center()
        macro_agent = self.enderman_icon().move_to(start)
        clock_value = ValueTracker(0)
        clock_readout = always_redraw(lambda: Text(
            self.compact_time(clock_value.get_value()), font="Consolas", weight=BOLD,
            font_size=24, color=self.WHITE,
        ).to_edge(DOWN, buff=0.42))

        self.play(
            FadeOut(self.walk_boundary), FadeOut(self.walker), FadeOut(event_tick),
            ReplacementTransform(self.walk_box, macro_regions),
            FadeIn(macro_agent), FadeIn(clock_readout), run_time=1.3,
        )
        jump = Arrow(start, destination, buff=0.55, color=self.GOLD, stroke_width=7)
        self.play(GrowArrow(jump), run_time=0.8)
        self.play(
            macro_agent.animate.move_to(destination),
            clock_value.animate.set_value(18_400),
            run_time=2.0,
            rate_func=smooth,
        )
        self.play(Flash(macro_agent, color=self.GOLD, flash_radius=0.48), run_time=0.45)
        self.wait(3.0)

        # Region scale and terrain alter the sampled waiting distribution.
        small = left_region.copy().scale(0.62).move_to(LEFT * 3.6)
        large = right_region.copy().scale(1.18).move_to(RIGHT * 2.8)
        fast_clock = self.clock_icon().scale(0.8).next_to(small, DOWN, buff=0.24)
        slow_clock = self.clock_icon().scale(0.8).next_to(large, DOWN, buff=0.24)
        water_stripes = VGroup(*[
            Line(LEFT * 1.4, RIGHT * 1.4, color="#54A6CF", stroke_width=3).shift(RIGHT * 2.8 + UP * y)
            for y in (-0.6, -0.2, 0.2, 0.6)
        ])
        self.play(
            FadeOut(jump), FadeOut(clock_readout), FadeOut(macro_agent),
            Transform(left_region, small), Transform(right_region, large),
            FadeIn(fast_clock), FadeIn(slow_clock), FadeIn(water_stripes), run_time=1.2,
        )
        self.play(
            Rotate(fast_clock[1], -TAU * 2.5, about_point=fast_clock[0].get_center()),
            Rotate(slow_clock[1], -TAU * 0.65, about_point=slow_clock[0].get_center()),
            run_time=2.6,
            rate_func=linear,
        )
        self.wait(1.8)
        self.play(*[FadeOut(mob) for mob in list(self.mobjects)], run_time=0.7)

    # ------------------------------------------------------------------
    # Terrain-weighted random destination and competing placement event.
    # ------------------------------------------------------------------
    def random_macro_outcomes(self):
        center = np.array([0, 0.2, 0])
        centers = {
            "north": center + UP * 2.15,
            "west": center + LEFT * 3.15,
            "east": center + RIGHT * 3.15,
            "south": center + DOWN * 2.15,
        }
        colors = {"north": "#D5E5EB", "west": "#477B50", "east": "#756A58", "south": "#315F78"}
        regions = VGroup()
        for name, point in centers.items():
            regions.add(RoundedRectangle(width=2.65, height=1.65, corner_radius=0.06,
                                         fill_color=colors[name], fill_opacity=1,
                                         stroke_color=self.GRID, stroke_width=2).move_to(point))
        origin = RoundedRectangle(width=2.8, height=1.7, corner_radius=0.06,
                                  fill_color="#83AD69", fill_opacity=1,
                                  stroke_color=self.WHITE, stroke_width=3).move_to(center)
        links = VGroup(*[Line(center, point, color=self.MUTED, stroke_width=3) for point in centers.values()])
        stronghold = self.stronghold_icon().move_to(centers["north"])
        carrier = self.enderman_icon(carrying=True).move_to(center)

        self.play(FadeIn(links), FadeIn(regions), FadeIn(origin), FadeIn(stronghold), FadeIn(carrier), run_time=1.0)

        # Several equally unguided histories: toward, away, then placement.
        choice_paths = [centers["east"], centers["west"], centers["south"], centers["north"]]
        ghosts = VGroup()
        for index, destination in enumerate(choice_paths):
            ghost = carrier.copy().set_opacity(0.5).move_to(center)
            ghosts.add(ghost)
            route = Arrow(center, destination, buff=0.7, color=self.MUTED, stroke_width=3)
            self.play(FadeIn(ghost), Create(route), run_time=0.25)
            self.play(ghost.animate.move_to(destination), run_time=0.75, rate_func=linear)
            self.play(FadeOut(route), run_time=0.12)
        self.play(ghosts[0].animate.set_color(self.RED), ghosts[1].animate.set_color(self.RED),
                  ghosts[2].animate.set_color(self.RED), Flash(ghosts[3], color=self.GREEN, flash_radius=0.4),
                  run_time=0.6)
        self.wait(1.7)

        # Movement and placement are competing sampled outcomes.
        move_card = RoundedRectangle(width=3.7, height=1.35, corner_radius=0.06,
                                     fill_color="#182333", fill_opacity=1,
                                     stroke_color=self.CYAN, stroke_width=3).shift(LEFT * 2.25)
        place_card = RoundedRectangle(width=3.7, height=1.35, corner_radius=0.06,
                                      fill_color="#2B2218", fill_opacity=1,
                                      stroke_color=self.GOLD, stroke_width=3).shift(RIGHT * 2.25)
        move_icon = Arrow(LEFT * 0.6, RIGHT * 0.6, color=self.CYAN, stroke_width=5).move_to(move_card)
        placed_block = Square(0.42, fill_color=self.GOLD, fill_opacity=1,
                              stroke_color=self.WHITE, stroke_width=1.5).move_to(place_card)
        cards = VGroup(move_card, place_card, move_icon, placed_block)
        self.play(*[FadeOut(mob) for mob in list(self.mobjects)], FadeIn(cards), run_time=0.9)
        selector = SurroundingRectangle(move_card, buff=0.08, color=self.WHITE, stroke_width=4)
        self.play(Create(selector), run_time=0.4)
        for _ in range(3):
            target = SurroundingRectangle(place_card if selector.get_center()[0] < 0 else move_card,
                                          buff=0.08, color=self.WHITE, stroke_width=4)
            self.play(Transform(selector, target), run_time=0.5)
        self.play(Flash(placed_block, color=self.GOLD, flash_radius=0.48), run_time=0.45)
        self.wait(2.2)
        self.play(*[FadeOut(mob) for mob in list(self.mobjects)], run_time=0.65)

    # ------------------------------------------------------------------
    # Millions of ticks collapse into an ordered meaningful-event process.
    # ------------------------------------------------------------------
    def event_time_summary(self):
        rows, cols = 7, 60
        ticks = VGroup()
        for row in range(rows):
            for col in range(cols):
                tick = Line(DOWN * 0.07, UP * 0.07,
                            color=self.GRID if col % 10 else self.MUTED,
                            stroke_width=1.1)
                tick.move_to(LEFT * 5.7 + RIGHT * col * 0.19 + UP * (1.4 - row * 0.42))
                ticks.add(tick)
        self.play(LaggedStart(*[FadeIn(tick) for tick in ticks], lag_ratio=0.001), run_time=2.0)
        self.wait(1.7)

        labels = ("MOVE", "PLACE", "MOVE", "PLACE")
        colors = (self.CYAN, self.GOLD, self.CYAN, self.GOLD)
        event_points = [LEFT * 4.5, LEFT * 1.5, RIGHT * 1.6, RIGHT * 4.7]
        event_line = Line(LEFT * 5.35, RIGHT * 5.35, color=self.MUTED, stroke_width=4).shift(DOWN * 0.2)
        events = VGroup()
        for label, color, point in zip(labels, colors, event_points):
            marker = Dot(point + DOWN * 0.2, radius=0.12, color=color)
            text = Text(label, font="Consolas", weight=BOLD, font_size=18, color=color)
            text.next_to(marker, UP, buff=0.22)
            events.add(VGroup(marker, text))

        self.play(
            FadeOut(ticks, scale=0.15),
            Create(event_line),
            LaggedStart(*[GrowFromCenter(event) for event in events], lag_ratio=0.18),
            run_time=2.2,
        )
        clock = self.clock_icon().scale(0.9).move_to(event_line.get_start() + DOWN * 0.75)
        self.play(FadeIn(clock), run_time=0.35)
        for event in events:
            target = event[0].get_center() + DOWN * 0.75
            self.play(clock.animate.move_to(target), run_time=1.05, rate_func=smooth)
            self.play(Flash(event[0], color=event[0].get_color(), flash_radius=0.38), run_time=0.32)
        self.wait(1.0)

        equation = VGroup(
            Text("VANILLA SYSTEM", font="Consolas", weight=BOLD, font_size=24, color=self.WHITE),
            Arrow(LEFT, RIGHT, color=self.GOLD, stroke_width=6),
            Text("PROBABILISTIC MODEL", font="Consolas", weight=BOLD, font_size=24, color=self.WHITE),
        ).arrange(RIGHT, buff=0.55).move_to(ORIGIN)
        behavior = Text("SAME CAUSAL BEHAVIOR", font="Consolas", font_size=18, color=self.GREEN)
        behavior.next_to(equation, DOWN, buff=0.5)
        self.play(FadeOut(VGroup(event_line, events, clock)), FadeIn(equation), run_time=1.1)
        self.play(FadeIn(behavior, shift=UP * 0.12), run_time=0.65)
        self.wait(3.0)

    def make_region_map(self, rows, cols, cell):
        seeds = ((1, 1, 0), (4, 1, 1), (8, 1, 2), (1, 5, 3), (5, 4, 4), (9, 5, 5))
        rng = np.random.default_rng(72)
        group = VGroup()
        lookup = {}
        for row in range(rows):
            for col in range(cols):
                distances = [(col - sx) ** 2 + (row - sy) ** 2 + rng.uniform(-1.4, 1.4)
                             for sx, sy, _ in seeds]
                region = seeds[int(np.argmin(distances))][2]
                square = Square(cell, fill_color=self.REGION_COLORS[region], fill_opacity=1,
                                stroke_color="#15202A", stroke_width=0.65)
                square.move_to(LEFT * ((cols - 1) * cell / 2) + RIGHT * col * cell
                               + UP * ((rows - 1) * cell / 2) + DOWN * row * cell)
                square.region = region
                group.add(square)
                lookup[(col, row)] = square
        return group, lookup

    def make_region_borders(self, lookup):
        borders = VGroup()
        for (col, row), square in lookup.items():
            for dx, dy, side in ((1, 0, RIGHT), (0, 1, DOWN)):
                neighbor = lookup.get((col + dx, row + dy))
                if neighbor and neighbor.region != square.region:
                    if side is RIGHT:
                        start, end = square.get_corner(UR), square.get_corner(DR)
                    else:
                        start, end = square.get_corner(DL), square.get_corner(DR)
                    borders.add(Line(start, end, color=self.WHITE, stroke_width=3.2))
        return borders

    def enderman_icon(self, carrying=False):
        body = RoundedRectangle(width=0.34, height=0.8, corner_radius=0.05,
                                fill_color="#17111F", fill_opacity=1,
                                stroke_color=self.PURPLE, stroke_width=2)
        eyes = VGroup(
            Line(LEFT * 0.11, LEFT * 0.02, color=self.PURPLE, stroke_width=3),
            Line(RIGHT * 0.02, RIGHT * 0.11, color=self.PURPLE, stroke_width=3),
        ).shift(UP * 0.2)
        legs = VGroup(
            Line(DOWN * 0.38 + LEFT * 0.09, DOWN * 0.68 + LEFT * 0.12, color=self.PURPLE, stroke_width=3),
            Line(DOWN * 0.38 + RIGHT * 0.09, DOWN * 0.68 + RIGHT * 0.12, color=self.PURPLE, stroke_width=3),
        )
        icon = VGroup(body, eyes, legs)
        if carrying:
            block = Square(0.22, fill_color=self.GOLD, fill_opacity=1,
                           stroke_color=self.WHITE, stroke_width=1).next_to(body, RIGHT, buff=0.05)
            icon.add(block)
        return icon

    def clock_icon(self):
        face = Circle(radius=0.32, fill_color=self.BG, fill_opacity=1,
                      stroke_color=self.WHITE, stroke_width=2)
        hand = Line(face.get_center(), face.get_center() + UP * 0.21,
                    color=self.GOLD, stroke_width=2.5)
        return VGroup(face, hand)

    def stronghold_icon(self):
        outer = Square(0.48, fill_color="#777C8A", fill_opacity=1,
                       stroke_color=self.WHITE, stroke_width=1.3)
        inner = Square(0.2, fill_color=self.BG, fill_opacity=1, stroke_width=0)
        return VGroup(outer, inner)

    def jagged_path(self, start, end, seed, steps):
        rng = np.random.default_rng(seed)
        points = [np.array(start)]
        for index in range(1, steps):
            progress = index / steps
            base = interpolate(np.array(start), np.array(end), progress)
            offset = np.array([rng.normal(0, 0.16), rng.normal(0, 0.16), 0])
            points.append(base + offset)
        points.append(np.array(end))
        return VMobject().set_points_as_corners(points)

    def random_walk_path(self, start, seed, steps, bounds):
        rng = np.random.default_rng(seed)
        point = np.array(start).copy()
        points = [point.copy()]
        xmin, xmax, ymin, ymax = bounds
        for _ in range(steps):
            delta = rng.normal(size=2)
            delta /= max(np.linalg.norm(delta), 0.001)
            point = point + np.array([delta[0], delta[1], 0]) * 0.27
            point[0] = np.clip(point[0], xmin, xmax)
            point[1] = np.clip(point[1], ymin, ymax)
            points.append(point.copy())
        return VMobject().set_points_as_corners(points)

    def compact_time(self, years):
        if years < 1_000:
            return f"{years:,.0f} YEARS"
        return f"{years / 1_000:,.1f}K YEARS"
