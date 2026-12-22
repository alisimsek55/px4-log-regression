"""Repeat the C++ calculation in NumPy and fail if the two disagree.

Usage: python tools/cross_check.py build/course_check data/*.csv
"""
import re
import subprocess
import sys

import numpy as np


def course_error_deg(path):
    d = np.genfromtxt(path, delimiter=",", names=True)
    # Angle between two unit vectors: no wrapping, so it shares no logic with the C++ version.
    to_sp = np.column_stack([d["sp_x_m"] - d["x_m"], d["sp_y_m"] - d["y_m"]])
    to_sp /= np.linalg.norm(to_sp, axis=1, keepdims=True)
    course = np.column_stack([np.cos(d["course_sp_rad"]), np.sin(d["course_sp_rad"])])
    cross = course[:, 0] * to_sp[:, 1] - course[:, 1] * to_sp[:, 0]
    return np.degrees(np.arctan2(np.abs(cross), (course * to_sp).sum(axis=1)))


def main(tool, paths):
    if not paths:
        raise SystemExit("no logs given")
    ok = True
    for path in paths:
        # A limit of 180 deg always passes, so the exit code says nothing about the bug here.
        out = subprocess.run([tool, path, "180"], capture_output=True, text=True, check=True).stdout
        cpp = float(re.search(r"largest course error (\S+) deg", out)[1])
        numpy = course_error_deg(path).max()
        same = abs(cpp - numpy) < 1e-3
        ok &= same
        print(f"{'ok  ' if same else 'DIFF'} {path}: C++ {cpp:.4f} deg, NumPy {numpy:.4f} deg")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], sys.argv[2:]))
