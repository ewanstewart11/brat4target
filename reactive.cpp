#include "LSM6DSOX.h"
#include "c1lidarrpi.h"
#include "lib/configurator_reactive.h"
#include "lib/const.h"
#include "lib/debug.h"
#include "lib/targetloc.h"
#include "lib/task.h"
#include "lib/ico_tracker.h"
#include "lib/worldbuilder.h"
#include "zetabot.h"
#include <LSM6DSOXSample.h>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>

int main (int, char **)
{
    printf ("->>> Reactive.\n");

    bratlogger.start ("/tmp", "reactive");
    const std::filesystem::path lidarLogPath
        = std::filesystem::path (bratlogger.get_fileName ())
              .replace_extension (".lidar.tsv");
    std::ofstream lidarLog (lidarLogPath);
    if (!lidarLog)
    {
        std::cerr << "Cannot open LiDAR run log " << lidarLogPath << std::endl;
        bratlogger.stop ();
        return 1;
    }
    lidarLog << "scan\ttime_s\tx\ty\tsignal_strength\n"
             << std::setprecision (9);
    const auto runStart = std::chrono::steady_clock::now ();
    bratlogger.log ("LiDAR run start; scan data: %s", lidarLogPath.c_str ());
    std::cout << "LiDAR scan log: " << lidarLogPath << std::endl;

    C1Lidar lidar;
    TargetLoc targetLoc;
    ReactiveConfigurator configurator;
    ZetaBot zetabot;
    LSM6DSOX lsm6dS0x;
    LSMSettings lsmsettings;
    lsmsettings.samplingRate = LSMSettings::ODR_12_5;
    lsmsettings.gyro_scale = LSMSettings::GYRO_1000_DPS;

    lsm6dS0x.registerCallback ([&] (const LSM6DSOXSample &s) {
        const float gyroTurn = -s.gz / lsm6dS0x.getODR ();
        bratlogger.logVariable ("gyroTurn", gyroTurn);
        configurator.onGyroTurn (gyroTurn);
    });

    configurator.registerMotorEvent ([&] (float l, float r) {
        zetabot.setLeftWheelSpeed (l);
        zetabot.setRightWheelSpeed (r);
        bratlogger.log ("Motor out: %f,%f", l, r);
    });

    targetLoc.registerDetectionEvent ([&] (const float r, const float phi) {
        bratlogger.log ("Target detected:%f,%f", r, phi);
        configurator.onTargetDetected (r, phi);
    });

    WorldClusterBuilder worldBuilder;
    long int nWorld = 0;
    std::uint64_t scanNo = 0;
    bool lidarLogFailed = false;
    worldBuilder.registerWorldReadyCallback ([&] (std::shared_ptr<b2World>
                                                      world) {
        bratlogger.log ("nWorld = %ld", nWorld);
        configurator.onLIDARworld (world);
        //            char tmp[256];
        //            sprintf (tmp, "/tmp/reactive_bodies%05ld.svg", nWorld);
        //            worldBuilder.exportWorldToSVG (tmp);
        //            sprintf (tmp, "/tmp/reactive_bodies%05ld.tsv", nWorld);
        //            worldBuilder.bodies_dump (tmp);
        nWorld++;
    });

    lidar.registerCallbackFunction (
        [&] (C1LidarData (&data)[C1Lidar::nDistance]) {
            CoordinateContainer coords;
            const double timeSeconds
                = std::chrono::duration<double> (
                      std::chrono::steady_clock::now () - runStart)
                      .count ();
            for (const C1LidarData &d : data)
            {
                if (d.valid)
                { // Only process valid data
                    coords.push_back ({ d.x, d.y });
                    if (!lidarLogFailed)
                    {
                        lidarLog << scanNo << '\t' << timeSeconds << '\t'
                                 << d.x << '\t' << d.y << '\t'
                                 << d.signal_strength << '\n';
                    }
                }
            }
            if (!lidarLogFailed)
            {
                lidarLog.flush ();
                if (!lidarLog)
                {
                    std::cerr << "Failed writing LiDAR run log "
                              << lidarLogPath << std::endl;
                    bratlogger.log ("Failed writing LiDAR run log: %s",
                                    lidarLogPath.c_str ());
                    lidarLogFailed = true;
                }
            }
            ++scanNo;
            worldBuilder.doAsyncBuildWorld (coords, b2Transform_zero);
        });

    try
    {
        zetabot.start ();
    }
    catch (const char *tmp)
    {
        fprintf (stderr, "\nZetabot error: %s\n", tmp);
        return -1;
    }

    try
    {
        lsm6dS0x.start (lsmsettings);
    }
    catch (const char *msg)
    {
        std::cerr << "Gyro ERROR: " << msg << std::endl;
        zetabot.stop ();
        return -1;
    }

    try
    {
        lidar.start (C1Lidar::RPI_SERIAL_DEV); // Start the LIDAR
    }
    catch (const char *msg)
    {
        std::cerr << "LIDAR ERROR: " << msg << std::endl;
        lidar.stop (); // Make sure motor and scan stop
        zetabot.stop ();
        lsm6dS0x.stop ();
        return -1;
    }

    targetLoc.start ();

    // We are starting from the task which is waiting for a target.
    auto task = std::make_unique<Waiting4TargetTask> ();
    // You can also set here alternative trackers:
    task->setTargetTracker(std::make_unique<ICO_tracker>(2, 0.0001));
    configurator.setInitialTask (std::move(task));

    printf ("Up and running.\n");

    // waiting for a keypress
    getchar ();

    printf ("Stopping.\n");

    lsm6dS0x.stop ();
    targetLoc.stop ();
    lidar.stop ();
    worldBuilder.stop ();
    zetabot.stop ();

    bratlogger.log ("END");
    lidarLog.close ();
    if (!lidarLog)
    {
        std::cerr << "Failed closing LiDAR run log " << lidarLogPath
                  << std::endl;
        return 1;
    }

    return 0;
}
