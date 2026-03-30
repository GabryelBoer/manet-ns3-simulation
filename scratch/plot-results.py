#!/usr/bin/env python3
"""
Generate comparative charts from MANET video streaming simulation results.
Reads manet-video-streaming-summary.csv and produces bar charts for each metric.

Usage:
    python3 scratch/plot-results.py [summary_csv_path]
"""

import csv
import sys
import os

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    import numpy as np
except ImportError:
    print("matplotlib and numpy are required. Install with:")
    print("  pip install matplotlib numpy")
    sys.exit(1)

DEFAULT_CSV = "manet-video-streaming-summary.csv"
OUTPUT_DIR = "simulation-plots"


def read_summary(csv_path):
    rows = []
    with open(csv_path, "r") as f:
        reader = csv.DictReader(f)
        for row in reader:
            rows.append(row)
    return rows


def plot_grouped_bars(data, metric_key, ylabel, title, filename, invert=False):
    protocols = sorted(set(r["protocol"] for r in data))
    mobilities = sorted(set(r["mobility"] for r in data))

    x = np.arange(len(protocols))
    width = 0.3
    offsets = np.linspace(-width * (len(mobilities) - 1) / 2,
                          width * (len(mobilities) - 1) / 2,
                          len(mobilities))

    fig, ax = plt.subplots(figsize=(8, 5))

    colors = ["#2196F3", "#FF9800", "#4CAF50", "#E91E63"]

    for i, mob in enumerate(mobilities):
        values = []
        for proto in protocols:
            for r in data:
                if r["protocol"] == proto and r["mobility"] == mob:
                    values.append(float(r[metric_key]))
                    break

        bars = ax.bar(x + offsets[i], values, width, label=mob, color=colors[i % len(colors)])

        for bar, val in zip(bars, values):
            ax.annotate(f"{val:.1f}",
                        xy=(bar.get_x() + bar.get_width() / 2, bar.get_height()),
                        xytext=(0, 4),
                        textcoords="offset points",
                        ha="center", va="bottom", fontsize=9, fontweight="bold")

    ax.set_xlabel("Protocolo de Roteamento", fontsize=12)
    ax.set_ylabel(ylabel, fontsize=12)
    ax.set_title(title, fontsize=14, fontweight="bold")
    ax.set_xticks(x)
    ax.set_xticklabels(protocols, fontsize=11)
    ax.legend(title="Modelo de Mobilidade", fontsize=10)
    ax.grid(axis="y", alpha=0.3)

    if not invert:
        ax.set_ylim(bottom=0)

    plt.tight_layout()
    plt.savefig(os.path.join(OUTPUT_DIR, filename), dpi=150, bbox_inches="tight")
    plt.close()
    print(f"  Saved: {os.path.join(OUTPUT_DIR, filename)}")


def plot_combined_summary(data, filename="combined-summary.png"):
    protocols = sorted(set(r["protocol"] for r in data))
    mobilities = sorted(set(r["mobility"] for r in data))

    metrics = [
        ("pdr_percent", "PDR (%)"),
        ("packet_loss_percent", "Perda de Pacotes (%)"),
        ("avg_delay_ms", "Delay Medio (ms)"),
        ("avg_jitter_ms", "Jitter Medio (ms)"),
    ]

    fig, axes = plt.subplots(2, 2, figsize=(14, 10))
    axes = axes.flatten()

    colors = ["#2196F3", "#FF9800"]
    x = np.arange(len(protocols))
    width = 0.3

    for idx, (metric_key, ylabel) in enumerate(metrics):
        ax = axes[idx]
        offsets = np.linspace(-width / 2, width / 2, len(mobilities))

        for i, mob in enumerate(mobilities):
            values = []
            for proto in protocols:
                for r in data:
                    if r["protocol"] == proto and r["mobility"] == mob:
                        values.append(float(r[metric_key]))
                        break

            bars = ax.bar(x + offsets[i], values, width, label=mob, color=colors[i % len(colors)])
            for bar, val in zip(bars, values):
                ax.annotate(f"{val:.1f}",
                            xy=(bar.get_x() + bar.get_width() / 2, bar.get_height()),
                            xytext=(0, 3),
                            textcoords="offset points",
                            ha="center", va="bottom", fontsize=9, fontweight="bold")

        ax.set_xlabel("Protocolo")
        ax.set_ylabel(ylabel)
        ax.set_title(ylabel, fontweight="bold")
        ax.set_xticks(x)
        ax.set_xticklabels(protocols)
        ax.legend(title="Mobilidade", fontsize=8)
        ax.grid(axis="y", alpha=0.3)
        ax.set_ylim(bottom=0)

    fig.suptitle("Comparacao AODV vs OLSR - MANET Video Streaming", fontsize=16, fontweight="bold")
    plt.tight_layout()
    plt.savefig(os.path.join(OUTPUT_DIR, filename), dpi=150, bbox_inches="tight")
    plt.close()
    print(f"  Saved: {os.path.join(OUTPUT_DIR, filename)}")


def main():
    csv_path = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_CSV

    if not os.path.exists(csv_path):
        print(f"File not found: {csv_path}")
        sys.exit(1)

    os.makedirs(OUTPUT_DIR, exist_ok=True)
    data = read_summary(csv_path)

    print(f"Read {len(data)} results from {csv_path}")
    print("Generating charts...")

    plot_grouped_bars(data, "pdr_percent",
                      "PDR (%)", "Packet Delivery Ratio (PDR)", "pdr.png")

    plot_grouped_bars(data, "packet_loss_percent",
                      "Perda de Pacotes (%)", "Taxa de Perda de Pacotes", "packet-loss.png")

    plot_grouped_bars(data, "avg_delay_ms",
                      "Delay Medio (ms)", "Atraso Medio Fim-a-Fim", "delay.png")

    plot_grouped_bars(data, "avg_jitter_ms",
                      "Jitter Medio (ms)", "Variacao do Atraso (Jitter)", "jitter.png")

    plot_grouped_bars(data, "total_throughput_kbps",
                      "Throughput Total (kbps)", "Throughput Total da Rede", "throughput.png")

    plot_combined_summary(data)

    print("\nAll charts saved to:", OUTPUT_DIR)


if __name__ == "__main__":
    main()
