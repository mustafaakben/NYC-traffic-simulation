#pragma once
#include "shape.h"
constexpr int rubber = 0x191b20, trim = 0x15202a, glass = 0x112638, silver = 0xbfc8cd,
              white = 0xffffff;
int cars[6];
const float lens[] = {4.85f, 4.62f, 4.98f, 5.47f, 7.65f, 4.85f},
            widths[] = {1.85f, 1.82f, 1.95f, 2.01f, 2.36f, 1.85f};
void wheel(float x, float y, float r, bool small = false) {
    int s = y > 0 ? 1 : -1;
    V a = {x, y, r + .008f}, b = a + Y * (.20f * s);
    int n = small ? 10 : 16;
    pole(a, b, r, rubber, Tire, n);
    pole(b, b + .025f * s * Y, r * .655f, 0x879099, Alloy, n);
    pole(b + .026f * s * Y, b + .036f * s * Y, r * .52f, 0x3b414a, Alloy, n);
    pole(b + .04f * s * Y, b + .058f * s * Y, r * .23f, silver, Chrome, 7);
    if (!small)
        for (int i = 0; i < 5; i++) {
            V arm = X * cosf(i * PI * .4f) + Z * sinf(i * PI * .4f);
            V u = b + Y * (.048f * s);
            panel(u + arm * .34f * r, arm * .49f * r, cross(s * Y, arm) * .058f, 0xc6c7ca, Alloy);
        }
}
void carShell(int kind, float L, float w) {
    bool taxi = kind == 0 || kind == 5, suv = kind == 2;
    const float a = L * .5f,
                h = suv    ? 1.31f
                    : taxi ? 1.25f
                           : 1.09f,
                z = suv    ? 1.78f
                    : taxi ? 1.62f
                           : 1.47f;
    struct Cut {
        float x, w, r, sh, top;
    };
    vector<Cut> st = {{-a, .885f, .77f, .798f, .87f},
                      {-a + .102f, .962f, .807f, .934f, 1.002f},
                      {-a + .34f, .995f, .830f, 1.002f, suv ? 1.55f : 1.061f},
                      {suv ? -a + .52f : -1.68f, 1, .845f, 1.043f, suv ? z - .058f : h + .07f},
                      {suv ? -1.45f : -1.08f, 1, .84f, 1.030f, z - .034f},
                      {-.21f, 1, .836f, 1.014f, z},
                      {.50f, 1, .832f, .978f, z - .045f},
                      {1.245f, 1, .856f, .942f, suv ? 1.157f : 1.03f},
                      {a - .41f, .983f, .795f, .885f, suv ? 1.105f : .947f},
                      {a - .075f, .892f, .755f, .815f, suv ? .982f : .836f},
                      {a, .79f, .686f, .671f, .721f}};
    if (suv || taxi)
        for (auto& k : st) {
            k.sh *= suv ? 1.079f : 1.045f;
            k.top = max(k.top, k.sh + .058f);
        }
    auto ring = [&](Cut q, int s) {
        float b = w * q.w * s, r = w * q.r * s;
        array<V, 10> v = {V{q.x, 0, .219f},
                          V{q.x, b * .939f, .245f},
                          V{q.x, b * .994f, .365f},
                          V{q.x, b, .73f * q.sh},
                          V{q.x, b * .985f, q.sh - .054f},
                          V{q.x, b * .927f, q.sh},
                          V{q.x, r, q.top - .058f},
                          V{q.x, r * .95f, q.top - .014f},
                          V{q.x, r * .815f, q.top + .009f},
                          V{q.x, 0, q.top + .048f}};
        return v;
    };
    for (int s : {-1, 1}) {
        for (int j = 0; j < (int)st.size() - 1; j++) {
            auto r1 = ring(st[j], s), r2 = ring(st[j + 1], s);
            for (int k = 0; k < 9; k++) {
                bool isGlass = (k == 5 && j >= 3 && j <= 6) ||
                               (k >= 6 && (j == 6 || (!suv && j == 3) || (suv && j == 2)));
                V n = s * unit(cross(r1[k + 1] - r1[k], r2[k] - r1[k]));
                quad(r1[k], r1[k + 1], r2[k + 1], r2[k], n,
                     isGlass  ? glass
                     : k == 0 ? trim
                              : white,
                     isGlass  ? CarWindow
                     : k == 0 ? Flat
                              : Lacquer);
            }
        }
        for (auto j : {0, (int)st.size() - 1}) {
            auto r = ring(st[j], s);
            for (int k = 0; k < 9; k++)
                tri(r[k], r[k + 1], V{st[j].x, 0, .61f}, j ? X : -X, white, Lacquer);
        }
        float belt = suv ? 1.09f : taxi ? 1.04f : 1;
        for (float x : {suv ? -1.95f : -1.65f, -.33f, .515f}) {
            float yt = x < -.5f ? (suv ? 1.564f : h + .055f) : z - .06f;
            pole(V{x + .035f, w * .93f * s, belt}, V{x, w * .838f * s, yt}, .048f, trim, Flat, 5);
        }
        pole(V{1.255f, w * .877f * s, .968f * belt}, V{.5f, w * .84f * s, z - .065f}, .042f, white,
             Lacquer, 6);
        pole(V{-1.59f, w * .939f * s, 1.044f * belt}, V{1.20f, w * .935f * s, belt - .043f}, .018f,
             silver, Chrome, 5);
        for (float x : {-.36f, .88f})
            box(x, s * (w + .002f), .699f, .016f, .009f, .512f, 0x374049, Steel);
        for (float x : {-1.177f, -.089f})
            box(x, s * w, .915f, .205f, .035f, .036f, 0xc0c0c3, Chrome);
        box(.984f, s * (w + .059f), 1.012f, .2f, .227f, .114f, trim, Steel);
        box(1.009f, s * (w + .059f), 1.043f, .176f, .197f, .067f, white, Lacquer);
        if (taxi) {
            pole(V{.277f, w * s, .645f}, V{.277f, (w + .023f) * s, .645f}, .186f, 0x101a20, Flat,
                 15);
            box(.277f, (w + .028f) * s, .734f, .201f, .02f, .044f, 0xffc118);
            box(.277f, (w + .028f) * s, .634f, .05f, .02f, .19f, 0xffc118);
        }
        if (suv)
            box(-.54f, s * .647f, z - .007f, 2.57f, .052f, .086f, trim, Alloy);
        float f = taxi ? 1.51f : 1.43f;
        for (float x : {f, -f - .033f})
            wheel(x, (w - .159f) * s, suv ? .368f : .339f);
        // Broad, bent LED strips and narrow white wraparound daytime running lights.
        pole(V{-a - .022f, s * .44f, .812f}, V{-a - .026f, s * w * .869f, .807f}, .071f, 0xff2615,
             Rear, 7);
        pole(V{-a - .01f, s * w * .858f, .805f}, V{-a + .198f, s * w * .988f, .84f}, .061f,
             0xfb2612, Rear, 7);
        pole(V{a + .018f, s * .461f, .631f}, V{a - .052f, s * w * .874f, .744f}, .067f, 0xfff5d9,
             Head, 6);
        pole(V{a - .052f, s * w * .874f, .744f}, V{a - .279f, s * w * .927f, .834f}, .041f,
             0xffedce, Head, 6);
    }
    box(0, 0, .325f, L - .453f, w * 1.86f, .339f, trim, Steel);
    box(a + .007f, 0, .495f, .038f, .824f, .297f, trim, Steel);
    for (float x : {a + .032f, -a - .032f})
        box(x, 0, .50f, .049f, .368f, .169f, 0xffb937, Alloy);
    box(-a - .032f, 0, .35f, .033f, 1.29f, .08f, 0x333842, Steel);
    if (taxi) {
        float z0 = z + .079f;
        box(-.31f, 0, z0, .95f, .482f, .09f, trim);
        box(-.31f, 0, z0 + .139f, .911f, .402f, .244f, 0xffefc5, Lamp);
        box(-.31f, 0, z0 + .269f, .912f, .412f, .033f, 0xffffee);
        for (int s : {-1, 1})
            box(-.31f, s * .216f, z0 + .152f, .458f, .024f, .138f, 0x18383e);
        if (kind == 5)
            box(-.31f, 0, z0 + .294f, .323f, .215f, .035f, 0x181d1f);
    } else if ((kind == 1 || suv)) {
        box(-.17f, 0, z + .04f, 1.05f, 1.225f, .034f, glass, CarWindow);
        box(-.18f, 0, z + .063f, .073f, 1.228f, .03f, trim);
    }
}
void fleet() {
    for (int k = 0; k < 6; k++) {
        cars[k] = beginMesh("vehicle " + to_string(k));
        float L = lens[k], w = widths[k] / 2, a = L * .5f;
        if (k == 3 || k == 4) {
            bool truck = k == 4;
            float r = truck ? .448f : .36f, h = truck ? 3.34f : 2.295f, c = truck ? 2.31f : 1.77f;
            float d = L - c - .087f;
            box(0, 0, .59f, L - .14f, w * 1.68f, .42f, trim);
            box(-c * .5f, 0, (h + .557f) * .5f, d, w * 1.984f, h - .58f, white, Lacquer);
            box(-c * .5f, 0, h, d - .08f, w * 1.958f, .078f, 0xe2e4e0, Alloy);
            int strips = truck ? 12 : 6;
            for (int j = 0; j < strips; j++)
                box(-a + .225f + (d - .44f) * j / (strips - 1), 0, h + .054f, .068f, w * 1.832f,
                    .039f, 0xabaeac, Alloy);
            float b = a - c * .5f, roof = truck ? 2.61f : 2.18f;
            box(b, 0, .88f, c - .13f, 2 * w - .123f, .968f, white, Lacquer);
            box(b - .08f, 0, 1.686f, c - .25f, 2 * w - .182f, roof - 1.305f, glass, CarWindow);
            box(b - .161f, 0, roof - .196f, c - .412f, 2 * w - .15f, .282f, white, Lacquer);
            box(a - .071f, 0, .851f, .14f, 1.246f, .545f, 0x253038);
            box(-a + .036f, 0, h * .579f, .09f, 2 * w - .374f, h - .982f, 0xb5b8b8, Alloy);
            for (int s : {-1, 1}) {
                wheel(a - c * .421f, (w - .20f) * s, r);
                wheel(-a + (truck ? 1.53f : .946f), (w - .2f) * s, r);
                if (truck)
                    wheel(-a + 2.6f, (w - .2f) * s, r);
                box(-c * .5f, w * s, 1.46f, d - .2f, .038f, .212f, truck ? 0xed6931 : 0x335673);
                box(-a - .01f, s * w * .815f, .804f, .082f, .201f, .326f, 0xef3612, Rear);
                box(a - .031f, s * w * .74f, 1.012f, .064f, .244f, .153f, 0xffeed6, Head);
                box(a - .331f, s * w, 1.674f, .157f, .257f, .306f, trim);
            }
        } else
            carShell(k, L, w);
        endMesh(cars[k]);
    }
}
