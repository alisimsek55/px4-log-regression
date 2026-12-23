"""Extract seconds 1 to 20 of Offboard flight from a PX4 ULog into a small CSV.

Usage: python tools/extract.py flight.ulg flight.csv

Stops with an error instead of writing a CSV when the log cannot support the check.
"""
import sys

import numpy as np

OFFBOARD = 14  # vehicle_status.nav_state
WINDOW_S = (1.0, 20.0)  # the first second is the mode transition
MAX_SETPOINT_AGE_S = 0.5  # this topic is logged about every 0.2 s
MAX_GAP_S = 0.5
MAX_STATUS_GAP_S = 1.5  # vehicle_status is logged about every 0.5 s
ROUNDING_S = 1e-6
HEADER = "t_s,x_m,y_m,sp_x_m,sp_y_m,course_sp_rad,signed_track_error_m"
TOPICS = ["vehicle_status", "vehicle_local_position", "trajectory_setpoint", "fixed_wing_lateral_guidance_status"]


class UnusableLog(Exception):
    pass


def require(condition, message):
    if not condition:
        raise UnusableLog(message)


def no_gaps(times, limit):
    return bool((np.diff(times) <= limit + ROUNDING_S).all())


def build_rows(logs):
    """Turn {topic: {field: array}} into CSV rows, one per guidance sample."""
    for topic in TOPICS:
        require(topic in logs and len(logs[topic]["timestamp"]), f"no {topic} in the log")
    status, pos, sp, guidance = (logs[topic] for topic in TOPICS)

    offboard = status["nav_state"] == OFFBOARD
    require(offboard.any(), "the log never enters Offboard")
    first = int(np.argmax(offboard))
    start = int(status["timestamp"][first])

    def since_start(data):
        t = (data["timestamp"].astype(np.int64) - start) / 1e6
        require((np.diff(t) > 0).all(), "timestamps do not increase")
        return t

    t_status, t_pos, t_sp, t_all = map(since_start, (status, pos, sp, guidance))
    begin, end = WINDOW_S
    left = t_status[first:][~offboard[first:]]
    # Up to and including the first sample after the window: a gap may span its end.
    until = int(np.searchsorted(t_status, end)) + 1
    require(t_status[-1] >= end and no_gaps(t_status[first:until], MAX_STATUS_GAP_S), "gap in the flight mode data")
    require(not len(left) or left[0] >= end, f"Offboard lasts less than {end:g} s")

    keep = (t_all >= begin) & (t_all < end)
    t = t_all[keep]
    require(len(t) and no_gaps(np.concatenate([[begin], t, [end]]), MAX_GAP_S),
            "gap in the guidance data")

    # Only the samples that the interpolation uses.
    near = slice(max(int(np.searchsorted(t_pos, t[0], side="right")) - 1, 0), int(np.searchsorted(t_pos, t[-1])) + 1)
    t_near = t_pos[near]
    require(len(t_near) and t_near[0] <= t[0] and t_near[-1] >= t[-1] and no_gaps(t_near, MAX_GAP_S),
            "gap in the position data")
    require(pos["xy_valid"][near].all(), "the position estimate is not valid")
    require(len(np.unique(pos["xy_reset_counter"][near])) == 1, "the position estimate was reset")

    last_sp = np.searchsorted(t_sp, t, side="right") - 1
    require((last_sp >= 0).all() and (t_sp[last_sp] >= 0).all() and (t - t_sp[last_sp] <= MAX_SETPOINT_AGE_S + ROUNDING_S).all(),
            "Offboard setpoints are missing or too old")

    rows = np.column_stack([
        t, np.interp(t, t_near, pos["x"][near]), np.interp(t, t_near, pos["y"][near]),
        sp["position[0]"][last_sp], sp["position[1]"][last_sp],
        guidance["course_setpoint"][keep], guidance["signed_track_error"][keep]])
    require(np.isfinite(rows).all(), "non-finite value; are these position setpoints?")
    return rows


def main(src, dst):
    from pyulog import ULog

    logs = {d.name: d.data for d in ULog(src, TOPICS).data_list if d.multi_id == 0}
    try:
        rows = build_rows(logs)
    except UnusableLog as problem:
        raise SystemExit(f"{src}: {problem}")
    np.savetxt(dst, rows, delimiter=",", fmt="%.9g", comments="", header=HEADER, newline="\n")
    print(f"{dst}: {len(rows)} rows")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    main(sys.argv[1], sys.argv[2])
