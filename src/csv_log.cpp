#include "csv_log.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

std::vector<Sample> read_log(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::string line;
    std::getline(in, line);  // header
    std::vector<Sample> log;
    while (std::getline(in, line)) {
        if (line.empty() || line == "\r") continue;
        std::istringstream row(line);
        double v[7];
        for (int i = 0; i < 7; ++i) {
            char comma = ',';
            if ((i > 0 && !(row >> comma)) || comma != ',' || !(row >> v[i]))
                throw std::runtime_error(path + ": bad row: " + line);
        }
        log.push_back({v[0], v[1], v[2], v[3], v[4], v[5], v[6]});
    }
    if (log.empty()) throw std::runtime_error(path + ": no samples");
    return log;
}
