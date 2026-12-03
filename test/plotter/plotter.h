#pragma once

#include "extractvars.h"
#include <string>
#include <vector>

void plot_combined(
    const LogData& log_data,
    const std::vector<std::string>& variables_to_plot = {},
    const std::string& output_filename = "log_plot.png"
);