from manim import *
import numpy as np


# Render:
#   manim -pqh sim_explainer.py SimExplainer
#
# Target duration: approximately 11 seconds.


class SimExplainer(Scene):
    BG = "#080B12"
    WHITE = "#F4F7FB"
    GRID = "#273247"
    MUTED = "#6D7A90"
    CYAN = "#54D9FF"
    GOLD = "#FFCA58"
    RED = "#FF647C"
    GREEN = "#75F0A0"
    PURPLE = "#B48CFF"

    def construct(self):
        self.camera.background_color = self.BG
        self.wait_time_visual()
        self.grid_world_visual()

    # 0:00–0:05.7
    def wait_time_visual(self):
        # Beat 1: establish the enormous amount of ordinary tick activity.
        tick_field = VGroup()
        for row in range(5):
            for col in range(52):
                tick = Line(
                    DOWN * 0.085,
                    UP * 0.085,
                    color=self.GRID if col % 10 else self.MUTED,
                    stroke_width=1.35,
                )
                tick.move_to(LEFT * 5.7 + RIGHT * col * 0.22 + UP * (1.7 - row * 0.34))
                tick_field.add(tick)

        tick_label = Text("billions of ticks", font="Consolas", font_size=22, color=self.MUTED)
        tick_label.next_to(tick_field, UP, buff=0.24)
        # Beat 1: only the dense tick field is visible.
        self.play(
            LaggedStart(*[FadeIn(tick) for tick in tick_field], lag_ratio=0.002),
            FadeIn(tick_label),
            run_time=1.05,
        )
        self.wait(0.25)

        # Beat 2: zoom down to the underlying idea. Each eligible tick has the
        # same small event chance; the first success defines the waiting time.
        trial_count = 39
        event_index = 31
        trial_ticks = VGroup()
        chance_dots = VGroup()
        for index in range(trial_count):
            x = -5.35 + index * 0.28
            tick = Line(DOWN * 0.16, UP * 0.16, color=self.MUTED, stroke_width=1.6)
            tick.move_to(RIGHT * x + UP * 0.25)
            dot = Dot(RIGHT * x + UP * 0.72, radius=0.025, color=self.CYAN)
            trial_ticks.add(tick)
            chance_dots.add(dot)

        event_marker = Square(
            side_length=0.34,
            fill_color=self.RED,
            fill_opacity=1,
            stroke_color=self.WHITE,
            stroke_width=1.4,
        ).move_to(trial_ticks[event_index])
        event_label = Text("event", font="Consolas", font_size=19, color=self.RED)
        event_label.next_to(event_marker, DOWN, buff=0.18)
        trial_visual = VGroup(trial_ticks, chance_dots)
        self.play(
            ReplacementTransform(tick_field, trial_visual),
            FadeOut(tick_label),
            run_time=0.6,
        )

        # The dots are equal because no individual eligible tick is privileged.
        # One sampled first success is then revealed.
        self.play(
            FadeOut(chance_dots[event_index]),
            GrowFromCenter(event_marker),
            FadeIn(event_label),
            run_time=0.45,
        )

        start_point = trial_ticks[0].get_center() + DOWN * 0.52
        end_point = trial_ticks[event_index].get_center() + DOWN * 0.52
        wait_brace = BraceBetweenPoints(start_point, end_point, direction=DOWN, color=self.GOLD)
        self.play(
            GrowFromCenter(wait_brace),
            run_time=0.5,
        )
        self.wait(0.25)

        # Beat 3: retain the tick line and sampled interval while the event
        # clock makes the corresponding direct jump.
        now = Dot(trial_ticks[0].get_center(), radius=0.09, color=self.WHITE)
        jump_path = Arrow(
            trial_ticks[0].get_center(),
            event_marker.get_center(),
            buff=0.2,
            color=self.GOLD,
            stroke_width=6,
            max_tip_length_to_length_ratio=0.1,
        )
        clock_face = Circle(
            radius=0.15,
            stroke_color=self.WHITE,
            stroke_width=2,
            fill_color=self.BG,
            fill_opacity=1,
        ).move_to(now)
        clock_hand = Line(
            clock_face.get_center(),
            clock_face.get_center() + UP * 0.09,
            color=self.WHITE,
            stroke_width=1.8,
        )
        clock = VGroup(clock_face, clock_hand)

        self.play(
            FadeIn(now),
            run_time=0.25,
        )
        self.play(
            GrowArrow(jump_path),
            MoveAlongPath(clock, Line(now.get_center(), event_marker.get_center())),
            run_time=0.75,
            rate_func=smooth,
        )
        self.play(Flash(event_marker, color=self.RED, flash_radius=0.55, line_length=0.18), run_time=0.35)
        self.wait(0.2)
        self.play(*[FadeOut(mob) for mob in list(self.mobjects)], run_time=0.45)

    # 0:04.6–0:11
    def grid_world_visual(self):
        rows, cols, cell = 12, 20, 0.48
        rng = np.random.default_rng(28)

        # Broad irregular regions, rendered as the square-cell macro map.
        seeds = [
            (2, 2, "#315F78"),    # water
            (16, 1, "#8DBB72"),   # plains
            (3, 9, "#477B50"),    # forest
            (10, 6, "#D7E3E8"),   # snow
            (18, 10, "#356647"),  # dark forest
            (1, 11, "#88B96D"),   # plains
            (14, 10, "#6F835A"),  # hills
        ]

        cells = VGroup()
        cell_lookup = {}
        for row in range(rows):
            for col in range(cols):
                distances = [
                    (col - sx) ** 2 + (row - sy) ** 2 + rng.uniform(-4.0, 4.0)
                    for sx, sy, _ in seeds
                ]
                color = seeds[int(np.argmin(distances))][2]
                square = Square(
                    side_length=cell,
                    fill_color=color,
                    fill_opacity=1,
                    stroke_color="#15202A",
                    stroke_width=0.55,
                )
                square.move_to(
                    LEFT * ((cols - 1) * cell / 2)
                    + RIGHT * col * cell
                    + UP * ((rows - 1) * cell / 2)
                    + DOWN * row * cell
                )
                cells.add(square)
                cell_lookup[(col, row)] = square

        cells.scale(1.04).shift(DOWN * 0.05)
        self.play(FadeIn(cells, lag_ratio=0.001), run_time=0.65)

        # Only landmark labels remain; there is no explanatory copy.
        landmarks = {
            "Outpost": ((1, 1), self.GOLD),
            "Snow": ((10, 5), self.CYAN),
            "Mansion": ((17, 2), self.PURPLE),
            "Stronghold": ((14, 9), self.RED),
        }
        landmark_group = VGroup()
        for name, (coord, color) in landmarks.items():
            center = cell_lookup[coord].get_center()
            marker = Square(0.18, fill_color=color, fill_opacity=1, stroke_color=self.WHITE, stroke_width=1)
            marker.move_to(center)
            label = Text(name, font="Consolas", font_size=15, color=self.WHITE)
            label.next_to(marker, RIGHT, buff=0.09)
            landmark_group.add(VGroup(marker, label))

        self.play(FadeIn(landmark_group), run_time=0.4)

        pumpkin = self.resource_square("P", self.GOLD).move_to(cell_lookup[(1, 1)])
        tnt = self.resource_square("T", self.RED).move_to(cell_lookup[(17, 2)])
        self.play(GrowFromCenter(pumpkin), GrowFromCenter(tnt), run_time=0.35)

        pumpkin_route = [(1, 1), (3, 2), (4, 4), (6, 5), (8, 5), (10, 5)]
        tnt_route = [(17, 2), (16, 4), (15, 6), (15, 8), (14, 9)]

        pumpkin_path = self.cell_path(cell_lookup, pumpkin_route)
        tnt_path = self.cell_path(cell_lookup, tnt_route)
        pumpkin_trace = pumpkin_path.copy().set_stroke(self.GOLD, width=3, opacity=0.55)
        tnt_trace = tnt_path.copy().set_stroke(self.RED, width=3, opacity=0.55)

        self.play(
            Create(pumpkin_trace),
            Create(tnt_trace),
            MoveAlongPath(pumpkin, pumpkin_path),
            MoveAlongPath(tnt, tnt_path),
            run_time=2.05,
            rate_func=linear,
        )

        # A second pair demonstrates stochastic alternatives without prose:
        # one carrier stops in an irrelevant region; one reaches the route.
        pumpkin_2 = self.resource_square("P", self.GOLD).scale(0.85).move_to(cell_lookup[(1, 1)])
        tnt_2 = self.resource_square("T", self.RED).scale(0.85).move_to(cell_lookup[(17, 2)])
        failed_route = self.cell_path(cell_lookup, [(1, 1), (2, 4), (4, 7), (6, 9)])
        useful_route = self.cell_path(cell_lookup, [(17, 2), (18, 5), (17, 7), (14, 9)])

        self.play(FadeIn(pumpkin_2), FadeIn(tnt_2), run_time=0.2)
        self.play(
            MoveAlongPath(pumpkin_2, failed_route),
            MoveAlongPath(tnt_2, useful_route),
            run_time=1.45,
            rate_func=linear,
        )
        self.play(
            pumpkin_2.animate.set_opacity(0.42),
            Flash(tnt_2, color=self.GREEN, flash_radius=0.38, line_length=0.14),
            Flash(pumpkin, color=self.GREEN, flash_radius=0.38, line_length=0.14),
            run_time=0.55,
        )
        self.wait(0.5)

    def resource_square(self, symbol, color):
        body = Square(
            0.28,
            fill_color=color,
            fill_opacity=1,
            stroke_color=self.WHITE,
            stroke_width=1.3,
        )
        text = Text(symbol, font="Consolas", weight=BOLD, font_size=13, color=self.BG).move_to(body)
        return VGroup(body, text)

    def cell_path(self, lookup, coords):
        path = VMobject()
        path.set_points_as_corners([lookup[coord].get_center() for coord in coords])
        return path
