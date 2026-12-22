#include "course_check.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
const double kPi = std::acos(-1.0);
}

double wrap_pi(double angle_rad) { return std::remainder(angle_rad, 2.0 * kPi); }

double bearing_to_setpoint(const Sample& s) {
    // NED: x is north and y is east, so atan2(east, north) gives 0 for north and +90 deg for east.
    return std::atan2(s.sp_y_m - s.y_m, s.sp_x_m - s.x_m);
}

double max_course_error_deg(const std::vector<Sample>& log) {
    if (log.empty()) throw std::invalid_argument("no samples to check");
    double worst = 0.0;
    for (const Sample& s : log) {
        const double error = std::fabs(wrap_pi(s.course_sp_rad - bearing_to_setpoint(s)));
        // std::max would silently drop a NaN and let a broken log pass.
        if (!std::isfinite(error)) throw std::invalid_argument("non-finite value in the log");
        worst = std::max(worst, error);
    }
    return worst * 180.0 / kPi;
}
