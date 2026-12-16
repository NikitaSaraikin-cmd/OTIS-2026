/**
 * @file models.cpp
 * @brief implementation of plant models from task 01 (variant 11).
 */

#include "models.hpp"
#include <cmath>
#include <memory>

using namespace std;

Model::Model(double initial_y) : y(initial_y) {}

double Model::getState() const {
    return y;
}

double Model::getY() const {
    return y;
}

void Model::setY(double new_y) {
    y = new_y;
}

void Model::reset(double initial_y) {
    y = initial_y;
}

Model1_1::Model1_1(double a_val, double b_val, double initial_y)
    : Model(initial_y), a(a_val), b(b_val) {}

double Model1_1::step(double u) {
    // linear first-order difference equation
    double next_y = a * getY() + b * u;
    setY(next_y);
    return next_y;
}

string Model1_1::getName() const {
    return "Model 1.1";
}

Model2_5::Model2_5(double a_val, double b_val, double initial_y)
    : Model(initial_y), a(a_val), b(b_val) {}

double Model2_5::sign(double val) {
    if (val > 0.0) {
        return 1.0;
    }
    if (val < 0.0) {
        return -1.0;
    }
    return 0.0;
}

double Model2_5::step(double u) {
    // nonlinear friction and exponential saturation
    double next_y = a * getY() + b * sign(u) * (1.0 - exp(-fabs(u)));
    setY(next_y);
    return next_y;
}

string Model2_5::getName() const {
    return "Model 2.5";
}

Model3_9::Model3_9(double b_val, double dt_val, double initial_y)
    : Model(initial_y), b(b_val), dt(dt_val) {}

double Model3_9::step(double u) {
    // euler integration for bounded saturation rate
    double dy = b * tanh(u);
    double next_y = getY() + dy * dt;
    setY(next_y);
    return next_y;
}

string Model3_9::getName() const {
    return "Model 3.9";
}

unique_ptr<Model> createModel(ModelType type, double a, double b, double dt, double initial_y) {
    switch (type) {
        case ModelType::NONLINEAR_2_5:
            return make_unique<Model2_5>(a, b, initial_y);
        case ModelType::DIFF_EQ_3_9:
            return make_unique<Model3_9>(b, dt, initial_y);
        case ModelType::LINEAR_1_1:
        default:
            return make_unique<Model1_1>(a, b, initial_y);
    }
}