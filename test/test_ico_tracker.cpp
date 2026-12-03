#include "extractvars.h"
#include "plotter.h"
#include "ico_tracker.h"
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " logfile.txt\n";
        return 1;
    }

    LogData log_data = parse_logfile(argv[1]);

    //Create ico tracker here
    //1 neuron for dphi, 1 for gyro offset; learning rate
    ICO_tracker trackerSim = ICO_tracker(2, 0.001);

    //create array for ico tracker's estimated target angle throughout
    TimeSeries dphi = log_data["dphi"] ;
    TimeSeries targetPhi = log_data["targetPhi"];

    TimeSeries trackerSimAngle;

    trackerSimAngle.timestamps = dphi.timestamps;

    trackerSimAngle.timestamps.insert(trackerSimAngle.timestamps.end(), targetPhi.timestamps.begin(), targetPhi.timestamps.end());
    sort(trackerSimAngle.timestamps.begin(), trackerSimAngle.timestamps.end());

    //loop through trackerSimAngle timestamps and pass dphi and phi data to target tracker
    

    //add array to log_data so it is also plotted

    plot_combined(log_data);

    return 0;
}