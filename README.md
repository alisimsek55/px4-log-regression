# PX4 flight log regression check

[![CI](https://github.com/alisimsek55/px4-log-regression/actions/workflows/ci.yml/badge.svg)](https://github.com/alisimsek55/px4-log-regression/actions/workflows/ci.yml) · [Türkçe](README.tr.md)

A C++ tool that reads a flight log and fails the build when a fixed-wing aircraft is steered away from its Offboard setpoint.

![Left: in v1.18.0 the commanded course points away from the setpoint; with the fix it points at it. Right: course error grows from 15 to 58 degrees in v1.18.0 and stays below 0.3 degrees with the fix.](docs/course_error.png)

It is built around a real bug. In PX4 v1.18.0, a fixed-wing aircraft switched from Mission to Offboard followed a line drawn from latitude 0, longitude 0 instead of flying to its setpoint. I found it while testing our UAV in simulation and reported the cause with three flight logs in [PX4 #30130](https://github.com/PX4/PX4-Autopilot/issues/30130). The PX4 team merged the fix in [#30271](https://github.com/PX4/PX4-Autopilot/pull/30271). This repo turns those logs into a test.

## Result

The tool compares the commanded course with the bearing from the aircraft to the setpoint, and reports the largest difference.

| Simulated flight | Course error | Cross-track error | Verdict |
| --- | --- | --- | --- |
| v1.18.0 ([log](https://logs.px4.io/plot_app?log=ed2e10ac-69ea-48bf-ac20-48fe6bd7779e)) | 15.4° to 58.5° | up to 336 m | FAIL |
| v1.18.0 with the fix ([log](https://logs.px4.io/plot_app?log=9319a6f2-421f-48d7-9b45-73aa52ddc0b6)) | at most 0.23° | 0 m | PASS |
| Earlier build without the bug, cf50ecf41b ([log](https://logs.px4.io/plot_app?log=fba3f30e-36b9-4dcd-972f-ce5fb0754ef7)) | at most 0.26° | 0 m | PASS |

PX4 SITL with Gazebo, seconds 1 to 20 after the switch to Offboard, 190 samples per flight.

**Why not check the cross-track error?** It separates these three logs, but it cannot confirm a good flight. PX4 reports it as zero whenever the aircraft flies to a point instead of along a line, even if the course is wrong.

**Why 5 degrees?** The worst error in the healthy flights is 0.26°, and the smallest in the buggy one is 15.4°. A limit of 5° is about 19 times above the first and 3 times below the second, so neither small control noise nor a weaker version of the bug should cross it. With only three flights this is a reasoned choice, not a statistical one.

## Run it

Linux, CMake 3.16+ and a C++17 compiler:

```bash
cmake -B build && cmake --build build
ctest --test-dir build --output-on-failure
./build/course_check data/v1.18.0_unpatched.csv 5
```

The exit code is 0 for a pass, 1 for a course error above the limit and 2 for a usage or input error.

## How the check itself is tested

- **It has to catch the bug.** CI expects exit code 1 on the v1.18.0 log. An unreadable file gives 2, so it cannot pass as a catch.
- **Edge cases:** the ±180° seam, empty logs, NaN values and malformed CSV rows. A NaN is rejected, because `std::max` would silently skip it.
- **A second implementation:** [`tools/cross_check.py`](tools/cross_check.py) repeats the calculation in NumPy with a different formula, and CI compares the two.
- CI also runs every test with address and undefined behaviour sanitizers.

## Check your own log

```bash
pip install pyulog numpy
python tools/extract.py flight.ulg flight.csv
./build/course_check flight.csv 5
```

The log needs an Offboard section with position setpoints, starting while the setpoint is still far away.

## Limitations

- The data comes from simulation, not a real flight.
- It covers one failure mode in one scenario. It does not measure how well the aircraft follows the commanded course.
- Close to the setpoint a fixed-wing aircraft has to turn or loiter, so its course stops pointing at the setpoint. In these logs the setpoint stays about 350 m ahead.

Built with AI-assisted development (Claude Code). [MIT](LICENSE)
