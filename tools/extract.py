"""Extract the first seconds of Offboard flight from a PX4 ULog into a small CSV.

Usage: python tools/extract.py flight.ulg data/flight.csv [seconds]
"""
import sys

import numpy as np
from pyulog import ULog

OFFBOARD = 14  # vehicle_status.nav_state
TOPICS = ["vehicle_status", "vehicle_local_position", "trajectory_setpoint",
          "fixed_wing_lateral_guidance_status"]


def main(src, dst, seconds=20.0):
    logs = {d.name: d.data for d in ULog(src, TOPICS).data_list if d.multi_id == 0}
    status = logs["vehicle_status"]
    start = int(status["timestamp"][np.flatnonzero(status["nav_state"] == OFFBOARD)[0]])

    def since_start(name):
        return (logs[name]["timestamp"].astype(np.int64) - start) / 1e6

    guidance, pos, sp = (logs[n] for n in
                         ("fixed_wing_lateral_guidance_status", "vehicle_local_position", "trajectory_setpoint"))
    t, t_pos, t_sp = map(since_start, ("fixed_wing_lateral_guidance_status", "vehicle_local_position",
                                      "trajectory_setpoint"))
    # The first second is the mode transition; skip it.
    keep = (t >= 1.0) & (t < seconds)
    last_sp = np.searchsorted(t_sp, t[keep], side="right") - 1
    if (last_sp < 0).any():
        raise SystemExit("no Offboard setpoint before the first sample")
    rows = np.column_stack([
        t[keep],
        np.interp(t[keep], t_pos, pos["x"]), np.interp(t[keep], t_pos, pos["y"]),
        sp["position[0]"][last_sp], sp["position[1]"][last_sp],
        guidance["course_setpoint"][keep], guidance["signed_track_error"][keep]])
    np.savetxt(dst, rows, delimiter=",", fmt="%.4f", comments="",
               header="t_s,x_m,y_m,sp_x_m,sp_y_m,course_sp_rad,signed_track_error_m")
    print(f"{dst}: {len(rows)} rows")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], *(float(a) for a in sys.argv[3:4]))
