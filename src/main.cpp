#include <cmath>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "course_check.hpp"

namespace {
// tools/extract.py writes seconds 1 to 20 and allows a 0.5 s gap at each end.
constexpr double kMinDurationS = 18.0;

double parse_limit(const std::string& text) {
    std::size_t used = 0;
    double limit = 0.0;
    try {
        limit = std::stod(text, &used);
    } catch (const std::exception&) {
        used = 0;
    }
    if (used == 0 || used != text.size() || !std::isfinite(limit) || limit < 0.0)
        throw std::invalid_argument("limit must be a number of degrees, got '" + text + "'");
    return limit;
}
}  // namespace

// Exit code: 0 pass, 1 course error above the limit, 2 usage or input error.
int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: course_check <log.csv> <limit_deg>\n";
        return 2;
    }
    try {
        const double limit = parse_limit(argv[2]);
        const std::vector<Sample> log = read_log(argv[1]);
        const double error = max_course_error_deg(log);
        require_duration(log, kMinDurationS);
        const bool pass = error <= limit;
        std::cout << (pass ? "PASS " : "FAIL ") << argv[1] << ": largest course error " << error
                  << " deg, limit " << limit << " deg, " << log.size() << " samples from "
                  << log.front().t_s << " to " << log.back().t_s << " s\n";
        return pass ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 2;
    }
}
