#include "course_check.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace {
const double kPi = std::acos(-1.0);
constexpr double kMaxGapS = 0.5 + 1e-6;  // allows for rounding in the CSV
constexpr double kMinDistanceM = 1.0;

void require(bool condition, const std::string& problem, const Sample& s) {
    if (!condition) throw std::invalid_argument(problem + " at t = " + std::to_string(s.t_s) + " s");
}
}  // namespace

double wrap_pi(double angle_rad) { return std::remainder(angle_rad, 2.0 * kPi); }

double bearing_to_setpoint(const Sample& s) {
    // NED: x is north and y is east, so atan2(east, north) gives 0 for north and +90 deg for east.
    return std::atan2(s.sp_y_m - s.y_m, s.sp_x_m - s.x_m);
}

void require_duration(const std::vector<Sample>& log, double min_s) {
    const double covered = log.empty() ? 0.0 : log.back().t_s - log.front().t_s;
    if (!(covered >= min_s))
        throw std::invalid_argument("log covers " + std::to_string(covered) + " s, need at least " +
                                    std::to_string(min_s) + " s");
}

double max_course_error_deg(const std::vector<Sample>& log) {
    if (log.empty()) throw std::invalid_argument("no samples to check");
    double worst = 0.0;
    for (std::size_t i = 0; i < log.size(); ++i) {
        const Sample& s = log[i];
        // Every condition is written so that a NaN fails it. std::max would silently drop one.
        if (i > 0) {
            const double gap = s.t_s - log[i - 1].t_s;
            require(gap > 0.0 && gap <= kMaxGapS, "time goes backwards or has a gap", s);
        }
        require(std::fabs(s.course_sp_rad) <= kPi + 1e-6, "course is not within +-pi rad", s);
        const double distance = std::hypot(s.sp_x_m - s.x_m, s.sp_y_m - s.y_m);
        require(distance >= kMinDistanceM && std::isfinite(distance), "no usable bearing to the setpoint", s);
        worst = std::max(worst, std::fabs(wrap_pi(s.course_sp_rad - bearing_to_setpoint(s))));
    }
    return worst * 180.0 / kPi;
}
