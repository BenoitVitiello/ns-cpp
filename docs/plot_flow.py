"""Generate the README figure from the solver's exported CSV, without a display."""

import argparse
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)
    parser.add_argument("--out", type=Path, default=Path(__file__).with_name("flow.png"))
    args = parser.parse_args()
    field = np.genfromtxt(args.csv, delimiter=",", names=True)
    x, y = np.unique(field["x"]), np.unique(field["y"])
    field = field.reshape(len(y), len(x))
    if not (np.all(field["x"] == x) and np.all(field["y"] == y[:, None])):
        raise ValueError("Expected a complete row-major field")
    mask = field["solid"].astype(bool)
    u, v = (np.ma.array(field[name], mask=mask) for name in ("u", "v"))
    omega = np.ma.array(field["vorticity"], mask=mask)
    speed = np.hypot(u, v)
    fig, axes = plt.subplots(1, 2, figsize=(12, 4.65))
    fig.subplots_adjust(left=0.025, right=0.975, top=0.80, bottom=0.195, wspace=0.06)
    fg = "#162c39"
    fig.text(0.025, 0.905, "Flow around a cylinder", color=fg, fontsize=18, weight="bold")
    fig.text(0.975, 0.91, "160 × 80 cells   /   300 steps   /   t = 1", ha="right", color=fg, fontsize=10)
    for ax, values, cmap, bounds, label, ticks in [
        (axes[0], speed, "viridis", (0, 0.65), "Speed", [0, 0.2, 0.4, 0.6]),
        (axes[1], omega, "RdBu_r", (-20, 20), "Vorticity", [-20, -10, 0, 10, 20]),
    ]:
        colors = plt.get_cmap(cmap).copy()
        colors.set_bad("#15252c")
        im = ax.imshow(values, origin="lower", extent=[0, 2, 0, 1], interpolation="nearest",
                       cmap=colors, vmin=bounds[0], vmax=bounds[1])
        ax.set_title(label, fontsize=11, loc="left", color=fg, pad=6)
        ax.axis("off")
        cb = fig.colorbar(im, cax=ax.inset_axes([0, -0.12, 1, 0.036]), orientation="horizontal", ticks=ticks)
        cb.outline.set_visible(False)
        cb.ax.tick_params(labelsize=9, length=0, pad=5, colors=fg)
    axes[0].streamplot(x, y, u, v, density=0.76, linewidth=0.6, arrowsize=0.68, color="#ffffffb0")
    fig.savefig(args.out, dpi=150, facecolor="white")
    plt.close(fig)


if __name__ == "__main__":
    main()
