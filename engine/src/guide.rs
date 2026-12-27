//! Ground directions for the first broom. Enemy routes go through open air,
//! so a walking route needs its own edges and explicit stair connections.
use super::*;
use crate::flight::RACKS;
use std::sync::OnceLock;

const COUNT: usize = 64;
const EAST: i32 = 5;

#[repr(C)]
#[derive(Copy, Clone, Default, Debug)]
pub struct Mark {
    p: V,
    // Surface on the way INTO this waypoint. 0..2 galleries, 3..4 moving
    // stairs, 5 east stairs. Same tags on the map and in the 3D scene.
    via: i32,
}
#[repr(C)]
pub struct Guide {
    count: i32,
    goal: i32,
    metres: f32,
    wait: i32,
    path: [Mark; COUNT],
}
impl Guide {
    fn push(&mut self, p: V, via: i32) {
        let n = self.count as usize;
        if n >= COUNT {
            return;
        }
        if n > 0 {
            let d = (p - self.path[n - 1].p).len();
            if d < 0.002 {
                return;
            }
            self.metres += d;
        }
        self.path[n] = Mark { p, via };
        self.count += 1;
    }
}

fn floor(p: V, l: i32) -> bool {
    if east(p) {
        return (l == 0 && p.y >= -39.) || (l == 1 && p.y <= -60.);
    }
    landing(p, l) && (l != 0 || !hall(p) || (p - column(p)).len() > 1.02)
}
fn walk(a: V, b: V, l: i32, margin: f32) -> bool {
    let d = b - a;
    let n = (d.len() * 6.).ceil().max(1.) as i32;
    let side = d.norm().side() * margin;
    for i in 1..=n {
        let q = a + d * (i as f32 / n as f32);
        if !floor(q, l) {
            return false;
        }
        if margin > 0. {
            let s = side * (i as f32 / n as f32 * d.len() / 1.3).min(1.);
            if !floor(q + s, l) || !floor(q - s, l) {
                return false;
            }
        }
    }
    true
}
#[derive(Clone, Copy)]
struct Node {
    p: V,
    layer: i32,
    goal: i32,
    cost: f32,
    next: usize,
    via: i32,
}
struct Network(Vec<Node>);
impl Network {
    fn new(dock: i32) -> Self {
        let mut v = Vec::new();
        let mut add = |p: V, layer: i32| {
            let i = v.len();
            v.push(Node {
                p,
                layer,
                goal: -1,
                cost: f32::INFINITY,
                next: i,
                via: layer,
            });
            i
        };
        for p in RACKS {
            add(p, 0);
        }
        for &(x, y, z) in NODES {
            let p = V { x, y };
            let l = (z / RISE).round().max(0.) as i32;
            if floor(p, l) {
                add(p, l);
            }
        }
        // Both sides of the hall columns and of the courtyard hedges.
        for &x in &[-5.65, 0., 5.65] {
            for y in [-18., -6., 5., 16.] {
                add(V { x, y }, 0);
            }
        }
        for x in [-60., -50., -42., -32.] {
            for y in [-19., -30., -42., -54., -69.] {
                add(V { x, y }, 0);
            }
        }
        for i in 0..3 {
            for k in 0..16 {
                add(PIVOT + V::polar(k as f32 * PI / 8.) * 13.3, i);
            }
        }
        let mut bridges = Vec::new();
        for i in 0..2 {
            let axis = stairs(i, dock as f32);
            let top = add(PIVOT + axis * 12.5, i + 1);
            let low = add(PIVOT - axis * 12.5, i);
            bridges.push((low, top, i + 3));
        }
        let top = add(V { x: 25., y: -60. }, 1);
        let low = add(V { x: 25., y: -39. }, 0);
        bridges.push((low, top, EAST));
        // Multi-source shortest paths are static for each dock position.
        let mut links = vec![Vec::new(); v.len()];
        for (i, a) in v.iter().enumerate() {
            for (j, b) in v.iter().enumerate().take(i) {
                let d = (a.p - b.p).len();
                if a.layer == b.layer
                    && d < 43.
                    && walk(a.p, b.p, a.layer, 0.57)
                    && walk(b.p, a.p, a.layer, 0.57)
                {
                    links[i].push((j, a.layer, d));
                    links[j].push((i, a.layer, d));
                }
            }
        }
        for (low, top, via) in bridges {
            links[low].push((top, via, (v[low].p - v[top].p).len() + 1.));
        }
        for i in 0..2 {
            v[i].cost = 0.;
            v[i].goal = i as i32;
        }
        let mut used = vec![false; v.len()];
        while let Some(i) = (0..v.len())
            .filter(|&i| !used[i])
            .min_by(|&a, &b| v[a].cost.total_cmp(&v[b].cost))
        {
            used[i] = true;
            for &(j, via, len) in &links[i] {
                let cost = v[i].cost + len;
                if cost < v[j].cost {
                    v[j].cost = cost;
                    v[j].goal = v[i].goal;
                    v[j].next = i;
                    v[j].via = via;
                }
            }
        }
        Network(v)
    }
    fn get(dock: i32) -> &'static Self {
        static ROUTES: [OnceLock<Network>; 2] = [OnceLock::new(), OnceLock::new()];
        ROUTES[dock as usize].get_or_init(|| Self::new(dock))
    }
    fn entry(&self, p: V, l: i32) -> Option<usize> {
        for margin in [0.55, 0.] {
            let mut best = f32::INFINITY;
            let mut pick = None;
            for (i, n) in self.0.iter().enumerate() {
                if n.layer != l || n.cost >= best {
                    continue;
                }
                let d = (p - n.p).len();
                let cost = d + n.cost;
                if d <= 43. && cost < best && walk(p, n.p, l, margin) {
                    pick = Some(i);
                    best = cost;
                }
            }
            if pick.is_some() {
                return pick;
            }
        }
        None
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn guide_route(g: &World, out: &mut Guide) {
    out.count = 0;
    out.goal = -1;
    out.metres = 0.;
    out.wait = -1;
    if g.level < 10 || g.flying != 0 || g.owns != 0 || g.mode == crate::TITLE {
        return;
    }
    let moving = g.swing.fract() != 0.;
    let dock = if moving { g.dest } else { g.swing as i32 };
    let graph = Network::get(dock);
    let mut layer = g.layer;
    let mut start = g.pos;
    out.push(g.pos, g.layer);
    if g.stair >= 0 {
        layer = g.stair;
        let live_axis = stairs(layer, g.swing);
        let bottom = PIVOT - live_axis * if moving { 10.55 } else { 12.5 };
        out.push(bottom, layer + 3);
        start = PIVOT - stairs(layer, dock as f32) * 12.5;
        if moving {
            out.wait = out.count - 1;
        }
    } else if east(start) && start.y < -39. && start.y > -60. {
        start = V { x: 25., y: -39. };
        layer = 0;
        out.push(start, EAST);
    }
    let Some(mut idx) = graph.entry(start, layer) else {
        return;
    };
    out.goal = graph.0[idx].goal;
    let entry = graph.0[idx];
    // Once aligned with a flight, keep pointing down it while crossing
    // the short lip between the landing centre and the first tread.
    let boarding = (3..=4).contains(&entry.via) && !moving && (start - entry.p).len() < 1.35;
    if !boarding {
        out.push(entry.p, layer);
    }
    while idx > 1 && out.count < COUNT as i32 {
        let node = graph.0[idx];
        if node.next == idx {
            break;
        }
        if moving && (3..=4).contains(&node.via) && out.wait < 0 {
            out.wait = out.count - 1;
        }
        idx = node.next;
        out.push(graph.0[idx].p, node.via);
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    fn spawn(x: f32, y: f32, layer: i32, dock: i32) -> World {
        let mut g: World = unsafe { std::mem::zeroed() };
        g.reset(741, false);
        g.level = 10;
        g.pos = V { x, y };
        g.layer = layer;
        g.stair = -1;
        g.swing = dock as f32;
        g.dest = dock;
        g.hold = 10.;
        g.walk_room(V::default());
        g
    }
    fn route(g: &World) -> Guide {
        let mut r: Guide = unsafe { std::mem::zeroed() };
        guide_route(g, &mut r);
        r
    }
    #[test]
    fn unlock_and_claim() {
        let mut g = spawn(-42., -32., 0, 0);
        g.level = 9;
        assert_eq!(route(&g).count, 0);
        g.level = 10;
        g.pending = 1;
        assert_eq!(route(&g).goal, 0);
        g.pos = V { x: -128., y: -20. };
        assert_eq!(route(&g).goal, 1);
        g.pos = RACKS[1];
        g.mount();
        assert_eq!(g.flying, 1);
        assert_eq!(route(&g).count, 0);
        g.flying = 0;
        assert_eq!(route(&g).count, 0);
    }

    #[test]
    fn sampled_floors_find_a_broom() {
        for dock in 0..2 {
            for n in &Network::get(dock).0 {
                assert!(
                    n.goal >= 0,
                    "unreachable waypoint {:?} floor {}",
                    n.p,
                    n.layer
                );
            }
            for l in 0..3 {
                for x in (-164..28).step_by(3) {
                    for y in (-79..126).step_by(3) {
                        let p = V {
                            x: x as f32,
                            y: y as f32,
                        };
                        if !floor(p, l) {
                            continue;
                        }
                        let g = spawn(p.x, p.y, l, dock);
                        let r = route(&g);
                        assert!(r.goal >= 0 && r.count >= 1, "no path at {p:?} floor {l}");
                        assert!(
                            (r.path[r.count as usize - 1].p - RACKS[r.goal as usize]).len() < 0.01
                        );
                    }
                }
            }
        }
    }
    #[test]
    fn follow_lights_on_foot() {
        // Re-query frequently while walking, including riding the turning stairs.
        for dock in 0..2 {
            for &(x, y, l) in &[
                (5., 18., 0),
                (0., -14., 0),
                (-24., -64., 0),
                (0., -51., 0),
                (14., -76., 0),
                (25., -58., 1),
                (-12., -76., 1),
                (0., -34., 2),
                (-13., -78., 2),
                (-50., -57., 0),
                (-92., -58., 0),
                (-160., -35., 0),
                (-133., -91., 0),
                (-72., 120., 0),
                (-128., 33., 0),
            ] {
                let mut g = spawn(x, y, l, dock);
                for _ in 0..950 {
                    let r = route(&g);
                    assert!(r.goal >= 0, "no route from {:?}", g.pos);
                    if g.status() == 1 {
                        break;
                    }
                    let stop = if r.wait >= 0 { r.wait } else { r.count - 1 } as usize;
                    let to = if stop > 1 && (r.path[1].p - g.pos).len() < 0.26 {
                        2
                    } else {
                        1.min(stop)
                    };
                    let d = r.path[to].p - g.pos;
                    let speed = d.norm() * (d.len().min(0.36) / 6.);
                    for _ in 0..6 {
                        g.walk_room(speed);
                        g.switchbacks(0.01, 0);
                    }
                }
                let r = route(&g);
                assert_eq!(
                    g.status(),
                    1,
                    "stuck from {x} {y} L{l} dock {dock} at {:?} stair {} layer {} next {:?}",
                    g.pos,
                    g.stair,
                    g.layer,
                    &r.path[..4]
                );
            }
        }
    }
}
