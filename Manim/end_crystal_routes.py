"""Narration insert: one down, nine to go ... once in a while a shot connected.

Render: manim -pqh end_crystal_routes.py EndCrystalRoutes
Preview still: manim -ql -s end_crystal_routes.py EndCrystalRoutesPreview

Illustrative reconstruction, NOT a literal replay of individual steps/shots.
Debris uses the exporter's 26k scatter / 900 mound / 130 drift composition,
aggregated into grounded 4x4-block columns. No per-block historical claim.
Seven further hits leave two crystals for the following narration segment.
"""
import math
import numpy as np
from manim import *
from end_accumulation_3d import EndAccumulation3D


class EndCrystalRoutes(EndAccumulation3D):
    DURATION = 18.0
    STILL_AT = None
    CELL = 4
    CYAN = "#71DEEF"

    def construct(self):
        self.camera.background_color = self.BG
        self.load_replay()
        self.set_camera_orientation(phi=61 * DEGREES, theta=-58 * DEGREES, zoom=0.94)
        self.rng = np.random.default_rng(self.seed & 0xFFFFFFFF)
        self.build_field()
        self.routes_xyz = [self.walking_route(i) for i in range(1, 8)]
        terrain, deposits = self.field_mesh()
        towers, self.crystals = self.make_towers()
        self.crystals[0].set_opacity(0)
        self.add(terrain, deposits, towers, self.crystals, self.make_exit_fountain())
        platform_top = self.ground(100, 0)
        platform = Prism(dimensions=[0.65, 0.65, 0.12], fill_color=self.OBSIDIAN,
                         fill_opacity=1, stroke_width=0.4)
        platform.move_to(self.world(100, 0, platform_top) - OUT * 0.06)
        self.add(platform)

        # Restrained labels: no title, no rapidly changing year counter.
        label = Text("END PLATFORM", font="Consolas", font_size=12, color=self.MUTED)
        label.move_to(platform.get_center() + np.array([0.3, 0, -0.25]))
        self.add_fixed_orientation_mobjects(label)
        self.badges = []
        for count in range(1, 9):
            badge = Text(f"{count} / 10", font="Consolas", font_size=25,
                         color=self.CRYSTAL).to_corner(UR, buff=0.35)
            self.add_fixed_in_frame_mobjects(badge)
            badge.set_opacity(0)
            self.badges.append(badge)

        self.walkers = []
        self.traces = []
        self.shots = []
        self.bursts = []
        for index, points in enumerate(self.routes_xyz):
            # Hostile target at each perch: snowballs are provocation shots,
            # not a depiction of golems deliberately targeting crystals.
            toward = self.crystals[index+1].get_center() - points[-1]
            toward[2] = 0
            toward /= max(1e-9,np.linalg.norm(toward))
            enderman = Prism(dimensions=[0.07,0.07,0.22],fill_color="#211A2A",
                             fill_opacity=1,stroke_color="#A178BC",stroke_width=0.4)
            enderman.move_to(points[-1] + toward*0.08 - OUT*0.02)
            self.add(enderman)
            trace = VMobject(stroke_color=self.CYAN, stroke_width=2.1)
            trace.set_points_as_corners(points)
            visible = trace.copy().set_opacity(0)
            self.add(visible)
            self.traces.append((trace, visible))
            # Three arrivals per route: a successful golem and two companions.
            for follower in range(3):
                marker = Cube(side_length=0.24, fill_color=self.CYAN,
                              fill_opacity=1, stroke_color="#CEF8FF", stroke_width=0.6)
                letter = Text("G", font="Consolas", font_size=14, color="#08363F")
                letter.move_to(OUT * 0.125)
                mob = VGroup(marker, letter).set_opacity(0)
                self.add(mob)
                self.walkers.append((index, follower, mob))
            for attempt in range(6):
                ball = Dot3D(radius=0.033, color=WHITE, resolution=(4, 6)).set_opacity(0)
                self.add(ball)
                self.shots.append((index, attempt, ball))
            rays = VGroup(*[
                Line(ORIGIN, np.array([math.cos(a), math.sin(a), 0.4 * math.sin(a * 3)]) * 0.4,
                     color=self.CRYSTAL, stroke_width=2)
                for a in np.linspace(0, TAU, 10, endpoint=False)
            ])
            rays.move_to(self.crystals[index + 1].get_center()).set_opacity(0)
            self.add(rays)
            self.bursts.append(rays)

        # One clock drives every object and camera: no animation-queue drift.
        clock = ValueTracker(0)
        self.update_scene(0)
        if self.STILL_AT is not None:
            self.update_scene(float(self.STILL_AT))
            return
        # Attach the clock to the FIRST scene object so Cairo treats the whole
        # orbiting scene as moving, rather than caching the terrain and actors
        # into a stale static background behind a late invisible driver.
        terrain.add_updater(lambda _m, dt: self.update_scene(clock.get_value()))
        self.play(clock.animate.set_value(self.DURATION), run_time=self.DURATION, rate_func=linear)
        terrain.clear_updaters()

    def ground(self, x, z):
        # Smooth, voxel-quantized low relief, rather than per-cell hash spikes.
        return round(66 - math.hypot(x, z) * 0.085 + 2 * math.sin(x * 0.06)
                     + 1.5 * math.cos(z * 0.07))

    def end_surface_height(self, x, z):
        return self.ground(x, z)

    def world(self, x, z, y):
        return np.array([x * self.WORLD_SCALE, z * self.WORLD_SCALE,
                         (y - self.BASE_Y) * self.HEIGHT_SCALE])

    def build_field(self):
        self.field = {}
        centers = []
        for _ in range(900):
            angle = self.rng.uniform(0, TAU)
            radius = math.sqrt(self.rng.uniform()) * 86
            centers.append((math.cos(angle) * radius, math.sin(angle) * radius,
                            self.rng.uniform(3, 10), self.rng.integers(1, 7)))
        drifts = []
        for _ in range(130):
            angle = self.rng.uniform(0, TAU)
            radius = math.sqrt(self.rng.uniform()) * 82
            drifts.append((math.cos(angle) * radius, math.sin(angle) * radius,
                           self.rng.uniform(9, 27), self.rng.uniform(7, 22), self.rng.integers(4, 14)))
        for x in range(-92, 93, self.CELL):
            for z in range(-92, 93, self.CELL):
                if math.hypot(x, z) > 89 + 2 * math.sin(math.atan2(z, x) * 9):
                    continue
                depth = float(self.rng.integers(1, 4))
                for cx, cz, radius, peak in centers:
                    depth = max(depth, peak * max(0, 1 - math.hypot(x-cx, z-cz)/radius))
                for cx, cz, rx, rz, peak in drifts:
                    d = ((x-cx)/rx)**2 + ((z-cz)/rz)**2
                    depth = max(depth, peak * max(0, 1-d))
                # Protect the fountain and pillar footprints.
                protected = math.hypot(x, z) < 8 or any(math.hypot(x-tx, z-tz) < 5 for tx, tz, _ in self.TOWERS)
                self.field[x, z] = self.ground(x, z) + (0 if protected else round(depth))

    def walking_route(self, index):
        tx, tz, ty = self.TOWERS[index]
        angle = math.atan2(tz, tx)
        target = np.array([tx + math.cos(angle)*12, tz + math.sin(angle)*12])
        # A wandering approach followed by a supported rubble ascent. Synthetic
        # route anchors; not pathfinding evidence from the JSONL.
        anchors = [np.array([100., 0.]), np.array([76., 0.])]
        # Take the outside of the pillar ring; a straight chord would bury or
        # intersect unrelated towers and make the shots unreadable.
        for a in np.linspace(0, angle, max(3,int(abs(angle)*8))):
            r = 69 + 3*math.sin(a*5 + index)
            anchors.append(np.array([math.cos(a)*r,math.sin(a)*r]))
        anchors.append(target)
        cells = []
        for a, b in zip(anchors, anchors[1:]):
            for t in np.linspace(0, 1, max(2, int(np.linalg.norm(b-a)) + 1)):
                p = a + (b-a)*t
                cell = tuple(int(round(v/self.CELL))*self.CELL for v in p)
                if not cells or cells[-1] != cell:
                    cells.append(cell)
        for j, (x,z) in enumerate(cells):
            ramp = self.ground(x,z) + max(0, (j / max(1,len(cells)-1) - 0.45)/0.55) * max(0, ty-7-self.ground(x,z))
            for dx,dz in ((0,0), (self.CELL,0), (-self.CELL,0), (0,self.CELL), (0,-self.CELL)):
                cell=(x+dx,z+dz)
                self.field[cell] = max(self.field.get(cell,self.ground(*cell)), round(ramp) - (2 if dx or dz else 0))
        # Store cells until all routes have contributed to shared supports.
        return cells

    def field_mesh(self):
        terrain, debris = VGroup(), VGroup()
        colors = ["#876447", "#9C7951", "#687E48", "#B4A071", "#72716A"]
        for (x,z), top in self.field.items():
            base = self.ground(x,z)
            terrain.add(self.column(x,z,base-4,base,self.END_STONE, include_top=top==base))
            if top > base:
                color = colors[int(self.rng.integers(len(colors)))]
                debris.add(self.column(x,z,base,top,color))
        # Convert to 3D only after final shared terrain heights are known.
        for i,cells in enumerate(self.routes_xyz):
            points = []
            for j,(x,z) in enumerate(cells):
                p = self.world(x,z,self.field[x,z]) + OUT * 0.13
                if points:
                    previous = points[-1]
                    # Step up before moving across the higher support.
                    elbow = np.array([previous[0], previous[1], p[2]]) if p[2] > previous[2] else np.array([p[0],p[1],previous[2]])
                    points.append(elbow)
                points.append(p)
            self.routes_xyz[i] = np.array(points)
        return terrain,debris

    def column(self,x,z,bottom,top,color,include_top=True):
        # Merged column faces, not thousands of hidden internal cube faces.
        h = self.CELL/2
        a,b,c,d = [self.world(x+dx,z+dz,top) for dx,dz in [(-h,-h),(h,-h),(h,h),(-h,h)]]
        faces = [(a,b,c,d)] if include_top else []
        # Only exposed side strips survive; adjacent columns hide the rest.
        for p,q,neighbor in [(a,b,(x,z-self.CELL)),(b,c,(x+self.CELL,z)),
                              (c,d,(x,z+self.CELL)),(d,a,(x-self.CELL,z))]:
            low = max(bottom,self.field.get(neighbor,bottom))
            if low >= top:
                continue
            pp,qq = p.copy(),q.copy()
            pp[2] = qq[2] = (low-self.BASE_Y)*self.HEIGHT_SCALE
            faces.append((pp,qq,q,p))
        return VGroup(*[Polygon(*pts,fill_color=color,fill_opacity=1,stroke_color="#43392D",stroke_width=0.18,
                               shade_in_3d=True)
                        for pts in faces])

    @staticmethod
    def position(points, fraction):
        lengths = np.linalg.norm(np.diff(points,axis=0),axis=1)
        cumulative = np.r_[0,np.cumsum(lengths)]
        distance = np.clip(fraction,0,1)*cumulative[-1]
        j = min(len(points)-2,max(0,int(np.searchsorted(cumulative,distance,side="right")-1)))
        return interpolate(points[j], points[j+1], (distance-cumulative[j])/max(1e-9,lengths[j]))

    def update_scene(self,t):
        self.set_camera_orientation(phi=61*DEGREES,theta=(-58 + t*2.0)*DEGREES,zoom=0.94)
        # Hits span the narration; the last two crystals remain deliberately.
        hits = [5.0 + i*1.75 for i in range(7)]
        count = 1 + sum(t >= hit for hit in hits)
        for i,badge in enumerate(self.badges):
            badge.set_opacity(1 if i == count-1 else 0)
        for i,(full,visible) in enumerate(self.traces):
            progress = np.clip((t - i*1.75)/3.7,0,1)
            visible.pointwise_become_partial(full,0,max(0.0001,progress))
            visible.set_stroke(opacity=0.85 if t < hits[i] else 0.16)
            self.crystals[i+1].set_opacity(0 if t >= hits[i] else 1)
            pulse = (t-hits[i])/0.4
            self.bursts[i].set_opacity(max(0,1-pulse) if 0 <= pulse <= 1 else 0)
        for i,follower,mob in self.walkers:
            elapsed = t - i*1.75 - follower*0.42
            p = np.clip(elapsed/(3.7+follower*0.25),0,1)
            mob.move_to(self.position(self.routes_xyz[i],p))
            mob.set_opacity(1 if elapsed >= 0 and t < hits[i]+0.6 else 0)
        for i,attempt,ball in self.shots:
            hit = hits[i]
            # Five failed shots, then one connecting shot; not a probability estimate.
            launch = hit - 1.05 + attempt*0.15
            age = (t-launch)/0.30
            if not 0 <= age <= 1:
                ball.set_opacity(0)
                continue
            start = self.routes_xyz[i][-1] + OUT*0.08
            target = self.crystals[i+1].get_center()
            if attempt != 5:
                target = target + np.array([(-1 if attempt%2 else 1)*(0.4+attempt*0.08),0.35, -0.4])
            ball.move_to(interpolate(start,target,age)+OUT*(0.13*math.sin(PI*age)))
            ball.set_opacity(1)


class EndCrystalRoutesPreview(EndCrystalRoutes):
    STILL_AT = 12.4
