#pragma once
#include "streets.h"
#include <unordered_map>
struct Vehicle {
    int id, lane, type, c;
    float l, w;
};
struct Position {
    int id;
    float x, y, v;
    int brake;
};
struct Frame {
    char lamps[11];
    vector<Position> cars;
};
struct Scene {
    unordered_map<int, Vehicle> roster;
    vector<Frame> f;
    void read(string name) {
        ifstream in("temp/" + name + ".bin", ios::binary);
        if (!in) {
            fprintf(stderr, "Run python3 src/pack.py first\n");
            exit(2);
        }
        int n, m;
        in.read((char*)&n, 4);
        in.read((char*)&m, 4);
        assert(m == 2101 && n > 250);
        for (int i = 0; i < n; i++) {
            Vehicle v;
            in.read((char*)&v, sizeof(v));
            roster[v.id] = v;
        }
        f.resize(m);
        for (Frame& s : f) {
            int count;
            in.read((char*)&count, 4);
            in.read(s.lamps, 11);
            assert(count > 0 && count < 1000);
            s.cars.resize(count);
            in.read((char*)s.cars.data(), sizeof(Position) * count);
            assert(in.good());
        }
    }
} sim[2];
int walkers[16];
const int hero = 200081;
void buildWalker(int phase) {
    walkers[phase] = beginMesh("Walking");
    float p = phase * 2. * PI / 16, travel = .029f * cosf(2 * p);
    V pelvis = V{0, 0, .902f + travel};
    V shoulders = pelvis + V{.057f, 0, .51f};
    auto limb = [](V a, V b, float r, int c, int mat = Flat) {
        pole(a, b, r, c, mat, 5, r * .82f, true);
    };
    pole(pelvis - .087f * Z, shoulders, .17f, white, Latex, 7, .206f);
    V head = shoulders + V{.041f, 0, .204f};
    blob(head, V{.117f, .108f, .145f}, 0xb67e5a);
    blob(head + V{-.023f, 0, .077f}, V{.128f, .121f, .107f}, 0x38291f, Flat, 7, 3);
    box(-.127f, 0, 1.211f + travel, .143f, .309f, .413f, 0x343842);
    for (int s : {-1, 1}) {
        float q = p + (s < 0 ? PI : 0);
        V hip = pelvis + Y * (s * .085f);
        float f = cosf(q) * .57f + .104f, g = f - .18f - .69f * max(0.f, sinf(q));
        V knee = hip + V{sinf(f) * .43f, 0, -cosf(f) * .43f};
        V ankle =
            hip + V{.344f * cosf(q) - .011f, .013f * s, .129f - hip.z + .225f * max(0.f, sinf(q))};
        knee =
            (hip + ankle) * .5f +
            X * (sqrtf(max(0.f, .425f * .425f - simd_length_squared(ankle - hip) * .25f)) * .78f);
        limb(hip, knee, .101f, 0x2b3844);
        limb(knee, ankle, .081f, 0x283342);
        bx(ankle + V{.068f, 0, -.067f}, V{.242f, .131f, .111f}, 0xdcd9cd);
        V a = shoulders + Y * (s * .167f), b = a + V{-.156f * cosf(q), s * .068f, -.221f};
        V c = b + V{.122f - .208f * cosf(q), 0, -.214f};
        limb(a, b, .078f, white, Latex);
        limb(b, c, .068f, white, Latex);
        blob(c, V{.054f, .061f, .081f}, 0xb67e5a, Flat, 5, 3);
    }
    endMesh(walkers[phase]);
}
vector<size_t> frozen;
void loadSet() {
    sim[0].read("baseline");
    sim[1].read("retimed");
    vertices.reserve(4900000);
    groups.reserve(460);
    fleet();
    street();
    architecture();
    for (int i = 0; i < 16; i++)
        buildWalker(i);
    for (auto& g : groups)
        frozen.push_back(g.copies.size());
}
struct Moment {
    float t;
    char lights[11];
    V featured;
    int all = 0, stopped = 0, passed = 0;
    float v = 0;
};
Moment activeSet(int plan, float seconds, bool pedestrians = true) {
    for (size_t i = 0; i < groups.size(); i++)
        groups[i].copies.resize(frozen[i]);
    Scene& d = sim[plan];
    float fi = clamp(seconds * 10.f, 0.f, (float)d.f.size() - 1.01f);
    int i = (int)floor(fi + .00001f);
    float p = fi - i;
    Frame &a = d.f[i], &b = d.f[i + 1];
    Moment moment{seconds, {}, V{1.65f, 500, 0}};
    memcpy(moment.lights, a.lamps, 10);
    int z = 0;
    for (auto& c : a.cars) {
        while (z < b.cars.size() && b.cars[z].id < c.id)
            z++;
        const Position& n = (z < b.cars.size() && b.cars[z].id == c.id) ? b.cars[z] : c;
        const auto& v = d.roster.at(c.id);
        float x = mix(c.x, n.x, p), y = mix(c.y, n.y, p);
        float speed = mix(c.v, n.v, p);
        float dir = v.lane < 4 ? PI / 2 : ((v.lane - 4) / 2) % 2 == 1 ? 0 : PI;
        bool main = v.lane < 4;
        if (main && y >= 0 && y <= S[4]) {
            moment.all++;
            moment.stopped += speed < .5f;
        }
        if (main && y > S[4])
            moment.passed++;
        if (c.id == hero) {
            moment.featured = {x, y, 1.71f};
            moment.v = speed;
        }
        place(cars[v.type], V{x, y, 0}, dir, v.c, c.brake, 0,
              V{v.l / lens[v.type], v.w / widths[v.type], 1}, v.id);
    }
    for (int i = 0; i < 5; i++) {
        int k = a.lamps[i] == 'G' ? 2 : a.lamps[i] == 'Y' ? 1 : 0;
        for (int side : {-1, 1})
            place(lampIDs[k], V{4.865f * side, S[i] + 10.41f, 5.1f}, -PI * .5f);
        int j = a.lamps[i + 5] == 'G' ? 2 : a.lamps[i + 5] == 'Y' ? 1 : 0;
        int s = i % 2 ? -1 : 1;
        place(lampIDs[j], V{-10.94f * s, S[i] - 1.824f, 4.583f}, s > 0 ? 0 : PI);
    }
    if (!pedestrians)
        return moment;
    rng.seed(4014);
    auto walk = [&](V pos, float dir, float speed, float walking) {
        float q = rnd();
        float phase = fmodf(q + speed * .684f * seconds, 1);
        int gait = walking > .012f ? int(phase * 16) % 16 : 4;
        float size = rnd(.897f, 1.094f);
        place(walkers[gait], pos, dir,
              pal({0x384d74, 0xf2e8ce, 0x212930, 0x30353a, 0x493831, 0xc55a3e, 0x333c45, 0x66734b,
                   0xa1978f, 0xedd496, 0xad2147, 0xadc5c8}),
              0, 0, V{size, size, size});
    };
    // Walkers are scenery. They use dedicated paths and the matching signal phase.
    for (int i = 0; i < 5; i++) {
        float phase = fmodf(140 + seconds - 10 - 8 * i * plan, 70);
        for (int side : {-1, 1}) {
            for (int k = 0; k < 5; k++)
                for (int sign : {-1, 1}) {
                    float speed = rnd(1.318f, 1.594f);
                    float progress = sat((phase - 40.4f - 1.37f * k) * speed / 22.96f);
                    float offset = (k * .253f + .207f) * sign;
                    float dest = mix(11.48f + rnd(0, .865f), -11.48f - rnd(0, .74f), progress);
                    float base = S[i] + 7.6f * side + offset;
                    float theta = (float)(sign > 0 ? PI : 0);
                    float travel = progress > 0 && progress < 1;
                    walk(V{sign * dest, base,
                           .022f + .151f * smooth((fabsf(dest) - 10.221f) * 2.44f)},
                         theta, speed, travel);
                }
            for (int k = 0; k < 4; k++)
                for (int sign : {-1, 1}) {
                    float speed = rnd(1.108f, 1.51f);
                    float progress = sat((phase - .41f - 3.9f * k) * speed / 12.492f);
                    float dest = mix(-6.29f - rnd(0, .467f), 6.29f + rnd(0, .47f), progress);
                    walk(V{12.54f * side + sign * (.175f + .33f * k), S[i] + sign * dest,
                           .034f + .135f * smooth((fabsf(dest) - 5.3f) * 3)},
                         sign * PI * .5f, speed, progress > 0 && progress < 1);
                }
        }
    }
    for (int i = 1; i < 9; i++)
        for (int s : {-1, 1}) {
            float y0 = boundary[i] + 7.75f, y1 = boundary[i + 1] - 7.75f;
            for (int k = 0; k < 20; k++) {
                float x = (k % 2 ? 13.191f : 14.291f) + rnd(-.181f, .196f);
                float v = rnd(1.089f, 1.698f),
                      a = fmodf((k + rnd(-.18f, .18f)) * .1f + v * seconds / (y1 - y0), 2);
                walk(V{x * s, y0 + (y1 - y0) * (a < 1 ? a : 2 - a), .17f},
                     a < 1 ? PI * .5f : -PI * .5f, v, 1);
            }
            for (int j : {-1, 1})
                for (int k = 0; k < 9; k++) {
                    float speed = rnd(1.12f, 1.64f),
                          q = fmodf((k + rnd(-.2f, .2f)) * .222f + speed * seconds / 77.f, 2);
                    walk(V{s * (14.5f + 77.f * (q < 1 ? q : 2 - q)),
                           S[0] + float(boundary[i]) + j * rnd(7.66f, 9.36f), .175f},
                         (q < 1) == (s > 0) ? 0 : PI, speed, 1);
                }
        }
    return moment;
}
