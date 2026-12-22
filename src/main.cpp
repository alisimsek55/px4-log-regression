#include <cstdlib>
#include <exception>
#include <iostream>

#include "course_check.hpp"

// Exit code: 0 pass, 1 course error above the limit, 2 usage or input error.
int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: course_check <log.csv> <limit_deg>\n";
        return 2;
    }
    try {
        const double limit = std::stod(argv[2]);
        const double error = max_course_error_deg(read_log(argv[1]));
        const bool pass = error <= limit;
        std::cout << (pass ? "PASS " : "FAIL ") << argv[1] << " max course error " << error
                  << " deg, limit " << limit << " deg\n";
        return pass ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 2;
    }
}
