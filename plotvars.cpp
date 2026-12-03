#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cctype>
#include <cstdio>

// Equivalent to the nested dictionary {"timestamps": [...], "values": [...]}
struct TimeSeries {
    std::vector<double> timestamps;
    std::vector<double> values;
};

using LogData = std::map<std::string, TimeSeries>;

// Helper to trim leading and trailing whitespace (equivalent to Python's .strip())
std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

// Helper to split a string by a specific delimiter character
std::vector<std::string> split_char(const std::string& str, char delim) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string item;
    while (std::getline(ss, item, delim)) {
        tokens.push_back(item);
    }
    return tokens;
}

// Helper to split a string by any whitespace (equivalent to Python's .split())
std::vector<std::string> split_whitespace(const std::string& str) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string item;
    while (ss >> item) {
        tokens.push_back(item);
    }
    return tokens;
}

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

        // Only process lines ending with the <<<VAR marker
        if (line.size() < marker.size() || 
            line.compare(line.size() - marker.size(), marker.size(), marker) != 0) {
            continue;
        }

        // Remove the '<<<VAR' suffix
        std::string clean_line = line.substr(0, line.size() - marker.size());

        // Split by tab (falls back to whitespace if tabs were converted to spaces)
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

void plot_combined(const LogData& log_data, const std::vector<std::string>& variables_to_plot = {}) {
    if (log_data.empty()) {
        std::cerr << "No data to plot.\n";
        return;
    }

    // Determine which keys to plot
    std::vector<std::string> keys;
    if (!variables_to_plot.empty()) {
        keys = variables_to_plot;
    } else {
        for (const auto& pair : log_data) {
            keys.push_back(pair.first);
        }
    }

    // Filter to ensure keys actually exist in log_data
    std::vector<std::string> valid_keys;
    for (const auto& key : keys) {
        if (log_data.find(key) != log_data.end()) {
            valid_keys.push_back(key);
        }
    }

    if (valid_keys.empty()) {
        std::cerr << "None of the requested variables were found in log_data.\n";
        return;
    }

    // Open a pipe to Gnuplot (use _popen on Windows if needed)
    FILE* gp = popen("gnuplot", "w");
    if (!gp) {
        std::cerr << "Error: Could not open pipe to Gnuplot. Is gnuplot installed?\n";
        return;
    }

    std::string output_filename = "log_plot.png";

    // Configure plot styling to match matplotlib settings
    fprintf(gp, "set terminal pngcairo size 1000,500 enhanced font 'Arial,10'\n");
    fprintf(gp, "set output '%s'\n", output_filename.c_str());
    fprintf(gp, "set title 'Log Variables Over Time'\n");
    fprintf(gp, "set xlabel 'Time/sec'\n");
    fprintf(gp, "set ylabel 'Value'\n");
    fprintf(gp, "set grid linetype 0 linecolor rgb '#999999'\n");
    fprintf(gp, "set key outside right top\n");

    // Build the plot command for all variables
    fprintf(gp, "plot ");
    for (size_t i = 0; i < valid_keys.size(); ++i) {
        fprintf(gp, "'-' with linespoints pointtype 7 pointsize 0.5 title '%s'%s",
                valid_keys[i].c_str(),
                (i + 1 < valid_keys.size()) ? ", " : "\n");
        std::cout << valid_keys[i] << "\n";
    }

    // Stream the inline data points for each variable
    for (const auto& key : valid_keys) {
        const auto& series = log_data.at(key);
        for (size_t i = 0; i < series.timestamps.size(); ++i) {
            fprintf(gp, "%f %f\n", series.timestamps[i], series.values[i]);
        }
        fprintf(gp, "e\n"); // 'e' tells gnuplot this dataset has ended
    }

    fflush(gp);
    pclose(gp);

    std::cout << "Plot saved successfully to " << output_filename << "\n";
}


int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " logfile.txt\n";
        return 1;
    }

    LogData log_data = parse_logfile(argv[1]);
    plot_combined(log_data);

    return 0;
}