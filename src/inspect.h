int inspect(int argc, char** argv) {
    int w = envf("W", 1080), h = envf("H", 1350);
    GPU gpu(w, h);
    vector<uint8_t> pic(w * h * 4);
    int plan;
    float t;
    View v;
    auto tic = chrono::steady_clock::now();
    while (scanf("%d %f %f %f %f %f %f %f %f %f", &plan, &t, &v.x, &v.y, &v.yaw, &v.el, &v.alt,
                 &v.fov, &v.focus, &v.brightness) == 10)
        @autoreleasepool {
            // A negative plan renders the original streets and parked cars only. The
            // interactive viewer draws moving traffic from its current timing plan.
            Moment m{};
            if (plan < 0) {
                for (size_t i = 0; i < groups.size(); ++i)
                    groups[i].copies.resize(frozen[i]);
            } else {
                m = activeSet(plan, t);
            }
            Camera c(v, gpu.tw, gpu.th, gpu.sh);
            gpu.image(c, pic.data());
            fwrite(pic.data(), 1, pic.size(), stdout);
            fflush(stdout);
            V q = c.project(m.featured, w, h);
            fprintf(stderr, "t %.2f x %.2f y %.2f %d stopped (%d total) %.2f s\n", t, q.x, q.y,
                    m.stopped, m.all,
                    chrono::duration<double>(chrono::steady_clock::now() - tic).count());
        }
    return 0;
}
