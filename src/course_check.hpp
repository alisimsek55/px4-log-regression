#pragma once
#include <vector>

#include "csv_log.hpp"

// Wrap an angle in radians to [-pi, pi].
double wrap_pi(double angle_rad);

// Bearing from the aircraft to the setpoint, in the local NED frame (x north, y east).
double bearing_to_setpoint(const Sample& s);

// Largest |course_sp - bearing_to_setpoint| over the log, in degrees.
// Throws std::invalid_argument for an empty log or non-finite values.
double max_course_error_deg(const std::vector<Sample>& log);
