"""Seamless pigment pools, bristles, and granulation. Generated once for all scenes."""

from pathlib import Path

import numpy as np
from scipy.ndimage import map_coordinates


def make():
    rng = np.random.default_rng(1680)
    y, x = (np.indices((1024, 1024), dtype="f") + 0.5) / 1024

    def marks(w, h):
        a = rng.standard_normal((h, w), dtype="f")
        return map_coordinates(a, [y * h, x * w], order=3, mode="grid-wrap")

    def warp(a, dx, dy):
        return map_coordinates(a, [(y + dy) * 1024, (x + dx) * 1024], order=1, mode="grid-wrap")

    ripple = marks(8, 8) + 0.26 * marks(36, 44)
    warp_x = marks(11, 7) + 0.25 * marks(27, 28)
    bloom = warp(marks(6, 7), warp_x * 0.035, ripple * 0.04)
    cloud = warp(marks(21, 22), ripple * 0.022, warp_x * 0.024)
    body = (
        0.51 * bloom
        + 0.32 * cloud
        + 0.16 * marks(53, 62)
        + 0.086 * marks(116, 130)
        + 0.047 * marks(295, 241)
    )
    line = warp(
        marks(4, 86) + 0.58 * marks(7, 270) + 0.34 * marks(31, 460), 0, 0.012 * warp_x + 0.001 * ripple
    )
    grain = marks(271, 256) + 0.55 * rng.standard_normal(x.shape, dtype="f")
    raw = np.stack((body * 0.35, line * 0.19, cloud * 0.23, grain * 0.18), -1)
    return np.rint(255 * np.clip(raw + 0.5, 0, 1)).astype("u1")


if __name__ == "__main__":
    make().tofile(Path(__file__).with_name("pigment.rgba"))
