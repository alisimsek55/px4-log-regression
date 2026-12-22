#include <cmath>
#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>

#include "course_check.hpp"

namespace {
int failures = 0;

void report(bool ok, const std::string& name, const std::string& detail = "") {
    std::cout << (ok ? "ok   " : "FAIL ") << name << detail << "\n";
    failures += !ok;
}

void near(const std::string& name, double got, double want, double tol = 1e-9) {
    report(std::fabs(got - want) <= tol, name,
           ": got " + std::to_string(got) + ", want " + std::to_string(want));
}

template <typename F>
void throws(const std::string& name, F f) {
    try {
        f();
    } catch (const std::exception&) {
        return report(true, name);
    }
    report(false, name, ": no exception");
}

const double kPi = std::acos(-1.0);
const char* const kHeader = "t_s,x_m,y_m,sp_x_m,sp_y_m,course_sp_rad,signed_track_error_m\n";

double rad(double deg) { return deg * kPi / 180.0; }

// Aircraft at the origin, setpoint at (north, east), commanded course in degrees.
Sample sample(double north, double east, double course_deg) {
    return {0.0, 0.0, 0.0, north, east, rad(course_deg), 0.0};
}

std::vector<Sample> read_text(const std::string& text) {
    const std::string path = "unit_test_log.csv";
    std::ofstream(path, std::ios::binary) << text;
    try {
        const std::vector<Sample> log = read_log(path);
        std::remove(path.c_str());
        return log;
    } catch (...) {
        std::remove(path.c_str());
        throw;
    }
}
}  // namespace

int main() {
    near("wrap keeps a small angle", wrap_pi(rad(30)), rad(30));
    near("wrap 270 deg to -90 deg", wrap_pi(rad(270)), rad(-90));
    near("wrap several turns", wrap_pi(rad(725)), rad(5));

    near("bearing north", bearing_to_setpoint(sample(100, 0, 0)), 0.0);
    near("bearing east", bearing_to_setpoint(sample(0, 100, 0)), rad(90));
    near("bearing south-west", bearing_to_setpoint(sample(-100, -100, 0)), rad(-135));
    near("bearing uses the aircraft position", bearing_to_setpoint({0, 50, 50, 50, 150, 0, 0}), rad(90));

    near("course at the setpoint", max_course_error_deg({sample(0, 100, 90)}), 0.0);
    near("course left and right of the setpoint count the same",
         max_course_error_deg({sample(0, 100, 80)}), max_course_error_deg({sample(0, 100, 100)}));
    // Setpoint at 179 deg, course at -179 deg: 2 deg apart, not 358.
    near("error across the +-180 deg seam",
         max_course_error_deg({sample(100 * std::cos(rad(179)), 100 * std::sin(rad(179)), -179)}), 2.0);
    near("flying away from the setpoint", max_course_error_deg({sample(100, 0, 180)}), 180.0);
    near("worst sample wins, wherever it is",
         max_course_error_deg({sample(100, 0, 3), sample(100, 0, -40), sample(100, 0, 1)}), 40.0);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    throws("empty log is rejected", [] { max_course_error_deg({}); });
    throws("NaN is rejected, not skipped",
           [nan] { max_course_error_deg({sample(100, 0, 0), sample(100, 0, nan)}); });

    report(read_text(std::string(kHeader) + "1,2,3,4,5,6,7\r\n").size() == 1, "CSV row with CRLF is read");
    near("CSV columns keep their order", read_text(std::string(kHeader) + "1,2,3,4,5,6,7\n")[0].course_sp_rad, 6.0);
    throws("CSV with the wrong header is rejected", [] { read_text("t,x,y\n1,2,3,4,5,6,7\n"); });
    throws("CSV without samples is rejected", [] { read_text(kHeader); });
    throws("CSV with a missing column is rejected", [] { read_text(std::string(kHeader) + "1,2,3,4,5,6\n"); });
    throws("CSV with an extra column is rejected", [] { read_text(std::string(kHeader) + "1,2,3,4,5,6,7,8\n"); });
    throws("CSV with text is rejected", [] { read_text(std::string(kHeader) + "1,2,3,4,5,x,7\n"); });
    throws("missing file is rejected", [] { read_log("does_not_exist.csv"); });

    std::cout << (failures ? "FAILED" : "all passed") << "\n";
    return failures ? 1 : 0;
}
