/**
 * @file models.hpp
 * @brief mathematical models of controlled plants from task 01 (variant 11).
 */

#ifndef MODELS_HPP
#define MODELS_HPP

#include <memory>
#include <string>

/**
 * @brief enumeration of available plant model types.
 */
enum class ModelType {
    LINEAR_1_1 = 1,      ///< linear discrete model 1.1
    NONLINEAR_2_5 = 2,   ///< nonlinear discrete model 2.5
    DIFF_EQ_3_9 = 3      ///< differential equation model 3.9
};

/**
 * @brief abstract base class for a controlled plant model.
 */
class Model {
private:
    double y; ///< current output temperature

public:
    /**
     * @brief construct a new Model object.
     * @param initial_y initial output state value.
     */
    explicit Model(double initial_y = 0.0);

    /**
     * @brief virtual destructor for safe polymorphic deletion.
     */
    virtual ~Model() = default;

    /**
     * @brief advance the plant state by one discrete time step.
     * @param u control input signal.
     * @return updated output value y.
     */
    virtual double step(double u) = 0;

    /**
     * @brief get the human-readable name of the model.
     * @return model name string.
     */
    virtual std::string getName() const = 0;

    /**
     * @brief get current output state.
     * @return current output y.
     */
    double getState() const;

    /**
     * @brief get current output value y.
     * @return current output y.
     */
    double getY() const;

    /**
     * @brief set current output value y.
     * @param new_y new output value.
     */
    void setY(double new_y);

    /**
     * @brief reset plant state to initial value.
     * @param initial_y value to reset state to.
     */
    void reset(double initial_y = 0.0);
};

/**
 * @brief linear discrete model 1.1: y[t+1] = a * y[t] + b * u[t].
 */
class Model1_1 : public Model {
private:
    double a; ///< inertia coefficient
    double b; ///< input gain coefficient

public:
    /**
     * @brief construct Model 1.1.
     * @param a_val inertia coefficient a.
     * @param b_val input gain b.
     * @param initial_y initial output state.
     */
    explicit Model1_1(double a_val = 0.8, double b_val = 0.5, double initial_y = 0.0);

    /**
     * @brief compute next output for linear model 1.1.
     * @param u control signal.
     * @return next output y.
     */
    double step(double u) override;

    /**
     * @brief get model name.
     * @return "Model 1.1".
     */
    std::string getName() const override;
};

/**
 * @brief nonlinear discrete model 2.5: y[t+1] = a * y[t] + b * sign(u) * (1 - exp(-|u|)).
 */
class Model2_5 : public Model {
private:
    double a; ///< inertia coefficient
    double b; ///< nonlinear input gain

    /**
     * @brief compute sign of a scalar value.
     * @param val input value.
     * @return -1.0, 0.0, or 1.0.
     */
    static double sign(double val);

public:
    /**
     * @brief construct Model 2.5.
     * @param a_val inertia coefficient a.
     * @param b_val nonlinear gain b.
     * @param initial_y initial output state.
     */
    explicit Model2_5(double a_val = 0.7, double b_val = 0.6, double initial_y = 0.0);

    /**
     * @brief compute next output for nonlinear model 2.5.
     * @param u control signal.
     * @return next output y.
     */
    double step(double u) override;

    /**
     * @brief get model name.
     * @return "Model 2.5".
     */
    std::string getName() const override;
};

/**
 * @brief differential equation model 3.9: dy/dt = b * tanh(u).
 */
class Model3_9 : public Model {
private:
    double b;  ///< rate gain coefficient
    double dt; ///< integration step size

public:
    /**
     * @brief construct Model 3.9.
     * @param b_val rate gain coefficient b.
     * @param dt_val time step dt.
     * @param initial_y initial output state.
     */
    explicit Model3_9(double b_val = 0.8, double dt_val = 0.2, double initial_y = 0.0);

    /**
     * @brief compute next output using euler integration of dy/dt = b * tanh(u).
     * @param u control signal.
     * @return next output y.
     */
    double step(double u) override;

    /**
     * @brief get model name.
     * @return "Model 3.9".
     */
    std::string getName() const override;
};

/**
 * @brief factory function to create a plant model instance by type.
 * @param type selected model type.
 * @param a parameter a (used by Model 1.1 and 2.5).
 * @param b parameter b (used by all models).
 * @param dt integration step (used by Model 3.9).
 * @param initial_y initial output value.
 * @return unique_ptr owning the created Model instance.
 */
std::unique_ptr<Model> createModel(ModelType type, double a = 0.8, double b = 0.5, double dt = 0.2, double initial_y = 0.0);

#endif
