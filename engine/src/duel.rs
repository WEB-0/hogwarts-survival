use super::*;

// Each caster owns its target, warning and recovery timer.
#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct Duel {
    pub boss: i32,
    pub phase: i32,
    pub pattern: i32,
    pub sequence: i32,
    pub spell_delay: f32,
    pub windup: f32,
    pub danger: V,
    pub danger_z: f32,
    pub radius: f32,
    pub aim: V,
    pub span: f32,
    pub duration: f32,
    pub impact: f32,
}
impl Duel {
    pub fn empty() -> Self {
        Self {
            boss: -1,
            ..Self::default()
        }
    }
    pub fn marked(&self, g: &World) -> bool {
        let d = g.pos - self.danger;
        let r = d.len();
        let inside = match self.pattern {
            1 => {
                d.dot(self.aim) >= 0.
                    && d.dot(self.aim) <= self.span
                    && d.dot(self.aim.side()).abs() < self.radius
            }
            2 => r >= self.span && r <= self.radius,
            3 => {
                d.dot(self.aim).abs().min(d.dot(self.aim.side()).abs()) < self.radius
                    && d.dot(self.aim).abs().max(d.dot(self.aim.side()).abs()) < self.span
            }
            _ => r < self.radius,
        };
        inside
            && (g.flying == 0 || (g.ground - self.danger_z).abs() < 3.2)
            && g.visible(self.danger, self.danger_z, g.pos, g.ground)
    }
}
impl World {
    pub(super) fn prime(&mut self, slot: usize, e: Shade, phase: i32) {
        let mut h = self.duel[slot];
        h.pattern = if phase == 3 {
            [3, 1, 2, 3, 0][h.sequence as usize % 5]
        } else {
            h.sequence % 3
        };
        h.sequence += 1;
        h.danger = self.pos;
        h.danger_z = self.ground;
        h.duration = 1.55;
        h.radius = 3.12 + 0.49 * phase as f32;
        h.span = 0.;
        let diff = self.pos - e.p;
        let dist = diff.len();
        h.aim = if dist > 0.02 {
            diff.norm()
        } else {
            V::polar(self.yaw)
        };
        if h.pattern == 1 {
            h.danger = e.p;
            h.danger_z = if self.flying != 0 {
                self.ground
            } else {
                e.floor
            };
            h.radius = 1.43 + 0.13 * phase as f32;
            h.duration = 1.34;
            h.span = dist;
            for _ in 0..24 {
                let t = h.span + 0.25;
                let q = e.p + h.aim * t;
                if self.flying == 0
                    && (!self.visible(e.p, e.floor, q, paths::ground_hint(q, self.ground))
                        || !paths::air(q, paths::ground_hint(q, self.ground)))
                {
                    break;
                }
                h.span = t;
            }
        } else if h.pattern == 2 {
            h.span = 2.48;
            h.radius = 7.6 + 0.46 * phase as f32;
            h.duration = 1.84;
        } else if h.pattern == 3 {
            h.radius = 2.1;
            h.span = 12.;
            h.duration = 1.62;
        }
        if self.flying != 0 {
            h.radius *= 1.62;
            h.span *= if h.pattern == 1 { 1.12 } else { 1.62 };
        }
        h.windup = h.duration;
        self.duel[slot] = h;
        self.sounds |= 128;
    }
    pub(super) fn resolve(&mut self, slot: usize, phase: i32) {
        let h = self.duel[slot];
        self.duel[slot].impact = 0.39;
        self.sounds |= 128;
        self.particles(
            h.danger,
            h.danger_z + 0.15,
            if h.pattern == 1 { 1 } else { 2 },
            36,
        );
        if self.dodge > 0. && h.marked(self) {
            self.evade_impact();
        }
        if self.imm <= 0. && h.marked(self) {
            self.hp =
                (self.hp - [16., 13., 19., 24.][h.pattern as usize] - phase as f32 * 3.).max(0.);
            self.imm = 0.81;
            self.hurt = 0.45;
            self.sounds |= 4;
            if h.pattern == 1 {
                self.chill = 1.85;
            }
        }
        if phase > 0 && h.pattern != 1 {
            self.incoming(1);
            if phase >= 2 {
                self.incoming(2);
            }
        }
        self.duel[slot].spell_delay = 3.53 - phase as f32 * 0.43;
    }
    pub(super) fn living(&self) -> bool {
        self.duel.iter().any(|h| h.boss >= 0)
    }
    // Level milestones may promote a boss while an encounter is in progress.
    pub(super) fn elites(&mut self, dt: f32) {
        let scheduled = self.next_boss;
        let rank = if self.level >= 20 {
            2
        } else if self.level >= 10 {
            1
        } else {
            0
        };
        if self.rank < rank || (!self.living() && self.time >= scheduled) {
            let starting = !self.living();
            let mut count = if rank >= 1 { 2 } else { 1 };
            for j in 0..count {
                if self.duel[j].boss < 0 {
                    self.incoming(3);
                }
                if self.duel[j].boss < 0 {
                    count = 0;
                    break;
                }
            }
            if count > 0 {
                if starting {
                    self.encounters += 1;
                }
                for j in 0..count {
                    let h = &mut self.duel[j];
                    let b = &mut self.enemy[h.boss as usize];
                    let phase = if rank == 2 && j == 0 {
                        3
                    } else {
                        (self.encounters - 1 + j as i32) % 3
                    };
                    let promote = phase == 3 && b.kind != 4;
                    if promote {
                        b.kind = 4;
                        b.limit = (b.limit * 1.8).max(116.);
                        b.hp = b.limit;
                    }
                    if b.age == 0. || promote {
                        h.phase = phase;
                        h.sequence = phase % 3;
                        h.spell_delay = 1.52 + j as f32 * 1.79;
                        h.windup = 0.;
                        h.impact = 0.;
                    }
                }
                self.rank = rank;
                self.next_boss = self.time + if rank > 0 { 37. } else { 42. };
            }
        }
        for slot in 0..2 {
            let h = &mut self.duel[slot];
            if h.boss < 0 {
                continue;
            }
            let e = self.enemy[h.boss as usize];
            let phase = h.phase;
            h.impact = (h.impact - dt).max(0.);
            if h.windup > 0. {
                h.windup = (h.windup - dt).max(0.);
                if h.windup == 0. {
                    self.resolve(slot, phase);
                }
            } else {
                h.spell_delay -= dt;
                if h.spell_delay <= 0.
                    && paths::distance(e.p, e.floor, self.pos, self.ground)
                        < if self.flying != 0 { 32. } else { 13.5 }
                    && self.visible(e.p, e.floor, self.pos, self.ground)
                {
                    self.prime(slot, e, phase);
                }
            }
        }
    }
}
#[unsafe(no_mangle)]
pub extern "C" fn exposed(g: &World, slot: usize) -> bool {
    g.duel[slot].marked(g)
}
