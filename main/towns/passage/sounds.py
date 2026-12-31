"""Two short procedural stereo cues. Tones, wood, surf and wind are synthesized locally."""

from pathlib import Path

import numpy as np
from scipy.signal import butter, sosfilt

R = 48000
N = 72000


def make(sea):
    rng = np.random.default_rng(1704 + sea)
    t = np.arange(N) / R
    out = np.zeros((N, 2))

    def add(sound, pan=0.5):
        out[:] += sound[:, None] * np.column_stack((np.sqrt(1 - pan), np.sqrt(pan)))

    def air(lo, hi):
        y = sosfilt(butter(2, (lo, hi), btype="bandpass", fs=R, output="sos"), rng.normal(size=N))
        return y / y.std()

    def pulse(center, width):
        return np.exp(-(((t - center) / width) ** 2))

    # Wind crosses the panorama, then the destination comes into focus.
    pan = 0.5 + (0.31 if sea else -0.31) * np.tanh(6 * (t - 0.42))
    add(0.011 * air(130, 540) * pulse(0.39, 0.173), pan)
    add(0.004 * air(620, 2720) * pulse(0.428, 0.154), pan)
    if sea:
        for side in (0.19, 0.78):
            bed = air(108, 625) * 0.007 + air(910, 4600) * 0.004
            add(bed * (pulse(0.59 + side * 0.15, 0.305) + 0.56 * pulse(0.98, 0.25)), side)
        for at in (0.51, 0.648):
            x = t - at
            add(0.017 * np.sin(2 * np.pi * (578 * x + 14 * np.sin(x * 10))) * pulse(at + 0.065, 0.07), 0.74)
    for at, hz, pan in (
        [(0.29, 286, 0.68), (0.355, 351, 0.36)]
        if sea
        else [(0.34, 145, 0.39), (0.57, 180, 0.53), (0.88, 159, 0.67)]
    ):
        x = t - at
        e = (1 - np.exp(-1000 * np.maximum(0, x))) * np.exp(-np.maximum(0, x) * 32)
        add(
            (
                0.038 * np.sin(6.283 * hz * x)
                + 0.017 * np.sin(6.283 * hz * 1.82 * x)
                + 0.009 * air(260, 1480)
            )
            * e,
            pan,
        )
    if not sea:
        for multiple in (1.0, 1.498, 2.024, 2.66):
            x = np.maximum(0, t - 0.39)
            add(
                0.012 * np.sin(6.283 * 523.25 * multiple * x) * np.exp(-3.3 * x * multiple) / multiple, 0.35
            )
    out *= np.minimum(1, np.minimum(t * 12, (1.5 - t) * 5))[:, None]
    return (out * 32767).round().astype("<i2")


if __name__ == "__main__":
    np.vstack((make(1), make(0))).tofile(Path(__file__).with_name("sounds.pcm"))
