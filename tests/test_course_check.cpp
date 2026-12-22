#include <cmath>
#include <exception>
#include <iostream>

#include "course_check.hpp"

static int failures = 0;

static void near(const char* name, double got, double want, double tol = 1e-9) {
    const bool ok = std::fabs(got - want) <= tol;
    std::cout << (ok ? "ok   " : "FAIL ") << name << ": got " << got << ", want " << want << "\n";
    failures += !ok;
}

int main() try {
    const double pi = std::acos(-1.0);
    near("wrap leaves small angles alone", wrap_pi(0.5), 0.5);
    near("wrap across +pi", wrap_pi(1.5 * pi), -0.5 * pi);

    near("setpoint due north", bearing_to_setpoint({0, 0, 0, 100, 0, 0, 0}), 0.0);
    near("setpoint due east", bearing_to_setpoint({0, 0, 0, 0, 100, 0, 0}), pi / 2);

    near("flying at the setpoint", max_course_error_deg({{0, 0, 0, 100, 0, 0, 0}}), 0.0);
    // TODO(Ali): add the edge cases from CALISMA.md, step 3.
    return failures ? 1 : 0;
} catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << "\n";
    return 1;
}
