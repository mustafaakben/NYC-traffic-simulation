"""Original 120 bpm score, 30 or 24 seconds, stereo 48 kHz. No samples or external recordings."""

import sys
import wave
from pathlib import Path

import numpy as np
from scipy import signal

feature = "--feature" in sys.argv
R = np.random.default_rng(63536)
rate = 48000
dur = 24 if feature else 30
n = dur * rate
bed = np.zeros((n, 2))
music = np.zeros_like(bed)
rhythm = np.zeros_like(bed)
pi = np.pi


def seconds(d):
    return np.arange(round(d * rate)) / rate


def pitch(m):
    return 440 * 2 ** ((m - 69) / 12)


def fade(t, attack=0.012, tail=0.05):
    return np.clip(t / attack, 0, 1) * np.clip((t[-1] - t) / tail, 0, 1)


def noise(t, f0=100, f1=6000):
    x = signal.sosfilt(
        signal.butter(3, (f0, f1), btype="band", fs=rate, output="sos"),
        R.standard_normal(len(t)),
    )
    return x / (1e-7 + np.std(x))


def stamp(dest, t, x, level=1, p=0):
    start = round(t * rate)
    ii = max(0, -start)
    jj = min(len(x), n - start)
    if jj <= ii:
        return
    a = pi * (np.asarray(p) + 1) / 4
    for k, w in enumerate((np.cos(a), np.sin(a))):
        dest[start + ii : start + jj, k] += level * (x * w)[ii:jj]


def strike(t, note, dt=1, level=0.16, pan=0, kind="keys"):
    a = seconds(dt)
    f = pitch(note)
    w = 2 * pi * f * a
    if kind == "keys":
        env = np.exp(-2.05 * a) * fade(a, 0.006, 0.114)
        x = np.sin(w + 0.72 * np.exp(-6 * a) * np.sin(2.001 * w))
        x += 0.155 * np.sin(1.002 * w) + 0.136 * np.sin(2.004 * w + 0.09) * np.exp(
            -5 * a
        )
    elif kind == "wood":
        env = np.exp(-6.7 * a) * fade(a, 0.005, 0.046)
        x = (
            np.sin(w)
            + 0.182 * np.sin(3.008 * w) * np.exp(-19 * a)
            + 0.063 * noise(a, 1500, 5400) * np.exp(-83 * a)
        )
    elif kind == "glass":
        env = np.exp(-2.98 * a) * fade(a, 0.007, 0.098)
        x = (
            np.sin(w)
            + 0.31 * np.cos(2.006 * w) * np.exp(-4 * a)
            + 0.11 * np.sin(w * 3.792) * np.exp(-4 * a)
        )
    else:
        env = fade(a, 0.014, min(0.12, dt * 0.5)) * np.exp(-2.43 * a)
        x = (
            np.sin(0.3 + w + 0.04 * np.sin(2 * w))
            + 0.38 * np.sin(w * 2 + 0.09) * np.exp(-3 * a)
            + 0.14 * np.sin(w * 3) * np.exp(-9 * a)
        )
    stamp(music, t, x * env, level, pan)


def kick(t, level=0.38):
    a = seconds(0.37)
    x = np.sin(2 * pi * (53 * a + 2.27 * (1 - np.exp(-49 * a)))) + 0.095 * noise(
        a, 560, 3400
    ) * np.exp(-68 * a)
    stamp(rhythm, t, x * fade(a, 0.002, 0.05) * np.exp(-12 * a), level)


def stick(t, level=0.12):
    a = seconds(0.21)
    x = (
        0.75 * noise(a, 460, 8400) * np.exp(-33 * a)
        + 0.53 * np.sin(a * 2 * pi * 213) * np.exp(-41 * a)
        + 0.31 * np.sin(a * 2 * pi * 761) * np.exp(-90 * a)
    )
    stamp(rhythm, t, x * fade(a, 0.001, 0.021), level, 0.06)


def brush(t, level=0.041, long=False):
    a = seconds(0.22)
    x = noise(a, 5800, 13800) * np.exp(-(21 if long else 62) * a) * fade(a, 0.002, 0.04)
    stamp(rhythm, t, x, level, (-1) ** round(t * 4) * 0.29)


def whoosh(t, dt=1.75, level=0.044, direction=1):
    a = seconds(dt)
    q = a / dt
    v = np.exp(-(((q - 0.49) / 0.26) ** 2)) * fade(a, 0.12, 0.15)
    y = (
        noise(a, 84, 322) * 0.72
        + noise(a, 533, 1554) * 0.243
        + 0.129 * np.sin(2 * pi * (164 * a - 22 * a * q))
    )
    stamp(bed, t, y * v, level, direction * (q * 1.84 - 0.92))


def horn(t, length=0.126, p=-0.28, vol=0.046):
    a = seconds(length)
    y = sum(
        np.sin(2 * pi * f * a + 0.07 * np.sin(31 * a))
        + 0.38 * np.sin(2 * pi * 2 * f * a)
        + 0.16 * np.sin(2 * pi * 3 * f * a)
        for f in (346, 432)
    )
    stamp(bed, t, y * fade(a, 0.017, 0.024), vol, p)


def hiss(t):
    a = seconds(1.02)
    x = (
        (0.55 * noise(a, 840, 6100) + 0.22 * noise(a, 130, 570))
        * np.exp(-4.65 * a)
        * fade(a, 0.029, 0.052)
    )
    stamp(bed, t, x, 0.075, 0.1)


a = seconds(dur)
# Stereo street bed. Heavy traffic falls away at the aerial pullback, then swells on the way to the finish.
for ch in (-1, 1):
    env = (
        0.85
        + 0.18 * np.sin(a * 1.65 + ch * 0.69)
        + 0.22 * np.cos(a * 0.84)
        + 0.39 * np.sin(0.12 * a)
    )
    env *= 1 - 0.65 * (
        ((a > 3.48) & (a < 8.02)) if feature else ((a > 6.42) & (a < 12.6))
    )
    stamp(
        bed,
        0,
        env
        * (
            0.015 * noise(a, 58, 202)
            + 0.006 * noise(a, 301, 992)
            + 0.0026 * noise(a, 1089, 5100)
        ),
        1,
        0.79 * ch,
    )
for j, at in enumerate(
    [
        -0.38,
        0.3,
        1.1,
        1.42,
        2.19,
        2.68,
        3.23,
        4.11,
        4.73,
        5.56,
        6,
        11.7,
        12.2,
        12.86,
        13.74,
        14.49,
        14.8,
        15.68,
        16.9,
        18.04,
        19.31,
        20.07,
        21.05,
        22.26,
        22.96,
        23.47,
        24.76,
        25.11,
        26.72,
        27.2,
        28,
        28.58,
    ]
):
    whoosh(at, R.uniform(0.67, 1.6), R.uniform(0.022, 0.072), (-1) ** j)
horn(0.135, 0.176, -0.21, 0.078)
horn(0.427, 0.128, -0.21, 0.073)
if feature:
    horn(1.18, 0.197, 0.28, 0.033)
    horn(12.79, 0.154, -0.38, 0.048)
    horn(12.989, 0.142, -0.38, 0.032)
else:
    horn(2.91, 0.198, 0.167, 0.038)
    horn(4.383, 0.324, 0.32, 0.046)
if feature:
    hiss(0.646)
    hiss(3.37)
    hiss(7.88)
    hiss(12.461)
    hiss(19.32)
else:
    hiss(3.383)
    hiss(6.458)
    hiss(14.88)
    hiss(21.5)
    hiss(25.38)
# Musical logic. Same five bell notes as a single chord in the left channel and as moving lights in the right.
tones = [62, 66, 69, 73, 76]
for i, note in enumerate(tones):
    strike((3.894 if feature else 7.025) + i * 0.005, note, 1.18, 0.046, -0.61, "glass")
    strike(
        (3.894 + i * 0.9375 if feature else 7.025 + i * 1.25),
        note,
        1.172,
        0.202,
        0.29,
        "glass",
    )
    strike(
        (3.894 + i * 0.9375 if feature else 7.025 + i * 1.25) + 0.163,
        note - 12,
        0.75,
        0.062,
        0.51,
        "wood",
    )
    stick((3.894 + i * 0.9375 if feature else 7.025 + i * 1.25), 0.069)


# Air and metal ticks from world motion. Three harmonic pulses give the cab a voice.
def cab(t0, note, dt, pan, level, glide):
    t = seconds(dt)
    f = pitch(note)
    ang = 2 * pi * f * (t + 0.5 * glide * t * t / dt)
    env = np.exp(-t / dt * 1.35) * fade(t, 0.033, 0.115)
    y = (
        np.sin(ang)
        + 0.37 * np.sin(2 * ang + 0.02 * np.sin(2 * pi * 5 * t))
        + 0.22 * np.sin(3 * ang)
    )
    stamp(bed, t0, env * y, level, pan)


if feature:
    cab(0.845, 36, 2.091, 0, 0.05, 0.53)
    cab(8.09, 37, 2.35, 0, 0.052, 0.37)
    cab(10.68, 40, 2.23, -0.57, 0.041, -0.44)
    cab(15.4, 38, 3.48, 0.52, 0.05, 0.42)
else:
    cab(12.658, 37, 2.145, 0, 0.036, 0.28)
    cab(16, 36, 2.173, 0.24, 0.052, 0.25)
    cab(19.035, 40, 1.04, -0.66, 0.049, -0.41)
    cab(22.99, 35, 1.62, 0.67, 0.052, 0.48)
    horn(19.66, 0.14, -0.41, 0.048)
    horn(19.91, 0.154, -0.41, 0.041)
# Syncopated electric keys and brushed drums at 120 bpm.
changes = [
    (38, [54, 57, 61, 64]),
    (35, [54, 57, 62, 66]),
    (31, [50, 54, 57, 62]),
    (33, [52, 55, 59, 62]),
    (38, [54, 57, 61, 64]),
    (38, [52, 57, 61, 66]),
    (35, [50, 57, 61, 66]),
    (31, [50, 54, 57, 62]),
    (38, [54, 57, 61, 64]),
    (35, [54, 57, 62, 66]),
    (31, [50, 54, 57, 62]),
    (33, [52, 55, 59, 62]),
    (40, [55, 59, 62, 66]),
    (33, [52, 55, 59, 62]),
    (38, [54, 57, 61, 64]),
]
if feature:
    changes = changes[:2] + changes[4:6] + changes[7:]
for i, (root, chord) in enumerate(changes):
    s = 2 * i
    quiet = i in ([2, 3, 6] if feature else [3, 4, 5, 11])
    for dt, len_, amp in [(0, 1.248, 0.067), (0.87, 0.36, 0.043), (1.49, 0.415, 0.048)]:
        if (quiet or i == len(changes) - 1) and dt:
            continue
        for j, note in enumerate(chord):
            strike(
                s + dt + j * 0.011,
                note,
                (1.816 if i == len(changes) - 1 else len_),
                amp * R.uniform(0.71, 1.12) * (0.51 if quiet else 1),
                -0.34 + j * 0.21,
            )
    if quiet or i == len(changes) - 1:
        strike(s, root, 1.78, 0.127 if i < len(changes) - 1 else 0.195, 0, "bass")
        if i == len(changes) - 1:
            kick(s, 0.24)
        continue
    for delay, m, dt, g in [
        (0, root, 0.428, 0.231),
        (0.611, root + 12, 0.255, 0.084),
        (0.76, root, 0.423, 0.169),
        (1.238, root + 7, 0.434, 0.143),
        (1.758, root + 12, 0.166, 0.104),
    ]:
        strike(s + delay, m, dt, g, 0, "bass")
    for d in [0, 0.745, 1.252]:
        if (s + d < 12.38 or s + d > 14) if feature else (s + d < 21.48 or s + d > 23):
            kick(s + d, 0.283 if d == 0 else 0.206)
    stick(s + 0.517, 0.139)
    stick(s + 1.519, 0.137)
    for j in range(8):
        brush(
            s + j * 0.25 + (j % 2) * 0.017, 0.022 if j % 2 == 0 else 0.046, j % 4 == 3
        )
for t in (
    [3.5, 8, 12.38, 14.05, 18.89, 19.5]
    if feature
    else [3.5, 6.5, 12.5, 15, 19.01, 21.55, 23.042, 24.666, 25.5]
):
    kick(t, 0.19)
melody = [
    (0.728, 69),
    (0.994, 73),
    (1.258, 74),
    (1.807, 71),
    (2.503, 69),
    (3.03, 66),
    (3.49, 62),
    (4.77, 66),
    (5.243, 69),
    (5.747, 71),
    (6.197, 73),
    (12.519, 74),
    (12.752, 73),
    (13.125, 69),
    (13.515, 66),
    (14.261, 69),
    (14.77, 71),
    (15.016, 74),
    (15.755, 78),
    (16.502, 76),
    (16.745, 73),
    (17.522, 69),
    (17.76, 71),
    (18.247, 74),
    (18.736, 71),
    (19.257, 69),
    (20.33, 66),
    (20.742, 69),
    (21.117, 62),
    (22.99, 69),
    (23.524, 71),
    (23.753, 73),
    (24.126, 74),
    (24.683, 78),
    (24.886, 81),
    (25.483, 76),
    (25.752, 74),
    (26.52, 73),
    (26.752, 69),
    (27.494, 64),
    (28.026, 62),
]
if feature:
    melody = (
        [(t, m) for t, m in melody if t <= 3.49]
        + [(t - 7, m) for t, m in melody if 15 <= t <= 19.3]
        + [
            (14.062, 66),
            (14.53, 69),
            (15.032, 71),
            (15.28, 74),
            (16.012, 69),
            (16.39, 66),
            (16.792, 69),
            (17.52, 71),
            (18.024, 74),
            (18.342, 78),
            (18.898, 81),
        ]
        + [(t - 6, m) for t, m in melody if t >= 25.48]
    )
for j, (t, note) in enumerate(melody):
    strike(t, note, 0.914, 0.129 if j % 3 == 1 else 0.103, (-1) ** j * 0.22, "wood")
    strike(t + 0.408, note, 0.749, 0.027, 0.37, "keys")
for ts, notes in (
    [
        (8, [62, 69]),
        (12.39, [55, 62]),
        (18.89, [74, 78, 81]),
        (19.50, [69, 73, 76]),
        (22, [62, 66, 69]),
    ]
    if feature
    else [
        (15, [62, 69]),
        (21.55, [55, 62]),
        (24.664, [74, 78, 81]),
        (25.5, [69, 73, 76]),
        (28, [62, 66, 69]),
    ]
):
    for j, note in enumerate(notes):
        strike(ts + 0.083 * j, note, 1.35, 0.112, 0, "glass")
for k in (0, 1):
    t = seconds(0.689)
    ir = R.standard_normal(len(t)) * np.exp(-8.5 * t)
    ir[:649] = 0
    ir /= np.sqrt(np.sum(ir**2))
    music[:, k] += (
        signal.fftconvolve(music[:, 1 - k] + rhythm[:, 1 - k] * 0.28, ir)[:n] * 0.129
    )
out = 0.90 * music + 0.81 * rhythm + 0.917 * bed
for k in (0, 1):
    out[:, k] = signal.sosfilt(
        signal.butter(2, 41, btype="highpass", fs=rate, output="sos"), out[:, k]
    )
out *= fade(a, 0.018, 1.16)[:, None]
out = 0.874 * np.tanh(out * 2.17)
print("Peak", round(np.max(np.abs(out)), 3), "RMS", round(np.sqrt(np.mean(out**2)), 3))
Path("temp").mkdir(exist_ok=True)
with wave.open("temp/feature.wav" if feature else "temp/score.wav", "wb") as f:
    f.setnchannels(2)
    f.setsampwidth(2)
    f.setframerate(rate)
    f.writeframes((out * 32767).astype("<i2").tobytes())
