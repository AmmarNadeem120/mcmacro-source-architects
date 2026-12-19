"""Transparent Ender Dragon health-bar overlay.

Render with alpha:
    manim -pqh -t dragon_healthbar.py DragonHealthbar

For editing workflows that prefer ProRes 4444:
    manim -pqh --format=mov -t dragon_healthbar.py DragonHealthbar
"""

from manim import *


class DragonHealthbar(Scene):
    MAX_HEALTH = 200
    START_HEALTH = 200
    END_HEALTH = 196

    def construct(self):
        # Alpha is also enabled by Manim's -t flag. Keeping this here makes the
        # scene transparent when rendered programmatically.
        self.camera.background_color = BLACK
        self.camera.background_opacity = 0

        health = ValueTracker(self.START_HEALTH)

        bar_width = 8.8
        bar_height = 0.28
        border = RoundedRectangle(
            width=bar_width + 0.12,
            height=bar_height + 0.12,
            corner_radius=0.035,
            stroke_color="#170C20",
            stroke_width=5,
            fill_color="#170C20",
            fill_opacity=0.9,
        )

        track = Rectangle(
            width=bar_width,
            height=bar_height,
            stroke_width=0,
            fill_color="#30153E",
            fill_opacity=0.92,
        )

        fill = always_redraw(
            lambda: Rectangle(
                width=max(0.001, bar_width * health.get_value() / self.MAX_HEALTH),
                height=bar_height,
                stroke_width=0,
                fill_color="#B638D1",
                fill_opacity=1,
            ).move_to(track).align_to(track, LEFT)
        )

        # A thin highlight keeps the overlay legible over dark footage without
        # turning it into a large UI card.
        highlight = Line(
            track.get_left() + UP * 0.075,
            track.get_right() + UP * 0.075,
            color="#E982FA",
            stroke_width=1.2,
            stroke_opacity=0.72,
        )

        value = always_redraw(
            lambda: Text(
                f"{int(round(health.get_value()))} / {self.MAX_HEALTH}",
                font="Consolas",
                weight=BOLD,
                font_size=22,
                color=WHITE,
            ).next_to(border, DOWN, buff=0.10)
        )

        bar = VGroup(border, track, fill, highlight).move_to(UP * 2.8)
        value.next_to(border, DOWN, buff=0.10)
        self.add(bar, value)
        self.wait(0.45)

        damage = Text(
            "-4",
            font="Consolas",
            weight=BOLD,
            font_size=32,
            color="#FF5B67",
            stroke_color="#31080D",
            stroke_width=1.2,
        ).next_to(border, RIGHT, buff=0.22).shift(DOWN * 0.02)

        self.play(
            Flash(
                border.get_right(),
                color="#FF6A77",
                line_length=0.12,
                flash_radius=0.32,
                num_lines=7,
            ),
            FadeIn(damage, shift=UP * 0.10, scale=0.75),
            health.animate.set_value(self.END_HEALTH),
            run_time=0.62,
            rate_func=rate_functions.ease_out_cubic,
        )
        self.play(
            damage.animate.shift(UP * 0.28).set_opacity(0),
            run_time=0.62,
            rate_func=rate_functions.ease_in_cubic,
        )
        self.remove(damage)
        self.wait(1.0)
