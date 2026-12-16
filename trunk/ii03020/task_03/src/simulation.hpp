/**
 * @file simulation.hpp
 * @brief closed-loop control simulation engine with fixed-step and steady-state modes.
 */

#ifndef SIMULATION_HPP
#define SIMULATION_HPP

#include <string>
#include "models.hpp"
#include "pid_controller.hpp"

using namespace std;

/**
 * @brief enumeration of simulation termination modes.
 */
enum class SimulationMode {
    FIXED_STEPS = 1,   ///< mode a: run for a fixed number of steps n
    STEADY_STATE = 2   ///< mode b: run until |e| <= epsilon
};

/**
 * @brief single discrete record of a simulation trajectory.
 */
struct SimulationPoint {
    int step;        ///< discrete step index
    double time;     ///< elapsed simulation time
    double setpoint; ///< target temperature w
    double output;   ///< plant output temperature y
    double control;  ///< controller output u
    double error;    ///< tracking error e = w - y
};

/**
 * @brief simulation configuration parameters.
 */
struct SimulationConfig {
    SimulationMode mode; ///< simulation stopping mode
    int steps;           ///< step count for mode a (or max steps for mode b)
    double epsilon;      ///< steady-state error tolerance for mode b
    double setpoint;     ///< target temperature w
    double dt;           ///< time step duration
};

/**
 * @brief container for simulation results using manual memory management.
 */
struct SimulationResult {
    SimulationPoint* points; ///< dynamically allocated array of trajectory points
    int count;               ///< number of recorded points
    int capacity;            ///< allocated array capacity
    bool converged;          ///< true if steady-state tolerance was reached
};

/**
 * @brief closed-loop simulation runner for plant models and pid controller.
 */
class Simulator {
public:
    /**
     * @brief print a clear summary block of all simulation parameters before execution.
     * @param config simulation configuration.
     * @param plant pointer to controlled plant model.
     * @param pid reference to pid controller.
     * @param model_a plant parameter a.
     * @param model_b plant parameter b.
     * @param model_dt plant integration step (for model 3.9).
     * @param initial_y initial plant output temperature.
     */
    static void printSummary(const SimulationConfig& config,
                             const Model* plant,
                             const PIDController& pid,
                             double model_a,
                             double model_b,
                             double model_dt,
                             double initial_y);

    /**
     * @brief run closed-loop simulation with the given plant, controller, and config.
     * @param plant pointer to controlled plant model.
     * @param pid reference to pid controller.
     * @param config simulation configuration.
     * @return dynamically allocated SimulationResult (must be freed with freeResult).
     */
    static SimulationResult run(Model* plant, PIDController& pid, const SimulationConfig& config);

    /**
     * @brief free dynamically allocated memory inside SimulationResult.
     * @param result simulation result structure to clean up.
     */
    static void freeResult(SimulationResult& result);

    /**
     * @brief print simulation trajectory in strict tabular format to stdout.
     * @param result simulation result to display.
     * @param model_name name of the controlled plant.
     */
    static void printTable(const SimulationResult& result, const string& model_name);

    /**
     * @brief export simulation trajectory to a csv file.
     * @param result simulation result to export.
     * @param filename output csv file path.
     * @param model_name name of the controlled plant.
     * @return true on success, false if file could not be opened.
     */
    static bool exportCsv(const SimulationResult& result, const string& filename, const string& model_name);
};

#endif
