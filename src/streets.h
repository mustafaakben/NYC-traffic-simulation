#pragma once
#include "blocks.h"
constexpr Col paint = 0xeee9dc, signalYellow = 0xe5a32a;
int lampIDs[3] = {};
int treeIDs[6];
void treeShapes() {
    for (int k = 0; k < 6; k++) {
        int id = beginMesh("Tree");
        treeIDs[k] = id;
        float h = rnd(4.55f, 6.46f), r = rnd(1.31f, 2.02f);
        pole(O, Z * h, .143f, 0x534331, Flat, 8, .088f);
        int green[] = {0x688235, 0xb58523, 0x67823e, 0x5e772e, 0xd79521, 0x748335};
        for (int i = 0; i < 16; i++) {
            float a = 2 * PI * i * .618f;
            float radius = i % 4 == 0 ? .25f : r * rnd(.44f, .872f);
            V p = {radius * cosf(a), radius * sinf(a),
                   h + rnd(-1.17f, .85f) + (i % 4 == 0 ? .83f : 0)};
            pole(Z * 2.524f, p, .062f, 0x493828, Flat, 5, .017f);
            float u = rnd(.47f, .77f) * r;
            blob(p, V{u, u, u * 1.12f}, tone(green[k], rnd(.64f, .927f)), Foliage, 7, 5, .29f);
            for (int j = 0; j < 8; j++) {
                float s = rnd(0, 6.28f), ca = rnd(-.697f, .894f);
                V b = p + V{cosf(s), sinf(s), ca} * (u * .865f);
                float size = rnd(.17f, .498f);
                blob(b, V{size, size, size * 1.292f}, tone(green[k], rnd(.81f, 1.29f)), Foliage, 5,
                     3, .36f);
            }
        }
        endMesh(id);
    }
}
void stripe(float x, float y, float w, float h, int c = paint, float z = .021f, int mat = Mark) {
    panel(V{x, y, z}, X * w, Y * h, c, mat);
}
void signalGeometry() {
    for (int i = 0; i < 3; i++) {
        lampIDs[i] = beginMesh("Three aspect signal");
        box(0, 0, 0, .45f, .34f, 1.208f, signalYellow, Alloy);
        box(.178f, 0, 0, .13f, .365f, 1.161f, 0x191b20);
        for (int k = 0; k < 3; k++) {
            float z = .371f * (1 - k);
            int lamps[] = {0xff2818, 0xffaa15, 0x00ed85};
            pole(V{.246f, 0, z}, V{.343f, 0, z}, .145f, k == i ? lamps[k] : 0x24262a,
                 k == i ? Neon : Flat, 12);
            box(.284f, 0, z + .153f, .309f, .34f, .035f, 0x111a22);
        }
        endMesh(lampIDs[i]);
    }
}
void arrow(float x, float y, float k = 1) {
    V p = {x, y, .034f};
    line2(p - Y * (1.5f * k), p + Y * (1.24f * k), .2f * k, paint);
    for (int s : {-1, 1})
        line2(p + Y * (1.15f * k), p + X * (.514f * k * s) + .212f * k * Y, .218f * k, paint);
}
void intersection(float y, int i) {
    int g = beginMesh("Intersection");
    Local base(V{0, y, 0});
    int signOdd = i % 2 == 0 ? -1 : 1;
    for (int s : {-1, 1}) {
        // Standard white ladder crossings on all four approaches.
        for (int k = -11; k <= 11; k++)
            stripe(k * .875f, s * 7.55f, .446f, 3.38f);
        for (int k = -5; k <= 5; k++)
            stripe(s * 12.51f, k * .896f, 3.39f, .49f);
        for (int k = 0; k < 20; k++) {
            stripe((17.61f + k * 7.37f) * s, 0, 3.49f, .101f);
            for (int t : {-1, 1})
                stripe((17.61f + k * 7.37f) * s, 3.42f * t, 7.38f, .11f, 0xecece5);
        }
        for (int t : {-1, 1}) {
            box(s * 11.47f, t * 6.39f, .162f, 1.49f, .812f, .077f, 0xf0bf52);
            box(s * 11.28f, t * 6.61f, .856f, .6f, .713f, 1.37f, 0x535b59, Alloy);
            box(s * 11.32f, t * 6.61f, 1.564f, .63f, .768f, .11f, 0x888e8f);
        }
        // Avenue mast arm and west/east cross-street signals.
        pole(V{s * 10.87f, 10.41f, .1f}, V{s * 10.87f, 10.41f, 6.11f}, .095f, 0x616364, Alloy);
        pole(V{s * 10.87f, 10.41f, 5.77f}, V{s * 4.68f, 10.41f, 5.77f}, .076f, 0x767574, Alloy);
        pole(V{s * 10.87f, 10.41f, 4.77f}, V{s * 8.1f, 10.41f, 5.77f}, .071f, 0x4b5250, Alloy);
        box(s * 10.88f, 10.45f, 4.01f, 2.24f, .092f, .529f, sign);
        box(s * 10.88f, 10.38f, 3.39f, .117f, 2.079f, .552f, sign);
        pole(V{s * 10.93f, -5.93f, .1f}, V{s * 10.93f, -5.93f, 5.49f}, .087f, 0x646969, Alloy);
        box(s * 10.89f, -5.94f, 3.29f, .446f, .383f, .56f, signalYellow);
        pole(V{s * 10.94f, -5.95f, 5.26f}, V{s * 10.94f, -1.81f, 5.26f}, .06f, 0x707377, Alloy);
        for (int t : {-1, 1}) {
            cylinder(10.941f * s, 5.991f * t, .919f, .095f, 1.482f, 0x424b52, Alloy, 7);
            box(10.945f * s, 5.99f * t, 2.96f, .39f, .263f, .549f, 0xffbb38);
        }
    }
    stripe(.013f, -10.396f, 13.52f, .423f);
    stripe(-signOdd * 15.19f, 0, .399f, 6.84f);
    for (int n = -3; n <= 3; n++)
        stripe(-9.132f, 1.555f * n, 2.003f, .956f, 0x417d63, .017f);
    endMesh(g);
    place(g);
}
void street() {
    int big = beginMesh("Asphalt");
    stripe(0, 155, 400, 856, 0x424950, 0, Asphalt);
    endMesh(big);
    place(big);
    treeShapes();
    signalGeometry();
    rng.seed(345659);
    for (int i = 0; i < 10; i++) {
        float y0 = boundary[i], y1 = boundary[i + 1], dy = y1 - y0, mid = (y0 + y1) * .5f;
        if (i >= 2 && i <= 8)
            intersection(y0, i - 3);
        int g = beginMesh("Street");
        for (int s : {-1, 1}) {
            box(s * 101.661f, mid, .047f, 182.721f, dy - 10.61f, .224f, 0xb9b7af, Walk, 61);
            box(s * 10.34f, mid, .112f, .243f, dy - 10.61f, .148f, 0xd7d4c9, Curb);
            for (int t : {-1, 1}) {
                box(101.62f * s, mid + t * (dy * .5f - 5.347f), .119f, 182.75f, .169f, .15f,
                    0xd2cdc0, Curb);
                for (int j = 0; j < 4; j++) {
                    float x = s * (19.38f + 11.551f * j);
                    box(x, mid + t * (dy * .5f - 6.369f), .223f, 1.674f, 1.733f, .174f, 0x4f4d3d);
                    place(treeIDs[dice(6)], V{x, mid + t * (dy * .5f - 6.369f), .19f},
                          rnd(-1.52f, 1.52f));
                }
                for (int j = 0; j < 18; j++) {
                    if (dice(5) == 1)
                        continue;
                    int k = dice(5) == 0 ? 2 : 1;
                    place(cars[k], V{s * (20.7f + 6.5f * j), mid + t * (dy * .5f - 4.316f), 0},
                          i % 2 ? 0 : PI,
                          pal({0x333a3e, 0x575653, 0x212836, 0xb7b4aa, 0xdddcd8, 0xa49b89,
                               0x464b59}));
                }
            }
            for (int t = 0; t < 5; t++) {
                float yy = mid + (t - 2) * 11.68f + .94f * s;
                float x = s * 11.558f;
                box(x, yy, .186f, 1.707f, 2.524f, .06f, 0x4c443d, Roofing);
                if ((t + i + s) % 4 != 0)
                    place(treeIDs[dice(6)], V{x, yy, .219f}, rnd(-1.6f, 1.6f));
                else {
                    cylinder(x, yy, .705f, .423f, 1.004f, 0x304740, Steel, 9);
                    cylinder(x, yy, 1.212f, .473f, .082f, 0x242e2b, Steel, 9);
                    box(x, yy + 1.137f, .843f, .859f, .612f, 1.296f, 0x24507d, Alloy);
                }
                if (t % 2 == 0) {
                    float k = yy + 4.14f;
                    pole(V{10.78f * s, k, .136f}, V{10.78f * s, k, 7.28f}, .119f, iron, Alloy, 9,
                         .064f);
                    pole(V{10.78f * s, k, 7.28f}, V{8.27f * s, k, 7.761f}, .079f, iron, Alloy, 7);
                    box(8.021f * s, k, 7.71f, .867f, .318f, .191f, 0x79847f, Steel);
                }
                if (t == 1 || t == 3) {
                    cylinder(x, yy + 3.46f, .565f, .173f, .784f, 0xb54b27, Steel, 8);
                    cylinder(x, yy + 3.46f, .996f, .223f, .119f, graphite, Alloy, 8);
                }
            }
            for (int j = 0; j < 4; j++) {
                box(s * 10.1f, y0 + 10.622f + j * 16.91f, .032f, .398f, .738f, .037f, 0x161c21);
                for (int t = -3; t <= 3; t++)
                    box(s * 10.1f + .03f, y0 + 10.622f + j * 16.91f + .086f * t, .053f, .374f,
                        .032f, .011f, iron);
            }
            stripe(s * 6.628f, mid, .14f, dy - 20.42f);
        }
        for (int lane = -1; lane <= 1; lane++)
            for (int j = 0; j < 8; j++) {
                float y = mid + (j - 3.5f) * 7.66f;
                stripe(lane * 3.3f, y, .128f, 3.188f);
            }
        // Protected bike lane, painted buffer, islands and bollards.
        stripe(-9.074f, mid, 2.045f, dy - 20.04f, 0x317253, .019f);
        stripe(-8.041f, mid, .095f, dy - 20.06f, paint, .022f);
        stripe(-10.10f, mid, .104f, dy - 20.06f, paint, .022f);
        for (int j = -9; j <= 9; j++)
            line2(V{-7.965f, mid + 3 * j - .681f, .017f}, V{-6.755f, mid + 3 * j + .68f, .017f},
                  .179f, paint);
        for (int j = -7; j <= 7; j++) {
            float y = mid + 3.96f * j;
            cylinder(-7.32f, y, .462f, .054f, .853f, paint, Steel, 6);
            cylinder(-7.32f, y, .787f, .056f, .09f, signalYellow);
        }
        for (int j = -1; j <= 1; j++)
            arrow(-9.09f, mid + j * 19.03f, .655f);
        for (int j = -1; j <= 1; j++)
            for (int k = 0; k < 4; k++)
                if (j == 1)
                    arrow(k * 3.3f - 4.95f, mid + j * 21.73f, .89f);
        for (int j = 0; j < 9; j++) {
            if (dice(5) == 0)
                continue;
            int k = pal({0, 1, 1, 1, 1, 2, 2, 3});
            int c =
                k == 0 ? 0xffba05
                : k == 3
                    ? 0xdddeda
                    : pal({0x192026, 0x344655, 0xbabdba, 0xe4e1da, 0x394856, 0x767570, 0x872823});
            place(cars[k], V{8.86f + rnd(-.133f, .115f), mid + (j - 4) * 6.317f, .029f},
                  PI * .5f + rnd(-.026f, .026f), c);
        }
        for (int j = 0; j < 4; j++) {
            V p = {rnd(-5.2f, 5.2f), rnd(y0 + 12, y1 - 12), .031f};
            disc(p, .381f, 0x20272a, Steel, 14);
            disc(p + Z * .0035f, .29f, 0x414142, Steel, 14);
        }
        endMesh(g);
        place(g);
    }
}
