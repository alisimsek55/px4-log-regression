#pragma once
#include <vector>

#include "csv_log.hpp"

// Wrap an angle in radians to [-pi, pi].
double wrap_pi(double angle_rad);

// Bearing from the aircraft to the setpoint, in the local NED frame (x north, y east).
double bearing_to_setpoint(const Sample& s);

// Largest |course_sp - bearing_to_setpoint| over the log, in degrees.
// Throws std::invalid_argument if the log is empty, has a time gap over 0.5 s, holds a
// non-finite value or a course outside +-pi, or puts the aircraft within 1 m of the setpoint.
double max_course_error_deg(const std::vector<Sample>& log);
