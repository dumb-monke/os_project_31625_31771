#!/usr/bin/env python3
"""Task 4.1: observed vs expected CPU share, and error vs run length.

Reads data/ratio.csv (ticks,trial,pid,tickets,rticks,nsched) and writes
plots/ratio.png plus a summary table to stdout.

Observed share = rticks / sum of rticks of the three processes in that trial.
Expected share = tickets / sum of tickets.
Error of a trial = mean over the three processes of |observed - expected|.

Usage: python3 plot_ratio.py [data/ratio.csv] [plots/ratio.png]
"""
import csv
import os
import sys
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

src = sys.argv[1] if len(sys.argv) > 1 else "data/ratio.csv"
out = sys.argv[2] if len(sys.argv) > 2 else "plots/ratio.png"

# Group rows by (ticks, trial).
trials = defaultdict(list)
with open(src) as f:
    for r in csv.DictReader(f):
        trials[(int(r["ticks"]), int(r["trial"]))].append(
            (int(r["tickets"]), int(r["rticks"])))

points = []                      # (ticks, tickets, expected, observed)
err_by_T = defaultdict(list)     # ticks -> [trial error]
for (T, trial), procs in sorted(trials.items()):
    tsum = sum(t for t, _ in procs)
    rsum = sum(r for _, r in procs)
    errs = []
    for t, r in procs:
        exp, obs = t / tsum, r / rsum
        points.append((T, t, exp, obs))
        errs.append(abs(obs - exp))
    err_by_T[T].append(sum(errs) / len(errs))

# ---- summary table ----
print(f"{'T':>5} {'tickets':>7} {'expected':>9} {'observed (3 trials)':>28}")
for T in sorted(err_by_T):
    for t in sorted({p[1] for p in points if p[0] == T}):
        obs = [p[3] for p in points if p[0] == T and p[1] == t]
        exp = [p[2] for p in points if p[0] == T and p[1] == t][0]
        print(f"{T:>5} {t:>7} {exp*100:>8.1f}% " +
              " ".join(f"{o*100:>7.1f}%" for o in obs))
print()
print(f"{'T':>5}  mean |error| per trial (percentage points)   mean")
for T in sorted(err_by_T):
    e = err_by_T[T]
    print(f"{T:>5}  " + " ".join(f"{x*100:6.2f}" for x in e) +
          f"   {sum(e)/len(e)*100:6.2f}")

# ---- plot ----
INK, MUTED, GRID = "#1f2328", "#6e7781", "#e6e8eb"
COLORS = {50: "#d1495b", 200: "#edae49", 1000: "#00798c"}

fig, (a1, a2) = plt.subplots(1, 2, figsize=(11, 4.6))
fig.suptitle("Lottery scheduler, CPUS=1: tickets 10 / 40 / 30 (K = 71)",
             color=INK, fontsize=12, x=0.02, ha="left")

# Left: observed vs expected share.
lim = (0, 0.75)
a1.plot(lim, lim, color=MUTED, lw=1, ls="--", zorder=1)
a1.text(0.62, 0.66, "observed = expected", color=MUTED, fontsize=8,
        rotation=38, ha="center")
for T in sorted(COLORS):
    xs = [p[2] for p in points if p[0] == T]
    ys = [p[3] for p in points if p[0] == T]
    a1.scatter(xs, ys, s=38, color=COLORS[T], alpha=0.85,
               edgecolor="white", lw=0.6, label=f"{T} ticks", zorder=2)
a1.set_xlim(lim); a1.set_ylim(lim)
a1.set_xticks([0.125, 0.375, 0.5])
a1.set_xticklabels(["12.5%\n(10)", "37.5%\n(30)", "50%\n(40)"])
a1.yaxis.set_major_formatter(matplotlib.ticker.PercentFormatter(1.0, decimals=0))
a1.set_xlabel("expected share (tickets)", color=INK)
a1.set_ylabel("observed share of CPU ticks", color=INK)
a1.set_title("Observed vs expected share (3 trials each)", color=INK,
             fontsize=10, loc="left")
a1.legend(frameon=False, fontsize=8, loc="upper left")

# Right: error vs run length.
Ts = sorted(err_by_T)
for T in Ts:
    a2.scatter([T] * len(err_by_T[T]), [e * 100 for e in err_by_T[T]],
               s=34, color=COLORS[T], alpha=0.85, edgecolor="white",
               lw=0.6, zorder=3)
means = [sum(err_by_T[T]) / len(err_by_T[T]) * 100 for T in Ts]
a2.plot(Ts, means, color=INK, lw=1.6, marker="o", ms=4, zorder=2,
        label="mean of trials")
for T, m in zip(Ts, means):
    a2.annotate(f"{m:.1f}", (T, m), textcoords="offset points",
                xytext=(7, 4), fontsize=8, color=INK)
a2.set_xscale("log")
a2.set_xticks(Ts); a2.set_xticklabels([str(T) for T in Ts])
a2.minorticks_off()
a2.set_ylim(bottom=0)
a2.set_xlabel("run length (ticks, log scale)", color=INK)
a2.set_ylabel("mean |observed − expected| (pct. points)", color=INK)
a2.set_title("Error shrinks as the run gets longer", color=INK,
             fontsize=10, loc="left")
a2.legend(frameon=False, fontsize=8)

for ax in (a1, a2):
    ax.grid(color=GRID, lw=0.8)
    ax.set_axisbelow(True)
    for s in ("top", "right"):
        ax.spines[s].set_visible(False)
    for s in ("left", "bottom"):
        ax.spines[s].set_color(MUTED)
    ax.tick_params(colors=MUTED, labelsize=8)

fig.tight_layout(rect=(0, 0, 1, 0.94))
os.makedirs(os.path.dirname(out) or ".", exist_ok=True)
fig.savefig(out, dpi=160)
print(f"\nwrote {out}")
