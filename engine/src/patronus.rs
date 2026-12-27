//! Corporeal Patronus. Both the renderer and the fear test use this path.
use super::*;
pub(super) const EXTRA: f32 = 3.;
#[unsafe(no_mangle)]
pub extern "C" fn ward_duration(rank: i32) -> f32 {
    6. + EXTRA * rank.clamp(0, 4) as f32
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct Guardian {
    pub p: V,
    pub z: f32,
    pub axis: V,
    pub dir: V,
    pub age: f32,
    pub scale: f32,
    pub pitch: f32,
    pub charge: V,
    pub side: f32,
    pub reach: f32,
    pub burst_age: f32,
}
fn ease(x: f32) -> f32 {
    let t = x.clamp(0., 1.);
    t * t * (3. - 2. * t)
}
impl World {
    pub(super) fn summon(&mut self) {
        let refresh = self.nova > 0.;
        self.nova = ward_duration(self.skills[6]);
        self.center = self.pos;
        self.pulse_z = self.ground;
        let axis = V::polar(self.yaw);
        let mut target = axis;
        let mut best = 0.;
        for e in &mut self.enemy {
            e.ward_until = 0.;
        }
        // Recasting refreshes the ward and the launch burst. Keep the
        // existing animal in stride instead of teleporting it to the wand.
        if refresh {
            self.stag.burst_age = 0.;
            return;
        }
        for e in &self.enemy {
            if e.hp <= 0. {
                continue;
            }
            let d = e.p - self.pos;
            let alignment = d.norm().dot(axis);
            if alignment < 0.26 || d.len() > if self.flying == 0 { 18. } else { 33. } {
                continue;
            }
            let s = (if e.kind >= 3 { 2.0 } else { 1. }) * (0.5 + alignment) / (4. + d.len());
            if s > best && self.visible(self.pos, self.ground, e.p, e.floor) {
                best = s;
                target = d.norm();
            }
        }
        let side = if target.dot(axis.side()) > 0.22 {
            -1.
        } else {
            1.
        };
        self.stag = Guardian {
            p: self.pos,
            z: self.ground,
            axis,
            dir: axis,
            age: 0.,
            scale: 0.,
            pitch: self.pitch.clamp(-0.6, 0.6),
            charge: target,
            side,
            reach: 0.,
            burst_age: 0.,
        };
    }
    pub(super) fn run_guardian(&mut self, dt: f32) {
        if self.nova <= 0. {
            return;
        }
        let mut a = self.stag;
        let t = a.age + dt;
        a.burst_age += dt;
        a.age = t;
        let air = self.flying != 0;
        let open = ease(t / 0.54);
        let leap = ease((t - 0.17) / 1.12);
        let rush = ease((t - 1.12) / 1.16);
        let range = if air { 21. } else { 9.4 };
        let f = a.axis;
        let across = f.side() * a.side;
        let aim = (f * (1. - rush) + a.charge * rush).norm();
        let offset = across * ((1.41 - 3.20 * leap) * (1. - rush) * open);
        let launch = aim * (0.4 + 3.92 * open + 0.56 * leap + range * rush) + offset;
        // Peel away from the first charge in an arc. Rotate in world space,
        // not view space, so looking around doesn't drag the guardian.
        let lap = (t - 2.08).max(0.);
        let angular_speed = 2.15;
        let angle = angular_speed * (lap - 0.34 * (1. - (-lap / 0.34).exp()));
        let (sn, cs) = angle.sin_cos();
        let radial = a.charge * cs + a.charge.side() * (sn * a.side);
        let tangent = radial.side() * a.side;
        let orbit = ease(lap / 1.04);
        let orbit_radius = if air { 7.6 } else { 5.25 };
        let radius = orbit_radius * (1. + 0.084 * (angle * 2.).sin());
        let wish = launch * (1. - orbit) + radial * (radius * orbit);
        // Clip the path along the same line of sight as a wand shot.
        // This also protects the library directly above the entrance hall.
        let place = |d: V| {
            let q = self.pos + d;
            let h = if air {
                self.ground + d.len() * a.pitch.sin() * (1. - orbit) + 0.62 * sn * orbit
            } else {
                paths::ground_hint(q, self.ground)
            };
            (q, h)
        };
        let passable = |offset: V| {
            let (q, h) = place(offset);
            self.visible(self.pos, self.ground, q, h)
                && if air {
                    flight::roof(q) < h + 0.4
                } else {
                    paths::air(q, h)
                }
        };
        // Move inwards immediately if the player runs up to a wall, then
        // ease out as a doorway opens. Do not interpolate through masonry.
        let distance = wish.len();
        let direction = wish.norm();
        let mut reach = distance;
        if !passable(wish) {
            let (mut l, mut r) = (0., distance);
            for _ in 0..9 {
                let mid = (l + r) * 0.5;
                if passable(direction * mid) {
                    l = mid;
                } else {
                    r = mid;
                }
            }
            reach = (l - 0.78).max(l * 0.52);
        }
        if t > 2.08 {
            reach = reach.min(a.reach + dt * if air { 24. } else { 12. });
        }
        if !passable(direction * reach) {
            reach = 0.;
        }
        a.reach = reach;
        let (p, z) = place(direction * reach);
        let turn = ease((t - 1.07) / 0.78);
        let depart = ease(t / 0.39);
        let facing = (aim * (1. - 1.26 * depart + 1.26 * turn)
            - across * (0.98 * depart * (1. - turn)))
            .norm();
        let curve = ease(lap / 0.56);
        let bank = 0.64 * (1. - orbit);
        let running = (tangent - radial * bank).norm();
        a.dir = (facing * (1. - curve) + running * curve).norm();
        a.p = p;
        a.z = z;
        a.scale = (open * (1.08 - 0.16 * orbit) * (0.56 + 0.44 * ease(t / 0.39)))
            .min((p - self.pos).len() * 0.302);
        self.stag = a;
        let radius = if air { 18. } else { 9.8 };
        let wave = radius * ease(a.burst_age / 0.51);
        for i in 0..MAX {
            let e = self.enemy[i];
            if e.hp <= 0. || t < e.ward_until {
                continue;
            }
            let burst = a.burst_age < 0.58
                && paths::distance(self.center, self.pulse_z, e.p, e.floor) < wave
                && self.visible(self.center, self.pulse_z, e.p, e.floor);
            let swept = t > 0.31
                && self.nova > 0.18
                && a.scale > 0.06
                && paths::distance(p, z, e.p, e.floor) < (if air { 5.4 } else { 3.15 }) * a.scale
                && self.visible(p, z, e.p, e.floor)
                && self.visible(self.pos, self.ground, e.p, e.floor);
            // A short outward pulse on each lap covers the blind side.
            // Each target has its own lockout, including resistant bosses.
            let returning = lap > 0.6
                && angle % TAU < 0.42
                && self.nova > 0.18
                && paths::distance(self.pos, self.ground, e.p, e.floor)
                    < (if air { 9. } else { 5.6 })
                && self.visible(self.pos, self.ground, e.p, e.floor);
            if !burst && !swept && !returning {
                continue;
            }
            let dir = (e.p - self.pos).norm();
            let away = if swept {
                (dir + (e.p - p).norm() * 0.55 + a.dir * 0.28).norm()
            } else {
                dir
            };
            let victim = &mut self.enemy[i];
            victim.ward_until = t + if e.kind >= 3 { 3.15 } else { 2.2 };
            victim.fear = if e.kind >= 3 { 0.46 } else { 1.42 };
            victim.flee = if away.len() > 0.01 { away } else { f };
            let initial = burst || (e.ward_until <= 0. && t <= 2.54);
            let damage = if initial {
                3.55 + self.skills[6] as f32
            } else {
                1.15 + self.skills[6] as f32 * 0.38
            };
            self.hit(
                i,
                damage,
                if air {
                    39.
                } else if initial {
                    22.
                } else {
                    14.
                },
            );
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn room() -> World {
        let mut g: World = unsafe { std::mem::zeroed() };
        g.reset(311, false);
        g.enemy.fill(Shade::default());
        g.cool = 20.;
        g.spawn = 20.;
        g.pos = V { x: 0., y: -14. };
        g.yaw = 0.;
        g.pitch = 0.;
        g
    }

    #[test]
    fn burst_repel_then_reset() {
        let mut g = room();
        g.create(V { x: 0., y: -12. }, 0, 0.);
        g.enemy[0].hp = 20.;
        g.enemy[0].age = 1.;
        g.tick(0.01, 0., 0., 2);
        assert_eq!(g.enemy[0].hp, 20.);
        for _ in 0..70 {
            g.tick(0.01, 0., 0., 2);
        }
        assert!((g.enemy[0].hp - 16.45).abs() < 0.001);
        assert!(g.enemy[0].fear > 0. && g.enemy[0].p.y > -9. && g.hp == 100.);
        assert!(g.stag.scale > 1. && g.shock > 8.);
        let age = g.stag.age;
        g.mode = PAUSE;
        g.tick(0.01, 0., 0., 0);
        assert_eq!(g.stag.age, age);
        g.mode = LIVE;
        for _ in 0..565 {
            g.tick(0.01, 0., 0., 0);
        }
        assert_eq!(g.nova, 0.);
        assert_eq!(g.enemy[0].fear, 0.);
        // After returning, the same enemy is caught by the orbit.
        assert!((g.enemy[0].hp - (20. - 3.55 - 1.15)).abs() < 0.001);
        g.shock = 0.;
        g.tick(0.01, 0., 0., 2);
        assert_eq!(g.enemy[0].ward_until, 0.);
        g.reset(18, false);
        assert_eq!(g.nova, 0.);
        assert_eq!(g.stag.scale, 0.);
    }

    #[test]
    fn charge_extends_beyond_the_initial_wave() {
        let mut g = room();
        g.create(V { x: 0., y: -0.5 }, 0, 0.);
        g.create(V { x: 0., y: -24.3 }, 0, 0.);
        g.summon();
        for i in 1..=250 {
            g.nova -= 0.01;
            g.run_guardian(0.01);
            if i <= 100 {
                assert_eq!(g.kills, 0);
            }
        }
        assert_eq!(g.kills, 1);
        assert!(g.enemy[0].ward_until > 0.);
        assert_eq!(g.enemy[1].ward_until, 0.);
        assert!(g.vanishing[0].flee.y > 0.7);
    }

    #[test]
    fn columns_and_upper_floors_block_the_guardian() {
        for (pos, foe, h) in [
            (V { x: 4.12, y: -14. }, V { x: 4.12, y: -7. }, 0.),
            (V { x: 13., y: -66. }, V { x: 13., y: -65. }, 7.2),
        ] {
            let mut g = room();
            g.pos = pos;
            assert!(!g.visible(pos, 0., foe, h));
            g.create(foe, 0, h);
            g.summon();
            for _ in 1..=260 {
                g.nova -= 0.01;
                g.run_guardian(0.01);
                assert_eq!(g.enemy[0].ward_until, 0.);
                assert!(g.visible(pos, 0., g.stag.p, g.stag.z));
            }
        }
    }

    #[test]
    fn flight_follows_pitch_and_respects_boss_resistance() {
        let mut g = room();
        g.pos = V { x: -140., y: -36. };
        g.ground = 26.;
        g.pitch = 0.32;
        g.flying = 1;
        g.level = 13;
        g.create(V { x: -140., y: -12. }, 3, 33.);
        let hp = g.enemy[0].hp;
        g.summon();
        for _ in 1..=245 {
            g.nova -= 0.01;
            g.run_guardian(0.01);
            assert!(g.stag.z > g.ground && g.stag.dir.len() > 0.99);
        }
        assert!((hp - g.enemy[0].hp - 3.55).abs() < 0.001);
        assert!(g.enemy[0].fear > 0. && g.enemy[0].fear < 0.5);
    }
    #[test]
    fn upgrade_and_refresh_keep_the_guardian_in_stride() {
        let mut g = room();
        g.pulse();
        for _ in 0..403 {
            g.tick(0.01, 0., 0., 0);
        }
        for rank in 1..=4 {
            let time = g.nova;
            let age = g.stag.age;
            let p = g.stag.p;
            g.pending = 1;
            g.choices = [6, 1, 2];
            g.choose(0);
            assert!((g.nova - time - 3.).abs() < 0.001);
            assert_eq!(g.shock, 0.);
            g.tick(0.01, 0., 0., 2);
            assert_eq!(g.nova, 6. + 3. * rank as f32);
            assert!((g.stag.p - p).len() < 0.25 && g.stag.age > age);
        }
        for _ in 0..1780 {
            g.tick(0.01, 0., 0., 0);
        }
        assert!(g.nova > 0.1 && g.stag.scale > 0.1);
        for _ in 0..25 {
            g.tick(0.01, 0., 0., 0);
        }
        assert_eq!(g.nova, 0.);
    }

    #[test]
    fn circling_follows_the_player_on_foot_and_in_flight() {
        for flying in [0, 1] {
            let mut g = room();
            g.flying = flying;
            g.ground = if flying == 1 { 65. } else { 0. };
            g.pos = V {
                x: if flying == 1 { -152. } else { -46. },
                y: -45.,
            };
            g.skills[6] = 4;
            g.summon();
            let mut quadrants = 0;
            for i in 1..=1700 {
                g.pos.y += 0.006;
                g.yaw += 0.04;
                g.nova -= 0.01;
                g.run_guardian(0.01);
                let delta = g.stag.p - g.pos;
                if i >= 330 {
                    assert!(delta.len() > 4. && delta.len() < 9.);
                    assert!(g.stag.dir.len() > 0.99);
                    quadrants |= 1 << ((delta.x > 0.) as i32 + 2 * (delta.y > 0.) as i32);
                }
            }
            assert_eq!(quadrants, 15);
        }
    }

    #[test]
    fn repeated_passes_repel_new_and_returning_enemies_with_a_lockout() {
        let mut g = room();
        g.skills[6] = 4;
        g.pos = V { x: -46., y: -36. };
        g.pulse();
        for _ in 0..420 {
            g.tick(0.01, 0., 0., 0);
        }
        g.create(g.stag.p, 2, 0.);
        g.enemy[0].hp = 100.;
        let mut hits = vec![];
        for _ in 0..980 {
            // A persistent foe following the stag must not take 120 hits/s.
            g.enemy[0].p = g.stag.p;
            let before = g.enemy[0].hp;
            g.tick(0.01, 0., 0., 0);
            if g.enemy[0].hp < before {
                hits.push(g.time);
                assert!(g.enemy[0].fear > 1.);
            }
        }
        assert!(hits.len() >= 4 && hits.windows(2).all(|w| w[1] - w[0] > 2.19));
    }

    #[test]
    fn no_deadline_after_three_minutes() {
        let mut g = room();
        g.time = 179.94;
        g.next_boss = 230.;
        for _ in 0..120 {
            g.tick(0.01, 0., 0., 0);
        }
        assert!(g.time > 181. && g.mode == LIVE && g.wave == 8);
    }
}
