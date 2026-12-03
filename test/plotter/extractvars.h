#pragma once

#include <map>
#include <string>
#include <vector>

struct TimeSeries {
    std::vector<double> timestamps;
    std::vector<double> values;
};

using LogData = std::map<std::string, TimeSeries>;

LogData parse_logfile(const std::string& filepath);