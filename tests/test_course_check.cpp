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
const double kNaN = std::numeric_limits<double>::quiet_NaN();
const std::string kHeader = "t_s,x_m,y_m,sp_x_m,sp_y_m,course_sp_rad,signed_track_error_m\n";

double rad(double deg) { return deg * kPi / 180.0; }

// Aircraft at the origin, setpoint at (north, east), commanded course in degrees.
Sample sample(double north, double east, double course_deg, double t_s = 0.0) {
    return {t_s, 0.0, 0.0, north, east, rad(course_deg), 0.0};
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

void angles() {
    near("wrap keeps a small angle", wrap_pi(rad(30)), rad(30));
    near("wrap 270 deg to -90 deg", wrap_pi(rad(270)), rad(-90));
    near("wrap several turns", wrap_pi(rad(725)), rad(5));
    near("bearing north", bearing_to_setpoint(sample(100, 0, 0)), 0.0);
    near("bearing east", bearing_to_setpoint(sample(0, 100, 0)), rad(90));
    near("bearing south-west", bearing_to_setpoint(sample(-100, -100, 0)), rad(-135));
    near("bearing uses the aircraft position", bearing_to_setpoint({0, 50, 50, 50, 150, 0, 0}), rad(90));
}

void course_error() {
    near("course at the setpoint", max_course_error_deg({sample(0, 100, 90)}), 0.0);
    near("course left of the setpoint", max_course_error_deg({sample(0, 100, 80)}), 10.0);
    near("course right of the setpoint", max_course_error_deg({sample(0, 100, 100)}), 10.0);
    // Setpoint at 179 deg, course at -179 deg: 2 deg apart, not 358.
    near("error across the +-180 deg seam",
         max_course_error_deg({sample(100 * std::cos(rad(179)), 100 * std::sin(rad(179)), -179)}), 2.0);
    near("flying away from the setpoint", max_course_error_deg({sample(100, 0, 180)}), 180.0);
    near("gap exactly at the limit is accepted",
         max_course_error_deg({sample(100, 0, 0, 1.7), sample(100, 0, 0, 2.2)}), 0.0);
    near("worst sample wins, wherever it is",
         max_course_error_deg({sample(100, 0, 3, 0.0), sample(100, 0, -40, 0.1), sample(100, 0, 1, 0.2)}), 40.0);
}

void unusable_logs() {
    throws("empty log", [] { max_course_error_deg({}); });
    throws("NaN course", [] { max_course_error_deg({sample(100, 0, 0, 0.0), sample(100, 0, kNaN, 0.1)}); });
    throws("NaN position", [] { max_course_error_deg({sample(kNaN, 0, 0)}); });
    throws("NaN time", [] { max_course_error_deg({sample(100, 0, 0, 0.0), sample(100, 0, 0, kNaN)}); });
    throws("time going backwards", [] { max_course_error_deg({sample(100, 0, 0, 1.0), sample(100, 0, 0, 0.9)}); });
    throws("gap in the log", [] { max_course_error_deg({sample(100, 0, 0, 1.0), sample(100, 0, 0, 1.6)}); });
    throws("course in degrees by mistake", [] { max_course_error_deg({{0, 0, 0, 0, 100, 90, 0}}); });
    throws("log too short", [] { require_duration({sample(100, 0, 0, 1.0), sample(100, 0, 0, 18.9)}, 18.0); });
    throws("no log to measure", [] { require_duration({}, 18.0); });
    require_duration({sample(100, 0, 0, 1.0), sample(100, 0, 0, 19.0)}, 18.0);  // exactly long enough
    throws("aircraft on top of the setpoint", [] { max_course_error_deg({sample(0, 0, 0)}); });
}

void csv() {
    near("columns keep their order", read_text(kHeader + "1,2,3,4,5,6,7\r\n").at(0).course_sp_rad, 6.0);
    throws("wrong header", [] { read_text("t,x,y\n1,2,3,4,5,6,7\n"); });
    throws("no samples", [] { read_text(kHeader); });
    throws("missing column", [] { read_text(kHeader + "1,2,3,4,5,6\n"); });
    throws("extra column", [] { read_text(kHeader + "1,2,3,4,5,6,7,8\n"); });
    throws("text in a number column", [] { read_text(kHeader + "1,2,3,4,5,x,7\n"); });
    throws("missing file", [] { read_log("does_not_exist.csv"); });
}

// Pins the committed logs, so a truncated or replaced file cannot pass unnoticed.
void fixture(const std::string& path, double want_deg) {
    const std::vector<Sample> log = read_log(path);
    report(log.size() == 190 && log.front().t_s < 1.1 && log.back().t_s > 19.9, path + " covers 1 to 20 s");
    near(path + " error", max_course_error_deg(log), want_deg, 0.001);
}
}  // namespace

int main(int argc, char** argv) try {
    if (argc != 2) throw std::invalid_argument("usage: unit_tests <data directory>");
    const std::string data = argv[1];
    angles();
    course_error();
    unusable_logs();
    csv();
    fixture(data + "/v1.18.0_unpatched.csv", 58.4662);
    fixture(data + "/v1.18.0_patched.csv", 0.2340);
    fixture(data + "/reference_cf50ecf41b.csv", 0.2620);
    std::cout << (failures ? "FAILED" : "all passed") << "\n";
    return failures ? 1 : 0;
} catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 1;
}
