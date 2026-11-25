"""
Cross-Layer Simulation of ARQ over a Reservation-Based MAC -- COE 4DK4 Lab 5

Draws the plots for the adapted experiments from the CSV files that
arq_mac_sim writes to the results directory, and writes one summary CSV
per experiment. Each marker is the mean over the random seeds and the
error bar is the 95% confidence interval of that mean (Student t, one
value per seed). Only markers are drawn for simulation results (no
interpolation). Dashed lines are analytical results.

Usage: python3 plot_results.py
"""

import csv
import math
import statistics
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

RESULTS = "results/"

# Must match simparameters.h (ms).
D = 1.0
ROUND_TRIP = 10.0
TIMEOUT = 15.0
LINKS = 2

# Two-sided 95% Student t quantiles by number of seeds (n - 1 degrees
# of freedom).
T95 = {2: 12.706, 3: 4.303, 4: 3.182, 5: 2.776, 6: 2.571, 7: 2.447,
       8: 2.365, 9: 2.306, 10: 2.262}

MACS = ["Sched M=10", "Sched M=2", "ALOHA M=2"]
PROTOCOLS = ["GBN", "SR"]
COLOR = {"Sched M=10": "tab:blue", "Sched M=2": "tab:green",
         "ALOHA M=2": "tab:red"}
MARKER = {"GBN": "s", "SR": "o"}
LINK_MARKER = {0: "^", 1: "v"}
MAC_LABEL = {"Sched M=10": "Sched M=10 (odd/even, 10 minislots/frame)",
             "Sched M=2": "Sched M=2 (odd/even, 2 minislots/frame)",
             "ALOHA M=2": "ALOHA M=2 (contention, 2 minislots/frame)"}

# Minimum MAC access delay A from the moment a frame becomes eligible to
# the start of its data slot when the data channel is free: wait for the
# next owned minislot and use it (scheduled), or use the next minislot
# (contention without a collision).
ACCESS_MIN = {"Sched M=10": 2 * D / 10, "Sched M=2": 2 * D / 2,
              "ALOHA M=2": D / 2}

EFFICIENCY = ("efficiency", "Shared-channel efficiency")
ATTEMPTS = ("attempts_per_frame",
            "Mean transmission attempts per delivered frame")
ACCESS = ("access_delay", "Mean MAC access delay per reservation (ms)")
COMPLETION = ("completion_time_mean",
              "Mean link transfer completion time (ms, log scale)")

METRICS = ["throughput_link0", "throughput_link1", "efficiency",
           "attempts_per_frame", "access_delay",
           "collisions_per_reservation", "unused_reservations",
           "completion_time_link0", "completion_time_link1",
           "completion_time_mean", "end_time"]


def load(name):
    """Return the rows of one results file."""
    with open(RESULTS + name) as f:
        return list(csv.DictReader(f))


def mean_ci(values):
    """Mean and 95% confidence half-width over the seeds."""
    m = statistics.mean(values)
    if len(values) < 2:
        return m, 0.0
    return m, T95[len(values)] * statistics.stdev(values) / math.sqrt(len(values))


def curves(rows, x, y):
    """Group rows into {(curve, mac): (xs, means, cis)} over the seeds."""
    groups = defaultdict(lambda: defaultdict(list))
    for row in rows:
        groups[(row["curve"], row["mac"])][float(row[x])].append(float(row[y]))
    out = {}
    for key, points in groups.items():
        xs = sorted(points)
        stats = [mean_ci(points[v]) for v in xs]
        out[key] = (xs, [s[0] for s in stats], [s[1] for s in stats])
    return out


def write_summary(name, x, output):
    """One line per curve, MAC case and data point: mean and 95% CI."""
    rows = load(name)
    groups = defaultdict(list)
    for row in rows:
        groups[(row["curve"], row["mac"], float(row[x]))].append(row)
    with open(RESULTS + output, "w", newline="") as f:
        writer = csv.writer(f)
        header = ["curve", "mac", x, "seeds"]
        for metric in METRICS:
            header += [metric, metric + "_ci95"]
        writer.writerow(header)
        for (curve, mac, xv) in sorted(groups, key=lambda k: (
                PROTOCOLS.index(k[0]), MACS.index(k[1]), k[2])):
            group = groups[(curve, mac, xv)]
            line = [curve, mac, "%g" % xv, len(group)]
            for metric in METRICS:
                m, ci = mean_ci([float(r[metric]) for r in group])
                line += ["%.6g" % m, "%.3g" % ci]
            writer.writerow(line)
    print("Wrote", RESULTS + output)


def finish(fig, ax, xlabel, ylabel, title, output, logx=False, logy=False):
    if logx:
        ax.set_xscale("log")
    if logy:
        ax.set_yscale("log")
    ax.set_xlabel(xlabel)
    ax.set_ylabel(ylabel)
    ax.set_title(title, fontsize=10)
    ax.grid(True, which="both", alpha=0.3)
    ax.legend(fontsize=8, loc="upper left", bbox_to_anchor=(1.01, 1.0))
    fig.tight_layout()
    fig.savefig(RESULTS + output, dpi=150)
    plt.close(fig)
    print("Wrote", RESULTS + output)


def plot(name, x, xlabel, y, title, output, analysis=None, logx=False,
         logy=False):
    """One figure, one marker series per protocol and MAC case."""
    data = curves(load(name), x, y[0])
    fig, ax = plt.subplots(figsize=(10, 5.5))
    for mac in MACS:
        for protocol in PROTOCOLS:
            if (protocol, mac) not in data:
                continue
            xs, means, cis = data[(protocol, mac)]
            ax.errorbar(xs, means, yerr=cis, linestyle="none", markersize=6,
                        markerfacecolor="none", capsize=2,
                        marker=MARKER[protocol], color=COLOR[mac],
                        label="%s, %s" % (protocol, MAC_LABEL[mac]))
    if analysis:
        analysis(ax)
    finish(fig, ax, xlabel, y[1], title, output, logx, logy)


def plot_links(name, x, xlabel, title, output, analysis=None, logx=False):
    """Normalized throughput of each link, one panel per protocol."""
    rows = load(name)
    data = [curves(rows, x, "throughput_link%d" % i) for i in range(LINKS)]
    fig, axes = plt.subplots(1, 2, figsize=(13, 5.5), sharey=True)
    for ax, protocol in zip(axes, PROTOCOLS):
        for mac in MACS:
            for i in range(LINKS):
                if (protocol, mac) not in data[i]:
                    continue
                xs, means, cis = data[i][(protocol, mac)]
                ax.errorbar(xs, means, yerr=cis, linestyle="none",
                            markersize=6, markerfacecolor="none", capsize=2,
                            marker=LINK_MARKER[i], color=COLOR[mac],
                            label="Link %d, %s" % (i, mac))
        if analysis:
            analysis(ax)
        if logx:
            ax.set_xscale("log")
        ax.set_xlabel(xlabel)
        ax.set_title("%s: %s" % (protocol, title), fontsize=9)
        ax.grid(True, which="both", alpha=0.3)
    axes[0].set_ylabel("Normalized link throughput (frames x D / T)")
    axes[1].legend(fontsize=8, loc="upper left", bbox_to_anchor=(1.01, 1.0))
    fig.tight_layout()
    fig.savefig(RESULTS + output, dpi=150)
    plt.close(fig)
    print("Wrote", RESULTS + output)


def part2_efficiency_analysis(ax):
    ws = [w / 10 for w in range(10, 201)]
    for mac in MACS:
        a = ACCESS_MIN[mac]
        ax.plot(ws, [min(1.0, LINKS * w * D / (D + ROUND_TRIP + a))
                     for w in ws], "--", color=COLOR[mac], linewidth=1,
                label="Analysis, %s: min(1, 2 Ws D / (D + 2 Tprop + %.1f ms))"
                % (mac, a))


def part2_link_analysis(ax):
    ws = [w / 10 for w in range(10, 201)]
    for mac in MACS:
        a = ACCESS_MIN[mac]
        ax.plot(ws, [min(1.0 / LINKS, w * D / (D + ROUND_TRIP + a))
                     for w in ws], "--", color=COLOR[mac], linewidth=1,
                label="Analysis, %s: min(1/2, Ws D / (D + 2 Tprop + %.1f ms))"
                % (mac, a))


def round_trip_marker(ax):
    ax.axvline(ROUND_TRIP, color="gray", linestyle=":", linewidth=1,
               label="Round-trip propagation 2 Tprop = 10 ms")


COMMON = "D = 1 ms, Tprop = 5 ms, 2 links"

# Part 2: backlogged links, no errors, efficiency versus Ws.
P2 = "Part 2: backlogged, pd = pa = 0, Tout = 15 ms, " + COMMON
plot("part2.csv", "ws", "Send window size Ws per link (frames)", EFFICIENCY,
     P2, "part2_efficiency.png", analysis=part2_efficiency_analysis)
plot_links("part2.csv", "ws", "Send window size Ws per link (frames)",
           "pd = pa = 0, Tout = 15 ms", "part2_link_throughput.png",
           analysis=part2_link_analysis)
plot("part2.csv", "ws", "Send window size Ws per link (frames)", ACCESS,
     P2, "part2_access_delay.png")
write_summary("part2.csv", "ws", "part2_summary.csv")

# Part 5: backlogged links with errors, timeout sweep. The fixed values
# are read from the results file.
R5 = load("part5.csv")[0]
F5 = "Ws = %s, pd = %s, pa = %s" % (R5["ws"], R5["pd"], R5["pa"])
P5 = "Part 5: backlogged, %s, %s" % (F5, COMMON)
X5 = "Retransmission timeout Tout (ms, log scale)"
for y, tag in ((EFFICIENCY, "efficiency"), (ATTEMPTS, "attempts"),
               (ACCESS, "access_delay")):
    plot("part5.csv", "timeout", X5, y, P5, "part5_%s.png" % tag,
         analysis=round_trip_marker, logx=True)
plot_links("part5.csv", "timeout", X5, F5,
           "part5_link_throughput.png", analysis=round_trip_marker, logx=True)
write_summary("part5.csv", "timeout", "part5_summary.csv")

# Part 6: finite transfer of N = 100 frames on each link.
FINITE = [
    ("part6_case1", "pd = pa = 0"),
    ("part6_case2", "pd = 0.05, pa = 0"),
    ("part6_case3", "pd = pa = 0.05"),
]
for name, errors in FINITE:
    P6 = ("Part 6: finite transfer, N = 100 frames per link, %s, Tout = 15 ms, "
          % errors) + COMMON
    plot(name + ".csv", "ws", "Send window size Ws per link (frames)",
         COMPLETION, P6, name + "_completion.png", logy=True)
    plot(name + ".csv", "ws", "Send window size Ws per link (frames)",
         ("efficiency", "Shared-channel efficiency (2 N D / T)"), P6,
         name + "_efficiency.png")
    write_summary(name + ".csv", "ws", name + "_summary.csv")
