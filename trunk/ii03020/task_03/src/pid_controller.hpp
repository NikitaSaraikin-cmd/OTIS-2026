/**
 * @file pid_controller.hpp
 * @brief discrete incremental pid controller with actuator saturation and anti-windup.
 */

#ifndef PID_CONTROLLER_HPP
#define PID_CONTROLLER_HPP

/**
 * @brief discrete incremental pid controller class.
 *
 * implements the velocity form:
 * du = kp * (e[k] - e[k-1]) + ki * e[k] * dt + (kd / dt) * (e[k] - 2*e[k-1] + e[k-2])
 * u[k] = clamp(u[k-1] + du, u_min, u_max)
 */
class PIDController {
private:
    double kp;            ///< proportional gain
    double ki;            ///< integral gain
    double kd;            ///< derivative gain
    double dt;            ///< sampling time step
    double u_min;         ///< lower actuator limit
    double u_max;         ///< upper actuator limit
    bool anti_windup;     ///< enable anti-windup clamping of internal state

    double prev_u = 0.0;  ///< previous control state u[k-1]
    double prev_e1 = 0.0; ///< previous error e[k-1]
    double prev_e2 = 0.0; ///< error two steps ago e[k-2]

public:
    /**
     * @brief construct a new PIDController object.
     * @param kp_val proportional gain.
     * @param ki_val integral gain.
     * @param kd_val derivative gain.
     * @param dt_val sampling period (must be > 0).
     * @param min_u minimum actuator output limit.
     * @param max_u maximum actuator output limit.
     * @param enable_anti_windup enable anti-windup protection.
     */
    explicit PIDController(double kp_val = 1.0,
                           double ki_val = 0.1,
                           double kd_val = 0.0,
                           double dt_val = 1.0,
                           double min_u = -100.0,
                           double max_u = 100.0,
                           bool enable_anti_windup = true);

    /**
     * @brief compute next control signal from setpoint and measured output.
     * @param setpoint desired target value w[k].
     * @param measured current plant output y[k].
     * @return clamped control signal u[k].
     */
    double compute(double setpoint, double measured);

    /**
     * @brief reset controller internal state.
     * @param initial_u initial control output value.
     */
    void reset(double initial_u = 0.0);

    /**
     * @brief update pid tuning gains.
     * @param kp_val proportional gain.
     * @param ki_val integral gain.
     * @param kd_val derivative gain.
     */
    void setGains(double kp_val, double ki_val, double kd_val);

    /**
     * @brief update sampling period dt.
     * @param dt_val new sampling period (must be > 0).
     */
    void setDt(double dt_val);

    /**
     * @brief set actuator saturation limits.
     * @param min_u lower limit.
     * @param max_u upper limit.
     */
    void setLimits(double min_u, double max_u);

    /**
     * @brief enable or disable anti-windup protection.
     * @param enabled true to enable anti-windup, false to disable.
     */
    void setAntiWindup(bool enabled);

    /**
     * @brief get proportional gain.
     * @return kp value.
     */
    double getKp() const;

    /**
     * @brief get integral gain.
     * @return ki value.
     */
    double getKi() const;

    /**
     * @brief get derivative gain.
     * @return kd value.
     */
    double getKd() const;

    /**
     * @brief get sampling period.
     * @return dt value.
     */
    double getDt() const;

    /**
     * @brief get lower actuator limit.
     * @return u_min value.
     */
    double getUMin() const;

    /**
     * @brief get upper actuator limit.
     * @return u_max value.
     */
    double getUMax() const;

    /**
     * @brief check whether anti-windup is enabled.
     * @return true if enabled.
     */
    bool isAntiWindupEnabled() const;

    /**
     * @brief get last control signal.
     * @return previous u value.
     */
    double getLastControl() const;
};

#endif