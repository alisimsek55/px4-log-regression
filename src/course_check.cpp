#include "course_check.hpp"

#include <stdexcept>

// TODO(Ali): see CALISMA.md, step 2.
double wrap_pi(double) { throw std::logic_error("wrap_pi: not implemented"); }
double bearing_to_setpoint(const Sample&) { throw std::logic_error("bearing_to_setpoint: not implemented"); }
double max_course_error_deg(const std::vector<Sample>&) { throw std::logic_error("max_course_error_deg: not implemented"); }
