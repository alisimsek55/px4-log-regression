"""Synthetic logs for tools/extract.py: one good flight, then one defect at a time."""
import sys
from pathlib import Path

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).parent.parent / "tools"))
from extract import OFFBOARD, UnusableLog, build_rows  # noqa: E402

MISSION = 3
START = 90_000_000  # us


def stamps(period_s, begin=-5.0, end=25.0):
    return START + np.round(np.arange(begin, end, period_s) * 1e6).astype(np.uint64)


def seconds(data):
    return (data["timestamp"].astype(np.int64) - START) / 1e6


@pytest.fixture
def logs():
    """Aircraft flies east at 20 m/s; the setpoint stays 300 m ahead."""
    status, pos, sp, guidance = ({"timestamp": stamps(p)} for p in (0.5, 0.03, 0.2, 0.1))
    status["nav_state"] = np.where(seconds(status) >= 0, OFFBOARD, MISSION)
    pos.update(x=np.zeros(len(pos["timestamp"])), y=20 * seconds(pos),
               xy_valid=np.ones(len(pos["timestamp"]), int), xy_reset_counter=np.zeros(len(pos["timestamp"]), int))
    sp.update({"position[0]": np.zeros(len(sp["timestamp"])), "position[1]": 300 + 20 * seconds(sp)})
    guidance.update(course_setpoint=np.full(len(guidance["timestamp"]), np.pi / 2),
                    signed_track_error=np.zeros(len(guidance["timestamp"])))
    return {"vehicle_status": status, "vehicle_local_position": pos, "trajectory_setpoint": sp,
            "fixed_wing_lateral_guidance_status": guidance}


def drop(data, mask):
    for field in data:
        data[field] = data[field][~mask]


def test_good_log(logs):
    rows = build_rows(logs)
    t, y, sp_y = rows[:, 0], rows[:, 2], rows[:, 4]
    assert t[0] == 1.0 and t[-1] == pytest.approx(19.9) and len(rows) == 190  # 20.0 is excluded
    np.testing.assert_allclose(y, 20 * t, atol=1e-6)  # interpolated between 0.03 s position samples
    np.testing.assert_allclose(sp_y, 300 + 20 * np.floor(t / 0.2 + 1e-6) * 0.2, atol=1e-6)  # last one, not the next


def test_setpoint_at_the_same_time_is_used(logs):
    row = build_rows(logs)[10]
    assert row[0] == pytest.approx(2.0) and row[4] == pytest.approx(340.0)


def test_data_outside_the_window_does_not_matter(logs):
    pos = logs["vehicle_local_position"]
    pos["xy_valid"] = np.where((seconds(pos) < 0.9) | (seconds(pos) > 20.1), 0, 1)
    assert len(build_rows(logs)) == 190


def test_gap_exactly_at_the_limit_is_accepted(logs):
    guidance = logs["fixed_wing_lateral_guidance_status"]
    drop(guidance, (seconds(guidance) > 1.75) & (seconds(guidance) < 2.15))
    assert len(build_rows(logs)) == 186


def leaves_offboard(logs):
    status = logs["vehicle_status"]
    status["nav_state"] = np.where(seconds(status) >= 3, MISSION, status["nav_state"])


def never_offboard(logs):
    logs["vehicle_status"]["nav_state"][:] = MISSION


def flight_mode_unknown(logs):
    drop(logs["vehicle_status"], seconds(logs["vehicle_status"]) > 3)


def flight_mode_unknown_until_after_the_window(logs):
    status = logs["vehicle_status"]
    drop(status, (seconds(status) > 3) & (seconds(status) < 21))


def log_ends_early(logs):
    guidance = logs["fixed_wing_lateral_guidance_status"]
    drop(guidance, seconds(guidance) > 10)


def setpoint_only_before_offboard(logs):
    drop(logs["trajectory_setpoint"], seconds(logs["trajectory_setpoint"]) >= 0)


def setpoints_stop(logs):
    drop(logs["trajectory_setpoint"], seconds(logs["trajectory_setpoint"]) > 5)


def velocity_setpoints(logs):
    logs["trajectory_setpoint"]["position[0]"][:] = np.nan


def position_stops(logs):
    drop(logs["vehicle_local_position"], seconds(logs["vehicle_local_position"]) > 5)


def position_invalid(logs):
    pos = logs["vehicle_local_position"]
    pos["xy_valid"] = np.where(seconds(pos) > 5, 0, 1)


def position_reset(logs):
    pos = logs["vehicle_local_position"]
    pos["xy_reset_counter"] = np.where(seconds(pos) > 5, 1, 0)


def topic_missing(logs):
    del logs["trajectory_setpoint"]


@pytest.mark.parametrize("break_log", [
    leaves_offboard, never_offboard, flight_mode_unknown,
    flight_mode_unknown_until_after_the_window, log_ends_early, setpoint_only_before_offboard, setpoints_stop,
    velocity_setpoints, position_stops, position_invalid, position_reset, topic_missing])
def test_unusable_log_is_rejected(logs, break_log):
    break_log(logs)
    with pytest.raises(UnusableLog):
        build_rows(logs)
