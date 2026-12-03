#include "extractvars.h"
#include "plotter.h"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " logfile.txt\n";
        return 1;
    }

    LogData log_data = parse_logfile(argv[1]);
    plot_combined(log_data);

    return 0;
}