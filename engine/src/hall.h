#pragma once
namespace architecture {
// Architectural mesh library. Right handed, Y up. Units are estimated metres.
// All vertical dimensions passed to block() and roundel() start at the base.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
using namespace std;
constexpr double PI = 3.141592653589793, TAU = 2 * PI;
struct V {
    double x, y, z;
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator*(double b) const { return {x * b, y * b, z * b}; }
    V cross(V b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }
    double len() const { return sqrt(x * x + y * y + z * z); }
    V unit() const { return *this * (1. / max(len(), 1.e-12)); }
};
const V up = {0, 1, 0};
enum Mat {
    Stone,
    Trim,
    Shade,
    Slate,
    Oak,
    Ebony,
    Gold,
    Glass,
    Warm,
    Coal,
    Floor,
    Wax,
    Fire,
    Red,
    Green,
    Blue,
    Yellow,
    Rock,
    Grass,
    Needle,
    Lake,
    Mount,
    Crystal,
    Iron,
    Night,
    Tile,
    Steel,
    Paper,
    Amber
};
enum Part {
    Shore,
    Earth,
    Trees,
    Hall,
    Interior,
    Stair,
    Court,
    Bridge,
    East,
    SkyTower,
    Bells,
    West,
    Clock,
    WoodBridge,
    Dock,
    Cloister,
    Garden,
    Mountains,
    Gallery
};
struct Tri {
    float p[9];
    uint32_t mat, part;
};
vector<Tri> tris;
int part = 0;
struct Frame {
    V o = {0, 0, 0};
    double c = 1, s = 0;
    V operator()(V v) const { return o + V{v.x * c + v.z * s, v.y, -v.x * s + v.z * c}; }
} frame;
// Nestable local frame. Positive rotation takes the outward +Z face towards +X.
struct Local {
    Frame prev;
    Local(double x, double y, double z, double a = 0) : prev(frame) {
        frame = {prev({x, y, z}), cos(a) * prev.c - sin(a) * prev.s, sin(a) * prev.c + cos(a) * prev.s};
    }
    ~Local() { frame = prev; }
};
void tri(int m, V a, V b, V c) {
    if ((b - a).cross(c - a).len() < 1e-9)
        return;
    a = frame(a);
    b = frame(b);
    c = frame(c);
    tris.push_back({{float(a.x), float(a.y), float(a.z), float(b.x), float(b.y), float(b.z), float(c.x),
                     float(c.y), float(c.z)},
                    uint32_t(m),
                    uint32_t(part)});
}
void quad(int m, V a, V b, V c, V d) {
    tri(m, a, b, c);
    tri(m, c, d, a);
}
void cuboid(int m, V o, V x, V y, V z) {
    V a = o - x - y - z, b = a + x * 2, c = b + z * 2, d = a + z * 2, u = y * 2;
    quad(m, a, b, c, d);
    quad(m, a + u, d + u, c + u, b + u);
    quad(m, d, c, c + u, d + u);
    quad(m, b, a, a + u, b + u);
    quad(m, a, d, d + u, a + u);
    quad(m, c, b, b + u, c + u);
}
void block(int m, double x, double y, double z, double w, double h, double d) {
    cuboid(m, {x, y + h * .5, z}, {w * .5, 0, 0}, {0, h * .5, 0}, {0, 0, d * .5});
}
void beam(int m, V a, V b, double w, double d = 0) {
    V dir = (b - a).unit(), u = dir.cross(abs(dir.z) > .985 ? up : V{0, 0, 1}).unit();
    cuboid(m, (a + b) * .5, u * (w * .5), (b - a) * .5, u.cross(dir) * ((d ? d : w) * .5));
}
V polar(double r, double a, double y = 0) {
    return {r * sin(a), y, r * cos(a)};
}
void roundel(int m, double x, double y, double z, double r, double top, double h, int n = 12,
             bool caps = true) {
    V b = {x, y, z}, t = b + up * h;
    for (int i = 0; i < n; i++) {
        double a = TAU * i / n, a1 = TAU * (i + 1) / n;
        V v = b + polar(r, a), w = b + polar(r, a1), u = t + polar(top, a1), p = t + polar(top, a);
        quad(m, v, w, u, p);
        if (caps) {
            tri(m, t, p, u);
            tri(m, b, w, v);
        }
    }
}
void ring(int m, double x, double y, double z, double r, double h, int n = 12) {
    roundel(m, x, y, z, r, r, h, n);
}
void rim(int m, double x, double y, double z, double r, double thick, int n = 20) {
    for (int i = 0; i < n; i++) {
        double a = TAU * i / n, b = TAU * (i + 1) / n;
        beam(m, {x + r * cos(a), y + r * sin(a), z}, {x + r * cos(b), y + r * sin(b), z}, thick);
    }
}
void peak(double x, double y, double z, double h) {
    roundel(Gold, x, y, z, .048 * h, 0, h, 7);
    ring(Gold, x, y + h * .21, z, h * .087, .09 * h, 8);
}
// A pointed arch built from two arcs, with an optional infill and a deep reveal.
double rise(double t) {
    return sqrt(max(0., (4 - pow(1 + abs(t), 2)) / 3));
}
void lancet(int m, double x, double y, double z, double w, double h, double r, double line, int fill = -1,
            int n = 6) {
    double hh = h - r;
    if (fill >= 0)
        quad(fill, {x - w / 2, y, z}, {x + w / 2, y, z}, {x + w / 2, y + hh, z}, {x - w / 2, y + hh, z});
    for (int s : {-1, 1}) {
        if (line > 0)
            block(m, x + s * w / 2, y, z + .014, line, hh + .03, line);
        V v = {x + s * w * .5, y + hh, z};
        for (int i = 1; i <= n; i++) {
            double t = 1. - double(i) / n;
            V u = {x + s * w * .5 * t, y + hh + r * rise(t), z};
            if (fill >= 0)
                tri(fill, {x, y + hh, z}, v, u);
            if (line > 0) {
                V a = {x + s * (w * .5 + line * .5) * (t + 1. / n), v.y + line * .5 * rise(t + 1. / n),
                       z + line * .5};
                V b = {x + s * (w * .5 + line * .5) * t, u.y + line * .5 * rise(t), z + line * .5};
                V c = {x + s * (w * .5 - line * .5) * t, u.y - line * .5 * rise(t), z + line * .5};
                V d = {x + s * (w * .5 - line * .5) * (t + 1. / n), v.y - line * .5 * rise(t + 1. / n),
                       z + line * .5};
                quad(m, a, b, c, d);
                quad(m, a, a - V{0, 0, line}, b - V{0, 0, line}, b);
                quad(m, c, c - V{0, 0, line}, d - V{0, 0, line}, d);
            }
            v = u;
        }
    }
}
unsigned seed = 72659;
double rnd() {
    seed = 1664525 * seed + 1013904223;
    return double(seed) / 4294967296.;
}
void window(double x, double y, double z, double w, double h, int detail = 0, int mat = -1) {
    int glass = mat < 0 ? (rnd() > .48 ? Warm : Glass) : mat;
    if (!detail) {
        block(Shade, x, y, z, w * 1.2, h, .13);
        quad(glass, {x - w * .42, y + .08, z + .075}, {x + w * .42, y + .08, z + .075},
             {x + w * .42, y + h - .08, z + .075}, {x - w * .42, y + h - .08, z + .075});
        block(Trim, x, y - .05, z, w * 1.4, .1, .28);
        block(Trim, x, y + h - .08, z, w * 1.24, .16, .217);
        for (double s : {-1., 1.})
            block(Trim, x + s * w * .487, y, z + .05, .116 * w, h, .174);
        block(Iron, x, y + .49 * h, z + .112, w * .86, .053, .045);
        block(Iron, x, y, z + .102, .036, h, .055);
        return;
    }
    double t = w * (detail > 1 ? .065 : .105), r = min(.82 * w, .44 * h);
    lancet(Trim, x, y, z + .02, w, h, r, t, Coal, 5);
    lancet(Stone, x, y + t, z + .046, w - t * 1.8, h - 2 * t, r * .95, 0, glass, 6);
    block(Trim, x, y - t * .6, z, w * 1.27, t * 1.3, t * 2.9);
    if (detail >= 1) {
        for (double sign : {-1., 1.}) {
            double dx = x + sign * (w * .5 + .65 * t);
            block(Stone, dx, y, z + .019, .87 * t, h - r, 1.48 * t);
            block(Trim, dx, y + h - r, z + .057, 1.45 * t, .90 * t, 2.08 * t);
            block(Trim, dx, y, z + .047, 1.33 * t, 1.67 * t, 1.79 * t);
        }
        block(Shade, x, y - t * .04, z + .037, w * 1.02, .36 * t, 2.19 * t);
        int cols = detail == 3 ? 8 : detail == 2 ? 4 : 2;
        for (int k = 1; k < cols; k++) {
            double a = 2. * k / cols - 1.;
            block(Iron, x + a * w * .47, y, z + .068, .027, h - r + r * rise(a) - t * .5, .035);
        }
        for (double level = .71; level < h - r; level += .77)
            block(Iron, x, y + level, z + .073, w * .93, .028, .036);
    }
    if (detail >= 2) {
        int count = detail == 2 ? 2 : 4;
        for (int i = 0; i < count; i++)
            lancet(Trim, x + w * ((i + .5) / count - .5), y, z + .083, w / count, h - r * .59,
                   .71 * w / count, t * .52, -1, 4);
        rim(Trim, x, y + h - r * .46, z + .1, w * .164, t * .51, 12);
        for (int i = 1; i < detail; i++)
            block(Trim, x, y + (h - r * .8) * i / detail, z + .08, w, t * .51, t * .7);
    }
}
// An open arcade with solid spandrels, used on the courtyard and the viaduct.
void arch(double x, double y, double z, double width, double height, double r, double depth, double pier,
          bool details = true) {
    double w = width - pier;
    for (int s : {-1, 1}) {
        block(Stone, x + s * (width * .5 - pier * .25), y, z, pier * .5, height, depth);
        for (int i = 0; i < 8; i++) {
            double a = i / 8., b = (i + 1) / 8.;
            V p = {x + s * w * .5 * a, y + height - r + r * rise(a), z - depth * .5};
            V q = {x + s * w * .5 * b, y + height - r + r * rise(b), z - depth * .5};
            V u = {0, 0, depth}, p1 = {p.x, y + height + .32, p.z}, q1 = {q.x, y + height + .32, q.z};
            quad(Stone, p, q, q1, p1);
            quad(Stone, p + u, q + u, q1 + u, p1 + u);
            quad(Shade, p, q, q + u, p + u);
        }
        if (details)
            lancet(Trim, x, y, z + s * (depth * .5 + .012), w, height, r, min(.23, pier * .29), -1, 8);
    }
    block(Trim, x, y + height, z, width, .36, depth + .24);
}
// Ridge runs along local X.
void gable(double x, double y, double z, double l, double w, double h, int mat = Slate) {
    for (int s : {-1, 1}) {
        V a = {x - l / 2, y, z + s * w / 2}, b = {x + l / 2, y, z + s * w / 2}, c = {x + l / 2, y + h, z},
          d = {x - l / 2, y + h, z};
        quad(mat, a, b, c, d);
        quad(Oak, a - up * .13, b - up * .13, c - up * .13, d - up * .13);
        beam(mat, a, b, .29);
        beam(Trim, a, d, .28);
        beam(Trim, b, c, .28);
        tri(Stone, {x + s * l * .5, y, z - w * .5}, {x + s * l * .5, y, z + w * .5},
            {x + s * l * .5, y + h, z});
    }
    block(Iron, x, y + h - .05, z, l + .4, .24, .27);
}
void spire(double x, double y, double z, double r, double h, int n = 16) {
    roundel(Slate, x, y, z, r * 1.1, r * .92, h * .1, n);
    roundel(Slate, x, y + .1 * h, z, r * .92, .035, h * .9, n);
    ring(Iron, x, y - .085, z, r * 1.1, .17, n);
    for (double t : {.23, .49, .74})
        roundel(Slate, x, y + t * h, z, (1.04 - t) * r, (1 - t) * r, .023 * h, n, false);
    peak(x, y + h - .06, z, min(h * .15, 2.2));
}
void pinnacle(double x, double y, double z, double r, double h) {
    roundel(Stone, x, y, z, r * .86, r, h * .41, 8);
    ring(Trim, x, y + h * .38, z, r * 1.15, h * .055, 8);
    spire(x, y + h * .43, z, r * 1.15, h * .57, 8);
}
void rose(double x, double y, double z, double r) {
    Local g(x, y, z);
    for (int j = 0; j < 24; j++) {
        double a = j * TAU / 24, b = (j + 1) * TAU / 24;
        tri(Glass, {0, 0, 0}, {r * cos(a), r * sin(a), 0}, {r * cos(b), r * sin(b), 0});
        if (j % 3 == 0) {
            V v = {cos(a), sin(a), 0};
            beam(Trim, v * (r * .2) + V{0, 0, .09}, v * (r * .96) + V{0, 0, .09}, .059 * r);
            double t = a + TAU / 16;
            rim(Gold, r * .66 * cos(t), r * .66 * sin(t), .081, r * .239, r * .044, 10);
            for (int k = 0; k < 10; k++) {
                double c = k * TAU / 10, e = (k + 1) * TAU / 10;
                V p = {r * .66 * cos(t), r * .66 * sin(t), .039};
                tri(k % 3 == 0 ? Crystal : Warm, p, p + V{r * .21 * cos(c), r * .21 * sin(c), 0},
                    p + V{r * .21 * cos(e), r * .21 * sin(e), 0});
            }
        }
    }
    rim(Trim, 0, 0, .1, r, .155 * r, 24);
    rim(Gold, 0, 0, .1, r * .23, r * .064, 16);
}
void torch(double x, double y, double z) {
    Local g(x, y, z);
    beam(Iron, {0, -1.64, 0}, {0, 0, .72}, .116);
    roundel(Iron, 0, -.38, .72, .13, .46, .47, 8);
    ring(Gold, 0, 0, .72, .49, .105, 8);
    roundel(Fire, 0, .09, .72, .26, .021, .74, 8);
    for (double t : {-.26, .26})
        roundel(Amber, t, .09, .72, .139, .01, .53, 8);
}
// Large round staircase tower with a crown of corbels, dormers and three hanging turrets.
void flame(double x, double y, double z, double r, double h, int m) {
    const double sizes[] = {.31, .83, 1., .68, .33, .008};
    double drift = .37 * r * sin(37 * x + z * 3.05);
    auto point = [&](int i, int k) {
        double t = k * .2, ang = i * TAU / 7;
        double R = r * sizes[k];
        return V{x + drift * t * t + R * cos(ang), y + h * t, z + .17 * r * sin(5 * t) + R * sin(ang)};
    };
    for (int j = 0; j < 5; j++)
        for (int i = 0; i < 7; i++)
            quad(m, point(i, j), point(i + 1, j), point(i + 1, j + 1), point(i, j + 1));
}
vector<V> flames;
void candle(double x, double y, double z, double size = 1) {
    roundel(Wax, x, y, z, .042 * size, .041 * size, .455 * size, 10);
    ring(Coal, x, y + .455 * size, z, .005, .027 * size, 5);
    flames.push_back(frame({x,y+.54*size,z}));
    flame(x, y + .47 * size, z, .021 * size, .133 * size, Fire);
}
void banner(double x, double y, double z, double w, double h, int fabric) {
    Local f(x, y, z);
    block(Gold, 0, h, 0, w * 1.32, .084, .1);
    for (int j = 0; j < 12; j++) {
        auto edge = [&](double t, double v) {
            return V{w * (t - .5), (v == 0 ? h : .18 * h * abs(2 * t - 1)), .09 * sin(t * TAU * 3)};
        };
        double a = j / 12., b = (j + 1) / 12.;
        quad(fabric, edge(a, 1), edge(b, 1), edge(b, 0), edge(a, 0));
        beam(Gold, edge(a, 1), edge(b, 1), .054);
    }
    for (int s : {-1, 1}) {
        beam(Gold, {s * w * .46, h, .09}, {s * w * .46, .18 * h, .09}, .049);
        beam(Gold, {0, h * .72, .12}, {s * w * .26, h * .54, .12}, .044);
        beam(Gold, {0, h * .36, .12}, {s * w * .26, h * .54, .12}, .044);
    }
    rim(Gold, 0, h * .54, .12, w * .133, .04);
}
void door(double x, double y, double z, double width, double h) {
    double r = width * .72;
    lancet(Trim, x, y, z, width + .6, h + .38, r, .42, Coal, 10);
    lancet(Gold, x, y, z + .12, width, h, r, .1, Oak, 10);
    block(Ebony, x, y, z + .16, .09, h, .12);
    for (int k = -7; k <= 7; k++) {
        double a = k / 16.;
        block(Ebony, x + width * a, y, z + .134, .024, h - r * pow(abs(a) * 2., 1.44), .055);
    }
    for (int s : {-1, 1}) {
        for (double level : {.11, .48, .86}) {
            block(Iron, x + s * width * .28, y + (h - r) * level, z + .21, width * .42, .14, .1);
            for (int i = 0; i < 4; i++)
                block(Gold, x + s * width * (.13 + i * .102), y + (h - r) * level, z + .27, .067, .067,
                      .065);
        }
        rim(Gold, x + s * .23, y + 1.28, z + .32, .129, .037, 12);
    }
}
void feast() {
    // Main axis +X. The raised high table is at the west end.
    part = Hall;
    Local f(0, 0, 0);

    block(Floor, 0, -.2, 0, 52.1, .21, 22.35);
    gable(0, 18.4, 0, 53, 23.9, 14);
    for (int s : {-1, 1}) {
        Local side(0, 0, 0, s < 0 ? PI : 0);
        block(Stone, 0, 0, 11, 52, 18.45, .77);
        block(Trim, 0, .05, 11, 52, .72, 1.75);
        block(Trim, 0, 17.8, 11, 52, .61, 1.5);
        for (int j = 0; j < 9; j++) {
            double x = (j - 4) * 5.7;
            window(x, 4.02, 11.39, 3.44, 11.54, 3, Warm);
            if (j % 2 == 0) {
                block(Slate, x, 21.7, 8.05, 1.64, 1.98, 2.32);
                window(x, 21.83, 9.22, .93, 1.46, 1, Glass);
                Local dorm(x, 23.6, 8.1, PI * .5);
                gable(0, 0, 0, 2.63, 2.21, 1.53);
            }
            part = Interior;
            {
                Local inner(x, 0, 10.62, PI);
                if (j != 2 && j != 6) {
                    lancet(Shade, 0, 3.1, .04, 4.65, 13.59, 3.1, .21, Stone);
                    window(0, 5.1, .12, 3.22, 9.95, 3, Crystal);
                    for (int k = -2; k <= 2; k++)
                        block(Ebony, k * .87, 0, .07, .08, 2.88, .18);
                    for (int k = 0; k < 3; k++)
                        block(Oak, 0, .12 + k * .87, .04, 5.64, .78, .12);
                    block(Ebony, 0, 2.82, .1, 5.68, .2, .22);
                } else {
                    block(Shade, 0, 0, .32, 5.34, 4.41, 1.25);
                    block(Coal, 0, 0, .99, 4, 2.97, .1);
                    block(Trim, 0, 3.01, .89, 5.52, .46, 1.09);
                    for (int k = 0; k < 21; k++) {
                        double xc = (k - 10) * .167;
                        flame(xc, .197, 1.145, .13 + rnd() * .092, .223 + rnd() * .98, Amber);
                        flame(xc + .07, .168, 1.254, .06, .16 + rnd() * .34, Fire);
                    }
                    for (int j = 0; j < 3; j++)
                        beam(Ebony, {-1.84, .126, 1.29 + j * .135}, {1.84, .175, 1.18 + j * .135}, .198);
                    for (int k = -7; k <= 7; k++)
                        block(Iron, .232 * k, 0, 1.67, .048, .53, .048);
                    for (double yy : {.1, .36})
                        block(Iron, 0, yy, 1.67, 3.67, .049, .06);
                    for (int side : {-1, 1}) {
                        for (int j = 0; j < 3; j++)
                            block(Trim, side * (2.1 + j * .18), 0, .99, .115, 3.09, .26);
                    }
                    for (int k = 0; k < 10; k++)
                        block(Stone, 0, 4.38 + k * .53, .43 - .041 * k, 5.31 - .28 * k, .55,
                              1.01 - .065 * k);
                    rim(Gold, 0, 5.58, 1.01, .75, .11);
                }
            }
            part = Hall;
        }
        for (int i = 0; i <= 9; i++) {
            double x = (i - 4.5) * 5.7;
            block(Stone, x, .3, 11.6, .99, 18.8, 1.43);
            block(Trim, x, 3.7, 12.43, .73, 9.24, .67);
            block(Trim, x, 13.08, 12.01, .39, 5.87, .89);
            for (int d : {-1, 1}) {
                ring(Trim, x + d * .36, 3.77, 12.68, .1, 8.96, 8);
                pinnacle(x + .34 * d, 12.95, 12.56, .148, 2.82);
            }
            for (int k = 0; k < 2; k++) {
                double bottom = 3.77 + k * 4.38;
                lancet(Trim, x, bottom, 12.79, .46, 4.09, .55, .08, Shade);
            }
            beam(Trim, {x, 3.92, 13.36}, {x, 4.77, 12.74}, .45, .84);
            block(Shade, x, -1.5, 12, 1.5, 5.2, 2.45);
            for (double y : {3.66, 12.7, 17.4, 19.07})
                block(Trim, x, y, 11.71, 1.34, .38, 2.04);
            pinnacle(x, 19.4, 11.65, .69, 6.3);
            part = Interior;
            block(Trim, x, .02, 10.41, 1.05, 1.18, .98);
            ring(Stone, x, 1.2, 10.29, .4, 10.4, 10);
            ring(Trim, x, 11.4, 10.29, .66, .47, 10);
            block(Ebony, x, 11.8, 10.26, .62, 8.04, .6);
            beam(Oak, {x, 18.36, 11.56}, {x, 31.87, 0}, .63);
            beam(Ebony, {x, 18.06, 10.32}, {x, 18.06, 5.7}, .45);
            for (int j = 0; j < 9; j++) {
                auto curve = [&](double k) { return V{x, 12.2 + 5.9 * sin(k), 5.67 + 4.61 * cos(k)}; };
                beam(Oak, curve(j * PI / 18), curve((j + 1) * PI / 18), .39);
            }
            block(Oak, x, 17.93, 5.79, .46, 6.65, .49);
            beam(Oak, {x, 16.99, 6.2}, {x, 24.1, 0}, .38);
            beam(Ebony, {x, 15, 10.06}, {x, 18, 7.15}, .24);
            block(Gold, x, 17.75, 5.79, .56, .44, .57);
            beam(Iron, {x, 5.43, 10.13}, {x, 6.42, 8.77}, .16);
            beam(Gold, {x, 6.22, 10.13}, {x, 6.42, 8.77}, .09);
            for (int q : {-1, 1})
                beam(Iron, {x, 6.42, 8.77}, {x + q * .49, 4.44, 8.77}, .038);
            roundel(Iron, x, 4.05, 8.77, .14, .63, .43, 12);
            ring(Gold, x, 4.42, 8.77, .64, .12);
            for (int j = -2; j <= 2; j++)
                flame(x + .18 * j, 4.52, 8.77, .121, .16 + rnd() * .394, j % 2 ? Fire : Amber);
            if (i > 0 && i < 9) {
                Local g(x, 0, 7.83, PI / 2);
                banner(0, 6.25, 0, 2.08, 8.18, Red + (i - 1) % 4);
                beam(Iron, {0, 14.4, 0}, {-2.58, 14.4, 0}, .1);
            }
            part = Hall;
        }
        for (int j = 0; j < 3; j++)
            block(Oak, 0, 21.4 + j * 3.52, 8.35 - 3 * j, 52, .32, .44);
        if (s > 0){
            for(int flank:{-1,1}) block(Stone,25.85,0,6.95*flank,.62,18.42,8.1);
            block(Stone,25.85,8.02,0,.62,10.4,5.8);
        } else block(Stone,25.85,0,0,.62,18.42,22);
        for (int a : {-1, 1})
            pinnacle(25.9, 15, a * 10.89, 1.05, 15.1);
        {
            Local end(26.53, 0, 0, PI / 2);
            block(Stone, 0, 17.74, -.24, 21.51, 1.03, .29);
            window(0, 8.4, 0, 8.45, 13.2, 3, Warm);
            rose(0, 24, .25, 1.54);
            if (s == 1) {

                for (int a : {-1, 1}) {
                    block(Stone, 6.04 * a, 0, 0, 1.17, 21.36, 1.33);
                    block(Shade, 6.04 * a, 0, .34, 1.48, 4.3, 1.98);
                    for (double y : {4.25, 8.14, 16.85, 20.46})
                        block(Trim, 6.04 * a, y, .21, 1.63, .39, 1.94);
                    pinnacle(6.04 * a, 20.8, .18, .83, 9.);
                    torch(4.19 * a, 3.41, .26);
                    beam(Trim, {0, 30.81, .17}, {a * 10.57, 18.42, .17}, .43);
                    banner(8.35 * a, 5.21, .46, 2.13, 9.86, a > 0 ? Green : Red);
                    beam(Iron, {a * 8.35, 15.08, 0}, {a * 8.35, 15.08, .65}, .12);
                    for (int k = 0; k < 3; k++)
                        lancet(Trim, a * (3.41 + .82 * k), .21, .12, .73, 2.41, .61, .1, Shade);
                }
            }
        }
        part = Interior;
        {
            Local inside(25.51, 0, 0, -PI / 2);
            if (s<0){
                block(Oak, 0, 0, 0, 21.1, 3.1, .16);
                for (int j : {-1, 1})
                    door(j * 8.6, .62, .23, 2.4, 4.22);
            }
            double sill = s > 0 ? 10 : 3.24, hh = s > 0 ? 12 : 19;
            window(0, sill, .22, 10.2, hh, 3, Crystal);
            for (int i = -3; i <= 3; i++)
                block(Trim, i * 1.27, sill, .46, .14, hh - 6.44, .22);
            for (int k = 1; k <= 3; k++)
                block(Trim, 0, sill + k * (hh - 6.55) / 4, .48, 10, .19, .2);
            for (int a : {-1, 1})
                banner(a * 6.68, 6.62, .45, 1.9, 9.59, s > 0 ? Red + (a + 1) / 2 : Blue + (a + 1) / 2);
        }
        part = Hall;
    }
    pinnacle(0, 28.5, 0, 1.58, 19.3);
    for (int a : {-1, 1})
        pinnacle(a * 25.6, 29, 0, .89, 10.35);
    part = Interior;
    block(Night, 0, 24.48, 0, 51.8, .1, 12.9);
    for (int i = 0; i < 3; i++)
        block(Trim, -23.52 - i * .22, .01 + i * .19, 0, 5.13 - i * .44, .19, 21.25);
    block(Oak, -22.8, 1.42, 0, 1.32, .19, 15.6);
    block(Ebony, -22.86, .55, 0, .35, .87, 15.2);
    for (int i = -4; i <= 4; i++) {
        block(Oak, -24, .57, i * 1.69, .61, 1, 1.12);
        block(Oak, -24.28, 1.55, i * 1.69, .2, i == 0 ? 2.84 : 1.7, 1.12);
        for (int s : {-1, 1})
            pinnacle(-24.29, 2.69 + (i == 0 ? 1.15 : 0), i * 1.69 + .52 * s, .087, .97);
        candle(-22.58, 1.61, 1.69 * i, 1.38);
    }
    for (int side : {-1, 1})
        for (int row = 1; row < 2; row++) {
            double z = side * (8.08 * row);
            for (int p = -2; p <= 2; p++)
                block(Oak, 1, .83, z + p * .28, 38, .136, .278);
            block(Ebony, 1, .71, z, 37.83, .12, 1.32);
            for (int s : {-1, 1})
                block(Oak, 1, .46, z + s * 1.11, 37.9, .112, .44);
            for (int i = 0; i < 12; i++) {
                double x = 1 + (i - 5.5) * 3.3;
                block(Oak, x, .01, z, .28, .76, 1.06);
                for (int s : {-1, 1})
                    block(Ebony, x, 0, z + s * 1.11, .2, .46, .42);
                candle(x, .96, z, 1.09);
                ring(Gold, x, .96, z, .148, .09, 8);
            }
            for (int j = 0; j < 30; j++)
                for (int s : {-1, 1}) {
                    double x = 1 + (j - 14.5) * 1.24;
                    roundel(Steel, x, .965, z + s * .418, .134, .197, .023, 20);
                    roundel(Steel, x, .988, z + s * .418, .226, .181, .013, 20, false);
                    for (int j : {-1, 1}) {
                        block(Steel, x + j * .256, .967, z + s * .416, .021, .012, .257);
                        block(Ebony, x + j * .256, .968, z + s * .492, .032, .019, .111);
                    }
                    ring(Gold, x + .37, .966, z + s * .24, .105, .017, 14);
                    ring(Gold, x + .37, .96, z + s * .24, .042, .119, 6);
                    roundel(Gold, x + .37, 1.072, z + s * .24, .046, .088, .055, 12);
                    roundel(Gold, x + .37, 1.127, z + s * .24, .088, .091, .108, 12, false);
                    roundel(Gold, x + .37, 1.233, z + s * .24, .096, .086, .008, 12, false);
                    if (j % 4 == 0) {
                        double p = x - .45;
                        ring(Steel, p, .967, z, .131, .032, 14);
                        roundel(Steel, p, .999, z, .128, .16, .167, 16);
                        roundel(Steel, p, 1.166, z, .16, .087, .136, 16);
                        roundel(Steel, p, 1.302, z, .087, .122, .121, 16, false);
                        rim(Gold, p - .14, 1.202, z, .089, .022, 12);
                    }
                }
        }
    for (int i = 0; i < 284; i++)
        candle(-21 + 43 * rnd(), 5.27 + 8.73 * rnd(), -8.48 + 16.96 * rnd(), .72 + .68 * rnd());
}

}
