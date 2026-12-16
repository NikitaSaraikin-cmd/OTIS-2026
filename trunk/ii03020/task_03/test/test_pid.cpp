/**
 * @file test_pid.cpp
 * @brief unit tests for discrete incremental pid controller.
 */

#include <gtest/gtest.h>
#include "pid_controller.hpp"

using namespace std;

TEST(PIDControllerTest, ProportionalOnlyResponse) {
    PIDController pid(2.0, 0.0, 0.0, 1.0, -100.0, 100.0);
    // step 0: e = 10, prev_e1 = 0 -> du = 2 * 10 = 20
    double u0 = pid.compute(10.0, 0.0);
    EXPECT_NEAR(u0, 20.0, 1e-9);

    // step 1: e = 5, prev_e1 = 10 -> du = 2 * (5 - 10) = -10 -> u = 10
    double u1 = pid.compute(10.0, 5.0);
    EXPECT_NEAR(u1, 10.0, 1e-9);
}

TEST(PIDControllerTest, IntegralAndDerivativeAction) {
    PIDController pid(1.0, 0.5, 0.2, 1.0, -100.0, 100.0);
    // step 0: e = 4, prev_e1 = 0, prev_e2 = 0
    // du = 1*(4-0) + 0.5*4*1 + 0.2*(4-0+0) = 4 + 2 + 0.8 = 6.8
    double u0 = pid.compute(4.0, 0.0);
    EXPECT_NEAR(u0, 6.8, 1e-9);

    // step 1: e = 2, prev_e1 = 4, prev_e2 = 0
    // du = 1*(2-4) + 0.5*2*1 + 0.2*(2 - 8 + 0) = -2 + 1 - 1.2 = -2.2 -> u1 = 4.6
    double u1 = pid.compute(4.0, 2.0);
    EXPECT_NEAR(u1, 4.6, 1e-9);
}

TEST(PIDControllerTest, ActuatorSaturationAndAntiWindup) {
    PIDController pid(5.0, 2.0, 0.0, 1.0, -10.0, 10.0);
    double u0 = pid.compute(50.0, 0.0);
    EXPECT_DOUBLE_EQ(u0, 10.0);
    EXPECT_DOUBLE_EQ(pid.getLastControl(), 10.0);

    // negative saturation
    pid.reset(0.0);
    double u_neg = pid.compute(-50.0, 0.0);
    EXPECT_DOUBLE_EQ(u_neg, -10.0);

    // when anti-windup is disabled, internal prev_u accumulates beyond u_max
    PIDController pid_no_aw(5.0, 2.0, 0.0, 1.0, -10.0, 10.0, false);
    double u_clamped = pid_no_aw.compute(50.0, 0.0);
    EXPECT_DOUBLE_EQ(u_clamped, 10.0);
    EXPECT_GT(pid_no_aw.getLastControl(), 10.0);
    EXPECT_FALSE(pid_no_aw.isAntiWindupEnabled());
}

TEST(PIDControllerTest, ResetAndGainsUpdate) {
    PIDController pid(1.0, 0.2, 0.1, 0.5, -50.0, 50.0);
    EXPECT_DOUBLE_EQ(pid.getUMin(), -50.0);
    EXPECT_DOUBLE_EQ(pid.getUMax(), 50.0);
    EXPECT_TRUE(pid.isAntiWindupEnabled());

    pid.compute(20.0, 0.0);
    pid.reset(0.0);
    EXPECT_DOUBLE_EQ(pid.getLastControl(), 0.0);

    pid.setGains(2.5, 0.4, 0.05);
    pid.setDt(0.25);
    pid.setAntiWindup(false);
    EXPECT_DOUBLE_EQ(pid.getKp(), 2.5);
    EXPECT_DOUBLE_EQ(pid.getKi(), 0.4);
    EXPECT_DOUBLE_EQ(pid.getKd(), 0.05);
    EXPECT_DOUBLE_EQ(pid.getDt(), 0.25);
    EXPECT_FALSE(pid.isAntiWindupEnabled());
}
