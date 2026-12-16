/**
 * @file test_simulation.cpp
 * @brief unit tests for closed-loop simulation modes A and B.
 */

#include <gtest/gtest.h>
#include <cmath>
#include <fstream>
#include "models.hpp"
#include "pid_controller.hpp"
#include "simulation.hpp"

using namespace std;

TEST(SimulationTest, ModeAFixedStepsLinearModel) {
    Model* plant = createModel(ModelType::LINEAR_1_1, 0.8, 0.5, 1.0, 0.0);
    PIDController pid(0.9, 0.35, 0.05, 1.0, -100.0, 100.0);

    SimulationConfig cfg;
    cfg.mode = SimulationMode::FIXED_STEPS;
    cfg.steps = 40;
    cfg.epsilon = 0.01;
    cfg.setpoint = 25.0;
    cfg.dt = 1.0;

    SimulationResult res = Simulator::run(plant, pid, cfg);
    EXPECT_EQ(res.count, 40);
    ASSERT_NE(res.points, nullptr);
    EXPECT_NEAR(res.points[res.count - 1].output, 25.0, 0.2);

    Simulator::freeResult(res);
    EXPECT_EQ(res.points, nullptr);
    EXPECT_EQ(res.count, 0);
    delete plant;
}

TEST(SimulationTest, ModeBSteadyStateConvergence) {
    Model* plant = createModel(ModelType::LINEAR_1_1, 0.8, 0.5, 1.0, 0.0);
    PIDController pid(0.9, 0.35, 0.05, 1.0, -100.0, 100.0);

    SimulationConfig cfg;
    cfg.mode = SimulationMode::STEADY_STATE;
    cfg.steps = 500;
    cfg.epsilon = 0.05;
    cfg.setpoint = 20.0;
    cfg.dt = 1.0;

    SimulationResult res = Simulator::run(plant, pid, cfg);
    EXPECT_TRUE(res.converged);
    EXPECT_GT(res.count, 0);
    EXPECT_LT(res.count, 500);
    EXPECT_LE(fabs(res.points[res.count - 1].error), 0.05);

    Simulator::freeResult(res);
    delete plant;
}

TEST(SimulationTest, NonlinearAndDiffModelsConverge) {
    Model* m2 = createModel(ModelType::NONLINEAR_2_5, 0.7, 0.6, 1.0, 0.0);
    PIDController pid2(1.2, 0.5, 0.05, 1.0, -50.0, 50.0);
    SimulationConfig cfg2 = {SimulationMode::STEADY_STATE, 500, 0.05, 1.5, 1.0};

    SimulationResult res2 = Simulator::run(m2, pid2, cfg2);
    EXPECT_TRUE(res2.converged);
    Simulator::freeResult(res2);
    delete m2;

    Model* m3 = createModel(ModelType::DIFF_EQ_3_9, 0.0, 0.8, 0.2, 0.0);
    PIDController pid3(1.5, 0.2, 0.05, 1.0, -20.0, 20.0);
    SimulationConfig cfg3 = {SimulationMode::FIXED_STEPS, 150, 0.05, 10.0, 1.0};

    SimulationResult res3 = Simulator::run(m3, pid3, cfg3);
    EXPECT_EQ(res3.count, 150);
    EXPECT_NEAR(res3.points[res3.count - 1].output, 10.0, 0.5);
    Simulator::freeResult(res3);
    delete m3;
}

TEST(SimulationTest, CsvExportWritesValidFile) {
    Model* plant = createModel(ModelType::LINEAR_1_1, 0.8, 0.5, 1.0, 0.0);
    PIDController pid(0.8, 0.2, 0.0, 1.0, -50.0, 50.0);
    SimulationConfig cfg = {SimulationMode::FIXED_STEPS, 5, 0.01, 10.0, 1.0};

    SimulationResult res = Simulator::run(plant, pid, cfg);
    string test_csv = "test_output_temp.csv";
    EXPECT_TRUE(Simulator::exportCsv(res, test_csv, plant->getName()));

    ifstream in(test_csv);
    EXPECT_TRUE(in.is_open());
    string header;
    getline(in, header);
    EXPECT_EQ(header, "step,time,setpoint,output,control,error,model_name");
    in.close();
    remove(test_csv.c_str());

    Simulator::freeResult(res);
    delete plant;
}

TEST(SimulationTest, PrintSummaryOutputsAllParameters) {
    Model* plant = createModel(ModelType::LINEAR_1_1, 0.8, 0.5, 0.2, 1.5);
    PIDController pid(0.9, 0.35, 0.08, 1.0, -100.0, 100.0, true);
    SimulationConfig cfg = {SimulationMode::FIXED_STEPS, 40, 0.01, 25.0, 1.0};

    testing::internal::CaptureStdout();
    Simulator::printSummary(cfg, plant, pid, 0.8, 0.5, 0.2, 1.5);
    string output = testing::internal::GetCapturedStdout();

    EXPECT_NE(output.find("ПАРАМЕТРЫ СИМУЛЯЦИИ"), string::npos);
    EXPECT_NE(output.find("Model 1.1"), string::npos);
    EXPECT_NE(output.find("Anti-windup"), string::npos);

    delete plant;
}
