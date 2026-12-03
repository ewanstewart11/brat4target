#include "plotter.h"

#include <cstdio>
#include <iostream>

void plot_combined(
    const LogData& log_data,
    const std::vector<std::string>& variables_to_plot,
    const std::string& output_filename
) {
    if (log_data.empty()) {
        std::cerr << "No data to plot.\n";
        return;
    }

    std::vector<std::string> keys;
    if (!variables_to_plot.empty()) {
        keys = variables_to_plot;
    } else {
        for (const auto& pair : log_data) {
            keys.push_back(pair.first);
        }
    }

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

    FILE* gp = popen("gnuplot", "w");
    if (!gp) {
        std::cerr << "Error: Could not open pipe to Gnuplot. Is gnuplot installed?\n";
        return;
    }

    fprintf(gp, "set terminal pngcairo size 1000,500 enhanced font 'Arial,10'\n");
    fprintf(gp, "set output '%s'\n", output_filename.c_str());
    fprintf(gp, "set title 'Log Variables Over Time'\n");
    fprintf(gp, "set xlabel 'Time/sec'\n");
    fprintf(gp, "set ylabel 'Value'\n");
    fprintf(gp, "set grid linetype 0 linecolor rgb '#999999'\n");
    fprintf(gp, "set key outside right top\n");

    fprintf(gp, "plot ");
    for (size_t i = 0; i < valid_keys.size(); ++i) {
        fprintf(gp, "'-' with linespoints pointtype 7 pointsize 0.5 title '%s'%s",
                valid_keys[i].c_str(),
                (i + 1 < valid_keys.size()) ? ", " : "\n");
        std::cout << valid_keys[i] << "\n";
    }

    for (const auto& key : valid_keys) {
        const auto& series = log_data.at(key);
        for (size_t i = 0; i < series.timestamps.size(); ++i) {
            fprintf(gp, "%f %f\n", series.timestamps[i], series.values[i]);
        }
        fprintf(gp, "e\n");
    }

    fflush(gp);
    pclose(gp);

    std::cout << "Plot saved successfully to " << output_filename << "\n";
}