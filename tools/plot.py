"""Draw docs/course_error.png from the CSV logs. Needs numpy and matplotlib."""
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

from cross_check import course_error_deg

BUG, FIXED = "#f47230", "#257de0"
INK, MUTED, GRID = "#191919", "#666666", "#e6e6e6"
LIMIT = 5

plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10, "text.color": INK, "axes.edgecolor": GRID,
                     "axes.labelcolor": MUTED, "xtick.color": MUTED, "ytick.color": MUTED})


def load(name):
    path = f"data/{name}.csv"
    return np.genfromtxt(path, delimiter=",", names=True), course_error_deg(path)


bug, bug_error = load("v1.18.0_unpatched")
fixed, fixed_error = load("v1.18.0_patched")

fig, grid = plt.subplot_mosaic([["bug", "error"], ["fixed", "error"]], figsize=(11, 6), layout="constrained")
axes = [grid["bug"], grid["fixed"], grid["error"]]
for ax, d, color, title in ((axes[0], bug, BUG, "v1.18.0"), (axes[1], fixed, FIXED, "v1.18.0 with the fix")):
    ax.plot(d["sp_y_m"], d["sp_x_m"], color=MUTED, lw=1.5, ls=(0, (1, 2)))
    ax.plot(d["y_m"], d["x_m"], color=color, lw=2)
    for second in (1.1, 7, 13, 19.9):
        i = np.abs(d["t_s"] - second).argmin()
        north, east, course = d["x_m"][i], d["y_m"][i], d["course_sp_rad"][i]
        ax.plot([east, d["sp_y_m"][i]], [north, d["sp_x_m"][i]], color=MUTED, lw=0.8, alpha=0.6)
        ax.plot(d["sp_y_m"][i], d["sp_x_m"][i], "o", mfc="white", mec=MUTED, ms=7)
        ax.annotate("", (east + 150 * np.sin(course), north + 150 * np.cos(course)), (east, north),
                    arrowprops={"arrowstyle": "-|>", "color": color, "lw": 2, "shrinkA": 0, "shrinkB": 0})
        ax.plot(east, north, "o", color=color, mec="white", mew=1.5, ms=8)
    ax.set(xlim=(310, 1090), ylim=(-130, 330), ylabel="north (m)", title=title, aspect="equal")
axes[1].set_xlabel("east (m)")
axes[0].annotate("setpoint", (bug["sp_y_m"][-1], bug["sp_x_m"][-1]), (0, 10), textcoords="offset points",
                 ha="center", color=MUTED)
axes[0].annotate("commanded course", (835, -98), va="center", color=INK)

ax = axes[2]
ax.plot(bug["t_s"], bug_error, color=BUG, lw=2)
ax.plot(fixed["t_s"], fixed_error, color=FIXED, lw=2)
ax.axhline(LIMIT, color=INK, lw=1, ls=(0, (4, 3)))
ax.annotate("v1.18.0", (bug["t_s"][-1], bug_error[-1]), (-14, -2), textcoords="offset points", ha="right")
ax.annotate("with the fix", (fixed["t_s"][-1], 0), (0, 5), textcoords="offset points", ha="right")
ax.annotate(f"limit {LIMIT}°", (1.0, LIMIT), (6, 4), textcoords="offset points")
ax.set(xlim=(1, 20), ylim=(0, 62), xticks=(1, 5, 10, 15, 20), xlabel="seconds after switching to Offboard", title="Course error (degrees)")
ax.grid(axis="y", color=GRID, lw=0.8)

for ax in axes:
    ax.spines[["top", "right"]].set_visible(False)
    ax.title.set(fontsize=11, fontweight="bold", color=INK)
    ax.tick_params(length=0)
fig.savefig("docs/course_error.png", dpi=160, facecolor="white")
