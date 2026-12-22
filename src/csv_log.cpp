#include "csv_log.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
const char* const kHeader = "t_s,x_m,y_m,sp_x_m,sp_y_m,course_sp_rad,signed_track_error_m";

bool next_line(std::istream& in, std::string& line) {
    if (!std::getline(in, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}
}  // namespace

std::vector<Sample> read_log(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::string line;
    if (!next_line(in, line) || line != kHeader)
        throw std::runtime_error(path + ": expected header " + kHeader);

    std::vector<Sample> log;
    while (next_line(in, line)) {
        std::istringstream row(line);
        double v[7];
        for (int i = 0; i < 7; ++i) {
            char comma = ',';
            if ((i > 0 && !(row >> comma)) || comma != ',' || !(row >> v[i]))
                throw std::runtime_error(path + ": bad row: " + line);
        }
        if (!(row >> std::ws).eof()) throw std::runtime_error(path + ": extra data in row: " + line);
        log.push_back({v[0], v[1], v[2], v[3], v[4], v[5], v[6]});
    }
    if (log.empty()) throw std::runtime_error(path + ": no samples");
    return log;
}
