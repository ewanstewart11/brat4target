#!/usr/bin/env python3
"""Plot recorded LiDAR bearing and range against elapsed run time."""

import argparse

import matplotlib.pyplot as plt
import numpy as np


def main():
    parser = argparse.ArgumentParser(
        description="Plot LiDAR bearing and range from a reactive run log."
    )
    parser.add_argument("logfile", help="Path to a *.lidar.tsv run log")
    parser.add_argument(
        "--output",
        help="Save the plot to this file instead of opening an interactive window",
    )
    args = parser.parse_args()

    data = np.loadtxt(args.logfile, delimiter="\t", skiprows=1, ndmin=2)
    if data.size == 0:
        parser.error("the LiDAR log contains no scan points")
    if data.shape[1] != 5:
        parser.error("expected columns: scan, time_s, x, y, signal_strength")

    time_s, x, y = data[:, 1], data[:, 2], data[:, 3]
    bearing_deg = np.degrees(np.arctan2(y, x))
    range_units = np.hypot(x, y)

    figure, axis = plt.subplots(figsize=(12, 6))
    points = axis.scatter(
        bearing_deg,
        time_s,
        c=range_units,
        s=4,
        cmap="viridis",
        rasterized=True,
    )
    axis.set(
        title="LiDAR bearing and range over robot run",
        xlabel="Bearing (degrees)",
        ylabel="Elapsed time (seconds)",
        xlim=(-180, 180),
    )
    axis.grid(True, linestyle="--", alpha=0.35)
    figure.colorbar(points, ax=axis, label="Range (LiDAR coordinate units)")
    figure.tight_layout()

    if args.output:
        figure.savefig(args.output, dpi=150)
        print(f"Saved plot to {args.output}")
    else:
        plt.show()


if __name__ == "__main__":
    main()
