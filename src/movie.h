#include "inspect.h"
#include "signs.h"
constexpr float entryTime = 33.827f, finishTime = 66.500f;
string clockText(float t) {
    return num(t, 1) + " s";
}
struct Film {
    bool publishCut = false; // 24-second edit. Only writes frames to standard output.
    float reelTime = 0;
    void stamp(string right, float t, float duration = 30) {
        credit(right, publishCut ? reelTime : t, publishCut ? 24.f : duration);
    }
    GPU full, half;
    vector<uint8_t> pic, work;
    int sample = 0;
    vector<uint8_t> openExposure, closeExposure;
    bool ready() {
        if (sample == -1) {
            openExposure = pic;
            return false;
        }
        if (sample == 1) {
            closeExposure = pic;
            return false;
        }
        if (!sample && !openExposure.empty()) {
            for (size_t i = 0; i < pic.size(); i++)
                pic[i] = uint8_t(
                    (int(pic[i]) * 4 + 3 * (int(openExposure[i]) + int(closeExposure[i])) + 5) /
                    10);
        }
        setup(pic.data());
        return true;
    }
    Film() : full(W, H), half(W / 2, H), pic(W * H * 4), work(H * W * 2) {}
    void duo(int plan, const Camera& c) {
        half.image(c, work.data());
        for (int y = 0; y < H; y++)
            memcpy(pic.data() + 4 * y * W + plan * 2 * W, work.data() + y * 2 * W, 2 * W);
    }
    void crane(float t) {
        float u = t / 3.5f, e = smooth(u);
        float clock = 6.85f + 3.83f * t;
        auto m = activeSet(0, clock);
        float pull = .19f * u + .81f * e;
        float track = powf(pull, 1.88f);
        View v = {.18f,
                  -26.f + 150 * track,
                  -16 + 35 * pull,
                  46 + 20 * pull,
                  32 + 57 * pull + 73 * track,
                  47 + 6 * pull,
                  1.06f - .43f * pull,
                  1.042f};
        Camera c(v, full.tw, full.th, full.sh);
        full.image(c, pic.data());
        if (!ready())
            return;
        fade(0, 491, .973f);
        fade(1350, 926, .969f);
        badge("SIXTH AVENUE   /   MANHATTAN");
        text("Can GPT-6.3 fix", 45, 222, 103, cream, 0, 985, face, -.054f);
        text("New York traffic?", 45, 324, 109, gold, 0, 992, face, -.052f);
        text("I gave it four blocks.", 54, 1197, 74, cream, 0, 972, face, -.039f);
        stamp("West 35th to West 39th", t);
        done();
    }
    void opening(float t) {
        float u = t / 3.5f, e = smooth(u);
        float clock = 39.20f + t * 5.f;
        auto m = activeSet(0, clock);
        View v = {0, 142 + 34 * u, 13 + 7.25f * u, 55 + 8 * u, 143 + 36 * u, 53, .79f, 1.018f};
        Camera c(v, full.tw, full.th, full.sh);
        full.image(c, pic.data());
        if (!ready())
            return;
        fade(0, 495, .956f);
        fade(1350, 934, .965f);
        badge("SIXTH AVENUE   /   MANHATTAN");
        text("Can GPT-6.3 fix", 45, 222, 103, cream, 0, 985, face, -.054f);
        text("New York traffic?", 45, 324, 109, gold, 0, 992, face, -.052f);
        text("Let’s start with four blocks.", 54, 1200, 67, cream, 0, 969, face, -.039f);
        stamp("West 35th to West 39th", t);
        done();
    }
    void problem(float t) {
        float u = (t - 3.5f) / 3.f;
        auto m = activeSet(0, 56.7f + u * 6);
        View v = {1.f, 150 + 8 * u, -11.f - 6 * u, 57 + 7 * u, 54.f + 14 * u, 51.5f, .88f, 1.f};
        Camera c(v, full.tw, full.th, full.sh);
        full.image(c, pic.data());
        if (!ready())
            return;
        fade(0, 486, .98f);
        fade(1350, 963, .974f);
        badge("THE RULES");
        text("Five lights.", 46, 220, 107, cream);
        text("34 seconds of green each.", 49, 304, 76, goGreen, 0, 971);
        V q = c.project(V{-4.865f, S[2] + 10.41f, 5.15f}, W, H);
        line(q.x, q.y, q.x - 81, q.y + 68, 6, tar);
        line(q.x, q.y, q.x - 81, q.y + 68, 2.74f, cream);
        dot(q.x, q.y, 10, tar);
        dot(q.x, q.y, 6, cream);
        rect(q.x - 285, q.y + 44, 237, 67, tar, .964f, 12);
        statusDot(q.x - 250, q.y + 77, stopRed, 14);
        text("W 37 St", q.x - 222, q.y + 91, 40, cream, 0, 158, heavy, -.017f);
        text("GPT-6.3 picks the start times.", 51, 1198, 62, cream, 0, 975, face, -.032f);
        stamp("Same roads and traffic demand", t);
        done();
    }
    void sequence(float t) {
        float u = t - 6.5f, sec = 9.2f + clamp((u - .4f) * 6.4f, 0.f, 34.42f);
        if (u > 5.78f)
            sec = 43.62f + (u - 5.78f);
        View v = {0, 164.f, 0, 89.99f, 526.f - 9 * u / 6, 53, .05f, 1.044f};
        Camera c(v, half.tw, half.th, half.sh);
        Moment scene[2];
        for (int k = 0; k < 2; k++) {
            scene[k] = activeSet(k, sec);
            duo(k, c);
        }
        if (!ready())
            return;
        rect(0, 0, W, H, tar, .232f);
        rect(537, 0, 6, H, tar);
        fade(0, 266, .99f);
        fade(1350, 1125, .967f);
        for (int k = 0; k < 2; k++) {
            float ox = k * 540;
            clip(ox, 0, 540, H);
            tag(k ? "GPT-6.3" : "BASELINE", ox + 270, 76, 35, k ? goGreen : cream, 1, 497);
            text(k ? "8 s apart" : "All at once", ox + 270, 152, 72, cream, 1, 479);
            for (int n = 0; n < 5; n++) {
                float cy = c.project(V{0, S[n], .2f}, 540, H).y;
                float offset = k * n * 8;
                float x = ox + 270;
                float yy = cy;
                int light = sig(scene[k].lights[n]);
                rect(x - 199, yy - 27, 127, 55, tar, .933f, 11);
                text("W " + to_string(35 + n), x - 132, yy + 13, 37, cream, 1, 110, heavy, -.012f);
                line(x - 75, yy, x - 42, yy, 4, tar, 1);
                line(x + 38, yy, x + 64, yy, 4, tar, 1);
                rect(x + 52, yy - 30, 148, 61, tar, .955f, 12);
                statusDot(x + 82, yy, light, 15);
                string wait = (offset > 0 ? "+" : "") + to_string((int)offset) + " s";
                text(wait, x + 143, yy + 13, 35, light == goGreen ? goGreen : cream, 1, 91, heavy,
                     -.028f);
                float since = sec - 10 - offset;
                if (n < 4 && k) {
                    float bottom = cy - 47, top = c.project(V{0, S[n + 1], .2f}, 540, H).y + 47;
                    float l = sat(since / 8.f);
                    for (int s = 0; s < 6; s++) {
                        float a = (s + .48f) / 6.f;
                        dot(x + 82, mix(bottom, top, a), 3.5f, a <= l ? goGreen : cream,
                            a <= l ? .976f : .511f);
                    }
                }
                if (light == goGreen) {
                    float w1 = 1 + 1.55f * abs(sinf(since * .22f));
                    for (int side : {-1, 1})
                        line(x + side * 36, yy - 10, x + side * 36, yy + 9, w1, goGreen, .85f);
                }
                if (since >= 0 && since < 3.2f) {
                    float a = since / 3.2f;
                    ring(x + 82, yy, 20 + 29 * a, light, 6, (1 - a) * .976f);
                }
                // Thin bands repeat the model signal color in the road, never on the cars.
                float r = c.project(V{6.65f, S[n], 0}, 540, H).x - 270;
                line(x - r, cy + 19, x + r, cy + 19, 4.692f, light, .941f);
            }
            unclip();
        }
        text(publishCut ? "Each light gets 34 seconds of green."
                        : "Watch the green wave on the right.",
             W * .5f, 1215, 53, cream, 1, 976);
        stamp(publishCut ? "Only the start times change" : "Simulated signal timing", t);
        done();
    }
    void follow(float t) {
        float u = (t - 12.5f) / 2.5f, e = smooth(u);
        float sec = entryTime + (t - 15) * 2.58f;
        auto m = activeSet(0, sec);
        float y = m.featured.y;
        View v = {1.1f,  y + 2.21f + e * 6.1f, -13 + 19 * e, 54 + 15 * e, 31 + 33 * e, 47, .85f,
                  1.013f};
        Camera c(v, full.tw, full.th, full.sh);
        full.image(c, pic.data());
        if (!ready())
            return;
        fade(0, 410, .94f);
        fade(1350, 995, .945f);
        badge("WEST 35TH STREET");
        text("Follow this cab.", 47, 232, 106, cream);
        V q = c.project(m.featured, W, H);
        mark(q, mix(128, 71, e), u * 2, gold, true);
        text("Two runs, one departure time.", 54, 1190, 62, cream, 0, 966);
        stamp("West 35th to West 39th", t);
        done();
    }
    void race(float t) {
        float u = t - 15;
        float toStill = (60 - entryTime) * .25f, hold = 1.50f;
        float simSec = min(finishTime, entryTime + (u - clamp(u - toStill, 0.f, hold)) * 4.f);
        float f = sat((simSec - entryTime) / (finishTime - entryTime));
        bool compare = u >= toStill && u < toStill + hold;
        bool arrival = simSec > finishTime - .01f;
        if (compare)
            simSec = 60;
        Moment m[2];
        V marker[2], pos[2][5];
        float r[2];
        for (int k = 0; k < 2; k++) {
            m[k] = activeSet(k, simSec);
            float y = m[k].featured.y;
            float pan = 3.7f * sinf(PI * f);
            View v = {.23f,
                      y + 7.74f + .24f * pan,
                      5.63f - 9.f * f,
                      65.f + 6.f * f,
                      90.f + 24.f * sinf(PI * f),
                      51.5f,
                      .52f,
                      1.017f};
            Camera c(v, half.tw, half.th, half.sh);
            marker[k] = c.project(m[k].featured, 540, H);
            r[k] = 42.f - 6.02f * sinf(PI * f);
            for (int i = 0; i < 5; i++)
                pos[k][i] = c.project(V{0, S[i], .1f}, 540, H);
            duo(k, c);
        }
        if (!ready())
            return;
        rect(537, 0, 6, H, tar);
        fade(0, 314, .975f);
        fade(1350, 935, .962f);
        for (int k = 0; k < 2; k++) {
            float ox = k * 540;
            clip(ox, 0, 540, H);
            float cx = ox + 270;
            int accent = k ? goGreen : cream;
            text(k ? "8 s apart" : "All at once", cx, 108, 61, accent, 1, 466);
            float y = m[k].featured.y;
            for (int i = 0; i < 5; i++) {
                V p = pos[k][i];
                float py = p.y;
                if (py < 239 || py > 1001 || p.z < 1)
                    continue;
                float alpha = smooth((py - 239) / 32) * smooth((1001 - py) / 33);
                CGContextSetAlpha(ctx, alpha);
                float dl = ox + 24;
                rect(dl, py - 26, 157, 52, tar, .94f, 10);
                statusDot(dl + 26, py, sig(m[k].lights[i]), 11.5f);
                text("W " + to_string(35 + i), dl + 96, py + 12, 33, cream, 1, 101, heavy, .002f);
                CGContextSetAlpha(ctx, 1);
            }
            V q = marker[k];
            q.x += ox;
            mark(q, r[k], u, gold, false);
            if (compare) {
                text(to_string(m[k].stopped) + " of " + to_string(m[k].all), cx, 1149, 79,
                     k ? goGreen : stopRed, 1, 483, face, -.044f);
                text("vehicles stopped", cx, 1207, 39.5f, cream, 1, 476, bar, -.006f);
            } else {
                float progress = sat(y / S[4]);
                line(ox + 58, 1088, ox + 482, 1088, 7, cream, .42f);
                line(ox + 58, 1088, ox + 58 + 424 * progress, 1088, 8, k ? goGreen : gold);
                for (int i = 0; i < 5; i++)
                    dot(ox + 58 + S[i] / S[4] * 424, 1088, 8,
                        (S[i] <= y + 1) ? (k ? goGreen : gold) : cream, .92f);
                dot(ox + 58 + 424 * progress, 1088, 18, tar);
                dot(ox + 58 + 424 * progress, 1088, 13.45f, k ? goGreen : gold);
                string desc = arrival ? (k ? "Arrived at 39th" : "Waiting at 37th")
                                      : num(clamp(y, 0.f, S[4]), 0) + " m";
                text(desc, cx, 1195, arrival ? 52 : 75, arrival && k ? goGreen : cream, 1, 479);
            }
            unclip();
        }
        float elapsed = simSec - entryTime;
        rect(411, 144, 258, 83, tar, .972f, 41.5f);
        text(clockText(elapsed), 540, 204, 54, gold, 1, 228, heavy, -.012f);
        stamp(compare   ? "Northbound on all four blocks"
              : arrival ? "Same instant   /   Simulation"
                        : "Distance from W 35 St   /   4× replay",
              t);
        done();
    }
    void finish(float t) {
        float u = (t - 25.5f) / 4.5f;
        auto m = activeSet(1, 24 + 4.32f * (t - 25.5f));
        View v = {0, 99 + u * 83.f, -16 + 8.f * u, 58 + 7 * u, 129 - 31.f * u, 53, .768f, 1.016f};
        Camera c(v, full.tw, full.th, full.sh);
        full.image(c, pic.data());
        if (!ready())
            return;
        fade(0, 581, .984f);
        fade(1350, 764, .984f);
        badge("SIXTH AVENUE   /   MANHATTAN");
        // One northbound trip each morning, using the validation means, not the filmed cab.
        if (publishCut && envf("MORNINGS", 0) > 0) {
            constexpr double together = 61.92176499, wave = 31.63082107;
            auto total = [](double seconds) {
                int minutes = int(round(120 * seconds / 60));
                return to_string(minutes / 60) + " h " + (minutes % 60 < 10 ? "0" : "") +
                       to_string(minutes % 60) + " min";
            };
            text("120 mornings later", 48, 222, 99, cream, 0, 980);
            text("One trip a day from 35th to 39th", 52, 298, 55, cream, 0, 974, medium, -.021f);
            fade(1350, 584, .89f);
            text("About an hour saved.", 49, 902, 78, gold, 0, 976);
            float a = smooth((t - 25.55f) / .52f);
            for (int i = 0; i < 2; ++i) {
                int y = 1000 + i * 125, color = i ? goGreen : cream;
                double average = i ? wave : together;
                text(i ? "8 s apart" : "All at once", 51, y, 48, color, 0, 435, heavy, -.012f);
                rect(52, y + 23, 485, 20, cream, .25f, 6);
                rect(52, y + 23, 485 * a * average / together, 20, color, 1, 6);
                text(total(average), 1026, y + 38, 92, color, 2, 446, face, -.041f);
            }
            stamp("Estimate from 40,045 simulated trips", t);
            done();
            return;
        }
        text("40,045 trips later", 49, 224, 94, cream, 0, 981);
        text("Average time from 35th to 39th", 53, 295, 50, cream, 0, 975, medium, -.019f);
        float a = smooth((t - 25.55f) / .44f);
        text("All at once", 50, 985, 44, cream, 0, 400, heavy, -.012f);
        text("8 s apart", 50, 1110, 44, goGreen, 0, 400, heavy, -.012f);
        float limit = 609;
        rect(51, 1018, limit, 23, cream, .26f, 7);
        rect(51, 1018, limit * a, 23, cream, .998f, 7);
        rect(51, 1141, limit, 23, cream, .26f, 7);
        rect(51, 1141, limit * a * (31.63082 / 61.92176), 23, goGreen, 1, 7);
        text("62 s", 1022, 1051, 113, cream, 2, 326);
        text("32 s", 1022, 1176, 113, goGreen, 2, 326);
        stamp("100 paired simulations   /   Northbound", t);
        done();
    }
    void chase(float t) {
        float elapsed = min(finishTime - entryTime, t * 3), simSec = entryTime + elapsed;
        Moment state[2];
        V markAt[2];
        for (int k = 0; k < 2; k++)
            state[k] = activeSet(k, simSec);
        float y0 = state[0].featured.y, y1 = state[1].featured.y;
        float mid = (y0 + y1) * .5f;
        // Both halves use exactly one perspective, one recorded instant and one scale.
        float a = smooth((elapsed - 9) / 23.676f), b = smooth((t - 10.88f) / 1.12f);
        float y = mid + 5.6f - 14.3f * a;
        View v = {0,     y, -5.f + 8.4f * a, 69 + 13 * a, 83 + 310 * a + 6 * b, 54, .64f - .44f * a,
                  1.031f};
        Camera c(v, half.tw, half.th, half.sh);
        for (int k = 0; k < 2; k++) {
            state[k] = activeSet(k, simSec);
            markAt[k] = c.project(state[k].featured, 540, H);
            duo(k, c);
        }
        if (!ready())
            return;
        rect(537, 0, 6, H, tar);
        fade(0, 306, .954f);
        fade(1350, 991, .931f);
        bool end = elapsed > finishTime - entryTime - .013f;
        for (int k = 0; k < 2; k++) {
            int accent = k ? goGreen : gold;
            float ox = 540 * k, cx = ox + 270;
            clip(ox, 0, 540, H);
            tag(k ? "GPT-6.3" : "BASELINE", cx, 70, 34, k ? goGreen : cream, 1, 473);
            text(k ? "8 s apart" : "All at once", cx, 146, 65, cream, 1, 485);
            V q = markAt[k];
            q.x += ox;
            if (getenv("AUDIT") && sample == 0)
                fprintf(stderr, "MARKER %.3f %d %.3f %.3f %.3f %.3f %.3f\n", t, k, q.x - ox, q.y,
                        y0, y1, a);
            for (int j = 0; j < 5; j++) {
                V p = c.project(V{0, S[j], 0}, 540, H);
                float py = p.y;
                if (py < 260 || py > 1022 || p.z < 1)
                    continue;
                float alpha = smooth((py - 260) / 26) * smooth((1022 - py) / 30);
                CGContextSetAlpha(ctx, alpha);
                float dx = ox + 26;
                rect(dx, py - 26, 150, 52, tar, .943f, 10);
                int col = sig(state[k].lights[j]);
                statusDot(dx + 25, py, col, 11.5f);
                text("W " + to_string(35 + j), dx + 93, py + 12, 34, cream, 1, 94, heavy, -.021f);
                V endLine = c.project(V{-9.12f, S[j], 0}, 540, H);
                if (endLine.x > 190)
                    line(dx + 150, py, ox + endLine.x, py, 3.25f, cream, .8f);
                CGContextSetAlpha(ctx, 1);
            }
            float radius = mix(54, 27, a);
            V rear = c.project(V{1.65f, state[k].featured.y - 59, 1.6f}, 540, H);
            float dy = rear.y - q.y, dx = (rear.x - (q.x - ox)) / max(.1f, dy);
            for (int i = 0; i < 17; i++) {
                float distance = radius + 7 + i * 9.f;
                float dnext = distance + 9.1f;
                float alpha = (17.f - i) / 17.f;
                if (q.y + dnext < 1032) {
                    line(q.x + dx * distance, q.y + distance, q.x + dx * dnext, q.y + dnext, 10,
                         tar, alpha * .71f);
                    line(q.x + dx * distance, q.y + distance, q.x + dx * dnext, q.y + dnext, 6,
                         accent, alpha);
                }
            }
            mark(q, radius, t, gold, t < 2.f);
            string metric =
                to_string(int(roundf(clamp(state[k].featured.y, 0.f, 315.153f)))) + " m";
            if (end)
                metric = k ? "At 39th" : "Before 37th";
            text(metric, cx, 1142, end ? 67 : 72, k ? goGreen : cream, 1, 449);
            unclip();
        }
        rect(414, 170, 252, 77, tar, .975f, 37);
        text(clockText(elapsed), 540, 225, 52, gold, 1, 226, heavy, -.012f);
        if (t <= (publishCut ? 3.20f : 4.72f))
            text(publishCut ? "Follow the same cab in both runs." : "Follow the yellow cab.", 540,
                 1233, 58, cream, 1, 963);
        else if (t <= 8.f)
            text(publishCut ? "Watch the light at 37th." : "Both get 34 seconds of green.", 540,
                 1233, publishCut ? 59 : 51, cream, 1, 979);
        else
            text(num(roundf(y1 - y0)) + " m ahead on the right", 540, 1233, 53, cream, 1, 961);
        stamp("Sixth Avenue   /   Simulation   /   3×", t, 12);
        done();
    }

    bool compact = false;
    void frame(float t) {
        float invFps = 1.f / 30;
        if (envf("SHUTTER", 1) > .5) {
            // Three subframes sample a half-open shutter. Text and counters stay on the exact
            // center frame.
            float lo = 0, hi = 30;
            if (publishCut) {
                for (float cut : {3.5f, 8.f, 19.5f}) {
                    if (t >= cut)
                        lo = cut;
                    else
                        hi = min(hi, cut);
                }
            } else if (!compact)
                for (float cut : {3.5f, 6.5f, 12.5f, 15.f, 25.5f}) {
                    if (t >= cut)
                        lo = cut;
                    else
                        hi = min(hi, cut);
                }
            sample = -1;
            shot(max(lo, t - .184f * invFps));
            sample = 1;
            shot(min(hi - .002f, t + .184f * invFps));
        }
        sample = 0;
        shot(t);
    }
    void shot(float t) {
        reelTime = t;
        if (publishCut) {
            if (t < 3.5f)
                crane(t);
            else if (t < 8)
                sequence(6.5f + (t - 3.5f) * 4 / 3);
            else if (t < 19.5f)
                chase(t - 8);
            else
                finish(t + 6);
        } else if (compact)
            chase(t);
        else if (t < 3.5f)
            opening(t);
        else if (t < 6.5f)
            problem(t);
        else if (t < 12.5f)
            sequence(t);
        else if (t < 15)
            follow(t);
        else if (t < 25.5f)
            race(t);
        else
            finish(t);
    }
};
int play(int argc, char** argv) {
    if (argc == 1 || string(argv[1]) == "inspect")
        return inspect(argc, argv);
    Film f;
    f.publishCut = envf("FEATURE", 0) > 0;
    f.compact = envf("QUICK", 0) > 0;
    auto start = chrono::steady_clock::now();
    auto draw = [&](float t) {
        @autoreleasepool {
            f.frame(t);
            if (fwrite(f.pic.data(), 1, f.pic.size(), stdout) != f.pic.size()) {
                exit(4);
            }
        }
    };
    if (string(argv[1]) == "render") {
        int fps = envf("FPS", 30);
        for (int i = 0; i < (f.publishCut ? 24 : f.compact ? 12 : 30) * fps; i++) {
            draw(float(i) / fps);
            if (i % fps == 0)
                fprintf(stderr, "second %d · %.2f s\n", i / fps,
                        chrono::duration<float>(chrono::steady_clock::now() - start).count());
        }
    } else
        for (int i = 1; i < argc; i++)
            draw(atof(argv[i]));
    return 0;
}
