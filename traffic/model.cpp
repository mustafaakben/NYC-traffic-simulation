// Matched-arrival, single-file lane microsimulation. Distances in m, time in s.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <deque>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <vector>
using namespace std;

constexpr double dt = .1, gap = 1.75, lineBuffer = .45;
constexpr int cycle = 700, warm = 5 * cycle, cohortEnd = warm + 6 * cycle;
constexpr double street[] = {0, 79.377, 157.879, 236.326, 315.153};
using Plan = array<int, 5>;
constexpr double frontLine(int i) {
    return street[i] - 10.4;
}
char signal(int tick, int i, bool cross, const Plan& plan) {
    int phase = (tick + cycle - plan[i]) % cycle;
    if (cross)
        return phase < 400 ? 'R' : phase < 640 ? 'G' : phase < 670 ? 'Y' : 'R';
    return phase < 340 ? 'G' : phase < 370 ? 'Y' : 'R';
}
struct Type {
    const char* name;
    double len, wid;
};
const Type types[] = {{"cab", 4.85, 1.85},
                      {"sedan", 4.62, 1.82},
                      {"suv", 4.98, 1.95},
                      {"van", 5.47, 2.01},
                      {"truck", 7.65, 2.36}};
const char* paint[] = {"#f4f3ed", "#e2e4e6", "#b3bac1", "#848c93", "#424954", "#292d35",
                       "#232932", "#1e293a", "#355574", "#a13838", "#305a4d", "#efece3"};
struct Car {
    int id, lane, kind, arrival;
    double len, wid, vmax, accel, headway;
    const char* color;
    double s, v, a = 0; // longitudinal FRONT position, speed, acceleration
    int next = 0, committed = -1, admitted = 0;
    double entry = -1, exit = -1;
    int stops = 0, slow = 0, stoppedTicks = 0;
    bool stopped = false;
    double center() const { return s - len * .5; }
};
using Demand = array<vector<Car>, 14>;
Demand generate(int seed, double mean) {
    Demand demand;
    for (int l = 0; l < 14; l++) {
        mt19937 rng(static_cast<uint32_t>(seed) * 1009u + l);
        auto U = [&]() { return double(rng()) / 4294967296.; };
        bool cross = l >= 4;
        double t = U() * (cross ? 11 : mean);
        int seq = 0;
        while (t < cohortEnd * dt + 180) {
            int u = int(U() * 100);
            int k = u < 24 ? 0 : u < 58 ? 1 : u < 87 ? 2 : u < 97 ? 3 : 4;
            auto ty = types[k];
            double len = ty.len + (U() - .5) * .27;
            double vmax = (cross ? 8.8 : 10.) + U() * 1.15 - (k == 4 ? .65 : 0);
            double acc = 1.95 + U() * .6 - (k == 4 ? .65 : 0);
            double head = 1.0 + U() * .25 + (k == 4 ? .12 : 0);
            auto color = k == 0   ? "#ffc20a"
                         : k >= 3 ? (U() < .7 ? "#f1f1ec" : "#455465")
                                  : paint[int(U() * 12)];
            demand[l].push_back({l * 100000 + (++seq), l, k, int(round(t * 10)), len, ty.wid, vmax,
                                 acc, head, color, (cross ? -195. : -280.) + len * .5, vmax});
            t += 2.65 + ((cross ? 11. : mean) - 2.65) * (U() + U());
        }
    }
    return demand;
}
struct Audit {
    int red = 0, conflict = 0, box = 0, overlap = 0, deferred = 0, missing = 0, hard = 0;
    double minGap = 1e4, peakBrake = 0;
};
struct Stats {
    int n = 0, nostop = 0, stops = 0;
    double time = 0, stopped = 0, door = 0, sourceWait = 0;
    void add(const Car& c) {
        sourceWait += (c.admitted - c.arrival) * dt;
        n++;
        nostop += c.stops == 0;
        stops += c.stops;
        time += c.exit - c.entry;
        stopped += c.stoppedTicks * dt;
        door += c.exit - c.arrival * dt;
    }
};
struct Output {
    ofstream replay, rows;
    map<int, Car> roster;
    int start = warm - 100, end = warm + 2000;
    Output(const string& prefix) : replay(prefix + ".json"), rows(prefix + ".csv") {
        replay << "{\"dt\":0.1,\"streets\":[0,79.377,157.879,236.326,315.153],\"frames\":[\n"
               << fixed << setprecision(3);
        rows << "id,lane,type,scheduled,cohort,entry,exit,seconds,stops,below_half_mps_s\n"
             << fixed << setprecision(3);
    }
    void row(const Car& c) {
        double t0 = start * dt;
        rows << c.id << ',' << c.lane << ',' << types[c.kind].name << ',' << c.arrival * dt - t0
             << ',' << (c.arrival >= warm && c.arrival < cohortEnd) << ',' << c.entry - t0 << ','
             << c.exit - t0 << ',' << c.exit - c.entry << ',' << c.stops << ','
             << c.stoppedTicks * dt << '\n';
    }
    void frame(int tick, const Plan& plan, const array<deque<Car>, 14>& lanes) {
        if (tick < start || tick > end)
            return;
        if (tick != start)
            replay << ",\n";
        replay << "{\"lights\":\"";
        for (int i = 0; i < 5; i++)
            replay << signal(tick, i, false, plan);
        replay << "\",\"cross\":\"";
        for (int i = 0; i < 5; i++)
            replay << signal(tick, i, true, plan);
        replay << "\",\"cars\":[";
        bool first = true;
        for (int l = 0; l < 14; l++)
            for (const Car& c : lanes[l]) {
                int i = (l - 4) / 2;
                double x = l < 4 ? 3.3 * l - 4.95 : (i % 2 ? 1 : -1) * c.center();
                double y = l < 4 ? c.center() : street[i] + (l % 2 ? 1.65 : -1.65);
                if (l < 4 ? (y < -145 || y > 460) : abs(x) > 178)
                    continue;
                roster.emplace(c.id, c);
                if (!first)
                    replay << ',';
                first = false;
                replay << '[' << c.id << ',' << x << ',' << y << ',' << c.v << ','
                       << (c.a < -.45 || c.v < .25) << ']';
            }
        replay << "]}";
    }
    ~Output() {
        replay << "\n],\"vehicles\":{";
        bool first = true;
        for (const auto& pair : roster) {
            const Car& c = pair.second;
            if (!first)
                replay << ',';
            first = false;
            replay << '"' << c.id << "\":[" << c.lane << ",\"" << types[c.kind].name << "\","
                   << c.len << ',' << c.wid << ",\"" << c.color << "\"]";
        }
        replay << "}}\n";
    }
};

void simulate(int seed, Plan plan, double mean, Output* out) {
    auto demand = generate(seed, mean);
    array<deque<Car>, 14> lanes;
    array<size_t, 14> cursor{};
    Audit audit;
    Stats stats[2];
    for (int tick = 0; tick < cohortEnd + 13000; tick++) {
        bool avenue[5] = {}, side[5] = {};
        if (out)
            out->frame(tick, plan, lanes);
        for (int l = 0; l < 14; l++) {
            auto& q = lanes[l];
            bool cross = l >= 4;
            int idx = (l - 4) / 2;
            if (cursor[l] < demand[l].size() && demand[l][cursor[l]].arrival <= tick) {
                const auto& fresh = demand[l][cursor[l]];
                if (q.empty() ||
                    q.back().s - q.back().len - fresh.s >
                        gap + fresh.headway * fresh.v +
                            max(0., (fresh.v * fresh.v - q.back().v * q.back().v) / 6)) {
                    q.push_back(fresh);
                    q.back().admitted = tick;
                    cursor[l]++;
                } else
                    audit.deferred++;
            }
            // Front-to-back, using the leader's previous state.
            double rear = 1e6, lv = 0;
            double packed[5] = {};
            for (auto& c : q) {
                double s = c.s, v = c.v;
                double clearance = rear - s;
                audit.minGap = min(audit.minGap, clearance);
                if (clearance < 0)
                    audit.overlap++;
                double a = c.accel * min(1., (c.vmax - v) / 1.4);
                if (clearance < 70) {
                    // Gap budget = standstill gap + time headway * target speed
                    // + relative difference of stopping distances at 3 m/s^2.
                    const double b = 3., bt = b * c.headway;
                    double safe = sqrt(max(0., bt * bt + lv * lv + 2 * b * (clearance - gap))) - bt;
                    a = min(a, (safe - v) / .52);
                }
                rear = s - c.len;
                lv = v;
                int j = cross ? idx : c.next;
                double line = cross ? -15.2 : (j < 5 ? frontLine(j) : 1e6);
                double dist = line - s;
                char light = 'G';
                if (c.next < (cross ? 1 : 5) && dist < 60) {
                    light = signal(tick, j, cross, plan);
                    // Reserve the vehicle's full length in a hypothetical packed queue.
                    // Keep 16.5 m past the street center clear, including the far crosswalk.
                    bool space =
                        cross || j == 4 ||
                        frontLine(j + 1) - lineBuffer - packed[j] - c.len > street[j] + 16.5;
                    // Commit only at amber onset. A stopped car does not launch in
                    // the last second of green. Use the buffer if braking space is tight.
                    if (light == 'Y' && signal(tick - 1, j, cross, plan) == 'G' &&
                        dist - lineBuffer < v * .32 + v * v / 5.6 && v > 1. && space)
                        c.committed = j;
                    bool late = light == 'G' && signal(tick + 10, j, cross, plan) != 'G' &&
                                v < .4 && dist < 1;
                    if (c.committed != j && (light != 'G' || !space || late)) {
                        double d = max(0., dist - lineBuffer);
                        if (v * v > 6 * d && v > 0.45)
                            d = max(d, dist - .02);
                        double stopSpeed = sqrt(2 * 2.65 * d);
                        if (d < .01)
                            a = -v / dt;
                        else if (stopSpeed < v + .28)
                            a = min(a, -v * v / (2 * d));
                        else
                            a = min(a, (stopSpeed - v - .15) / .25);
                        a = max(a, -max(0., v) / dt);
                    }
                }
                if (!cross && c.next > 0 && c.next < 5)
                    packed[c.next - 1] += c.len + gap;
                double newV = max(0., v + dt * a);
                c.s += (newV + v) * dt * .5;
                c.a = (newV - v) / dt;
                c.v = newV;
                audit.peakBrake = max(audit.peakBrake, -c.a);
                if (c.a < -4.5)
                    audit.hard++;
                if (s <= line && c.s > line) {
                    if (light == 'R')
                        audit.red++;
                    c.next++;
                }
                double a0 = cross ? -140. : 0., a1 = cross ? 140. : street[4];
                auto pass = [&](double p) {
                    return dt * (tick + (p + c.len * .5 - s) / (c.s - s));
                };
                if (s <= a0 + c.len * .5 && c.center() > a0)
                    c.entry = pass(a0);
                if (c.entry >= 0 && c.exit < 0) {
                    if (c.v < .5) {
                        c.stoppedTicks++;
                        if (++c.slow == 10 && !c.stopped) {
                            c.stops++;
                            c.stopped = true;
                        }
                    } else
                        c.slow = 0;
                    if (c.v >= 2.)
                        c.stopped = false;
                    if (c.center() > a1) {
                        c.exit = pass(a1);
                        if (c.arrival >= warm && c.arrival < cohortEnd)
                            stats[cross].add(c);
                        if (out)
                            out->row(c);
                    }
                }
                // Test both swept vehicle intervals over the whole simulation step.
                // A stopped vehicle is also checked against the crosswalk envelope.
                if (cross) {
                    if (c.s > -10.3 && s - c.len < 10.3)
                        side[idx] = true;
                    if (c.v < .5 && c.s > -14.3 && c.s - c.len < 14.3)
                        audit.box++;
                } else
                    for (int k = 0; k < 5; k++) {
                        if (c.s > street[k] - 5.3 && s - c.len < street[k] + 5.3)
                            avenue[k] = true;
                        if (c.v < .5 && c.s > street[k] - 9.25 && c.s - c.len < street[k] + 9.25)
                            audit.box++;
                    }
            }
            while (!q.empty() && q.front().center() > (cross ? 195. : 485.))
                q.pop_front();
        }
        for (int j = 0; j < 5; j++)
            if (avenue[j] && side[j])
                audit.conflict++;
    }
    audit.missing = -stats[0].n - stats[1].n;
    for (const auto& lane : demand)
        for (const auto& c : lane)
            if (c.arrival >= warm && c.arrival < cohortEnd)
                audit.missing++;
    cout << fixed << setprecision(9) << seed;
    for (int x : plan)
        cout << ',' << x * dt;
    for (auto r : stats)
        cout << ',' << r.n << ',' << r.time / r.n << ',' << r.stops * 1. / r.n << ','
             << r.stopped / r.n << ',' << r.nostop * 1. / r.n << ',' << r.door / r.n << ','
             << r.sourceWait / r.n;
    cout << ',' << audit.red << ',' << audit.conflict << ',' << audit.box << ',' << audit.overlap
         << ',' << audit.deferred << ',' << audit.missing << ',' << audit.hard << ','
         << audit.minGap << ',' << audit.peakBrake << '\n';
}
// The four offsets are absolute start times relative to W 35th, in seconds.
double parameter(const string& text, double low, double high) {
    size_t used;
    double value = stod(text, &used);
    if (used != text.size() || !isfinite(value) || value < low || value > high)
        throw invalid_argument("out of range: " + text);
    return value;
}

int main(int argc, char** argv) {
    if (argc != 8 && argc != 9) {
        cerr << "model firstSeed count meanHeadway offset36 offset37 offset38 offset39 "
                "[exportPrefix]\n";
        return 1;
    }
    try {
        double first = parameter(argv[1], 0, 1e9);
        double count = parameter(argv[2], 1, 1e6);
        if (first != floor(first) || count != floor(count) || (argc == 9 && count != 1))
            throw invalid_argument("Use integer seeds and counts. Export one seed at a time.");
        double mean = parameter(argv[3], 2.65, 70);
        Plan plan{};
        for (int i = 1; i < 5; i++)
            plan[i] = round(parameter(argv[3 + i], 0, 69.9) * 10);
        if (argc == 9) {
            Output out(argv[8]);
            if (!out.replay || !out.rows)
                throw runtime_error("Cannot write replay files");
            simulate(int(first), plan, mean, &out);
        } else {
            for (int i = 0; i < int(count); i++)
                simulate(int(first) + i, plan, mean, nullptr);
        }
    } catch (const exception& e) {
        cerr << "Invalid simulation request: " << e.what() << '\n';
        return 1;
    }
}
