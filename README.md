# PX4 flight log regression check

[![CI](https://github.com/alisimsek55/px4-log-regression/actions/workflows/ci.yml/badge.svg)](https://github.com/alisimsek55/px4-log-regression/actions/workflows/ci.yml) · [Türkçe](README.tr.md)

A C++ tool that reads a flight log and returns an error when a fixed-wing aircraft is not steered toward its Offboard setpoint, so a CI job can fail on it.

![Left: in v1.18.0 the commanded course misses the setpoint by a growing angle; with the fix it points at it. Right: course error grows from 15 to 58 degrees in v1.18.0 and stays below 0.3 degrees with the fix.](docs/course_error.png)

It is built around a real bug. In PX4 v1.18.0, a fixed-wing aircraft switched from Mission to Offboard followed a line drawn from latitude 0, longitude 0 instead of flying to its setpoint. I found it while testing our UAV in simulation and reported the cause with three flight logs in [PX4 #30130](https://github.com/PX4/PX4-Autopilot/issues/30130). PX4 merged a fix by another contributor in [#30271](https://github.com/PX4/PX4-Autopilot/pull/30271). This repo turns those logs into a test.

## Result

The tool compares the commanded course with the bearing from the aircraft to the setpoint, and reports the largest difference.

| Simulated flight | Course error | Cross-track error | Verdict |
| --- | --- | --- | --- |
| v1.18.0 ([log](https://logs.px4.io/plot_app?log=ed2e10ac-69ea-48bf-ac20-48fe6bd7779e)) | 15.4° to 58.5° | up to 336 m | FAIL |
| v1.18.0 with my two-line fix ([log](https://logs.px4.io/plot_app?log=9319a6f2-421f-48d7-9b45-73aa52ddc0b6)) | at most 0.23° | under 0.01 mm | PASS |
| Earlier build without the bug, cf50ecf41b ([log](https://logs.px4.io/plot_app?log=fba3f30e-36b9-4dcd-972f-ce5fb0754ef7)) | at most 0.26° | under 0.01 mm | PASS |

PX4 SITL with Gazebo, seconds 1 to 20 after the switch to Offboard, 190 samples per flight. The two-line fix is the one proposed in the issue. The merged change also resets the same flags when Offboard starts; these logs do not cover it.

**Why not check the cross-track error?** It separates these three logs, but it cannot confirm a good flight. When the aircraft flies to a point instead of along a line there is no line to deviate from, so it stays near zero.

**Why 5 degrees?** The worst error in the healthy flights is 0.26°, and the smallest in the buggy one is 15.4°. A limit of 5° leaves a wide margin on both sides. With only three flights this is a reasoned choice, not a statistical one, and an error below 5° would pass.

## Run it

Linux, CMake 3.20+ and a C++17 compiler:

```bash
cmake -B build && cmake --build build
ctest --test-dir build --output-on-failure
./build/course_check data/v1.18.0_unpatched.csv 5
```

The exit code is 0 for a pass, 1 for a course error above the limit and 2 for a usage or input error.

## How the check itself is tested

- **It has to catch the bug.** CI expects exit code 1 and a printed `FAIL` on the v1.18.0 log. An unreadable file or a crash does not count as a catch.
- **Bad data must not pass.** The extraction stops if the aircraft leaves Offboard, setpoints go stale, or the position is missing, invalid or reset. The C++ side rejects logs that cover less than 18 seconds, time gaps, NaN values and malformed rows. Each case has a test.
- **The logs are pinned.** A shortened CSV, or one with a different course error, fails the unit tests.
- **A second implementation:** [`tools/cross_check.py`](tools/cross_check.py) repeats the calculation in NumPy with a different formula, and CI compares the two.
- CI also runs the C++ tests with address and undefined behaviour sanitizers.

## Check your own log

```bash
pip install pyulog numpy
python tools/extract.py flight.ulg flight.csv
./build/course_check flight.csv 5
```

The log needs at least 20 seconds of Offboard flight with position setpoints, starting while the setpoint is still far away.

## Limitations

- The data comes from simulation, not a real flight.
- CI tests this checker on three stored logs. It does not build or fly PX4, so it would not notice a new PX4 regression by itself.
- It covers one failure mode in one scenario. It does not measure how well the aircraft follows the commanded course.
- Close to the setpoint a fixed-wing aircraft has to turn or loiter, so its course stops pointing at the setpoint. In these logs the setpoint stays about 350 m ahead.

Built with AI-assisted development (Claude Code). [MIT](LICENSE)
