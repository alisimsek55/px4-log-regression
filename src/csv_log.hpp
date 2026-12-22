#pragma once
#include <string>
#include <vector>

struct Sample {
    double t_s, x_m, y_m, sp_x_m, sp_y_m, course_sp_rad, signed_track_error_m;
};

// Throws std::runtime_error if the file is missing, empty or malformed.
std::vector<Sample> read_log(const std::string& path);
