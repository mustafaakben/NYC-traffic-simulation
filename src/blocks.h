#pragma once
#include "fleet.h"
constexpr int ivory = 0xeeeae0, sign = 0x055e45, graphite = 0x2f363a, iron = 0x465056;
void tank(float x, float y, float h, float r) {
    for (int i : {-1, 1})
        for (int j : {-1, 1}) {
            V a = {x + i * r * .79f, y + j * r * .79f, h},
              b = {x + i * r * .62f, y + j * r * .62f, h + 3.18f};
            pole(a, b, .124f, 0x333a39);
            pole(a, b - X * i * r * 1.24f, .049f, 0x323837, Steel, 5);
        }
    int wood = pal({0x8b6548, 0xb77146, 0x81553f, 0x71523a});
    cylinder(x, y, h + 3.2f + r, r, 2 * r, wood, Plaster, 24);
    for (int i = 0; i < 28; i++) {
        float ang = 2 * PI * i / 28;
        V p = V{x, y, h + 3.24f} + V{cosf(ang), sinf(ang), 0} * r;
        pole(p, p + Z * (2 * r - .07f), .035f, tone(wood, rnd(.64, 1.26)), Flat, 4);
    }
    for (int k = 0; k <= 4; k++)
        cylinder(x, y, h + 3.25f + k * (r * .455f), r + .045f, .081f, 0x393633, Steel, 24);
    cylinder(x, y, h + 3.2f + 2.32f * r, r + .17f, r * .65f, 0x4a5558, Steel, 24, .08f);
}
void fan(float x, float y, float z, float w) {
    box(x, y, z + w * .181f, w, w * .91f, w * .36f, 0xaeb4af, Steel, 61);
    box(x, y, z + w * .369f, w + .06f, w * .947f, .075f, 0xc8c9c3, Alloy, 61);
    disc(V{x, y, z + w * .374f + .043f}, w * .337f, 0x343c3e, Alloy, 14);
    cylinder(x, y, z + w * .394f + .044f, w * .087f, .087f, 0x8a908c, Alloy, 8);
    for (int t = 0; t < 4; t++) {
        float alpha = t * PI * .25f;
        V d = V{cosf(alpha), sinf(alpha), 0} * w * .297f, p = {x, y, z + w * .389f + .055f};
        line2(p - d, p + d, .066f, 0x788287, Steel);
    }
}
void boxhouse(float w, float d, float h, bool primary, bool close, bool farSide) {
    // The facade at x=0 faces the avenue. Each block has its own palette and roof plant.
    bool modern = dice(primary ? 5 : 3) < 2;
    int wall = modern ? pal({0x818f95, 0xa5b2b1, 0x596971, 0x8b9a99, 0xb7b7ad})
                      : pal({0xa8684f, 0x9b5f45, 0x885142, 0xbcb4a4, 0xd9c7aa, 0x9c5243, 0x846251,
                             0xbca58d, 0xd5c6ae, 0x8b6e62});
    int windows = pal({0x334454, 0x405769, 0x2c3b43, 0x1e3742, 0x566b76, 0x536370, 0x273946});
    int ledge = modern ? pal({0x9faaa9, 0x718085, 0x495862})
                       : pal({0xa39883, 0xc3b49c, 0xe1d9c5, 0x867a70});
    int top = pal({0x8e908b, 0xb4afa9, 0x727473, 0x575e61, 0xadafa9, 0xc5caca, 0x817c70});
    int bodyMat = modern ? Plaster : Brick;
    box(d * .5f, 0, h * .5f, d, w, h, wall, bodyMat, 61);
    auto face = [&](float width, bool avenue) {
        int cols = std::max(2, int(width / (modern ? 2.75f : 2.97f)));
        float span = (width - .45f) / cols;
        for (float z = 5.96f; z < h - 1.13f; z += 3.22f) {
            float ht = modern ? 2.96f : 2.14f;
            panel(V{-.045f, 0, z}, Y * (width - .76f), Z * ht, windows, Window, true);
            for (int j = 0; j <= cols; j++) {
                float yp = -.5f * (width - .45f) + j * span;
                float fw = modern ? .157f : span * .323f;
                if (!j || j == cols)
                    fw = modern ? .222f : .43f;
                box(-.088f, yp, z, .226f, fw, ht + .16f, modern ? ledge : wall, bodyMat, 53);
                if (!modern && primary && j < cols) {
                    box(-.159f, yp + .5f * span, z - ht * .5f - .075f, .466f, span * .747f, .184f,
                        ledge, Plaster, 53);
                    if (dice(10) == 1)
                        box(-.391f, yp + .36f * span, z - .81f, .619f, .843f, .512f, 0x9fa299,
                            Alloy);
                }
            }
            if ((modern && dice(3) == 1) || (!modern && int(z) % 9 == 0))
                box(-.133f, 0, z - 1.54f, .346f, width + .05f, .142f, ledge, Plaster);
        }
        int awning = pal({0x273840, 0x941f17, 0x136450, 0xcc4424, 0x354752, 0x313841, 0x245079});
        panel(V{-.078f, 0, 1.942f}, Y * (width - .35f), Z * 3.58f, 0x234454, Window, true);
        for (int f = 0; f <= cols; f++)
            box(-.11f, -width / 2 + .22f + f * span, 2.04f, .335f, .247f, 3.912f, 0x5a5c5a);
        box(-.33f, 0, 3.934f, .767f, width - .132f, .878f, awning, Steel);
        if (avenue && primary) {
            // Painted canvas awnings with contrasting seams and storefront lettering.
            for (int j = 0; j < cols * 3; j++) {
                float yp = -width * .5f + (j + .5f) * width / (cols * 3);
                int c = j % 2 && !modern ? 0xe9ddc4 : awning;
                float dy = width / (cols * 3);
                V a = {-1.672f, yp, 3.114f}, b = {-.126f, yp, 3.605f};
                panel((a + b) * .5f, b - a, Y * dy, c);
                box(-1.649f, yp, 2.988f, .09f, dy, .283f, c);
            }
            if (!modern && dice(3) == 1 && w > 9) {
                float yp = w * .27f;
                for (float z = 4.64; z < h - 2.88; z += 3.22f) {
                    box(-.88f, yp, z, 1.39f, 4.99f, .133f, 0x262f34, Steel);
                    box(-1.617f, yp, z + .962f, .072f, 4.99f, .076f, 0x263237, Steel);
                    for (int k = -6; k <= 6; k++)
                        box(-1.617f, yp + k * .394f, z + .49f, .053f, .048f, .905f, graphite);
                    if (z > 5)
                        pole(V{-1.09f, yp - 1.74f, z - 3.2f}, V{-1.09f, yp + 1.81f, z}, .134f,
                             0x31373c, Steel, 5);
                }
            }
        }
    };
    face(w, true);
    for (int end : {-1, 1}) {
        Local side(V{d * .5f, end * w * .5f, 0}, Y * (-end), X, Z);
        face(d, false);
    }
    for (float z : {4.53f, h - .32f})
        box(d * .5f, 0, z, d + .62f, w + .62f, .36f, ledge, Plaster);
    box(d * .5f, 0, h + .195f, d - .15f, w - .15f, .396f, top, Roofing, 61);
    for (int t : {-1, 1}) {
        box(d * .5f, t * (w - .24f) / 2, h + .58f, d, .254f, .659f, ledge, Plaster);
        box(d * .5f + t * (d - .24f) / 2, 0, h + .58f, .254f, w, .659f, ledge, Plaster);
        if (!modern && dice(2))
            for (int j = 0; j < 1 + int(w * .134f); j++) {
                V at = V{1.214f + 1.375f * j, t * (w * .5f - .764f), h + .36f};
                box(at.x, at.y, h + 1.29f, .72f, .76f, 2.02f, tone(wall, .89f), Brick, 61);
                cylinder(at.x, at.y, h + 2.68f, .269f, .867f, 0x444142, Steel, 7);
            }
    }
    // Roofs are fragmented into plant rooms, cast-iron vents, brick chimneys, stair towers and
    // occupied terraces.
    int treatment = dice(9);
    if (!primary && w > 16 && dice(4) == 0)
        treatment = 8;
    float hx = rnd(.265f, .358f) * d;
    float side = dice(2) ? -1 : 1;
    float z = h + .41f;
    int eq = pal({0x868b86, 0x737a7a, 0x9a9b91, 0x5b6264, 0x9c8d7a});
    float px = d * rnd(.28f, .67f), py = side * w * .228f;
    bool water = !modern && w > 11 && ((close && dice(2)) || dice(6) == 3);
    if (treatment <= 3) {
        float dx = d * rnd(.21f, .384f), dy = w * rnd(.23f, .35f), dh = rnd(1.75f, 4.27f);
        box(px, py, z + dh * .5f, dx, dy, dh, eq, Plaster, 61);
        box(px, py, z + dh + .07f, dx + .26f, dy + .29f, .199f, 0xb9b7ac, Roofing, 61);
        if (treatment == 2) {
            int n = max(1, (int)(dy / 2.5f));
            for (int u = 0; u < n; u++)
                fan(px, py + dy * ((u + .5f) / n - .5f), z + dh + .19f, 1.65f);
        }
        for (int k = 0; k < 2; k++) {
            float xx = px + dx * (.224f - k * .448f);
            box(xx, py - side * dy * .52f, z + .663f, .49f, .707f, 1.33f, 0xa2a6a0, Alloy);
            box(xx, py - side * dy * .77f, z + .337f, .48f, dy * .52f, .396f, 0xbcbdb6, Alloy);
        }
    }
    if (treatment == 4 || treatment == 8) {
        // Staggered penthouse setback
        float ww = w * (.49f + .08f * dice(4)), ll = d * .63f, hh = (2 + dice(2)) * 2.83f;
        box(.509f * d, 0, z + hh * .5f, ll, ww, hh, wall, Plaster, 61);
        for (int i = 0; i < (int)(hh / 2.8f); i++) {
            box(.509f * d, 0, z + 1.62f + i * 2.83f, ll + .085f, ww + .074f, 1.903f, windows,
                Window, 60);
        }
        box(.509f * d, 0, z + hh, ll + .464f, ww + .537f, .439f, 0x918e82, Roofing);
        for (int k = 0; k < 2; k++)
            fan(d * .5f, ww * (k - .5f) * .45f, z + hh + .226f, rnd(2.03f, 2.676f));
        box(.422f * d, 0, z + hh + .322f, ll * .052f, ww * .667f, .28f, 0xced0c9, Alloy);
        if (water)
            tank(d * .713f, 0, z + hh + .205f, 2.08f);
        water = false;
    } else if (treatment == 5 || treatment == 6) {
        // Upper garden with ipe deck and planted parapets
        int wood = pal({0xa68266, 0xa57c58, 0x83634e});
        for (float t = .243f; t < .816f; t += .014f)
            box(d * t, 0, z + .06f, d * .0138f, w * .73f, .081f, tone(wood, rnd(.893f, 1.07f)),
                Roofing, 1);
        for (int s : {-1, 1}) {
            box(d * .5f, s * w * .358f, z + .291f, d * .606f, .584f, .583f, 0x63584d, Plaster);
            for (int i = 0; i < 11; i++) {
                V anchor = {d * (.204f + .059f * i), s * w * .358f, z + .632f};
                blob(anchor, V{d * .04f, .494f, rnd(.466f, .843f)},
                     pal({0x566d38, 0x698040, 0x385536, 0x8a9a47}), Foliage, 6, 3, .19f);
            }
        }
        for (int k = 0; k < 3; k++) {
            float xx = d * (.32f + k * .198f), yy = -side * w * rnd(.054f, .189f);
            cylinder(xx, yy, z + .474f, .5f, .73f, 0xc4ad87, Steel, 9);
            for (float u : {-.823f, .823f})
                box(xx, yy + u, z + .518f, .493f, .528f, .516f, 0x313d3c, Steel);
            if (dice(3)) {
                cylinder(xx, yy, z + 1.048f, .036f, 2.05f, 0x33251a, Flat, 5);
                cylinder(xx, yy, z + 2.178f, 1.079f, .374f, dice(2) ? 0xeee4cc : 0xee694a, Flat, 10,
                         .19f);
            }
        }
        if (treatment == 6) {
            box(d * .278f, 0, z + .601f, 2.445f, w * .54f, 1.147f, 0x888882);
            box(d * .278f, 0, z + 1.199f, 2.542f, w * .533f, .122f, 0x3f4846);
        }
        water = false;
    } else {
        float span = d * .49f;
        float cx = d * .61f, cy = -side * w * .238f;
        int repeat = 1 + dice(4);
        if (treatment == 1) {
            for (int j = 0; j < 6; j++) {
                float xx = d * (.289f + .097f * j);
                box(xx, cy, z + .068f, d * .083f, w * .272f, .164f, 0x2c3d4e, Window);
                for (int u = 0; u < 3; u++)
                    box(xx, cy + (u - 1) * w * .073f, z + .155f, d * .081f, .035f, .04f, 0xa2a6a3);
            }
        } else if (treatment == 3) {
            for (int j = 0; j < repeat; j++) {
                float xx = cx + span * ((j + .5f) / repeat - .5f);
                box(xx, cy, z + .415f, 1.738f, 2.423f, .87f, 0xaba598, Alloy);
                box(xx, cy, z + .86f, 1.56f, 2.18f, .043f, 0x2f4247, Window);
            }
        } else {
            for (int i = 0; i < repeat; i++)
                fan(cx + span * ((i + .5f) / repeat - .5f), cy, z + .065f,
                    min(span / repeat * .848f, rnd(1.74f, 3.431f)));
            box(cx, cy - side * w * .121f, z + .187f, span - .44f, .431f, .274f, 0x919891, Steel);
        }
        if (water)
            tank(d * .20f, -side * w * .24f, z, 1.95f);
        for (int i = 0; i < 5; i++) {
            float xx = d * .929f, yy = w * rnd(-.37f, .37f);
            cylinder(xx, yy, z + .331f, .297f, .711f, eq, Steel, 7);
            cylinder(xx, yy, z + .711f, .334f, .074f, 0x383e40, Alloy, 8);
        }
    }

    if (farSide && dice(3) == 1) {
        pole(V{d * .5f, 0, h}, V{d * .5f, 0, h + 10.4f}, .176f, 0x657678, Steel);
        for (int i = 0; i < 5; i++)
            box(d * .5f, 0, h + 5.9f + i * .883f, .181f, 4.417f, .113f, 0x8b908d);
    }
}
void architecture() {
    rng.seed(68501);
    for (int b = 0; b < 10; b++) {
        float y0 = boundary[b] + 10.1f, y1 = boundary[b + 1] - 10.1f;
        for (int s : {-1, 1}) {
            for (int row = 0; row < 4; row++) {
                int group = beginMesh("Buildings");
                int count = row == 0 ? 3 + dice(3) : row == 1 ? 2 + dice(2) : 1 + dice(2);
                float start = y0, depths[] = {20.28f, 24.7f, 30.66f, 48.43f},
                      off[] = {16.12f, 36.823f, 61.85f, 92.99f};
                for (int j = 0; j < count; j++) {
                    float end =
                        j + 1 == count ? y1 : mix(y0, y1, (j + 1.f) / count) + rnd(-1.23f, 1.23f);
                    float floors[] = {4, 7, 8, 10};
                    int stories = (int)floors[row] + dice(row == 0 ? 6 : row == 1 ? 10 : 14);
                    if (row == 0 && s == 1 && j == 0 && b % 3 == 1)
                        stories += 3;
                    float h = 4.86f + (stories - 1) * 3.22f;
                    float setback = (row == 2 ? 2.1f : row == 3 ? 5.f : 0);
                    if (row >= 2) {
                        box(s * (off[row] + depths[row] * .5f), (start + end) / 2, 6.3f,
                            depths[row], end - start - .22f, 12.6f, 0x856f60, Brick, 61);
                        box(s * (off[row] + depths[row] * .5f), (start + end) / 2, 12.56f,
                            depths[row] + .2f, end - start - .16f, .35f, 0xbdb6a7, Roofing, 61);
                    }
                    {
                        Local ax(V{s * (off[row] + setback), (start + end) / 2, 0}, s * X, Y, Z);
                        boxhouse(end - start - .316f - setback * 2, depths[row] - setback * 1.5f, h,
                                 !row, b % 2 == 1 && j == 1 && !row, row > 0);
                    }
                    start = end;
                }
                endMesh(group);
                place(group);
            }
        }
    }
}
