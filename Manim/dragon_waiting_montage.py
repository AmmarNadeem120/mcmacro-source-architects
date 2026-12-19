"""29.5 s insert for “the waiting started again” through “three health remained”.

Render:
    manim -pqh dragon_waiting_montage.py DragonWaitingMontage

Recorded facts come from replay_updated.jsonl: the scene starts immediately
after the first dragon hit at 226,073,682 years (196 health), uses every replay
damage event through 1,959,334,132 years, and freezes on the recorded hit that
left the dragon alive at 3 health. The billion-year beat remains aligned with
“And still the dragon was alive.”
"""

from manim import *
import math
import numpy as np

from end_crystal_routes import EndCrystalRoutes


class DragonWaitingMontage(EndCrystalRoutes):
    DURATION = 29.5
    BILLION_AT = 21.25
    ACTIVE_DURATION = 28.5
    FINAL_HOLD = DURATION - ACTIVE_DURATION
    START_YEAR = 226_073_682.138671
    BILLION_YEAR = 1_000_000_000.0
    END_YEAR = 1_959_334_132.549588
    START_HEALTH = 196
    CELL = 7  # dense aggregated scenery without thousands of hidden voxels

    # (recorded year, damage, remaining health)
    DAMAGE_EVENTS = [
        (344_259_801.254434, 2, 194),
        (371_970_204.538177, 7, 187),
        (409_524_764.804684, 8, 179),
        (436_367_233.070051, 3, 176),
        (499_482_708.009417, 9, 167),
        (536_007_961.372810, 8, 159),
        (561_052_678.653749, 2, 157),
        (584_793_586.062917, 7, 150),
        (591_385_059.987313, 8, 142),
        (659_734_808.327238, 3, 139),
        (688_797_341.361740, 4, 135),
        (732_739_416.687438, 7, 128),
        (776_301_958.152213, 4, 124),
        (780_039_696.645053, 3, 121),
        (863_404_425.748268, 3, 118),
        (870_044_831.700210, 5, 113),
        (964_394_604.007369, 9, 104),
        (1_059_533_371.798670, 7, 97),
        (1_083_116_291.995923, 2, 95),
        (1_109_012_632.881048, 5, 90),
        (1_220_175_559.785316, 6, 84),
        (1_281_674_886.904327, 3, 81),
        (1_295_534_235.038404, 7, 74),
        (1_332_542_530.069456, 2, 72),
        (1_507_068_582.249987, 5, 67),
        (1_549_401_158.391051, 6, 61),
        (1_556_243_198.605105, 9, 52),
        (1_582_336_669.440016, 2, 50),
        (1_611_472_754.878158, 7, 43),
        (1_656_859_659.351979, 4, 39),
        (1_685_579_223.594528, 3, 36),
        (1_695_911_494.668584, 7, 29),
        (1_748_961_177.752000, 7, 22),
        (1_833_217_348.288015, 4, 18),
        (1_954_038_221.667920, 6, 12),
        (1_959_334_132.549588, 9, 3),
    ]

    def construct(self):
        self.camera.background_color = "#060509"
        self.load_replay()
        self.rng = np.random.default_rng(self.seed & 0xFFFFFFFF)
        self.set_camera_orientation(phi=63 * DEGREES, theta=-54 * DEGREES, zoom=1.0)

        clock = ValueTracker(0)
        self.clock = clock
        year = always_redraw(lambda: self.year_readout(self.year_at(clock.get_value())))
        health_ui = always_redraw(lambda: self.health_readout(self.health_at(self.year_at(clock.get_value()))))
        self.add_fixed_in_frame_mobjects(year, health_ui)

        end_world = self.make_end_world()
        self.dragon = self.make_dragon()
        self.combatants = self.make_combatants().set_opacity(0)
        self.blast = self.make_blast().set_opacity(0)
        self.damage_texts = VGroup(*[
            Text(f"-{damage}", font="Consolas", weight=BOLD, font_size=30,
                 color="#FF596C", stroke_color="#2B050A", stroke_width=1)
            for _, damage, _ in self.DAMAGE_EVENTS
        ])
        self.damage_texts.set_opacity(0)
        for text in self.damage_texts:
            self.add_fixed_orientation_mobjects(text)
        end_scene = VGroup(end_world, self.dragon, self.combatants, self.blast, self.damage_texts)
        self.add(end_scene)

        self.dragon.add_updater(lambda mob, dt: self.update_end_action(clock.get_value()))

        # END — waiting, then clustered and widely separated recorded hits.
        self.play(
            clock.animate.set_value(12.0),
            self.camera.theta_tracker.animate.set_value(-34 * DEGREES),
            run_time=12.0,
            rate_func=linear,
        )
        self.dragon.clear_updaters()

        # Hard editorial cut to the finite Overworld supply. The health bar and
        # time remain, connecting resource depletion to the End fight.
        overworld, pumpkins = self.make_overworld()
        pumpkin_supply = ValueTracker(1.0)
        pumpkin_bar = self.make_pumpkin_bar(pumpkin_supply)
        self.clear()
        self.set_camera_orientation(phi=50 * DEGREES, theta=-48 * DEGREES, zoom=0.64)
        self.add(overworld, pumpkins)
        # Add HUD last so Cairo cannot paint the 3D terrain over it.
        self.add_fixed_in_frame_mobjects(year, health_ui, pumpkin_bar)
        depletion = UpdateFromAlphaFunc(
            pumpkins,
            lambda group, alpha: self.update_pumpkins(group, alpha),
        )
        self.play(
            clock.animate.set_value(17.5),
            self.camera.theta_tracker.animate.set_value(-24 * DEGREES),
            pumpkin_supply.animate.set_value(0.12),
            depletion,
            run_time=5.5,
            rate_func=linear,
        )

        # Return to the same fight. Pass the one-billion beat, continue through
        # every recorded hit down to 3 health, then freeze on that final blast.
        self.clear()
        self.add_fixed_in_frame_mobjects(year, health_ui)
        self.set_camera_orientation(phi=63 * DEGREES, theta=-22 * DEGREES, zoom=1.0)
        self.combatants.set_opacity(0)
        self.blast.set_opacity(0)
        for text in self.damage_texts:
            text.set_opacity(0)
        self.add(end_scene)
        for text in self.damage_texts:
            self.add_fixed_orientation_mobjects(text)
        self.dragon.add_updater(lambda mob, dt: self.update_end_action(clock.get_value()))
        self.play(
            clock.animate.set_value(self.ACTIVE_DURATION),
            self.camera.theta_tracker.animate.set_value(-6 * DEGREES),
            run_time=self.ACTIVE_DURATION - 17.5,
            rate_func=linear,
        )
        self.dragon.clear_updaters()
        self.wait(self.FINAL_HOLD)

    # ------------------------------------------------------------------
    # Accurate replay timeline
    # ------------------------------------------------------------------
    def year_at(self, seconds):
        seconds = np.clip(seconds, 0, self.ACTIVE_DURATION)
        if seconds <= self.BILLION_AT:
            return interpolate(self.START_YEAR, self.BILLION_YEAR, seconds / self.BILLION_AT)
        alpha = (seconds - self.BILLION_AT) / (self.ACTIVE_DURATION - self.BILLION_AT)
        return interpolate(self.BILLION_YEAR, self.END_YEAR, alpha)

    def seconds_at(self, year):
        if year <= self.BILLION_YEAR:
            return self.BILLION_AT * (year - self.START_YEAR) / (self.BILLION_YEAR - self.START_YEAR)
        alpha = (year - self.BILLION_YEAR) / (self.END_YEAR - self.BILLION_YEAR)
        return interpolate(self.BILLION_AT, self.ACTIVE_DURATION, alpha)

    def health_at(self, year):
        health = self.START_HEALTH
        for hit_year, _damage, remaining in self.DAMAGE_EVENTS:
            if year >= hit_year:
                health = remaining
        return health

    def year_readout(self, year):
        if year >= 999_500_000:
            value = f"{year / 1_000_000_000:.3f}B YEARS"
        else:
            value = f"{year / 1_000_000:,.0f} MILLION YEARS"
        return Text(value, font="Consolas", weight=BOLD, font_size=22,
                    color="#F2ECDF").to_corner(UR, buff=0.28).shift(LEFT * 0.78 + DOWN * 0.50)

    def health_readout(self, health):
        width = 7.2
        track = RoundedRectangle(width=width, height=0.25, corner_radius=0.03,
                                 fill_color="#2E153A", fill_opacity=0.94,
                                 stroke_color="#15091B", stroke_width=4)
        fill = Rectangle(width=max(0.01, width * health / 200), height=0.19,
                         fill_color="#B638D1", fill_opacity=1, stroke_width=0)
        fill.move_to(track).align_to(track, LEFT)
        value = Text(f"{health} / 200", font="Consolas", weight=BOLD,
                     font_size=17, color=WHITE).next_to(track, DOWN, buff=0.06)
        return VGroup(track, fill, value).to_edge(UP, buff=0.20)

    def make_pumpkin_bar(self, supply):
        """A deliberately unitless visual gauge of the finite pumpkin supply."""
        width = 4.8
        track = RoundedRectangle(
            width=width, height=0.24, corner_radius=0.035,
            fill_color="#24150E", fill_opacity=0.94,
            stroke_color="#100906", stroke_width=3,
        )
        fill = always_redraw(
            lambda: Rectangle(
                width=max(0.01, width * supply.get_value()),
                height=0.17,
                fill_color="#E8872E", fill_opacity=1,
                stroke_width=0,
            ).move_to(track).align_to(track, LEFT)
        )
        label = Text(
            "TOTAL PUMPKINS", font="Consolas", weight=BOLD,
            font_size=16, color="#F3C089",
        ).next_to(track, UP, buff=0.07)
        return VGroup(track, fill, label).to_edge(DOWN, buff=0.24)

    # ------------------------------------------------------------------
    # End scene
    # ------------------------------------------------------------------
    def make_end_world(self):
        self.build_field()
        self.routes_xyz = []
        terrain, debris = self.field_mesh()
        towers, crystals = self.make_towers()
        crystals.set_opacity(0)  # all ten are already gone in this segment
        return VGroup(terrain, debris, towers, self.make_exit_fountain())

    def make_dragon(self, flap=0.0):
        marker = Cube(
            side_length=0.54,
            fill_color="#352044", fill_opacity=1,
            stroke_color="#C06AE0", stroke_width=1.0,
        )
        letter = Text(
            "D", font="Consolas", weight=BOLD, font_size=30,
            color=WHITE,
        ).move_to(OUT * 0.275)
        return VGroup(marker, letter)

    def make_combatants(self):
        creeper = Prism(dimensions=[0.16, 0.16, 0.45], fill_color="#55A84E",
                        fill_opacity=1, stroke_color="#18391A", stroke_width=0.5)
        golem = Cube(side_length=0.20, fill_color="#72DDEA", fill_opacity=1,
                     stroke_color=WHITE, stroke_width=0.5)
        g = Text("G", font="Consolas", weight=BOLD, font_size=12,
                 color="#12343B").move_to(OUT * 0.105)
        group = VGroup(creeper.shift(LEFT * 0.26), VGroup(golem, g).shift(RIGHT * 0.30))
        return group.move_to([0.05, -0.13, 0.67])

    def make_blast(self):
        rays = VGroup()
        for angle in np.linspace(0, TAU, 18, endpoint=False):
            direction = np.array([math.cos(angle), math.sin(angle), 0.45 * math.sin(angle * 3)])
            rays.add(Line(ORIGIN, direction * 0.72, color="#FFF1A3", stroke_width=3))
        rays.add(Circle(radius=0.24, color="#FF855C", stroke_width=5,
                        shade_in_3d=True).rotate(PI / 2, axis=RIGHT))
        return rays.move_to([0, 0, 0.76])

    def dragon_pose(self, seconds):
        # This montage compresses hundreds of millions of years into seconds.
        # Keeping the dragon in its vulnerable fountain perch is clearer than
        # inventing frantic flight between every compressed damage event.
        return np.array([0.0, 0.0, 1.10]), 0.0

    def update_end_action(self, seconds):
        position, heading = self.dragon_pose(seconds)
        fresh = self.make_dragon(flap=0.0).rotate(heading, axis=OUT).move_to(position)
        self.dragon.become(fresh)

        active = None
        for index, (year, damage, _remaining) in enumerate(self.DAMAGE_EVENTS):
            delta = seconds - self.seconds_at(year)
            if -0.55 <= delta <= 0.52:
                active = (index, damage, delta)
        self.combatants.set_opacity(1 if active else 0)
        self.blast.set_opacity(0)
        for text in self.damage_texts:
            text.set_opacity(0)
        if active:
            index, damage, delta = active
            if 0 <= delta <= 0.28:
                pulse = 1 - delta / 0.28
                self.blast.set_opacity(pulse)
                self.blast.scale_to_fit_width(1.1 + (1 - pulse) * 0.8)
            if 0 <= delta <= 0.48:
                text = self.damage_texts[index]
                text.set_opacity(max(0, 1 - delta / 0.48))
                text.move_to([0.68, 0.0, 1.45 + delta * 0.50])

    # ------------------------------------------------------------------
    # Overworld finite-pumpkin cutaway
    # ------------------------------------------------------------------
    def make_overworld(self):
        world = VGroup()
        tile_size = 0.25
        surface, biomes = {}, {}
        palette = {
            "ocean": ("#2E607A", "#39718B"),
            "forest": ("#356747", "#284F39"),
            "plains": ("#78A963", "#8BB66D"),
            "snowy_plains": ("#D8E7ED", "#C4D9E2"),
            "desert": ("#C9AD68", "#D8BE79"),
            "savanna": ("#9AA45B", "#B0AD61"),
            "swamp": ("#566B4C", "#465A41"),
            "mountains": ("#6E7780", "#879099"),
        }
        # Voronoi-like macro regions repeat biomes across the whole map. Each
        # tile represents a large region, not a literal Minecraft block.
        centers = [
            (-33,16,"snowy_plains"),(-23,17,"forest"),(-12,16,"mountains"),
            (0,17,"plains"),(12,16,"forest"),(24,17,"desert"),(34,15,"savanna"),
            (-34,7,"forest"),(-24,6,"plains"),(-13,7,"snowy_plains"),(-2,6,"swamp"),
            (9,7,"plains"),(20,6,"mountains"),(31,7,"desert"),
            (-33,-3,"plains"),(-22,-4,"swamp"),(-11,-3,"forest"),(1,-4,"plains"),
            (13,-3,"savanna"),(24,-4,"desert"),(35,-3,"forest"),
            (-34,-14,"mountains"),(-23,-15,"forest"),(-12,-14,"plains"),
            (0,-16,"snowy_plains"),(12,-14,"swamp"),(23,-15,"plains"),(34,-14,"desert"),
        ]
        x_values = range(-36, 37)
        z_values = range(-21, 22)
        # Do not put a single backing face beneath the map. Cairo's 3D painter
        # ordering can sort that face in front of distant tiles as the camera
        # rotates, making whole regions appear to cull in and out.
        for ix in x_values:
            for iz in z_values:
                river = abs(iz - 2.2 * math.sin(ix * 0.22) + 0.5 * math.sin(ix * 0.73)) < 0.48
                if river:
                    biome = "ocean"
                else:
                    biome = min(
                        centers,
                        key=lambda item: (ix-item[0])**2 + (iz-item[1])**2,
                    )[2]
                variation = (ix * 928371 + iz * 364479 + self.seed) & 1
                color = palette[biome][variation]
                top = 0.035 + 0.010 * (math.sin(ix * 0.41) + math.cos(iz * 0.47) + 2)
                if biome == "mountains":
                    top += 0.08 + 0.025 * (1 + math.sin(ix * 0.35 + iz * 0.24))
                elif biome == "ocean":
                    top = -0.025
                half = tile_size * 0.49
                tile = Polygon(
                    [ix*tile_size-half, iz*tile_size-half, top],
                    [ix*tile_size+half, iz*tile_size-half, top],
                    [ix*tile_size+half, iz*tile_size+half, top],
                    [ix*tile_size-half, iz*tile_size+half, top],
                    fill_color=color, fill_opacity=1,
                    stroke_color="#25333A", stroke_width=0.10,
                    shade_in_3d=True,
                )
                world.add(tile)
                surface[ix, iz], biomes[ix, iz] = top, biome

        # Tiny structure markers provide scale without turning regions into
        # miniature biome dioramas.
        for ix, iz, color in [(-30,15,"#E9C15F"),(-18,8,"#E9C15F"),(6,14,"#B9A27B"),
                              (28,12,"#B9A27B"),(-27,-12,"#9C7A58"),(21,-16,"#9C7A58"),
                              (3,-8,"#E9C15F"),(33,-5,"#B9A27B")]:
            marker = Prism(dimensions=[0.12,0.12,0.18], fill_color=color,
                           fill_opacity=1, stroke_color="#4B3D2D", stroke_width=0.2)
            marker.move_to([ix*tile_size,iz*tile_size,surface[ix,iz]+0.09])
            world.add(marker)

        pumpkins = VGroup()
        positions = []
        eligible = {"snowy_plains", "forest", "plains", "savanna"}
        for iz in range(-20, 21):
            for ix in range(-35, 36):
                placement_roll = self.hash_unit(
                    self.seed ^ self.imul(ix + 409, 0x45D9F3B) ^ self.imul(iz - 211, 0x27D4EB2D)
                )
                if biomes[ix, iz] in eligible and placement_roll < 0.105:
                    positions.append((ix, iz, placement_roll))
        for index, (ix, iz, _placement_roll) in enumerate(positions):
            pumpkin = Cube(side_length=0.075, fill_color="#E8872E",
                           fill_opacity=1, stroke_color="#65310F", stroke_width=0.35)
            pumpkin.move_to([ix * tile_size, iz * tile_size, surface[ix,iz] + 0.038])
            depletion_roll = self.hash_unit(
                self.seed ^ self.imul(ix - 73, 0x165667B1) ^ self.imul(iz + 151, 0x9E3779B1)
            )
            pumpkin.depletion_order = int(depletion_roll * max(1, len(positions)))
            pumpkin.original_width = 0.075
            pumpkins.add(pumpkin)
        return world, pumpkins

    @staticmethod
    def update_pumpkins(group, alpha):
        total = max(1, len(group))
        # Leave a visibly finite remnant rather than claiming literal extinction
        # at one billion years. Removed pumpkins shrink into their voxel first.
        consumed = int(total * 0.88 * alpha)
        for pumpkin in group:
            rank = getattr(pumpkin, "depletion_order", 0)
            target = 0.03 if rank < consumed else 1.0
            current = max(0.001, pumpkin.width / getattr(pumpkin, "original_width", 0.075))
            if abs(current - target) > 0.01:
                pumpkin.scale(target / current)
            pumpkin.set_opacity(0 if target < 0.1 else 1)


class DragonWaitingWorldPreview(DragonWaitingMontage):
    """Fast still for tuning the macro-world without rendering the montage."""

    def construct(self):
        self.camera.background_color = "#060509"
        self.load_replay()
        self.set_camera_orientation(phi=52 * DEGREES, theta=-42 * DEGREES, zoom=0.82)
        world, pumpkins = self.make_overworld()
        self.update_pumpkins(pumpkins, 0.45)
        self.add(world, pumpkins)
