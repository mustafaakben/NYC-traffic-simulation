// Browser version of traffic/model.cpp for the film's seed and time window.
// A tick is 0.1 s. Distances are meters. "front" is the front bumper.
"use strict";

const Traffic = (() => {
  const streets = [0, 79.377, 157.879, 236.326, 315.153];
  const lengths = [4.85, 4.62, 4.98, 5.47, 7.65];
  const widths = [1.85, 1.82, 1.95, 2.01, 2.36];
  const colors = [
    "#f4f3ed", "#e2e4e6", "#b3bac1", "#848c93", "#424954", "#292d35",
    "#232932", "#1e293a", "#355574", "#a13838", "#305a4d", "#efece3",
  ];
  const cab = 200081;
  const firstTick = 3730;
  const lastTick = 4460;
  const dt = 0.1;
  const gap = 1.75;
  const buffer = 0.45;

  // MT19937, including the same integer initialization as std::mt19937.
  // Keeping a separate stream per lane preserves arrival and driver identities.
  function randomStream(seed) {
    const state = new Uint32Array(624);
    state[0] = seed;
    for (let i = 1; i < 624; i++) {
      const previous = state[i - 1];
      state[i] = Math.imul(1812433253, previous ^ (previous >>> 30)) + i;
    }
    let index = 0;
    return function draw() {
      const join = (state[index] & 0x80000000) |
        (state[(index + 1) % 624] & 0x7fffffff);
      let x = state[(index + 397) % 624] ^ (join >>> 1) ^ ((join & 1) ? 0x9908b0df : 0);
      state[index] = x;
      index = (index + 1) % 624;
      x ^= x >>> 11;
      x ^= (x << 7) & 0x9d2c5680;
      x ^= (x << 15) & 0xefc60000;
      x ^= x >>> 18;
      return (x >>> 0) / 4294967296;
    };
  }

  function makeLane(lane) {
    const cross = lane >= 4;
    const mean = cross ? 11 : 4.2;
    const random = randomStream(313 * 1009 + lane);
    const demand = [];
    let t = random() * mean;
    while (t <= lastTick * dt) {
      const u = Math.floor(random() * 100);
      const kind = u < 24 ? 0 : u < 58 ? 1 : u < 87 ? 2 : u < 97 ? 3 : 4;
      const length = lengths[kind] + (random() - 0.5) * 0.27;
      const penalty = kind === 4 ? 0.65 : 0;
      const target = (cross ? 8.8 : 10) + random() * 1.15 - penalty;
      const power = 1.95 + random() * 0.6 - penalty;
      const headway = 1 + random() * 0.25 + (kind === 4 ? 0.12 : 0);
      const color = kind === 0 ? "#ffc20a" : kind >= 3
        ? (random() < 0.7 ? "#f1f1ec" : "#455465") : colors[Math.floor(random() * 12)];
      demand.push({
        id: lane * 100000 + demand.length + 1, lane, kind, length, width: widths[kind],
        color, power, headway, target, arrival: Math.round(t * 10),
        front: (cross ? -195 : -280) + length / 2, v: target, a: 0,
        next: 0, committed: -1, track: null,
      });
      t += 2.65 + (mean - 2.65) * (random() + random());
    }
    return {cross, junction: Math.floor((lane - 4) / 2), demand, cursor: 0, queue: []};
  }

  function light(tick, street, step, cross = false) {
    const phase = (tick + 700 - street * step) % 700;
    if (cross) return phase < 400 ? "R" : phase < 640 ? "G" : phase < 670 ? "Y" : "R";
    return phase < 340 ? "G" : phase < 370 ? "Y" : "R";
  }

  function admit(lane, tick) {
    const car = lane.demand[lane.cursor];
    if (!car || car.arrival > tick) return;
    const tail = lane.queue[lane.queue.length - 1];
    if (tail) {
      const braking = Math.max(0, (car.v * car.v - tail.v * tail.v) / 6);
      if (tail.front - tail.length - car.front <= gap + car.headway * car.v + braking) return;
    }
    lane.queue.push(car);
    lane.cursor++;
  }

  // Store one continuous track per vehicle, including a small offscreen margin.
  // Sampling happens before each step, exactly as in the two exported replays.
  function record(plan, car, cross, tick) {
    const center = car.front - car.length / 2;
    if (cross ? Math.abs(center) > 178 : center < -145 || center > 460) return;
    if (!car.track) {
      const size = lastTick - tick + 1;
      car.track = {
        id: car.id, lane: car.lane, kind: car.kind, length: car.length,
        width: car.width, color: car.color, start: tick, end: tick,
        position: new Float64Array(size), speed: new Float64Array(size),
        braking: new Uint8Array(size),
      };
      plan.tracks.push(car.track);
      if (car.id === cab) plan.taxi = car.track;
    }
    const track = car.track;
    const i = tick - track.start;
    track.end = tick;
    track.position[i] = center;
    track.speed[i] = car.v;
    track.braking[i] = car.a < -0.45 || car.v < 0.25;
  }

  function advance(lane, tick, plan, packed) {
    const {queue, cross, junction} = lane;
    const {step} = plan;
    packed.fill(0);
    let rear = 1e6;
    let leaderSpeed = 0;
    admit(lane, tick);

    for (const car of queue) {
      if (tick >= firstTick) record(plan, car, cross, tick);
      const {front, v, length} = car;
      const clearance = rear - front;
      let a = car.power * Math.min(1, (car.target - v) / 1.4);
      if (clearance < 70) {
        const bt = 3 * car.headway;
        const safe = Math.sqrt(Math.max(0, bt * bt + leaderSpeed * leaderSpeed +
          6 * (clearance - gap))) - bt;
        a = Math.min(a, (safe - v) / 0.52);
      }
      rear = front - length;
      leaderSpeed = v;

      const j = cross ? junction : car.next;
      const line = cross ? -15.2 : j < 5 ? streets[j] - 10.4 : 1e6;
      const distance = line - front;
      if (car.next < (cross ? 1 : 5) && distance < 60) {
        const color = light(tick, j, step, cross);
        const space = cross || j === 4 ||
          streets[j + 1] - 10.4 - buffer - packed[j] - length > streets[j] + 16.5;
        if (color === "Y" && light(tick - 1, j, step, cross) === "G" &&
            distance - buffer < v * 0.32 + v * v / 5.6 && v > 1 && space) {
          car.committed = j;
        }
        const late = color === "G" && light(tick + 10, j, step, cross) !== "G" &&
          v < 0.4 && distance < 1;
        if (car.committed !== j && (color !== "G" || !space || late)) {
          let d = Math.max(0, distance - buffer);
          if (v * v > 6 * d && v > 0.45) d = Math.max(d, distance - 0.02);
          const stopSpeed = Math.sqrt(5.3 * d);
          if (d < 0.01) a = -v / dt;
          else if (stopSpeed < v + 0.28) a = Math.min(a, -v * v / (2 * d));
          else a = Math.min(a, (stopSpeed - v - 0.15) / 0.25);
          a = Math.max(a, -v / dt);
        }
      }
      if (!cross && car.next > 0 && car.next < 5) packed[car.next - 1] += length + gap;
      car.v = Math.max(0, v + dt * a);
      car.front += (car.v + v) * dt * 0.5;
      car.a = (car.v - v) / dt;
      if (front <= line && car.front > line) car.next++;

      if (car.id === cab) {
        // Interpolate center crossings between ticks without rounding trip times.
        const pass = y => tick + (y + length / 2 - front) / (car.front - front);
        if (front <= length / 2 && car.front > length / 2) plan.start = pass(0);
        if (front <= streets[4] + length / 2 && car.front - length / 2 > streets[4]) {
          plan.finish = pass(streets[4]);
        }
      }
    }
    while (queue.length && queue[0].front - queue[0].length / 2 > (cross ? 195 : 485)) {
      queue.shift();
    }
  }

  function simulate(seconds) {
    if (!Number.isInteger(seconds * 10) || seconds < 0 || seconds > 11) {
      throw new RangeError("Choose 0 to 11 seconds in steps of 0.1.");
    }
    const plan = {step: seconds * 10, tracks: []};
    const lanes = Array.from({length: 14}, (_, i) => makeLane(i));
    const packed = new Float64Array(5);
    for (let tick = 0; tick <= lastTick; tick++) {
      for (const lane of lanes) advance(lane, tick, plan, packed);
    }
    plan.duration = (plan.finish - plan.start) * dt;
    if (!Number.isFinite(plan.duration)) throw new Error("The selected trip did not finish.");
    return plan;
  }

  return {streets, cab, light, simulate, firstTick, lastTick};
})();

if (typeof module !== "undefined") module.exports = Traffic;
