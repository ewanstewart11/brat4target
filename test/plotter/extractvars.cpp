#include "extractvars.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace {

std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

std::vector<std::string> split_char(const std::string& str, char delim) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string item;
    while (std::getline(ss, item, delim)) {
        tokens.push_back(item);
    }
    return tokens;
}

std::vector<std::string> split_whitespace(const std::string& str) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string item;
    while (ss >> item) {
        tokens.push_back(item);
    }
    return tokens;
}

} // namespace

LogData parse_logfile(const std::string& filepath) {
    LogData mapped_arrays;
    std::ifstream file(filepath);

    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filepath << "\n";
        return mapped_arrays;
    }

    std::string raw_line;
    int line_num = 0;
    const std::string marker = "<<<VAR";

    while (std::getline(file, raw_line)) {
        line_num++;
        std::string line = trim(raw_line);

        if (line.size() < marker.size() ||
            line.compare(line.size() - marker.size(), marker.size(), marker) != 0) {
            continue;
        }

        std::string clean_line = line.substr(0, line.size() - marker.size());

        std::vector<std::string> parts = split_char(clean_line, '\t');
        if (parts.size() != 3) {
            parts = split_whitespace(clean_line);
        }

        if (parts.size() != 3) {
            std::cout << "Skipping malformed line " << line_num << ": " << line << "\n";
            continue;
        }

        try {
            double dt = std::stod(parts[0]) / 1000.0;
            std::string var_name = parts[1];
            double val = std::stod(parts[2]);

            mapped_arrays[var_name].timestamps.push_back(dt);
            mapped_arrays[var_name].values.push_back(val);
        } catch (const std::exception&) {
            std::cout << "Skipping malformed numeric value on line " << line_num << ": " << line << "\n";
        }
    }

    return mapped_arrays;
}