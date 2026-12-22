"""Independent NumPy calculation, used to cross-check the C++ tool."""
import sys

import numpy as np

for path in sys.argv[1:]:
    d = np.genfromtxt(path, delimiter=",", names=True)
    bearing = np.arctan2(d["sp_y_m"] - d["y_m"], d["sp_x_m"] - d["x_m"])
    error = np.degrees(np.abs((d["course_sp_rad"] - bearing + np.pi) % (2 * np.pi) - np.pi))
    print(f"{path} samples={len(d)} max_course_error_deg={error.max():.2f} "
          f"max_track_error_m={np.abs(d['signed_track_error_m']).max():.1f}")
