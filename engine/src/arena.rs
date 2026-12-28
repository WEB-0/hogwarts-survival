mod duel;
mod flight;
mod paths;
mod patronus;
use duel::Duel;
use std::f32::consts::TAU;
pub const MAX: usize = 84;
pub const N: usize = 256;
pub const D: usize = 520;
pub const B: usize = 32;
#[repr(C)]
#[derive(Clone, Copy, Default, Debug)]
pub struct V {
    x: f32,
    y: f32,
}
impl std::ops::Add for V {
    type Output = V;
    fn add(self, b: V) -> V {
        V {
            x: self.x + b.x,
            y: self.y + b.y,
        }
    }
}
impl std::ops::Sub for V {
    type Output = V;
    fn sub(self, b: V) -> V {
        V {
            x: self.x - b.x,
            y: self.y - b.y,
        }
    }
}
impl std::ops::Mul<f32> for V {
    type Output = V;
    fn mul(self, b: f32) -> V {
        V {
            x: self.x * b,
            y: self.y * b,
        }
    }
}
impl V {
    fn polar(a: f32) -> V {
        V {
            x: a.sin(),
            y: a.cos(),
        }
    }
    fn len(self) -> f32 {
        (self.x * self.x + self.y * self.y).sqrt()
    }
    fn norm(self) -> V {
        self * (1. / self.len().max(0.0001))
    }
    fn cap(self, b: f32) -> V {
        self * (b / self.len().max(b))
    }
    fn side(self) -> V {
        V {
            x: self.y,
            y: -self.x,
        }
    }
    fn dot(self, b: V) -> f32 {
        self.x * b.x + self.y * b.y
    }
}
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct Shade {
    p: V,
    v: V,
    z: f32,
    hp: f32,
    limit: f32,
    phase: f32,
    age: f32,
    hit: f32,
    floor: f32,
    waypoint: V,
    next_z: f32,
    steer: f32,
    kind: i32,
    ward_until: f32,
    fear: f32,
    flee: V,
}
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct Spark {
    p: V,
    v: V,
    z: f32,
    vz: f32,
    ttl: f32,
    start: f32,
    kind: i32,
}
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct Gem {
    p: V,
    v: V,
    worth: i32,
    z: f32,
    age: f32,
}
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct Ray {
    from: V,
    to: V,
    h1: f32,
    h2: f32,
    life: f32,
    phase: f32,
}
#[repr(C)]
pub struct World {
    mode: i32,
    kills: i32,
    level: i32,
    wave: i32,
    xp: i32,
    need: i32,
    pending: i32,
    sounds: i32,
    choices: [i32; 3],
    skills: [i32; 8],
    time: f32,
    yaw: f32,
    pitch: f32,
    hp: f32,
    maxhp: f32,
    imm: f32,
    cast: f32,
    cool: f32,
    spawn: f32,
    dash: f32,
    dodge: f32,
    shock: f32,
    nova: f32,
    walk: f32,
    hurt: f32,
    notice: f32,
    heal: f32,
    pos: V,
    vel: V,
    dir: V,
    center: V,
    rng: u32,
    spi: u32,
    ri: u32,
    ground: f32,
    swing: f32,
    hold: f32,
    pulse_z: f32,
    layer: i32,
    stair: i32,
    dest: i32,
    zone: i32,
    encounters: i32,
    next_boss: f32,
    duel: [Duel; 2],
    chill: f32,
    rank: i32,
    flying: i32,
    owns: i32,
    vz: f32,
    takeoff: f32,
    bank: f32,
    blocked: f32,
    unlock: f32,
    drain: f32,
    source: V,
    perfect: f32,
    saved: f32,
    dodged: i32,
    stag: patronus::Guardian,
    vanishing: [Shade; 10],
    enemy: [Shade; MAX],
    drops: [Gem; N],
    sparks: [Spark; D],
    rays: [Ray; B],
}
pub const TITLE: i32 = 0;
pub const LIVE: i32 = 1;

pub const PAUSE: i32 = 3;
pub const LOST: i32 = 4;

// Interior space inside the east doors, bench line and the raised dais.
fn column(q: V) -> V {
    V {
        x: if q.x < 0. { -4.12 } else { 4.12 },
        y: (q.y / 10.5).round().clamp(-1., 1.) * 10.5,
    }
}
fn inside(p: V, extra: f32) -> V {
    let mut q = V {
        x: p.x.clamp(-6.35 - extra, 6.35 + extra),
        y: p.y.clamp(-24.4, 20.42),
    };
    let c = column(q);
    let r = q - c;
    if r.len() < 1.02 {
        q = c + if r.len() < 0.001 {
            V { x: 1.03, y: 0. }
        } else {
            r.norm() * 1.02
        };
    }
    q
}
fn blocked(a: V, b: V) -> bool {
    let d = b - a;
    for x in [-4.12, 4.12] {
        for y in [-10.5, 0., 10.5] {
            let c = V { x, y } - a;
            let w = c - d * (d.dot(c) / d.dot(d).max(0.001)).clamp(0., 1.);
            if w.dot(w) < 0.55 * 0.55 {
                return true;
            }
        }
    }
    false
}

impl World {
    fn rand(&mut self) -> f32 {
        let mut r = self.rng;
        r ^= r << 13;
        r ^= r >> 17;
        r ^= r << 5;
        self.rng = r;
        (r >> 8) as f32 / 16777216.
    }
    fn reset(&mut self, seed: u32, title: bool) {
        *self = unsafe { std::mem::zeroed() };
        self.rng = seed.max(1);
        self.mode = if title { TITLE } else { LIVE };
        self.hp = 100.;
        self.maxhp = 100.;
        self.level = 1;
        self.need = 4;
        self.duel = [Duel::empty(); 2];
        self.next_boss = 35.;
        self.wave = 1;
        self.pitch = 0.108;
        self.pos.y = -13.8;
        self.yaw = std::f32::consts::PI;
        self.hold = 11.;
        self.stair = -1;
        self.notice = 2.1;
        self.cool = 0.52;
        self.spawn = 1.05;
        if !title {
            self.sounds = 64;
            for a in [-0.47, 0.14, 0.65, -1.83, 2.41] {
                let r = 10.8 + self.rand() * 6.;
                let mut p = inside(self.pos + V::polar(a) * r, 0.4);
                if a > 2. {
                    p = V { x: 1., y: -30. };
                }
                self.create(p, 0, 0.);
            }
        }
    }
    fn create(&mut self, p: V, k: i32, h: f32) {
        let Some(i) = self.enemy.iter().position(|e| e.hp <= 0.) else {
            return;
        };
        let scale = 1.
            + ((self.time - 22.).max(0.) * 0.0047).min(1.78)
            + (self.time.min(480.) / 214.).powi(2) * 0.32;
        let hp = match k {
            1 => 0.91 * scale,
            2 => 3.6 * scale,
            3 => 17. + self.time.min(510.) * 0.16 + (self.encounters.min(15) as f32) * 3.5,
            _ => 1.0 * scale,
        };
        let hp = if k == 3 {
            hp * if self.level >= 10 { 0.83 } else { 1.12 }
        } else {
            hp
        };
        if k == 3 {
            let Some(h) = self.duel.iter_mut().find(|h| h.boss < 0) else {
                return;
            };
            h.boss = i as i32;
            self.sounds |= 128;
        }
        self.enemy[i] = Shade {
            p,
            hp,
            limit: hp,
            z: h + 1.8,
            floor: h,
            kind: k,
            phase: self.rand() * TAU,
            ..Shade::default()
        };
    }
    fn incoming(&mut self, k: i32) {
        if self.flying != 0 {
            if let Some((p, h)) = self.sky_spawn() {
                self.create(p, k, h);
            }
            return;
        }
        let mut best = None;
        for j in 0..38 {
            let a = if j < 3 && (k == 3 || self.rand() < 0.5) {
                self.yaw + (self.rand() - 0.5) * 1.5
            } else {
                self.rand() * TAU
            };
            let r = if j < 24 {
                9.4 + self.rand() * 7.2
            } else {
                6.8 + self.rand() * 4.
            };
            let q = self.pos + V::polar(a) * r;
            if let Some((p, h)) = paths::place_monster(q, self.ground) {
                let diff = (h - self.ground).abs();
                if (self.level >= 10 || !flight::locked(p))
                    && diff < 5.4
                    && (p - self.pos).len() > 6.6
                {
                    best = Some((p, h));
                    if paths::clear(self.pos, self.ground, p, h) {
                        break;
                    }
                }
            }
        }
        if let Some((p, h)) = best {
            self.create(p, k, h);
        }
    }
    fn particles(&mut self, p: V, z: f32, kind: i32, n: usize) {
        for _ in 0..n {
            self.spi = (self.spi + 1) % D as u32;
            let v = V::polar(self.rand() * TAU) * (1.2 + 4.0 * self.rand());
            let life = 0.35 + self.rand() * 0.58;
            self.sparks[self.spi as usize] = Spark {
                p,
                z,
                v,
                vz: self.rand() * 6. - 1.8,
                ttl: life,
                start: life,
                kind,
            };
        }
    }
    fn hit(&mut self, i: usize, damage: f32, impact: f32) {
        let e = &mut self.enemy[i];
        if e.hp <= 0. {
            return;
        }
        e.hp -= damage;
        e.hit = 0.16;
        e.v = e.v + (e.p - self.pos).norm() * impact * if e.kind >= 3 { 0.11 } else { 1. };
        let e = *e;
        self.particles(e.p, e.z, 0, 5);
        if e.hp > 0. {
            return;
        }
        let slot = (self.kills % 10) as usize;
        self.vanishing[slot] = e;
        self.vanishing[slot].hit = if e.fear > 0. { 0.84 } else { 0.44 };
        self.kills += 1;
        self.sounds |= 2;
        self.particles(
            e.p,
            e.z,
            if e.kind >= 3 { 2 } else { 1 },
            if e.kind >= 3 { 58 } else { 14 },
        );
        let pts = match e.kind {
            2 => 3,
            3 => 14,
            4 => 28,
            _ => 1,
        };
        if let Some(g) = self.drops.iter_mut().find(|a| a.worth == 0) {
            *g = Gem {
                p: e.p,
                worth: pts,
                z: e.floor,
                ..Gem::default()
            };
        } else {
            self.xp += pts;
        }
        if let Some(h) = self.duel.iter_mut().find(|h| h.boss == i as i32) {
            *h = Duel::empty();
            self.next_boss = self.next_boss.max(self.time + 18.);
            self.hp = (self.hp
                + if self.level >= 10 && e.kind == 3 {
                    16.
                } else {
                    28.
                })
            .min(self.maxhp);
            self.heal = 0.75;
            self.sounds |= 32;
        }
    }
    fn zap(&mut self, i: usize, from: Option<usize>, dmg: f32) {
        let e = self.enemy[i];
        let (p, z) = if let Some(j) = from {
            (self.enemy[j].p, self.enemy[j].z)
        } else {
            (self.pos, -1000.)
        };
        self.ri = (self.ri + 1) % B as u32;
        self.rays[self.ri as usize] = Ray {
            from: p,
            to: e.p,
            h1: z,
            h2: e.z,
            life: 0.209,
            phase: self.rand() * TAU,
        };
        self.hit(i, dmg, 3.4);
    }
    fn shoot(&mut self) {
        let dir = V::polar(self.yaw);
        let mut used = [false; MAX];
        let damage = 1.11 + 0.51 * self.skills[0] as f32;
        let mut fired = false;
        for _ in 0..(1 + self.skills[2]) {
            let mut best = 1e9;
            let mut target = None;
            for (i, e) in self.enemy.iter().enumerate() {
                if used[i] || e.hp <= 0. || e.age < 0.42 {
                    continue;
                }
                let d = e.p - self.pos;
                let r = paths::distance(self.pos, self.ground, e.p, e.floor);
                if r > if self.flying != 0 { 22. } else { 8.2 }
                    || !self.visible(self.pos, self.ground, e.p, e.floor)
                {
                    continue;
                }
                let score =
                    r * (1.0 - 0.28 * d.norm().dot(dir)) + if e.kind >= 3 { -0.9 } else { 0. };
                if score < best {
                    best = score;
                    target = Some(i);
                }
            }
            let Some(i) = target else { break };
            fired = true;
            used[i] = true;
            self.zap(i, None, damage);
            let mut src = i;
            for _ in 0..self.skills[3] {
                let mut next = None;
                let mut closest = if self.flying != 0 { 14. } else { 7.5 };
                for (j, e) in self.enemy.iter().enumerate() {
                    if used[j] || e.hp <= 0. || e.age < 0.39 {
                        continue;
                    }
                    let d = paths::distance(e.p, e.floor, self.enemy[src].p, self.enemy[src].floor);
                    if d < closest
                        && self.visible(self.enemy[src].p, self.enemy[src].floor, e.p, e.floor)
                    {
                        closest = d;
                        next = Some(j);
                    }
                }
                let Some(j) = next else { break };
                used[j] = true;
                self.zap(j, Some(src), damage * 0.72);
                src = j;
            }
        }
        if fired {
            self.cast = 0.247;
            self.sounds |= 1;
            self.cool = 0.59 * 0.83_f32.powi(self.skills[1]);
        } else {
            self.cool = 0.041;
        }
    }
    fn pulse(&mut self) {
        self.summon();
        self.shock = 9. - 1.4 * self.skills[6] as f32;
        self.imm = self.imm.max(0.52);
        self.sounds |= 16;
        for g in &mut self.drops {
            if g.worth > 0 {
                g.age = 19.;
            }
        }
    }
    fn choose(&mut self, n: usize) {
        if self.mode != LIVE || self.pending <= 0 || n > 2 {
            return;
        }
        let k = self.choices[n] as usize;
        self.skills[k] += 1;
        self.hp = (self.hp + 4.).min(self.maxhp);
        if k == 5 {
            self.maxhp += 24.;
            self.hp = (self.hp + 36.).min(self.maxhp);
        }
        if k == 6 {
            if self.nova > 0. {
                self.nova += patronus::EXTRA;
            }
            self.shock = 0.;
        }
        self.heal = 0.53;
        self.pending -= 1;
        if self.pending > 0 {
            self.offer();
        }
        self.sounds |= 64;
    }
    fn pick(&mut self) {
        self.pending += 1;
        self.level += 1;
        self.xp -= self.need;
        self.need = 4 + self.level * 3;
        if self.level == 10 || self.level == 20 {
            self.unlock = 6.;
        }
        if self.pending == 1 {
            self.offer();
        }
        self.sounds |= 32;
    }
    fn offer(&mut self) {
        for n in 0..3 {
            loop {
                let i = (self.rand() * 8.) as usize;
                let cap = [999, 5, 3, 3, 4, 999, 4, 4][i];
                if (self.skills[i] < cap || i == 0) && !self.choices[..n].contains(&(i as i32)) {
                    self.choices[n] = i as i32;
                    break;
                }
                if self
                    .skills
                    .iter()
                    .enumerate()
                    .filter(|(k, s)| **s < [999, 5, 3, 3, 4, 999, 4, 4][*k])
                    .count()
                    < 3
                {
                    self.choices = [0, 5, 0];
                    break;
                }
            }
        }
        self.sounds |= 32;
    }
    // A dash has a short active window followed by longer immunity.
    // Only the active window earns a reward, once even in a crowd.
    fn evade_impact(&mut self) {
        if self.dodge > 0. && self.perfect <= 0. {
            self.saved = self.shock.min(1.5);
            self.shock -= self.saved;
            self.perfect = 1.04;
            self.dodged += 1;
        }
    }
    fn tick(&mut self, dt: f32, mx: f32, my: f32, buttons: i32) {
        if self.mode != LIVE {
            return;
        }
        self.time += dt;
        for t in [
            &mut self.imm,
            &mut self.chill,
            &mut self.blocked,
            &mut self.unlock,
            &mut self.drain,
            &mut self.perfect,
            &mut self.hurt,
            &mut self.cast,
            &mut self.cool,
            &mut self.spawn,
            &mut self.dash,
            &mut self.dodge,
            &mut self.nova,
            &mut self.shock,
            &mut self.notice,
            &mut self.heal,
        ] {
            *t = (*t - dt).max(0.)
        }
        if buttons & 8 != 0 {
            self.mount();
        }
        self.switchbacks(dt, if self.flying != 0 { 0 } else { buttons });
        if self.imm == 0. {
            self.hp = (self.hp + dt * (2.4 - self.time.min(210.) * 0.006)).min(self.maxhp);
        }
        let face = V::polar(self.yaw);
        let mv = (face * my + face.side() * mx).cap(1.);
        let target =
            mv * (if self.flying != 0 {
                // At a stadium entrance, clear the overhead banners before
                // accelerating forward, even if W was held while mounting.
                let lift = if self.takeoff > 0.
                    && flight::RACKS.iter().any(|r| (*r - self.pos).len() < 6.)
                {
                    let u = ((0.53 - self.takeoff) / 0.42).clamp(0., 1.);
                    u * u * (3. - 2. * u)
                } else {
                    1.
                };
                (flight::CRUISE + 0.7 * self.skills[4] as f32) * lift
            } else {
                5.8 + 0.68 * self.skills[4] as f32
            }) * if self.chill > 0. { 0.68 } else { 1. };
        if buttons & 1 != 0 && self.dash <= 0. {
            self.dir = if mv.len() > 0.01 { mv.norm() } else { face };
            self.dodge = 0.175;
            self.imm = self.imm.max(0.33);
            self.dash = 2.26 - self.skills[4] as f32 * 0.23;
            self.sounds |= 8;
        }
        if buttons & 2 != 0 && self.shock <= 0. {
            self.pulse();
        }
        let response = if self.flying == 0 {
            16.
        } else if mv.len() < 0.01 {
            7.2 // Brake promptly after releasing a key or lifting a thumb.
        } else {
            4.2
        };
        self.vel = self.vel + (target - self.vel) * (dt * response).min(1.);
        let speed = if self.dodge > 0. {
            self.dir * if self.flying != 0 { flight::DODGE } else { 27. }
        } else {
            self.vel
        };
        if self.flying != 0 {
            self.fly(dt, speed, buttons);
        } else {
            self.walk_room(speed * dt);
        }
        self.run_guardian(dt);
        self.walk += self.vel.len() * dt * 1.72;
        // Ease in after the tutorial stretch; leave the first 18 seconds alone.
        let pressure = ((self.time - 18.) / 60.).clamp(0., 1.);
        let wave = 1 + (self.time / 25.) as i32;
        if wave > self.wave {
            self.wave = wave;
            self.notice = 2.4;
            self.sounds |= 128;
        }
        self.elites(dt);
        if self.spawn <= 0. {
            let rate = 0.86 + self.time.min(290.) * 0.012 + 0.067 * (self.wave - 1).min(12) as f32;
            self.spawn = (0.63 + self.rand() * 0.66)
                / (rate * (1. + pressure * 0.135 + if self.flying != 0 { 0.22 } else { 0. }));
            let chance = self.rand();
            self.incoming(
                if self.wave >= 2 && chance < 0.13 + 0.007 * self.wave.min(11) as f32 {
                    2
                } else if self.time > 12. && chance < 0.39 {
                    1
                } else {
                    0
                },
            );
        }
        for i in 0..MAX {
            if self.enemy[i].hp <= 0. {
                continue;
            }
            let e = self.enemy[i];
            let dist = paths::distance(e.p, e.floor, self.pos, self.ground);
            if dist > if self.flying != 0 { 52. } else { 33. }
                || e.age > 19. && dist > if self.flying != 0 { 27. } else { 12. }
            {
                if e.kind < 3 {
                    self.enemy[i].hp = 0.;
                    continue;
                }
                let slot = self.duel.iter().position(|h| h.boss == i as i32).unwrap();
                // Reposition by moving the same entity, never by creating an extra encounter.
                let mut best = None;
                if self.flying != 0 {
                    best = self.sky_spawn();
                } else {
                    for _ in 0..44 {
                        let p = self.pos + V::polar(self.rand() * TAU) * (8. + self.rand() * 6.);
                        if let Some((q, z)) = paths::place_monster(p, self.ground) {
                            if self.visible(self.pos, self.ground, q, z) {
                                best = Some((q, z));
                                break;
                            }
                        }
                    }
                }
                if let Some((p, z)) = best {
                    let b = &mut self.enemy[i];
                    b.p = p;
                    b.floor = z;
                    b.z = z + 2.;
                    b.age = 0.;
                    b.steer = 0.;
                    b.v = V::default();
                    let h = &mut self.duel[slot];
                    h.windup = 0.;
                    h.impact = 0.;
                    h.spell_delay = 1.3 + slot as f32 * 0.67;
                }
                continue;
            }
            let casting = self
                .duel
                .iter()
                .any(|h| h.boss == i as i32 && h.windup > 0.);
            let mut repel = V::default();
            for j in 0..MAX {
                if j == i || self.enemy[j].hp <= 0. || (self.enemy[j].floor - e.floor).abs() > 1.5 {
                    continue;
                }
                let diff = e.p - self.enemy[j].p;
                let d = diff.len();
                let w = if e.kind >= 3 || self.enemy[j].kind >= 3 {
                    2.45
                } else {
                    1.48
                };
                if d < w {
                    repel = repel + diff.norm() * ((w - d) * 1.85);
                }
            }
            let e = &mut self.enemy[i];
            e.age += dt;
            e.hit = (e.hit - dt).max(0.);
            let dist = paths::distance(e.p, e.floor, self.pos, self.ground);
            e.steer -= dt;
            if self.flying != 0 {
                e.waypoint = self.pos;
                e.next_z = self.ground;
            } else if e.steer <= 0. || dist < 5. {
                (e.waypoint, e.next_z) = paths::seek(e.p, e.floor, self.pos, self.ground);
                e.steer = 0.22;
            }
            let d = e.waypoint - e.p;
            let bob = (e.age * 2.6 + e.phase).sin();
            let swoop = (1. - e.age * 0.68).max(0.);
            e.z = e.floor
                + 1.57
                + bob * 0.22
                + 0.81 * e.phase.sin().abs() * (dist / 12.).min(1.)
                + swoop * swoop * 2.9
                + if e.kind >= 3 { 1.12 } else { 0. };
            let mut speed = [2.08, 3.45, 1.57, 2.3, 3.24][e.kind as usize]
                * (1. + self.time.min(330.) * 0.58 * 0.0038);
            speed *= 1. + 0.085 * pressure;
            let lunging = e.kind == 1 && (e.age + e.phase) % 3.1 < 0.55;
            if self.flying != 0 {
                speed = flight::pursuit_speed(speed, self.vel.len(), lunging);
            } else if lunging {
                speed *= 1.7;
            }
            if casting {
                speed *= 0.14;
            }
            if e.age < 0.44 {
                speed = 0.;
            }
            let mut motion = d.norm() * speed + d.norm().side() * (speed * 0.32 * bob) + repel;
            e.fear = (e.fear - dt).max(0.);
            if e.fear > 0. {
                let flight = if self.flying != 0 { 2.6 } else { 1. };
                motion = e.flee * flight * (if e.kind >= 3 { 2.05 } else { 5.8 }) + repel;
            }
            let radial = e.p - column(e.p);
            if self.flying == 0 && paths::hall(e.p) && radial.len() < 2.2 && motion.dot(radial) < 0.
            {
                let normal = radial.norm();
                let tangent = if normal.side().dot(d) > 0. {
                    normal.side()
                } else {
                    normal.side() * (-1.)
                };
                motion = motion + tangent * (speed * 0.88 * (2.21 - radial.len()));
            }
            if self.flying != 0 {
                let q = e.p + (motion + e.v) * dt;
                let h = flight::roof(q) + 0.6;
                if h < e.floor + 0.8 {
                    e.p = q;
                }
                let aim = if h > e.floor + 0.8 {
                    h + 1.
                } else {
                    self.ground.max(h)
                };
                let climb = dt * flight::PURSUIT_CLIMB;
                e.floor += (aim - e.floor).clamp(-climb, climb);
                e.floor = e.floor.max(flight::roof(e.p) + 0.58);
            } else {
                let dz = (e.next_z - e.floor).clamp(-dt * 3.9, dt * 3.9);
                let (q, h) = paths::glide(e.p, e.floor, (motion + e.v) * dt, dz);
                if self.level >= 10 || !flight::locked(q) {
                    e.p = q;
                    e.floor = h;
                }
            }
            e.v = e.v * (1. - dt * 5.8);
            let reach = if e.kind >= 3 { 2.33 } else { 1.34 };
            if dist < reach
                && e.fear <= 0.
                && e.age > 0.6
                && (self.flying != 0 || paths::clear(e.p, e.floor, self.pos, self.ground))
            {
                if self.imm <= 0. {
                    self.hp = (self.hp - [10., 9., 17., 22., 32.][e.kind as usize]).max(0.);
                    self.hurt = 0.45;
                    self.imm = 0.79;
                    self.sounds |= 1 << 11;
                    self.drain = 0.82;
                    self.source = e.p;
                }
                e.v = d.norm() * (-13.);
                self.evade_impact();
            }
        }
        for remnant in &mut self.vanishing {
            remnant.hit = (remnant.hit - dt).max(0.);
        }
        for r in &mut self.rays {
            r.life = (r.life - dt).max(0.);
        }
        for s in &mut self.sparks {
            if s.ttl <= 0. {
                continue;
            }
            s.ttl -= dt;
            s.p = s.p + s.v * dt;
            s.z += s.vz * dt;
            s.vz -= dt * 6.;
            s.v = s.v * (1. - dt * 1.7);
        }
        for g in &mut self.drops {
            if g.worth <= 0 {
                continue;
            }
            g.age += dt;
            let d = self.pos - g.p;
            let r = paths::distance(g.p, g.z, self.pos, self.ground);
            if r < (if self.flying != 0 { 16. } else { 4.7 }) + self.skills[7] as f32 * 2.3
                || g.age > 11.
                || g.v.len() > 0.5
            {
                g.v = d.norm()
                    * if self.flying != 0 {
                        43.
                    } else {
                        8. + (16. * g.age).min(17.)
                    };
                g.p = g.p + g.v * dt;
                g.z += (self.ground - g.z).clamp(-dt * 20., dt * 20.);
                if r < 0.85 {
                    self.xp += g.worth;
                    g.worth = 0;
                    self.sounds |= 256;
                }
            }
        }
        if self.cool <= 0. {
            self.shoot();
        }
        if self.hp <= 0. {
            self.mode = LOST;
            self.sounds |= 512;
        } else if self.xp >= self.need {
            self.pick();
        }
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn core_size() -> usize {
    std::mem::size_of::<World>()
}
#[unsafe(no_mangle)]
pub extern "C" fn core_reset(g: &mut World, seed: u32, title: bool) {
    g.reset(seed, title)
}
#[unsafe(no_mangle)]
pub extern "C" fn step_game(g: &mut World, dt: f32, x: f32, y: f32, buttons: i32) {
    g.tick(dt, x, y, buttons)
}
#[unsafe(no_mangle)]
pub extern "C" fn take_skill(g: &mut World, n: usize) {
    g.choose(n)
}
#[unsafe(no_mangle)]
pub extern "C" fn stair_surface(index: i32, t: f32) -> f32 {
    paths::height(index, t)
}
#[unsafe(no_mangle)]
pub extern "C" fn outside_height(x: f32, y: f32) -> f32 {
    paths::surface(V { x, y })
}
#[cfg(test)]
mod tests {
    use super::*;
    fn start(seed: u32) -> World {
        let mut g: World = unsafe { std::mem::zeroed() };
        g.reset(seed, false);
        g
    }
    #[test]
    fn contact_and_perfect_dodge() {
        for evade in [false, true] {
            let mut g = start(141);
            g.enemy.fill(Shade::default());
            g.sounds = 0;
            g.imm = 0.;
            g.shock = 6.;
            for i in 0..3 {
                g.create(
                    g.pos
                        + V {
                            x: 0.8,
                            y: 0.2 * i as f32,
                        },
                    0,
                    0.,
                );
                g.enemy[i].age = 1.;
            }
            g.tick(0.01, 0., 0., evade as i32);
            if evade {
                assert_eq!(g.hp, 100.);
                assert_eq!(g.dodged, 1);
                assert_eq!(g.drain, 0.);
                assert!((g.shock - 4.49).abs() < 0.01);
                assert_eq!(g.sounds & (1 << 11), 0);
            } else {
                assert_eq!(g.hp, 90.);
                assert!(g.drain > 0.);
                assert_ne!(g.sounds & (1 << 11), 0);
                g.sounds = 0;
                g.tick(0.01, 0., 0., 0);
                assert_eq!(g.sounds & (1 << 11), 0);
            }
        }
    }
    #[test]
    fn elite_patterns() {
        let mut g = start(52);
        g.level = 10;
        g.rank = 1;
        g.enemy.fill(Shade::default());
        g.pos = V { x: -72., y: 72. };
        g.create(V { x: -72., y: 62. }, 3, 0.);
        let b = g.enemy[g.duel[0].boss as usize];
        g.encounters = 1;
        g.prime(0, b, 0);
        assert!(g.duel[0].pattern == 0 && g.duel[0].marked(&g));
        g.prime(0, b, 0);
        assert!(g.duel[0].pattern == 1 && g.duel[0].marked(&g) && g.duel[0].span > 10.);
        g.pos.x += 2.5;
        g.elites(2.);
        assert!(g.hp == 100. && g.chill == 0.);
        g.pos.x -= 2.5;
        g.resolve(0, 0);
        assert!(g.hp == 87. && g.chill > 0.);
        assert_eq!(g.sounds & (1 << 11), 0);
        assert_eq!(g.drain, 0.);
        g.imm = 0.;
        g.prime(0, b, 0);
        assert_eq!(g.duel[0].pattern, 2);
        assert!(!g.duel[0].marked(&g));
        g.pos.x += 4.;
        assert!(g.duel[0].marked(&g));
        g.pos.x += 5.;
        assert!(!g.duel[0].marked(&g));
        g.pos.x -= 5.;
        g.imm = 0.3;
        g.elites(2.);
        assert_eq!(g.hp, 87.);
        g.imm = 0.;
        g.resolve(0, 0);
        assert_eq!(g.hp, 68.);
        g.prime(0, b, 0);
        g.hit(g.duel[0].boss as usize, 500., 0.);
        assert!(g.duel[0].windup == 0. && g.duel[0].boss < 0);
    }
    #[test]
    fn warded_floors() {
        let mut g = start(104);
        g.level = 10;
        g.duel[0].danger = V { x: 0., y: -35. };
        g.duel[0].radius = 8.;
        g.duel[0].span = 2.;
        g.duel[0].pattern = 2;
        g.pos = V { x: 4., y: -35. };
        g.ground = 14.4;
        assert!(!g.duel[0].marked(&g));
        g.ground = 0.;
        assert!(g.duel[0].marked(&g));
        g.duel[0].danger = V { x: -69., y: 35. };
        g.pos = V { x: -75., y: 27. };
        g.duel[0].radius = 1.5;
        g.duel[0].pattern = 1;
        g.duel[0].aim = (g.pos - g.duel[0].danger).norm();
        g.duel[0].span = 16.;
        assert!(!g.duel[0].marked(&g));
    }
    #[test]
    fn input() {
        let mut g = start(42);
        g.yaw = 0.;
        g.tick(0.01, 1., 0., 1);
        assert!(g.dodge > 0. && g.pos.x > 0.);
        g.tick(0.01, 0., 0., 2);
        assert!(g.nova > 0. && g.shock > 8.);
        g.mode = PAUSE;
        let t = g.time;
        g.tick(0.01, 0., 0., 0);
        assert_eq!(g.time, t);
        g.reset(42, false);
        g.yaw = 0.;
        for _ in 0..330 {
            g.tick(0.01, 0., 0., 0);
        }
        assert!(g.kills > 0);
        assert!(g.ri > 0);
        g.xp = g.need;
        g.tick(0.01, 0., 0., 0);
        assert_eq!(g.mode, LIVE);
        assert_eq!(g.pending, 1);
        g.choose(2);
        assert!(g.mode == LIVE && g.skills.iter().sum::<i32>() == 1);
    }
    #[test]
    fn play() {
        assert!(blocked(V { x: 0., y: 0. }, V { x: 6., y: 0. }));
        assert!(!blocked(V { x: 0., y: -11. }, V { x: 0., y: 12. }));
        let mut survivors = 0;
        for k in 0..12 {
            let mut g = start(342 + k);
            g.yaw = 0.;
            g.pos.y = -6.8;
            let mut cyc = 0;
            for _ in 0..120 * 210 {
                if g.pending > 0 {
                    let pref = if k == 0 {
                        [7, 5, 4, 6, 1, 0, 3, 2]
                    } else {
                        [2, 1, 0, 3, 6, 5, 4, 7]
                    };
                    let opt = pref
                        .iter()
                        .find_map(|v| g.choices.iter().position(|a| a == v))
                        .unwrap();
                    g.choose(opt);
                }
                if g.mode != LIVE {
                    break;
                }
                let a = g.time * 0.458;
                let v = if k == 0 { V::default() } else { V::polar(a) };
                let buttons = if k == 0 { 0 } else { 2 };
                g.tick(1. / 120., v.x, v.y, buttons);
                assert!(
                    (g.pos - column(g.pos)).len() > 1.018
                        && g.pos.x.abs() < 28.
                        && g.pos.y <= 20.43
                        && g.pos.y >= -80.
                        && g.hp >= 0.
                        && g.hp <= g.maxhp
                );
                if g.pending > 0 {
                    cyc += 1;
                }
            }
            if g.mode == LIVE {
                assert!(g.time > 209. && g.wave >= 9 && g.encounters >= 3);
                survivors += 1;
            }
            println!(
                "trial {k} state {} after {:.1}, health {} defeats {} choices {} skills {:?}",
                g.mode, g.time, g.hp, g.kills, cyc, g.skills
            );
            if k == 0 {
                assert_eq!(g.mode, LOST);
            }
        }
        assert!(survivors > 0);
    }
}
#[cfg(test)]
mod expansion {
    use super::*;
    fn run() -> World {
        let mut g: World = unsafe { std::mem::zeroed() };
        g.reset(6437, false);
        g.enemy.fill(Shade::default());
        g
    }
    #[test]
    fn two_locked_gates() {
        for (n, r) in flight::RACKS.into_iter().enumerate() {
            let mut g = run();
            g.level = 9;
            g.pos = r;
            g.mount();
            assert_eq!(g.flying, 0);
            let d = if n == 0 {
                V { x: 0., y: 0.04 }
            } else {
                V { x: 0.04, y: 0. }
            };
            for _ in 0..380 {
                g.walk_room(d);
            }
            assert_eq!(g.zone, if n == 0 { 11 } else { 13 });
            g.level = 10;
            assert_eq!(g.status(), 1);
            for _ in 0..340 {
                g.walk_room(d);
            }
            assert_eq!(g.zone, 12);
        }
    }
    #[test]
    fn clear_banners_before_acceleration() {
        for (i, p) in flight::RACKS.into_iter().enumerate() {
            let mut g = run();
            g.level = 10;
            g.pos = p;
            g.mount();
            g.yaw = if i == 0 {
                0.
            } else {
                std::f32::consts::FRAC_PI_2
            };
            for _ in 0..75 {
                g.tick(1. / 120., 0., 1., 16);
            }
            assert!(g.ground > 5. && (g.pos - p).len() < 0.1);
            for _ in 0..85 {
                g.tick(1. / 120., 0., 1., 16);
            }
            let travel = (g.pos - p).len();
            assert!(g.ground > 11. && (4.0..6.0).contains(&travel), "lift {}, travel {travel}", g.ground);
            for _ in 0..100 {
                g.tick(1. / 120., 0., 1., 16);
            }
            assert!((g.pos - p).len() > 13., "must clear the entrance");
        }
    }
    #[test]
    fn upgrades_are_live() {
        let mut g = run();
        g.xp = 125;
        let p = g.pos;
        for _ in 0..90 {
            g.tick(1. / 120., 0., 1., 0);
        }
        assert!(g.time > 0.7 && g.pending > 2 && (g.pos - p).len() > 2.);
        let n = g.pending;
        for _ in 0..n {
            g.choose(1);
        }
        assert_eq!(g.pending, 0);
        assert_eq!(g.skills.iter().sum::<i32>(), n);
        g.choose(0);
        assert_eq!(g.skills.iter().sum::<i32>(), n);
    }
    #[test]
    fn pair_and_ascension() {
        let mut g = run();
        g.level = 10;
        g.pos = V { x: -70., y: 71. };
        g.elites(0.01);
        assert!(g.duel.iter().all(|d| d.boss >= 0));
        assert_ne!(g.duel[0].boss, g.duel[1].boss);
        for j in 0..2 {
            let b = &mut g.enemy[g.duel[j].boss as usize];
            b.p = g.pos + V::polar(j as f32 * 3.14) * 8.;
        }
        g.elites(1.6);
        assert!(g.duel[0].windup > 0. && g.duel[1].windup == 0.);
        g.elites(1.8);
        assert!(g.duel[1].windup > 0.);
        let i = g.duel[0].boss as usize;
        g.hit(i, 999., 0.);
        assert!(g.duel[0].boss < 0 && g.duel[1].boss >= 0 && g.living());
        g.level = 20;
        g.elites(0.01);
        let lord = g.enemy[g.duel[0].boss as usize];
        assert!(lord.kind == 4 && lord.hp > g.enemy[g.duel[1].boss as usize].hp);
        g.prime(0, lord, 3);
        let h = g.duel[0];
        assert_eq!(h.pattern, 3);
        assert!(h.marked(&g));
        g.pos = g.pos + (h.aim + h.aim.side()) * 4.;
        assert!(!h.marked(&g));
        g.pos = h.danger + h.aim * 5.;
        assert!(h.marked(&g));
        g.flying = 1;
        g.ground = 6.;
        assert!(!h.marked(&g));
    }
    #[test]
    fn nimbus_cruise_braking_and_air_pursuit() {
        let mut g = run();
        g.level = 10;
        g.pos = flight::RACKS[0];
        g.mount();
        g.imm = 10.;
        for _ in 0..360 {
            g.tick(1. / 120., 0., 1., 16);
        }
        assert!((14.9..=15.).contains(&g.vel.len()));
        assert!((11.9..=12.).contains(&g.vz));
        let start = g.pos;
        for _ in 0..60 {
            g.tick(1. / 120., 0., 0., 0);
        }
        assert!(g.vel.len() < 0.5 && (g.pos - start).len() < 2.1);
        let normal = flight::pursuit_speed(2.08, 15., false);
        let fast = flight::pursuit_speed(3.45, 15., true);
        assert!(normal < 15. && fast > 15. && fast <= 22.);
        assert_eq!(flight::pursuit_speed(7., 18., true), 22.);
    }

    #[test]
    fn air_combat_and_landing() {
        let mut g = run();
        g.level = 10;
        g.pos = flight::RACKS[0];
        g.tick(0.01, 0., 0., 8);
        assert_eq!(g.flying, 1);
        for _ in 0..160 {
            g.tick(1. / 120., 0., 0., 16);
        }
        assert!(g.ground > 11.);
        g.mount();
        assert_eq!(g.flying, 1);
        g.create(g.pos + V { x: 2., y: 3. }, 0, g.ground + 4.);
        let e = g
            .enemy
            .iter_mut()
            .find(|e| e.hp > 0. && e.kind == 0 && e.floor > g.ground)
            .unwrap();
        e.age = 1.;
        e.hp = 0.7;
        g.skills[2] = 3;
        g.shoot();
        assert!(g.kills >= 1);
        g.pos = V { x: -185., y: 0. };
        g.ground = 0.;
        g.mount();
        assert_eq!(g.flying, 1);
        g.pos = V { x: -72., y: 72. };
        g.ground = 2.;
        g.mount();
        assert!(g.flying == 0 && g.zone == 12);
        g.mount();
        assert_eq!(g.flying, 1);
    }
}
#[cfg(target_arch = "wasm32")]
mod web;
