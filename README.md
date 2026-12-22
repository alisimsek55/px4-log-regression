# PX4 flight log regression check

A small C++ tool that reads a flight log and fails the build if a fixed-wing aircraft steers away from its Offboard setpoint.

It is built around a real bug. In PX4 v1.18.0, a fixed-wing aircraft switched from Mission to Offboard followed a line from latitude 0, longitude 0 instead of flying to the setpoint. I reported it in [PX4 #30130](https://github.com/PX4/PX4-Autopilot/issues/30130), and the fix was merged in [#30271](https://github.com/PX4/PX4-Autopilot/pull/30271).

## What it measures

For each sample, the tool compares the commanded course with the bearing from the aircraft to the setpoint, and reports the largest difference.

| Simulated flight | Largest course error | Largest track error |
| --- | --- | --- |
| v1.18.0 | 58.46° | 336.4 m |
| v1.18.0 with the fix | 0.23° | 0.0 m |
| Earlier build without the bug (cf50ecf41b) | 0.26° | 0.0 m |

Seconds 1 to 20 after the switch to Offboard, 190 samples per flight, PX4 SITL with Gazebo.

The track error alone is not a good test: it is zero whenever PX4 flies to a point rather than along a line, wherever the aircraft is heading. The course error does not have that blind spot.

## Limit

<!-- TODO(Ali): why this limit? See CALISMA.md, step 4. -->

## Run it

```bash
cmake -B build && cmake --build build
ctest --test-dir build --output-on-failure
```

CI also checks that the buggy v1.18.0 log is caught. An input error does not count as a catch.

To extract your own log: `pip install pyulog numpy`, then `python tools/extract.py flight.ulg data/flight.csv`. `tools/reference.py` repeats the calculation in NumPy as a cross-check.

## Limits of this check

- The data comes from simulation, not a real flight.
- It covers one failure mode on three flights.
