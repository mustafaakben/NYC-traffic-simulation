// node tests/replay.js
// Compare the browser engine with every recorded vehicle in the displayed time window.
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const traffic = require("../docs/traffic.js");

function near(actual, rounded) {
  assert.ok(Math.abs(actual - rounded) < 0.000501, actual + " versus " + rounded);
}

function check(gap, filename, seconds) {
  const plan = traffic.simulate(gap);
  const replay = JSON.parse(fs.readFileSync(filename, "utf8"));
  const tracks = new Map(plan.tracks.map(car => [car.id, car]));
  assert.deepEqual(traffic.streets, replay.streets);
  assert.equal(tracks.size, plan.tracks.length);
  if (seconds !== undefined) near(plan.duration, seconds);

  let states = 0;
  for (let t = traffic.firstTick; t <= traffic.lastTick; t++) {
    const frame = replay.frames[t - 3400];
    for (let j = 0; j < 5; j++) {
      assert.equal(traffic.light(t, j, plan.step), frame.lights[j]);
      assert.equal(traffic.light(t, j, plan.step, true), frame.cross[j]);
    }
    const present = plan.tracks.filter(track => track.start <= t && track.end >= t);
    assert.equal(present.length, frame.cars.length);
    for (const [id, x, y, v, brake] of frame.cars) {
      const car = tracks.get(id);
      const [lane, , length, width, color] = replay.vehicles[id];
      assert.equal(car.lane, lane);
      assert.equal(car.color, color);
      near(car.length, length);
      near(car.width, width);
      const j = Math.floor((lane - 4) / 2);
      const i = t - car.start;
      const s = car.position[i];
      near(lane < 4 ? 3.3 * lane - 4.95 : (j % 2 ? s : -s), x);
      near(lane < 4 ? s : traffic.streets[j] + (lane % 2 ? 1.65 : -1.65), y);
      near(car.speed[i], v);
      assert.equal(car.braking[i], brake);
      states++;
    }
  }
  console.log(gap + " s offset · " + states + " vehicle states match the C++ replay");
}

if (process.argv.length === 4) {
  check(Number(process.argv[2]), process.argv[3]);
} else {
  const folder = path.join(__dirname, "../traffic");
  check(0, path.join(folder, "baseline.json"), 68.845);
  check(8, path.join(folder, "retimed.json"), 32.673);
  for (let half = 0; half <= 22; half++) {
    const plan = traffic.simulate(half / 2);
    assert.ok(traffic.firstTick <= plan.start && plan.start < plan.finish);
    assert.ok(plan.finish <= traffic.lastTick);
    assert.equal(plan.taxi.id, traffic.cab);
  }
  assert.throws(() => traffic.simulate(-1), RangeError);
  assert.throws(() => traffic.simulate(12), RangeError);
  console.log("All 23 slider settings complete the trip.");
}
