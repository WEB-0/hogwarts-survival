// Each layer has a 32 m square gallery around the open stairwell. Positive Z is up.
use super::{blocked, column, World, V};
use std::f32::consts::{FRAC_PI_2, PI};
pub const RISE: f32 = 7.2;
const PIVOT: V = V { x: 0., y: -64. };
fn rect(p: V, x: f32, y: f32, dx: f32, dy: f32) -> bool {
    (p.x - x).abs() <= dx && (p.y - y).abs() <= dy
}
pub fn hall(p: V) -> bool {
    p.y >= -25. && p.x.abs() < 8.
}
pub fn tower(p: V) -> bool {
    rect(p, 0., -64., 15.48, 15.48)
}
fn inset(p: V) -> f32 {
    (p - PIVOT).len()
}
fn east(p: V) -> bool {
    rect(p, 25., -49.5, 2.51, 17.)
}
fn east_rise(p: V) -> f32 {
    ((-p.y - 39.) / 21.).clamp(0., 1.) * RISE
}
fn portal(p: V) -> bool {
    rect(p, 0., -25.5, 2.24, 1.8)
}
fn center(p: V) -> bool {
    portal(p) || rect(p, 0., -36.98, 3.38, 9.95) || rect(p, 0., -48., 2.42, 1.61)
}
fn wing(p: V) -> bool {
    rect(p, 0., -35., 27.51, 2.48)
        || rect(p, -25., -49.5, 2.51, 17.)
        || rect(p, -20.8, -64., 6.71, 2.36)
}
fn library(p: V) -> bool {
    rect(p, 0., -48., 2.42, 1.78) || rect(p, 0., -37.33, 8.54, 9.48)
}

// The two stone flights share a level bridge at -9 m and meet the beach at -18 m.
pub fn terrace(x: f32) -> f32 {
    -((-x - 64.).clamp(0., 24.) + (-x - 94.).clamp(0., 24.)) * 0.375
}
// The grounds connect to the old castle by a level causeway and to the lake
// by a second, sloping path. The goal uprights block movement and spells.
pub fn pitch(p: V) -> bool {
    let x = p.x + 72.;
    let y = p.y - 72.;
    if (x / 29.56).powi(2) + (y / 53.45).powi(2) > 1. {
        return false;
    }
    let dy = y.abs() - 41.;
    if dy.abs() < 0.74 {
        for offset in [-6., 0., 6.] {
            if (x - offset).powi(2) + dy * dy < 0.74 * 0.74 {
                return false;
            }
        }
    }
    true
}
fn causeway(p: V) -> bool {
    let center = -46. - 26. * ((p.y + 16.) / 28.).clamp(0., 1.);
    (-17.25..=21.).contains(&p.y) && (p.x - center).abs() < 3.51
}
fn sideline(p: V) -> bool {
    rect(p, -128., 38., 3.41, 37.93) || rect(p, -114., 72., 17.35, 3.63)
}
pub fn surface(p: V) -> f32 {
    if p.y >= 1. && p.x < -120. {
        return -18. + (p.y - 1.).clamp(0., 48.) * 0.375;
    }
    if p.y > 1. || causeway(p) {
        return 0.;
    }
    terrace(p.x)
}
pub fn outdoor(p: V) -> bool {
    if p.x > -26. || p.x < -164.6 {
        return false;
    }
    if causeway(p) || sideline(p) || pitch(p) {
        return true;
    }
    if rect(p, -46., -45., 17.3, 28.25) {
        for x in [-37., -55.] {
            for y in [-24., -48.] {
                if (p - V { x, y }).len() < 2.62 {
                    return false;
                }
            }
        }
        for y in [-35., -64.] {
            if (p.x > -29.36 || p.x < -62.64) && ((p.y - y).abs() - 3.35).abs() < 0.86 {
                return false;
            }
        }
        return true;
    }
    if rect(p, -91., -49.5, 2.66, 14.8) {
        return true;
    }
    for y in [-35., -64.] {
        if rect(p, -28., y, 2., 2.33) || rect(p, -91., y, 28., 3.03) {
            return true;
        }
    }
    rect(p, -128.5, -46.5, 10.49, 47.7)
        || rect(p, -149., -35., 15.59, 2.51)
        || rect(p, -160., -35., 4.5, 5.2)
        || rect(p, -146., -64., 7.51, 2.51)
}
fn landing(p: V, layer: i32) -> bool {
    if tower(p) && inset(p) >= 11.3 {
        return true;
    }
    if east(p) {
        return true;
    }
    match layer {
        0 => outdoor(p) || (hall(p) && p.x.abs() <= 6.34 && p.y <= 20.42) || center(p) || wing(p),
        1 => rect(p, 20.8, -64., 6.71, 2.36),
        2 => library(p),
        _ => false,
    }
}
fn unstick(p: V) -> V {
    if !hall(p) {
        return p;
    }
    let d = p - column(p);
    if d.len() < 1.02 {
        column(p) + d.norm() * 1.021
    } else {
        p
    }
}
pub fn stairs(i: i32, f: f32) -> V {
    V::polar(PI - (i as f32 + f * f * (3. - 2. * f)) * FRAC_PI_2)
}
pub fn height(i: i32, t: f32) -> f32 {
    let r = if t.abs() < 1. {
        0.5
    } else {
        0.5 + t.signum() * (t.abs() - 1.) / 20.
    };
    RISE * (i as f32 + r.clamp(0., 1.))
}
impl World {
    pub fn switchbacks(&mut self, dt: f32, input: i32) {
        if input & 4 != 0 && self.swing.fract() == 0. {
            self.hold = 0.;
        }
        self.hold -= dt;
        if self.hold <= 0. && self.swing == self.dest as f32 {
            self.dest = 1 - self.dest;
        }
        let prev = self.swing;
        if self.dest == 1 {
            self.swing = (self.swing + dt / 3.75).min(1.);
        } else {
            self.swing = (self.swing - dt / 3.75).max(0.);
        }
        if self.swing != prev {
            if prev.fract() == 0. {
                self.sounds |= 128;
            }
            if self.swing == self.dest as f32 {
                self.hold = 11.;
                self.sounds |= 64;
            }
            if self.stair >= 0 {
                let d = stairs(self.stair, prev);
                let b = stairs(self.stair, self.swing);
                let r = self.pos - PIVOT;
                self.pos = PIVOT + b * r.dot(d) + b.side() * r.dot(d.side());
                self.yaw += b.dot(d.side()).atan2(b.dot(d));
                self.vel = b * self.vel.dot(d) + b.side() * self.vel.dot(d.side());
                self.dir = b * self.dir.dot(d) + b.side() * self.dir.dot(d.side());
            }
        }
    }
    fn try_step(&mut self, q: V) {
        let dock = self.swing.fract() == 0.;
        if self.stair >= 0 {
            let i = self.stair;
            let f = stairs(i, self.swing);
            let t = (q - PIVOT).dot(f);
            let side = (q - PIVOT).dot(f.side()).clamp(-1.72, 1.72);
            if dock && t.abs() >= 11.32 {
                self.layer = i + if t > 0. { 1 } else { 0 };
                self.stair = -1;
                self.pos = PIVOT + f * t + f.side() * side;
                self.ground = RISE * self.layer as f32;
            } else {
                let length = if dock { 11.32 } else { 10.61 };
                let s = t.clamp(-length, length);
                self.pos = PIVOT + f * s + f.side() * side;
                self.ground = height(i, s);
            }
            return;
        }
        if dock && tower(q) && inset(q) < 11.31 && inset(q) > 10.6 {
            for i in 0..2 {
                let d = stairs(i, self.swing);
                let t = (q - PIVOT).dot(d);
                if (q - PIVOT).dot(d.side()).abs() < 1.72
                    && (t < 0. && i == self.layer || t > 0. && i + 1 == self.layer)
                {
                    self.stair = i;
                    self.pos = q;
                    self.ground = height(i, t);
                    return;
                }
            }
        }
        if !landing(q, self.layer) || (self.level < 10 && crate::flight::locked(q)) {
            return;
        }
        self.pos = unstick(q);
        if east(q) {
            self.ground = east_rise(q);
            self.layer = if self.ground < 3.6 { 0 } else { 1 };
        } else {
            self.ground = if self.layer == 0 {
                surface(q)
            } else {
                RISE * self.layer as f32
            };
        }
    }
    pub fn walk_room(&mut self, step: V) {
        if self.stair >= 0 {
            self.try_step(self.pos + step);
        } else {
            self.try_step(self.pos + V { x: step.x, y: 0. });
            self.try_step(self.pos + V { x: 0., y: step.y });
        }
        let p = self.pos;
        self.zone = if pitch(p) {
            12
        } else if causeway(p) && p.y > -16. {
            11
        } else if sideline(p) && p.y > 1. {
            13
        } else if p.x < -139. {
            10
        } else if p.x <= -118. {
            9
        } else if p.x < -64. {
            8
        } else if p.x < -28. {
            7
        } else if self.stair >= 0 {
            3
        } else if tower(p) {
            2
        } else if p.x > 14. && p.y < -37. {
            5
        } else if self.layer == 2 {
            6
        } else if p.x.abs() > 3.65 && p.y < -26. {
            4
        } else if p.y < -25. {
            1
        } else {
            0
        };
    }
}
// Flying monsters may cross the middle of the shaft, but not the solid floors of the galleries.
pub fn air(p: V, z: f32) -> bool {
    if outdoor(p) {
        return (z - surface(p)).abs() < 1.43;
    }
    if tower(p) {
        return if inset(p) < 11.1 {
            (-0.55..=15.1).contains(&z)
        } else {
            (z - (z / RISE).round().clamp(0., 2.) * RISE).abs() < 1.15
        };
    }
    if east(p) {
        return (z - east_rise(p)).abs() < 1.34;
    }
    (z.abs() < 1.25 && ((hall(p) && p.x.abs() < 6.91 && p.y <= 20.52) || center(p) || wing(p)))
        || ((z - RISE).abs() < 1.25 && rect(p, 20.8, -64., 6.71, 2.36))
        || ((z - 2. * RISE).abs() < 1.25 && library(p))
}
pub fn clear(a: V, za: f32, b: V, zb: f32) -> bool {
    if hall(a) && hall(b) {
        return !blocked(a, b);
    }
    if (hall(a) || hall(b)) && blocked(a, b) {
        return false;
    }
    let d = b - a;
    let n = ((d.len() + (za - zb).abs()) * 2.45).ceil() as i32;
    for i in 1..n {
        let t = i as f32 / n as f32;
        if !air(a + d * t, za + (zb - za) * t) {
            return false;
        }
    }
    true
}
pub fn ground_hint(q: V, z: f32) -> f32 {
    if q.x < -28. {
        return surface(q);
    }
    if east(q) {
        return east_rise(q);
    }
    if tower(q) {
        if inset(q) < 11.1 {
            return z.clamp(0., 14.4);
        }
        return (z / RISE).round().clamp(0., 2.) * RISE;
    }
    if q.x > 15. && q.y < -60. {
        return RISE;
    }
    if z > 10. && library(q) {
        return RISE * 2.;
    }
    0.
}
pub fn place_monster(p: V, z: f32) -> Option<(V, f32)> {
    let ground = ground_hint(p, z);
    if air(p, ground) {
        Some((unstick(p), ground))
    } else {
        None
    }
}
pub fn glide(mut start: V, mut h: f32, step: V, dz: f32) -> (V, f32) {
    let q = start + step;
    let z = if q.x < -28. {
        surface(q)
    } else if east(q) {
        east_rise(q)
    } else {
        h + dz
    };
    if air(q, z) {
        return (unstick(q), z);
    }
    if air(start, z) {
        h = z;
    }
    for d in [V { x: step.x, y: 0. }, V { x: 0., y: step.y }] {
        if air(start + d, h) {
            start = unstick(start + d);
        }
    }
    (start, h)
}
// A visibility graph through door centres, gallery landings, the open shaft and both side routes.
const N: usize = NODES.len();
const NODES: &[(f32, f32, f32)] = &[
    (0., -15., 0.),
    (0., -25., 0.),
    (0., -35., 0.),
    (0., -48., 0.),
    (-25., -35., 0.),
    (-25., -64., 0.),
    (-15., -64., 0.),
    (0., -64., 0.),
    (25., -35., 0.),
    (25., -39., 0.),
    (25., -60., 7.2),
    (25., -64., 7.2),
    (15., -64., 7.2),
    (0., -64., 7.2),
    (0., -64., 14.4),
    (0., -48., 14.4),
    (0., -35., 14.4),
    (-12., -52., 0.),
    (12., -52., 0.),
    (-12., -76., 0.),
    (12., -76., 0.),
    (-12., -52., 7.2),
    (12., -52., 7.2),
    (-12., -76., 7.2),
    (12., -76., 7.2),
    (-29., -35., 0.),
    (-29., -64., 0.),
    (-46., -35., 0.),
    (-46., -64., 0.),
    (-46., -20., 0.),
    (-46., -49., 0.),
    (-33., -20., 0.),
    (-60., -20., 0.),
    (-33., -49., 0.),
    (-60., -49., 0.),
    (-36., -29., 0.),
    (-55., -29., 0.),
    (-38., -43., 0.),
    (-55., -43., 0.),
    (-36., -53., 0.),
    (-55., -53., 0.),
    (-64., -35., 0.),
    (-64., -64., 0.),
    (-91., -35., -9.),
    (-91., -64., -9.),
    (-118., -35., -18.),
    (-118., -64., -18.),
    (-128., -35., -18.),
    (-128., -64., -18.),
    (-139., -35., -18.),
    (-139., -64., -18.),
    (-160., -35., -18.),
    (-152., -64., -18.),
    (-46., -16., 0.),
    (-59., -2., 0.),
    (-72., 12., 0.),
    (-72., 23., 0.),
    (-69., 27., 0.),
    (-75., 27., 0.),
    (-81., 30., 0.),
    (-63., 30., 0.),
    (-69., 35., 0.),
    (-75., 35., 0.),
    (-72., 43., 0.),
    (-84., 50., 0.),
    (-60., 50., 0.),
    (-72., 72., 0.),
    (-52., 72., 0.),
    (-92., 72., 0.),
    (-84., 94., 0.),
    (-60., 94., 0.),
    (-69., 109., 0.),
    (-75., 109., 0.),
    (-81., 113., 0.),
    (-63., 113., 0.),
    (-69., 117., 0.),
    (-75., 117., 0.),
    (-72., 122., 0.),
    (-102., 72., 0.),
    (-128., 72., 0.),
    (-128., 49., 0.),
    (-128., 25., -9.),
    (-128., 1., -18.),
];
fn node(i: usize) -> (V, f32) {
    let (x, y, z) = NODES[i];
    (V { x, y }, z)
}
pub fn distance(a: V, az: f32, b: V, bz: f32) -> f32 {
    ((a - b).dot(a - b) + (az - bz) * (az - bz)).sqrt()
}
fn routes() -> &'static [[f32; N]; N] {
    static PATHS: std::sync::OnceLock<[[f32; N]; N]> = std::sync::OnceLock::new();
    PATHS.get_or_init(|| {
        let mut map = [[1e6_f32; N]; N];
        for i in 0..N {
            for j in 0..N {
                let (p, h) = node(i);
                let (q, k) = node(j);
                if clear(p, h, q, k) {
                    map[i][j] = distance(p, h, q, k);
                }
            }
        }
        for k in 0..N {
            for i in 0..N {
                for j in 0..N {
                    map[i][j] = map[i][j].min(map[i][k] + map[k][j]);
                }
            }
        }
        map
    })
}
fn nearest(p: V, h: f32) -> usize {
    let (mut what, mut best) = (0, 1e6);
    for i in 0..N {
        let (q, k) = node(i);
        let len = distance(p, h, q, k);
        if len < best && clear(p, h, q, k) {
            what = i;
            best = len;
        }
    }
    what
}
pub fn seek(p: V, h: f32, dest: V, z: f32) -> (V, f32) {
    if (hall(p) && hall(dest)) || clear(p, h, dest, z) {
        return (dest, z);
    }
    let end = nearest(dest, z);
    let map = routes();
    let (mut next, mut best) = (end, 1e6);
    for i in 0..N {
        let (q, k) = node(i);
        let len = distance(p, h, q, k);
        let cost = len + map[i][end];
        if len > 0.52 && cost < best && clear(p, h, q, k) {
            best = cost;
            next = i;
        }
    }
    node(next)
}
#[test]
fn graph_is_connected() {
    for row in routes() {
        for n in row {
            assert!(*n < 320., "disconnected {n}")
        }
    }
}
#[cfg(test)]
mod test {
    use super::*;
    use crate::*;
    fn start() -> World {
        let mut g: World = unsafe { std::mem::zeroed() };
        g.reset(1209, false);
        g
    }
    fn go(g: &mut World, x: f32, y: f32) {
        let target = V { x, y };
        for _ in 0..3200 {
            let d = target - g.pos;
            if d.len() < 0.087 {
                return;
            }
            let f = d.norm();
            g.walk_room(f * 0.053);
            assert!(g.ground >= -18.001 && g.ground <= 14.401);
        }
        panic!(
            "stuck on route to {:?} at {:?} h={} layer={} stair={}",
            target, g.pos, g.ground, g.layer, g.stair
        )
    }
    #[test]
    fn both_west_doors_at_level_one() {
        let mut g = start();
        go(&mut g, 0., -35.);
        go(&mut g, -25., -35.);
        for y in [-35., -64.] {
            go(&mut g, -25., y);
            assert_eq!(g.zone, 4);
            go(&mut g, -46., y);
            assert_eq!(g.zone, 7);
            go(&mut g, -25., y);
            assert_eq!(g.zone, 4);
            assert_eq!(g.ground, 0.);
            assert_eq!(g.level, 1);
        }
    }
    #[test]
    fn pitch_circuit() {
        let mut g = start();
        g.level = 10;
        go(&mut g, 0., -35.);
        go(&mut g, -46., -35.);
        go(&mut g, -46., -16.);
        go(&mut g, -59., -2.);
        assert_eq!(g.zone, 11);
        go(&mut g, -72., 12.);
        go(&mut g, -72., 23.);
        assert_eq!(g.zone, 12);
        go(&mut g, -69., 27.);
        go(&mut g, -69., 117.);
        go(&mut g, -72., 124.);
        go(&mut g, -75., 117.);
        go(&mut g, -75., 105.);
        go(&mut g, -72., 72.);
        go(&mut g, -128., 72.);
        assert_eq!(g.zone, 13);
        assert_eq!(g.ground, 0.);
        go(&mut g, -128., 25.);
        assert!((g.ground + 9.).abs() < 0.05);
        go(&mut g, -128., -35.);
        assert_eq!(g.zone, 9);
        assert_eq!(g.ground, -18.);
        go(&mut g, -46., -35.);
        assert_eq!(g.zone, 7);
        go(&mut g, 0., -35.);
        go(&mut g, 0., -12.);
        assert_eq!(g.zone, 0);
        assert!(!clear(V { x: -72., y: 27. }, 0., V { x: -72., y: 36. }, 0.));
        assert!(clear(V { x: -69., y: 27. }, 0., V { x: -69., y: 36. }, 0.));
        assert!(!air(V { x: -106., y: 42. }, 0.));
        assert!(!air(V { x: -128., y: 25. }, 0.));
    }
    #[test]
    fn lake_circuit() {
        let mut g = start();
        go(&mut g, 0., -35.);
        go(&mut g, -46., -35.);
        assert_eq!(g.zone, 7);
        go(&mut g, -91., -35.);
        assert_eq!(g.ground, -9.);
        go(&mut g, -91., -64.);
        go(&mut g, -152., -64.);
        assert_eq!(g.zone, 10);
        go(&mut g, -129., -64.);
        go(&mut g, -129., -90.);
        go(&mut g, -129., 0.);
        assert_eq!(g.zone, 9);
        go(&mut g, -129., -35.);
        go(&mut g, -163., -35.);
        assert_eq!(g.ground, -18.);
        go(&mut g, -46., -35.);
        go(&mut g, -46., -64.);
        go(&mut g, -13.52, -64.);
        assert_eq!(g.zone, 2);
        assert_eq!(g.ground, 0.);
        assert!(!air(V { x: -79., y: -48. }, -6.));
        assert!(!clear(
            V { x: -36., y: -44. },
            0.,
            V { x: -25., y: -44. },
            0.
        ));
    }
    #[test]
    fn full_loop() {
        let mut g = start();
        go(&mut g, 0., -35.);
        assert_eq!(g.zone, 1);
        go(&mut g, -25., -35.);
        go(&mut g, -25., -64.);
        assert_eq!(g.zone, 4);
        go(&mut g, -13.5, -64.);
        go(&mut g, -13.5, -50.5);
        go(&mut g, 0., -50.5);
        go(&mut g, 0., -77.5);
        assert_eq!(g.layer, 1);
        go(&mut g, 13.5, -77.5);
        go(&mut g, 13.5, -64.);
        go(&mut g, 25., -64.);
        assert_eq!(g.zone, 5);
        assert_eq!(g.ground, RISE);
        go(&mut g, 25., -35.);
        go(&mut g, 0., -35.);
        go(&mut g, 0., -12.);
        assert_eq!(g.ground, 0.);
        assert_eq!(g.zone, 0);
    }
    #[test]
    fn ride_to_library_and_back() {
        let mut g = start();
        go(&mut g, 0., -59.);
        assert_eq!(g.stair, 0);
        let z = g.ground;
        for j in 0..490 {
            g.switchbacks(1. / 120., if j == 0 { 4 } else { 0 });
            g.walk_room(V::default());
        }
        assert!((g.pos.y + 64.).abs() < 0.15 && (g.pos.x + 5.).abs() < 0.15);
        assert!((g.yaw - FRAC_PI_2).abs() < 0.01 && (g.ground - z).abs() < 0.052);
        go(&mut g, 13.5, -64.);
        assert_eq!(g.layer, 1);
        go(&mut g, 13.5, -77.5);
        go(&mut g, 0., -77.5);
        go(&mut g, 0., -32.);
        assert_eq!(g.zone, 6);
        assert!((g.ground - 14.4).abs() < 0.01);
        go(&mut g, 0., -77.5);
        go(&mut g, 13.5, -77.5);
        go(&mut g, 13.5, -64.);
        go(&mut g, -13.5, -64.);
        assert_eq!(g.layer, 0);
    }
    #[test]
    fn locked_passage_and_floors() {
        let mut g = start();
        go(&mut g, 0., -50.);
        g.swing = 0.5;
        for _ in 0..210 {
            g.walk_room(V { x: 0., y: -0.227 });
        }
        assert_eq!(g.stair, -1);
        assert!(g.pos.y >= -52.71);
        assert!(!clear(V { x: 0., y: -35. }, 0., V { x: 0., y: -35. }, 14.4));
        assert!(!clear(
            V { x: 14., y: -64. },
            0.,
            V { x: 14., y: -64. },
            7.2
        ));
        assert!(clear(V { x: 2., y: -64. }, 0., V { x: 2., y: -64. }, 7.2));
        g.enemy.fill(Shade::default());
        g.create(g.pos, 0, 7.2);
        let hp = g.enemy[0].hp;
        g.shoot();
        g.pulse();
        assert_eq!(hp, g.enemy[0].hp);
    }
    #[test]
    fn lake_ambush() {
        let mut g = start();
        g.enemy.fill(Shade::default());
        g.pos = V { x: -128., y: -35. };
        g.ground = -18.;
        g.time = 35.;
        g.elites(0.01);
        assert!(g.duel[0].boss >= 0 && g.encounters == 1);
        let boss = g.duel[0].boss as usize;
        g.enemy[boss].p = V { x: -122., y: -35. };
        g.enemy[boss].floor = -18.;
        g.elites(1.6);
        assert!(g.duel[0].windup > 1.5);
        let hp = g.hp;
        go(&mut g, -128., -29.);
        g.elites(1.6);
        assert_eq!(hp, g.hp);
        g.elites(4.4);
        assert!(g.duel[0].windup > 1.);
        g.elites(1.6);
        assert!(hp > g.hp);
        g.hit(boss, 200., 0.);
        assert!(g.duel[0].boss < 0 && g.heal > 0.);
        g.time = 80.1;
        g.elites(0.01);
        assert_eq!(g.encounters, 2);
        assert!(g.duel[0].boss >= 0);
    }
    #[test]
    fn outdoor_fight() {
        let mut g = start();
        g.pos = V { x: -132., y: -39. };
        g.ground = -18.;
        g.enemy.fill(Shade::default());
        g.create(V { x: -132., y: -44. }, 0, -18.);
        g.enemy[0].age = 3.;
        g.shoot();
        assert!(g.kills == 1 && g.rays[1].h2 < 0.);
        assert!(clear(
            V { x: -90., y: -35. },
            -9.,
            V { x: -91., y: -64. },
            -9.
        ));
        let mut p = V { x: -79., y: -35. };
        let mut h = terrace(p.x);
        for _ in 0..325 {
            let (d, z) = seek(p, h, g.pos, g.ground);
            (p, h) = glide(p, h, (d - p).norm() * 0.19, (z - h).clamp(-0.12, 0.12));
        }
        assert!(distance(p, h, g.pos, g.ground) < 0.5);
    }
    #[test]
    fn exploration() {
        let mut g = start();
        g.pos = V { x: -128.5, y: -35. };
        g.ground = -18.;
        for _ in 0..120 * 194 {
            if g.pending > 0 {
                let opt = [2, 1, 0, 3, 6, 5, 4, 7]
                    .iter()
                    .find_map(|s| g.choices.iter().position(|v| v == s))
                    .unwrap();
                g.choose(opt);
            }
            if g.mode != 1 {
                break;
            }
            let a = g.time * 0.68;
            g.tick(1. / 120., a.cos() * 0.66, a.sin() * 0.96, 2);
        }
        println!(
            "explore time {}, kills {}, wave {}, elites {}",
            g.time, g.kills, g.wave, g.encounters
        );
        assert_eq!(g.mode, LIVE);
        assert!(g.wave >= 8 && g.encounters >= 4);
        assert!(g.time > 190. && g.kills > 15 && g.hp > 0.);
    }
}

#[path = "guide.rs"]
pub mod guide;
