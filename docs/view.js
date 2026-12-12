// Render the two computed trajectories over the film's original, empty 3D city.
"use strict";

(() => {
  const byId = id => document.getElementById(id);
  const ink = "#080f15";
  const gold = "#ffcd03";
  const paper = "#fffdf4";
  const signalColors = {G: "#6af4ba", R: "#ff6d59", Y: gold};
  const fullHeight = 2 * 560 * Math.tan(42.977 * Math.PI / 360);
  const center = 177.5765;
  const pixels = 912 / fullHeight;
  const roadY = meters => 456 + (center - meters) * pixels;
  const roadX = meters => 288 + meters * pixels;
  const elapsed = byId("elapsed");
  const offset = byId("offset");
  const time = byId("time");
  const play = byId("play");
  const speed = byId("speed");
  const dialog = document.querySelector("dialog");
  const film = document.querySelector("video");
  const control = Traffic.simulate(0);
  const wave = Traffic.simulate(8);
  let comparison = wave;
  let cursor = Number(time.value);
  let running = false;
  let previous;
  let animation;

  // Work in a fixed logical 576 × 912 space, even on high-density displays.
  function panel(id) {
    const canvas = byId(id);
    const ctx = canvas.getContext("2d");
    function resize() {
      const scale = Math.min(3, Math.max(2, window.devicePixelRatio || 1));
      canvas.width = Math.round(canvas.clientWidth * scale);
      canvas.height = Math.round(canvas.clientHeight * scale);
      ctx.setTransform(canvas.width / 576, 0, 0, canvas.height / 912, 0, 0);
    }
    resize();
    return {canvas, ctx, resize};
  }
  const left = panel("base");
  const right = panel("test");

  function circle(ctx, x, y, radius, color) {
    ctx.fillStyle = color;
    ctx.beginPath();
    ctx.arc(x, y, radius, 0, Math.PI * 2);
    ctx.fill();
  }

  function marker(ctx, x, y, scale) {
    ctx.save();
    ctx.translate(x, y);
    ctx.scale(scale, scale);
    // A magnified taxi in the marker stays legible on small screens.
    circle(ctx, 0, 0, 20, "#080f1580");
    ctx.fillStyle = gold;
    ctx.beginPath();
    ctx.roundRect(-6, -13, 12, 26, 3);
    ctx.fill();
    ctx.fillStyle = ink;
    ctx.fillRect(-4.6, -7.5, 9.2, 4);
    ctx.fillRect(-4.6, 5.2, 9.2, 3);
    ctx.fillStyle = paper;
    ctx.fillRect(-3, -1.4, 6, 3);
    ctx.beginPath();
    ctx.arc(0, 0, 23, 0, 2 * Math.PI);
    ctx.strokeStyle = ink;
    ctx.lineWidth = 8;
    ctx.stroke();
    ctx.strokeStyle = gold;
    ctx.lineWidth = 4;
    ctx.stroke();
    ctx.beginPath();
    ctx.moveTo(0, -30);
    ctx.lineTo(-12, -47);
    ctx.lineTo(12, -47);
    ctx.closePath();
    ctx.strokeStyle = ink;
    ctx.lineWidth = 3;
    ctx.stroke();
    ctx.fillStyle = gold;
    ctx.fill();
    ctx.restore();
  }

  function label(ctx, index, state, compact) {
    const y = roadY(Traffic.streets[index]);
    const w = compact ? 172 : 121;
    const h = compact ? 63 : 43;
    ctx.fillStyle = ink;
    ctx.beginPath();
    ctx.roundRect(5, y - h / 2, w, h, h * 0.24);
    ctx.fill();
    circle(ctx, 5 + h * 0.49, y, h * 0.21, signalColors[state]);
    ctx.font = "bold " + (compact ? 38 : 27) + "px Helvetica Neue, Arial, sans-serif";
    ctx.fillStyle = paper;
    ctx.textBaseline = "middle";
    ctx.fillText("W " + (35 + index), h * 0.91 + 6, y + 2);
  }

  function vehicle(ctx, car, s, brake) {
    const north = car.lane < 4;
    const j = Math.floor((car.lane - 4) / 2);
    const x = north ? car.lane * 3.3 - 4.95 : (j % 2 ? s : -s);
    const y = north ? s : Traffic.streets[j] + (car.lane % 2 ? 1.65 : -1.65);
    const px = roadX(x);
    const py = roadY(y);
    if (px < -12 || px > 588 || py < -12 || py > 924) return;

    const w = car.width * pixels;
    const l = car.length * pixels;
    ctx.save();
    ctx.translate(px, py);
    if (!north) ctx.rotate(j % 2 ? Math.PI / 2 : -Math.PI / 2);
    ctx.fillStyle = "#07111aaa";
    ctx.fillRect(-w / 2 + 0.7, -l / 2 - 1, w + 0.9, l + 1.6);
    ctx.fillStyle = car.color;
    ctx.fillRect(-w / 2, -l / 2, w, l);
    ctx.fillStyle = "#1a2c42";
    ctx.fillRect(-w * 0.42, -l * 0.31, w * 0.84, l * 0.16);
    if (car.kind < 3) ctx.fillRect(-w * 0.42, l * 0.21, w * 0.84, l * 0.13);
    if (car.kind === 0) {
      ctx.fillStyle = "#fffdf4";
      ctx.fillRect(-w * 0.32, -l * 0.03, w * 0.64, l * 0.14);
    }
    if (brake) {
      ctx.fillStyle = "#ff5942";
      ctx.fillRect(-w / 2, l * 0.4, w * 0.31, 1.1);
      ctx.fillRect(w * 0.19, l * 0.4, w * 0.31, 1.1);
    }
    ctx.restore();
  }

  function draw(panel, plan) {
    const {ctx, canvas} = panel;
    const compact = canvas.clientWidth < 300;
    // Each panel starts at its own W 35th crossing. Hold the entire scene at W 39th.
    const sample = Math.min(plan.finish, plan.start + cursor * 10);
    const tick = Math.floor(sample);
    const fraction = sample - tick;
    let taxiY;
    ctx.clearRect(0, 0, 576, 912);
    for (const car of plan.tracks) {
      if (tick < car.start || tick > car.end) continue;
      const i = tick - car.start;
      const a = car.position[i];
      const s = tick === car.end ? a : a + fraction * (car.position[i + 1] - a);
      vehicle(ctx, car, s, car.braking[i]);
      if (car.id === Traffic.cab) taxiY = roadY(s);
    }
    const description = [];
    Traffic.streets.forEach((_, j) => {
      const state = Traffic.light(tick, j, plan.step);
      label(ctx, j, state, compact);
      description.push((35 + j) + "th " + ({G: "green", Y: "amber", R: "red"})[state]);
    });
    marker(ctx, roadX(1.65), taxiY, compact ? 1.38 : 1);
    if (!running || sample >= plan.finish || tick % 4 === 0) {
      const meters = Math.round(center + (456 - taxiY) / pixels);
      const mode = panel === left ? "Left" : "Right";
      canvas.setAttribute("aria-label", mode + " cab, " + meters + " meters. " + description.join(", "));
    }
  }

  function fill(input) {
    input.style.setProperty("--fill", 100 * Number(input.value) / Number(input.max) + "%");
  }

  function refresh() {
    cursor = Math.min(cursor, Math.max(control.duration, comparison.duration));
    time.value = String(cursor);
    elapsed.textContent = cursor.toFixed(1) + " s";
    time.setAttribute("aria-valuetext", cursor.toFixed(1) + " seconds");
    fill(time);
    draw(left, control);
    draw(right, comparison);
  }

  function chooseGap() {
    const seconds = Number(offset.value);
    comparison = seconds === 0 ? control : seconds === 8 ? wave : Traffic.simulate(seconds);
    const gap = seconds + " s";
    const name = seconds ? gap + " apart" : "All at once";
    byId("caption").textContent = byId("test-label").textContent = name;
    byId("gap").textContent = gap;
    byId("base-time").textContent = control.duration.toFixed(1) + " s";
    byId("test-time").textContent = comparison.duration.toFixed(1) + " s";
    offset.setAttribute("aria-valuetext", name);
    time.max = String(Math.ceil(100 * Math.max(control.duration, comparison.duration)) / 100);
    fill(offset);
    refresh();
  }

  function frame(now) {
    if (!running) return;
    if (previous !== undefined) cursor += Math.min(0.1, (now - previous) / 1000) * Number(speed.value);
    previous = now;
    if (cursor >= Math.max(control.duration, comparison.duration)) {
      setRunning(false);
    } else {
      refresh();
      animation = requestAnimationFrame(frame);
    }
  }

  function setRunning(active) {
    running = active;
    cancelAnimationFrame(animation);
    previous = undefined;
    play.title = running ? "Pause" : "Play";
    play.setAttribute("aria-label", play.title);
    play.classList.toggle("playing", running);
    if (running && cursor >= Math.max(control.duration, comparison.duration)) cursor = 0;
    refresh();
    if (running) animation = requestAnimationFrame(frame);
  }

  offset.addEventListener("input", chooseGap);
  time.addEventListener("input", () => {
    cursor = Number(time.value);
    setRunning(false);
  });
  play.addEventListener("click", () => setRunning(!running));
  byId("restart").addEventListener("click", () => {
    cursor = 0;
    setRunning(true);
  });
  document.addEventListener("visibilitychange", () => {
    if (document.hidden) setRunning(false);
  });
  new ResizeObserver(() => {
    left.resize();
    right.resize();
    refresh();
  }).observe(document.querySelector(".maps"));

  function watch(autoplay) {
    setRunning(false);
    dialog.showModal();
    if (autoplay) film.play().catch(() => { /* The native controls remain available. */ });
  }
  byId("watch").addEventListener("click", () => watch(true));
  byId("close").addEventListener("click", () => dialog.close());
  dialog.addEventListener("click", e => {
    if (e.target === dialog) dialog.close();
  });
  dialog.addEventListener("close", () => film.pause());
  // A shared link can open on a particular timing and instant, even offline.
  const params = new URLSearchParams(location.search);
  function readNumber(key, fallback, max, scale) {
    if (!params.get(key)?.trim()) return fallback;
    const value = Number(params.get(key));
    return value >= 0 && value <= max && Number.isInteger(value * scale) ? value : fallback;
  }
  offset.value = String(readNumber("gap", Number(offset.value), 11, 2));
  cursor = readNumber("t", cursor, 69, 10);
  chooseGap();
  if (params.has("film")) watch(false);
})();
