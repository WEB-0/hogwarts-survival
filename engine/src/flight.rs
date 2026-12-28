use super::*;
use std::sync::OnceLock;
// Half-metre height samples rasterised from the same meshes as the Metal scene.
const W: usize = 1280;
const H: usize = 1152;
static ROOFS: OnceLock<Vec<f32>> = OnceLock::new();
#[unsafe(no_mangle)]
pub unsafe extern "C" fn install_roofs(raw: *const f32, w: usize, h: usize) {
    assert_eq!((w, h), (W, H));
    ROOFS.get_or_init(|| unsafe { std::slice::from_raw_parts(raw, w * h) }.to_vec());
}
pub fn roof(q: V) -> f32 {
    if let Some(grid) = ROOFS.get() {
        let x = ((q.x + 340.) * 2.) as usize;
        let y = ((q.y + 330.) * 2.) as usize;
        grid[y.min(H - 1) * W + x.min(W - 1)]
    } else if paths::pitch(q) || q.x > -120. {
        0.
    } else {
        -18.77
    }
}
pub fn locked(q: V) -> bool {
    paths::pitch(q)
        || (q.y >= 11.48 && q.y <= 24. && (q.x + 72.).abs() < 5.)
        || (q.x >= -108.5 && q.x < -96. && (q.y - 72.).abs() < 4.1)
}
// Flight speeds in metres per second, independent of the combat clock.
pub const CRUISE: f32 = 15.;
pub const DODGE: f32 = 34.;
pub const CLIMB: f32 = 12.;
pub const PURSUIT_CLIMB: f32 = 13.5;
pub const PURSUIT_MAX: f32 = 22.;

pub fn pursuit_speed(base: f32, rider: f32, lunging: bool) -> f32 {
    // Apply the cap after the fast variant's lunge, even late in a run.
    let chase = 2.15 * base + 0.55 * rider;
    (chase * if lunging { 1.4 } else { 1. }).min(PURSUIT_MAX)
}

pub const RACKS: [V; 2] = [V { x: -70.95, y: 9.28 }, V { x: -111., y: 73.38 }];
fn sky_clear(p: V, z: f32, q: V, h: f32) -> bool {
    let n = ((q - p).len() * 2.1).ceil() as i32;
    for i in 1..n {
        let t = i as f32 / n as f32;
        if roof(p + (q - p) * t) > z + (h - z) * t + 1.1 {
            return false;
        }
    }
    true
}
impl World {
    pub(super) fn visible(&self, p: V, z: f32, q: V, h: f32) -> bool {
        if self.flying != 0 {
            return sky_clear(p, z, q, h);
        }
        if self.level < 10 && (locked(p) || locked(q)) {
            return false;
        }
        paths::clear(p, z, q, h)
    }
    fn field(&self) -> Option<f32> {
        let q = self.pos;
        if !paths::outdoor(q) || q.x > -30. || locked(q) && self.level < 10 {
            return None;
        }
        let valid = paths::pitch(q)
            || (q.x < -119. && q.y < 0.)
            || (q.x > -62. && q.x < -31. && q.y < -18. && q.y > -72.)
            || RACKS.iter().any(|r| (*r - q).len() < 2.45);
        let h = paths::surface(q);
        (valid && roof(q) < h + 1.25).then_some(h)
    }
    pub(super) fn status(&self) -> i32 {
        if self.flying != 0 {
            if self.takeoff > 0. {
                return 5;
            }
            if let Some(h) = self.field() {
                return if self.ground - h < 5.8 { 3 } else { 4 };
            }
            return 5;
        }
        if self.level < 10 {
            return 0;
        }
        if self.owns == 0 {
            return if RACKS.iter().any(|r| (*r - self.pos).len() < 4.15) {
                1
            } else {
                0
            };
        }
        if self.field().is_some() {
            2
        } else {
            0
        }
    }
    pub(super) fn mount(&mut self) {
        let status = self.status();
        if status == 1 || status == 2 {
            if status == 1 && roof(self.pos) > self.ground + 1.25 {
                self.pos = *RACKS
                    .iter()
                    .find(|p| (**p - self.pos).len() < 4.15)
                    .unwrap();
            }
            self.owns = 1;
            self.flying = 1;
            self.vz = 4.;
            self.takeoff = 1.15;
            self.stair = -1;
            self.layer = 0;
        } else if status == 3 {
            self.flying = 0;
            self.ground = paths::surface(self.pos);
            self.vz = 0.;
            self.takeoff = 0.;
            self.walk_room(V::default());
        } else {
            return;
        }
        self.dodge = 0.;
        self.vel = V::default();
        self.imm = self.imm.max(0.9);
        self.sounds |= 8;
        self.particles(self.pos, self.ground + 0.85, 0, 32);
        // Entering a different traversal mode keeps both elites and their HP.
        for h in &mut self.duel {
            h.windup = 0.;
            h.impact = 0.;
            h.spell_delay = h.spell_delay.max(1.2);
        }
        if self.flying == 0 {
            for e in &mut self.enemy {
                if e.hp <= 0. {
                    continue;
                }
                if let Some((p, h)) = paths::place_monster(e.p, self.ground) {
                    e.p = p;
                    e.floor = h;
                    e.steer = 0.;
                } else if e.kind >= 3 {
                    e.age = 21.;
                    e.p = self.pos + V::polar(self.yaw) * 38.;
                } else {
                    e.hp = 0.;
                }
            }
        }
    }
    pub(super) fn fly(&mut self, dt: f32, speed: V, buttons: i32) {
        let up = (buttons & 16 != 0) as i32;
        let down = (buttons & 32 != 0) as i32;
        self.takeoff = (self.takeoff - dt).max(0.);
        let target = if self.takeoff > 0. {
            9.7
        } else {
            (up - down) as f32 * CLIMB
        };
        self.vz += (target - self.vz) * (dt * 7.).min(1.);
        self.ground = (self.ground + self.vz * dt).clamp(roof(self.pos) + 0.72, 158.);
        if self.ground <= roof(self.pos) + 0.721 {
            self.vz = self.vz.max(0.);
        }
        let d = speed * dt;
        for step in [V { x: d.x, y: 0. }, V { x: 0., y: d.y }] {
            let q = self.pos + step;
            if q.x.abs() > if q.x < 0. { 326. } else { 287. } || q.y < -317. || q.y > 232. {
                self.blocked = 1.;
                continue;
            }
            let min_h = roof(q) + 0.72;
            if min_h <= self.ground + 0.44 {
                self.pos = q;
                self.ground = self.ground.max(min_h);
            } else {
                self.blocked = 0.5;
            }
        }
        self.bank += ((-self.vel.dot(V::polar(self.yaw).side()) / 24.).clamp(-1., 1.) - self.bank)
            * (dt * 4.2).min(1.);
        self.zone = if paths::pitch(self.pos) {
            14
        } else if self.pos.x < -139. || roof(self.pos) < -18.5 {
            15
        } else {
            16
        };
    }
    pub(super) fn sky_spawn(&mut self) -> Option<(V, f32)> {
        let forward = if self.vel.len() > 2. {
            self.vel.y.atan2(-self.vel.x) - std::f32::consts::FRAC_PI_2
        } else {
            self.yaw
        };
        for j in 0..25 {
            let a = if j < 14 {
                forward + (self.rand() - 0.5) * 2.54
            } else {
                self.rand() * TAU
            };
            let r = 17. + self.rand() * 13.;
            let p = self.pos + V::polar(a) * r;
            let h = (self.ground + self.rand() * 12. - 6.).max(roof(p) + 1.1);
            if (self.ground - h).abs() < 12. && sky_clear(self.pos, self.ground, p, h) {
                return Some((p, h));
            }
        }
        None
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn broom_status(g: &World) -> i32 {
    g.status()
}
#[unsafe(no_mangle)]
pub extern "C" fn rack_position(n: usize) -> V {
    RACKS[n]
}
#[unsafe(no_mangle)]
pub extern "C" fn roof_height(x: f32, y: f32) -> f32 {
    roof(V { x, y })
}
