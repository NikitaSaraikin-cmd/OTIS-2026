/**
 * @file test_models.cpp
 * @brief unit tests for plant models 1.1, 2.5, 3.9 and factory switching.
 */

#include <gtest/gtest.h>
#include <cmath>
#include "models.hpp"

using namespace std;

TEST(ModelsTest, LinearModelStepAndReset) {
    Model1_1 model(0.8, 0.5, 1.0);
    EXPECT_DOUBLE_EQ(model.getY(), 1.0);
    EXPECT_EQ(model.getName(), "Model 1.1");

    double y1 = model.step(2.0); // 0.8 * 1.0 + 0.5 * 2.0 = 1.8
    EXPECT_NEAR(y1, 1.8, 1e-9);

    double y2 = model.step(0.0); // 0.8 * 1.8 = 1.44
    EXPECT_NEAR(y2, 1.44, 1e-9);

    model.reset(5.0);
    EXPECT_DOUBLE_EQ(model.getState(), 5.0);
}

TEST(ModelsTest, NonlinearModelSignAndSaturation) {
    Model2_5 model(0.7, 0.6, 0.0);
    EXPECT_EQ(model.getName(), "Model 2.5");

    double y_zero = model.step(0.0);
    EXPECT_NEAR(y_zero, 0.0, 1e-9);

    double y_pos = model.step(1.0); // 0 + 0.6 * (1 - exp(-1))
    EXPECT_NEAR(y_pos, 0.6 * (1.0 - exp(-1.0)), 1e-9);

    model.reset(0.0);
    double y_neg = model.step(-1.0); // 0 - 0.6 * (1 - exp(-1))
    EXPECT_NEAR(y_neg, -0.6 * (1.0 - exp(-1.0)), 1e-9);
}

TEST(ModelsTest, DifferentialModelStep) {
    Model3_9 model(0.8, 0.2, 10.0);
    EXPECT_EQ(model.getName(), "Model 3.9");

    double y1 = model.step(1.0); // 10.0 + 0.8 * tanh(1.0) * 0.2
    EXPECT_NEAR(y1, 10.0 + 0.8 * tanh(1.0) * 0.2, 1e-9);
}

TEST(ModelsTest, FactoryCreatesAndSwitchesModels) {
    Model* m1 = createModel(ModelType::LINEAR_1_1, 0.8, 0.5, 0.2, 0.0);
    Model* m2 = createModel(ModelType::NONLINEAR_2_5, 0.7, 0.6, 0.2, 0.0);
    Model* m3 = createModel(ModelType::DIFF_EQ_3_9, 0.0, 0.8, 0.2, 0.0);

    EXPECT_EQ(m1->getName(), "Model 1.1");
    EXPECT_EQ(m2->getName(), "Model 2.5");
    EXPECT_EQ(m3->getName(), "Model 3.9");

    delete m1;
    delete m2;
    delete m3;
}
