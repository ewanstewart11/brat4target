#include "configurator.h"
#include "const.h"
#include "debug.h"
#include "task.h"
#include "worldbuilder.h"
#include <format>
#include <memory>
#include "ico_tracker.h"

constexpr float target_angle = 0.44;
constexpr float target_distance = 0.93;

CoordinateContainer loadLIDARdata (const char *filename)
{
    FILE *f = fopen (filename, "rt");
    CoordinateContainer cc;
    float x, y, q;
    while (fscanf (f, "%f\t%f\t%f\n", &x, &y, &q) > 1)
    {
        cc.push_back ({ x, y });
    };
    fclose (f);
    return cc;
}

std::shared_ptr<TargetTask> drive_to_target (float learningRate)
{
    printf ("Drive to target:\n");
    bratlogger.start ("/tmp", "sim", "drive2target.txt");
    auto task = std::make_shared<TargetTask> ();
    task->setLinearSpeed (LINEAR_SPEED_DEFAULT);
    task->setTargetTracker(std::make_unique<ICO_tracker>(2, learningRate));
    CoordinateContainer coords = loadLIDARdata ("lidar_scans/far_target.tsv");
    WorldClusterBuilder worldBuilder;
    std::shared_ptr<b2World> world
        = worldBuilder.buildWorld (coords, b2Transform_zero);
    worldBuilder.exportWorldToSVG ("/tmp/test_configur_far_target_bodies.svg");
    worldBuilder.bodies_dump ("/tmp/test_configur_far_target_bodies.tsv");
    task->registerMotorEvent ([&] (const float l, const float r) {
        printf ("Motor event: %f,%f\n", l, r);
    });
    BaseConfigurator::TaskSimulator simulator (world);
    simulator.setTarget (target_distance, target_angle);
    simulator.run (task, "/tmp/test_configur_far_target_sim.tsv");
    printf ("\n");
    return task;
}

void avoid_obstacle_drive_to_target (
    std::shared_ptr<AbstractTask> previousTask, AvoidTask::AvoidDirecton ad)
{
    printf ("->>> Avoid obstacle & drive to target:\n");
    std::string prefix = "/tmp/test_configur_close_obst_far_target_sim_ad";
    auto filename
        = std::format ("avoid_obstacle_drive_to_target{}.txt", (int)ad);
    bratlogger.start ("/tmp/", "sim", filename);
    auto taskAvoid = std::make_shared<AvoidTask> (previousTask, ad);
    taskAvoid->setLinearSpeed (LINEAR_SPEED_DEFAULT);
    CoordinateContainer coords
        = loadLIDARdata ("lidar_scans/close_obst_far_target.tsv");
    WorldClusterBuilder worldBuilder;
    std::shared_ptr<b2World> world
        = worldBuilder.buildWorld (coords, b2Transform_zero);
    worldBuilder.exportWorldToSVG (
        "/tmp/test_configur_close_obst_far_target_bodies_seq.svg");
    worldBuilder.bodies_dump (
        "/tmp/test_configur_close_obst_far_target_bodies_seq.tsv");
    taskAvoid->registerMotorEvent ([&] (const float l, const float r) {
        printf ("Motor event: %f,%f\n", l, r);
    });
    BaseConfigurator::TaskSimulator simulator (world);
    simulator.setTarget (target_distance, target_angle);
    printf ("->Avoid obstacle:\n");
    filename = std::format ("{}_{}_seq_avoid.tsv", prefix, (int)ad);
    simulator.run (taskAvoid, filename);
    auto taskTarget = std::make_shared<TargetTask> (taskAvoid);
    printf ("->>> Drive to target:\n");
    filename = std::format ("{}_{}_seq_target.tsv", prefix, (int)ad);
    simulator.run (taskTarget, filename);
    printf ("\n");
}

int main (int, char **)
{
    float learningRate = 0.3;
    auto task = drive_to_target (learningRate);
    avoid_obstacle_drive_to_target (task, AvoidTask::RIGHT);
    avoid_obstacle_drive_to_target (task, AvoidTask::LEFT);
    
}
