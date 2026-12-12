// Geometry in metres. x east, y north, z up. Angles in radians.
#pragma once
#include <simd/simd.h>
#include <array>
#include <algorithm>
#include <vector>
#include <map>
#include <cmath>
#include <string>
#include <initializer_list>
#include <random>
#include <fstream>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cassert>
using namespace std;
using V = simd_float3;
using F = simd_float4;
using M = simd_float4x4;
constexpr float PI = 3.14159265359f;
static mt19937 rng(120612);
float rnd(float lo = 0, float hi = 1) {
    return lo + (hi - lo) * (rng() / 4294967296.f);
}
int dice(int mx) {
    return (int)(rng() % mx);
}
int pal(initializer_list<int> list) {
    return list.begin()[dice((int)list.size())];
}
float sat(float t) {
    return clamp(t, 0.f, 1.f);
}
float smooth(float t) {
    t = sat(t);
    return t * t * (3 - 2 * t);
}
float mix(float a, float b, float t) {
    return a + (b - a) * t;
}
V mix3(V a, V b, float t) {
    return a + (b - a) * t;
}
constexpr V X = {1, 0, 0}, Y = {0, 1, 0}, Z = {0, 0, 1}, O = {0, 0, 0};
F vec(V a, float w = 0) {
    return {a.x, a.y, a.z, w};
}
V unit(V a) {
    return simd_normalize(a);
}
V cross(V a, V b) {
    return simd_cross(a, b);
}
float product(V a, V b) {
    return simd_dot(a, b);
}
int tone(int c, float f) {
    int out = 0;
    for (int i = 0; i < 24; i += 8)
        out |= (int)clamp(((c >> i) & 255) * f, 0.f, 255.f) << i;
    return out;
}
enum Kind {
    Flat,
    Asphalt,
    Curb,
    Walk,
    Plaster,
    Brick,
    Window,
    Roofing,
    Foliage,
    Alloy,
    Lacquer,
    CarWindow,
    Chrome,
    Rear,
    Lamp,
    Head,
    Amber,
    Mark,
    Stripe,
    Latex,
    Tire,
    Neon,
    Steel,
    Solar,
    Door,
    Vapour
};
using Col = int;
struct Vertex {
    F p, n;
};
struct Instance {
    F px, py, pz, data;
}; // 3 model affine rows and tint, brake, light and id
struct Mesh {
    uint32_t start = 0, count = 0;
    V center = O;
    float radius = 0;
};
struct Group {
    string name;
    Mesh shape;
    vector<Instance> copies;
};
vector<Vertex> vertices;
vector<Group> groups;
const double boundary[] = {-244.77, -164.36, -85.99,  0,      79.377, 157.879,
                           236.326, 315.153, 393.472, 472.29, 556.47};
const float S[] = {0, 79.377f, 157.879f, 236.326f, 315.153f};
int beginMesh(string key) {
    int id = (int)groups.size();
    groups.push_back({key, {(uint32_t)vertices.size()}, {}});
    return id;
}
void endMesh(int id) {
    auto& m = groups[id].shape;
    m.count = (uint32_t)vertices.size() - m.start;
    if (!m.count)
        return;
    V hi = {-1e5, -1e5, -1e5}, lo = -hi;
    for (int i = m.start; i < m.start + m.count; i++) {
        V p = vertices[i].p.xyz;
        hi = simd_max(p, hi);
        lo = simd_min(p, lo);
    }
    m.center = (lo + hi) * .5f;
    m.radius = simd_length(hi - lo) * .5f;
}
void place(int g, V pos = O, float angle = 0, int color = 0xffffff, float brake = 0,
           float light = 0, V scale = {1, 1, 1}, int serial = 0) {
    float c = cosf(angle), s = sinf(angle);
    groups[g].copies.push_back({{c * scale.x, -s * scale.y, 0, pos.x},
                                {s * scale.x, c * scale.y, 0, pos.y},
                                {0, 0, scale.z, pos.z},
                                {float(color), brake, light, float(serial)}});
}
int firstMoving = 0;
struct Basis {
    V pos = O, ex = X, ey = Y, ez = Z;
    V operator()(V p) const { return pos + p.x * ex + p.y * ey + p.z * ez; }
    V dir(V n) const { return n.x * ex + n.y * ey + n.z * ez; }
};
Basis local;
struct Local {
    Basis last;
    Local(V p, V a = X, V b = Y, V c = Z) : last(local) {
        local = {last(p), last.dir(a), last.dir(b), last.dir(c)};
    }
    ~Local() { local = last; }
};
inline Vertex makeVert(V p, V n, Col c, int type) {
    return {vec(local(p), float(c)), vec(local.dir(n), float(type))};
}
inline void tri(V a, V b, V c, V n, Col color, int kind = Flat) {
    vertices.push_back(makeVert(a, n, color, kind));
    vertices.push_back(makeVert(b, n, color, kind));
    vertices.push_back(makeVert(c, n, color, kind));
}
inline void quad(V a, V b, V c, V d, V n, Col color, int kind = Flat) {
    Vertex v[] = {makeVert(a, n, color, kind), makeVert(b, n, color, kind),
                  makeVert(c, n, color, kind), makeVert(d, n, color, kind)};
    vertices.insert(vertices.end(), {v[0], v[1], v[2], v[0], v[2], v[3]});
}
inline void panel(V p, V u, V v, Col color, int kind = Flat, bool rev = false) {
    V n = unit(cross(u, v));
    if (rev)
        n = -n;
    u *= .5f;
    v *= .5f;
    quad(p - u - v, p + u - v, p + u + v, p - u + v, n, color, kind);
}
inline void bx(V p, V d, Col color, int kind = Flat, int faces = 63) {
    V a = X * d.x, b = Y * d.y, c = Z * d.z;
    if (faces & 1)
        panel(p + c * .5f, a, b, color, kind);
    if (faces & 2)
        panel(p - c * .5f, b, a, color, kind);
    if (faces & 4)
        panel(p - a * .5f, c, b, color, kind);
    if (faces & 8)
        panel(p + a * .5f, b, c, color, kind);
    if (faces & 16)
        panel(p - b * .5f, a, c, color, kind);
    if (faces & 32)
        panel(p + b * .5f, c, a, color, kind);
}
inline void box(float x, float y, float z, float w, float d, float h, Col color, int kind = Flat,
                int faces = 63) {
    bx(V{x, y, z}, V{w, d, h}, color, kind, faces);
}
void pole(V a, V b, float r, Col color, int kind = Flat, int seg = 7, float r2 = -1,
          bool caps = true) {
    if (r2 < 0)
        r2 = r;
    V n = unit(b - a), p = unit(cross(n, fabs(n.z) > .925f ? Y : Z)), q = cross(n, p), v = p;
    for (int i = 1; i <= seg; i++) {
        float u = 2 * PI * i / seg;
        V w = p * cosf(u) + q * sinf(u);
        quad(a + v * r, a + w * r, b + w * r2, b + v * r2, unit(v + w), color, kind);
        if (caps) {
            tri(b, b + v * r2, b + w * r2, n, color, kind);
            if (n.z < .99f)
                tri(a, a + w * r, a + v * r, -n, color, kind);
        }
        v = w;
    }
}
void cylinder(float x, float y, float z, float r, float h, int color, int kind = Flat, int seg = 10,
              float r2 = -1) {
    pole(V{x, y, z - h * .5f}, V{x, y, z + h * .5f}, r, color, kind, seg, r2);
}
void blob(V p, V radii, Col color, int kind = Flat, int seg = 7, int bands = 4, float jitter = 0) {
    auto vertex = [&](int i, int j) {
        float al = PI * (i + 0.5f * (j % 2)) * 2 / seg, el = PI * (j / (float)bands - .5f);
        V n = {cosf(al) * cosf(el), sinf(al) * cosf(el), sinf(el)};
        float f = 1 + (jitter > 0 ? jitter * sinf(6789.34f * (i % seg + 1) + 3456.8f * j) : 0.f);
        return p + n * radii * f;
    };
    for (int j = 0; j < bands; j++) {
        V a = vertex(0, j), d = vertex(0, j + 1);
        for (int i = 1; i <= seg; i++) {
            V b = vertex(i, j), c = vertex(i, j + 1);
            if (j)
                tri(a, b, d, unit(cross(b - a, d - a)), color, kind);
            if (j + 1 < bands)
                tri(d, b, c, unit(cross(b - d, c - d)), color, kind);
            a = b;
            d = c;
        }
    }
}
void disc(V p, float r, int color, int kind = Flat, int seg = 10) {
    V a = p + X * r;
    for (int i = 1; i <= seg; i++) {
        float th = PI * 2 * i / seg;
        V b = p + X * (cosf(th) * r) + Y * (sinf(th) * r);
        tri(p, a, b, Z, color, kind);
        a = b;
    }
}
void line2(V a, V b, float width, int c, int k = Mark) {
    panel((a + b) * .5f, b - a, unit(cross(Z, b - a)) * width, c, k);
}
