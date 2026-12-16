/**
 * @file pid_controller.cpp
 * @brief implementation of discrete incremental pid controller.
 */

#include "pid_controller.hpp"

using namespace std;

PIDController::PIDController(double kp_val,
                             double ki_val,
                             double kd_val,
                             double dt_val,
                             double min_u,
                             double max_u,
                             bool enable_anti_windup)
    : kp(kp_val),
      ki(ki_val),
      kd(kd_val),
      dt(dt_val > 0.0 ? dt_val : 1.0),
      u_min(min_u <= max_u ? min_u : max_u),
      u_max(min_u <= max_u ? max_u : min_u),
      anti_windup(enable_anti_windup),
      prev_u(0.0),
      prev_e1(0.0),
      prev_e2(0.0) {}

double PIDController::compute(double setpoint, double measured) {
    // calculate current tracking error
    double error = setpoint - measured;

    // incremental pid formula
    double p_term = kp * (error - prev_e1);
    double i_term = ki * error * dt;
    double d_term = (kd / dt) * (error - 2.0 * prev_e1 + prev_e2);

    double u_raw = prev_u + p_term + i_term + d_term;
    double u_clamped = u_raw;

    // clamp actuator output to physical bounds
    if (u_clamped > u_max) {
        u_clamped = u_max;
    } else if (u_clamped < u_min) {
        u_clamped = u_min;
    }

    // shift error history and update internal control state
    prev_e2 = prev_e1;
    prev_e1 = error;
    prev_u = anti_windup ? u_clamped : u_raw;

    return u_clamped;
}

void PIDController::reset(double initial_u) {
    prev_u = initial_u;
    if (anti_windup) {
        if (prev_u > u_max) {
            prev_u = u_max;
        } else if (prev_u < u_min) {
            prev_u = u_min;
        }
    }
    prev_e1 = 0.0;
    prev_e2 = 0.0;
}

void PIDController::setGains(double kp_val, double ki_val, double kd_val) {
    kp = kp_val;
    ki = ki_val;
    kd = kd_val;
}

void PIDController::setDt(double dt_val) {
    if (dt_val > 0.0) {
        dt = dt_val;
    }
}

void PIDController::setLimits(double min_u, double max_u) {
    if (min_u <= max_u) {
        u_min = min_u;
        u_max = max_u;
    } else {
        u_min = max_u;
        u_max = min_u;
    }
}

void PIDController::setAntiWindup(bool enabled) {
    anti_windup = enabled;
}

double PIDController::getKp() const {
    return kp;
}

double PIDController::getKi() const {
    return ki;
}

double PIDController::getKd() const {
    return kd;
}

double PIDController::getDt() const {
    return dt;
}

double PIDController::getUMin() const {
    return u_min;
}

double PIDController::getUMax() const {
    return u_max;
}

bool PIDController::isAntiWindupEnabled() const {
    return anti_windup;
}

double PIDController::getLastControl() const {
    return prev_u;
}
