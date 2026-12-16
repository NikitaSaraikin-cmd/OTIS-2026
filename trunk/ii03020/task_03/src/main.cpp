/**
 * @file main.cpp
 * @brief entry point for closed-loop pid temperature control simulation.
 */

#include <array>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
#include "models.hpp"
#include "pid_controller.hpp"
#include "simulation.hpp"

using namespace std;

namespace {

struct AppConfig {
    int model_choice = 1;
    int mode_choice = 1;
    int steps = 50;
    double epsilon = 0.01;
    double setpoint = 25.0;
    double dt = 1.0;
    double kp = 0.9;
    double ki = 0.35;
    double kd = 0.08;
    double u_min = -100.0;
    double u_max = 100.0;
    bool anti_windup = true;
    double y0 = 0.0;
    double model_a = 0.8;
    double model_b = 0.5;
    double model_dt = 0.2;
    bool custom_a = false;
    bool custom_b = false;
    bool custom_model_dt = false;
    string out_file = "results.csv";
    bool batch = false;
    bool run_plot = false;
};

/**
 * @brief read a double value from stdin with a fallback default.
 * @param prompt text prompt shown to user.
 * @param default_val default value if input is empty or invalid.
 * @return parsed double or default_val.
 */
double readDouble(const string& prompt, double default_val) {
    cout << prompt << " [по умолчанию " << default_val << "]: ";
    if (string line; getline(cin, line) && !line.empty()) {
        stringstream ss(line);
        double val = 0.0;
        if (ss >> val) {
            return val;
        }
    }
    return default_val;
}

/**
 * @brief read an integer value from stdin with range validation.
 * @param prompt text prompt shown to user.
 * @param default_val default value.
 * @param min_val minimum allowed value.
 * @param max_val maximum allowed value.
 * @return validated integer.
 */
int readInt(const string& prompt, int default_val, int min_val, int max_val) {
    cout << prompt << " [по умолчанию " << default_val << "]: ";
    if (string line; getline(cin, line) && !line.empty()) {
        stringstream ss(line);
        int val = default_val;
        if (ss >> val && val >= min_val && val <= max_val) {
            return val;
        }
    }
    return default_val;
}

/**
 * @brief read a boolean option (1/0 or y/n) from stdin with a fallback default.
 * @param prompt text prompt shown to user.
 * @param default_val default boolean value.
 * @return parsed boolean or default_val.
 */
bool readBool(const string& prompt, bool default_val) {
    cout << prompt << " [1 - да, 0 - нет, по умолчанию " << (default_val ? "1" : "0") << "]: ";
    if (string line; getline(cin, line) && !line.empty()) {
        if (line == "1" || line == "y" || line == "Y") {
            return true;
        }
        if (line == "0" || line == "n" || line == "N") {
            return false;
        }
    }
    return default_val;
}

bool parseOptionWithValue(const string& arg, const string& val, AppConfig& cfg) {
    if (arg == "--model") { cfg.model_choice = stoi(val); return true; }
    if (arg == "--a") { cfg.model_a = stod(val); cfg.custom_a = true; return true; }
    if (arg == "--b") { cfg.model_b = stod(val); cfg.custom_b = true; return true; }
    if (arg == "--model-dt") { cfg.model_dt = stod(val); cfg.custom_model_dt = true; return true; }
    if (arg == "--mode") { cfg.mode_choice = stoi(val); return true; }
    if (arg == "--steps") { cfg.steps = stoi(val); return true; }
    if (arg == "--epsilon") { cfg.epsilon = stod(val); return true; }
    if (arg == "--setpoint") { cfg.setpoint = stod(val); return true; }
    if (arg == "--dt") { cfg.dt = stod(val); return true; }
    if (arg == "--kp") { cfg.kp = stod(val); return true; }
    if (arg == "--ki") { cfg.ki = stod(val); return true; }
    if (arg == "--kd") { cfg.kd = stod(val); return true; }
    if (arg == "--u-min") { cfg.u_min = stod(val); return true; }
    if (arg == "--u-max") { cfg.u_max = stod(val); return true; }
    if (arg == "--anti-windup") { cfg.anti_windup = (stoi(val) != 0); return true; }
    if (arg == "--y0") { cfg.y0 = stod(val); return true; }
    if (arg == "--out") { cfg.out_file = val; return true; }
    return false;
}

void parseCliArgs(int argc, char* argv[], AppConfig& cfg) {
    for (int i = 1; i < argc; ++i) {
        const string arg = argv[i];
        if (arg == "--batch") {
            cfg.batch = true;
            continue;
        }
        if (arg == "--plot") {
            cfg.run_plot = true;
            continue;
        }
        if (i + 1 < argc && parseOptionWithValue(arg, argv[i + 1], cfg)) {
            ++i;
        }
    }
}

void applyModelPresets(AppConfig& cfg) {
    if (cfg.model_choice == 2) {
        cfg.model_a = cfg.custom_a ? cfg.model_a : 0.7;
        cfg.model_b = cfg.custom_b ? cfg.model_b : 0.6;
        if (!cfg.batch) {
            cfg.setpoint = 1.2;
            cfg.kp = 1.2;
            cfg.ki = 0.5;
            cfg.kd = 0.05;
        }
        return;
    }
    if (cfg.model_choice == 3) {
        cfg.model_b = cfg.custom_b ? cfg.model_b : 0.8;
        cfg.model_dt = cfg.custom_model_dt ? cfg.model_dt : 0.2;
        if (!cfg.batch) {
            cfg.setpoint = 25.0;
            cfg.kp = 1.5;
            cfg.ki = 0.2;
            cfg.kd = 0.05;
            cfg.steps = 160;
        }
    }
}

void configureInteractive(AppConfig& cfg) {
    cout << "========================================================\n";
    cout << "  ЛР №3 (ОТИС): Дискретный ПИД-регулятор температуры\n";
    cout << "========================================================\n\n";

    cout << "1. Выбор объекта управления (модели ЛР №1, вариант 11):\n"
         << "   1) Model 1.1 — линейная дискретная: y[k+1] = a*y[k] + b*u[k]\n"
         << "   2) Model 2.5 — нелинейная дискретная: y[k+1] = a*y[k] + b*sign(u)*(1 - exp(-|u|))\n"
         << "   3) Model 3.9 — дифференциальное уравнение: dy/dt = b*tanh(u)\n";
    cfg.model_choice = readInt("Выберите модель (1-3)", 1, 1, 3);
    applyModelPresets(cfg);

    cout << "\n2. Параметры выбранной модели и начальные условия:\n";
    if (cfg.model_choice == 3) {
        cfg.model_b = readDouble("  Коэффициент b", cfg.model_b);
        cfg.model_dt = readDouble("  Шаг интегрирования модели dt_мод", cfg.model_dt);
    } else {
        cfg.model_a = readDouble("  Коэффициент инерции a", cfg.model_a);
        cfg.model_b = readDouble("  Коэффициент усиления b", cfg.model_b);
    }
    cfg.y0 = readDouble("  Начальная температура y0", 0.0);
    cfg.setpoint = readDouble("  Целевая температура (уставка) w", cfg.setpoint);

    cout << "\n3. Настройка ПИД-регулятора и ограничений актуатора:\n";
    cfg.kp = readDouble("  Пропорциональный коэффициент Kp", cfg.kp);
    cfg.ki = readDouble("  Интегральный коэффициент Ki", cfg.ki);
    cfg.kd = readDouble("  Дифференциальный коэффициент Kd", cfg.kd);
    cfg.dt = readDouble("  Шаг квантования регулятора dt (T0)", cfg.dt);
    cfg.u_min = readDouble("  Нижний предел управления u_min", cfg.u_min);
    cfg.u_max = readDouble("  Верхний предел управления u_max", cfg.u_max);
    cfg.anti_windup = readBool("  Включить защиту от интегрального насыщения (Anti-windup)", cfg.anti_windup);

    cout << "\n4. Выбор режима симуляции:\n"
         << "   1) Режим А — фиксированное количество шагов n\n"
         << "   2) Режим Б — до достижения установившегося режима |e| <= epsilon\n";
    cfg.mode_choice = readInt("Выберите режим (1-2)", 1, 1, 2);

    if (cfg.mode_choice == 1) {
        cfg.steps = readInt("  Количество шагов n", cfg.steps, 1, 10000);
    } else {
        cfg.epsilon = readDouble("  Допустимая ошибка epsilon", cfg.epsilon);
        cfg.steps = readInt("  Максимальный лимит шагов (предохранитель)", 500, 1, 10000);
    }
}

ModelType resolveModelType(int model_choice) {
    if (model_choice == 2) {
        return ModelType::NONLINEAR_2_5;
    }
    if (model_choice == 3) {
        return ModelType::DIFF_EQ_3_9;
    }
    return ModelType::LINEAR_1_1;
}

string findPlotScript(int argc, char* argv[]) {
    const array<const char*, 3> candidates = {"plot_results.py", "..\\plot_results.py", "..\\..\\plot_results.py"};
    for (const char* candidate : candidates) {
        ifstream f(candidate);
        if (f.good()) {
            return candidate;
        }
    }
    if (argc > 0 && argv[0] != nullptr) {
        const string exe_path = argv[0];
        const size_t pos = exe_path.find_last_of("\\/");
        if (pos != string::npos) {
            const string alt = exe_path.substr(0, pos + 1) + "..\\..\\plot_results.py";
            ifstream f(alt);
            if (f.good()) {
                return alt;
            }
        }
    }
    return "plot_results.py";
}

void launchPlotScript(int argc, char* argv[], const AppConfig& cfg) {
    const string script_path = findPlotScript(argc, argv);
    cout << "\nПостроение графика...\n";
    string cmd = "py -3 \"" + script_path + "\" --csv \"" + cfg.out_file + "\"";
    if (!cfg.batch) {
        cmd += " --show";
    }
    const int plot_rc = system(cmd.c_str());
    if (plot_rc != 0) {
        cerr << "Не удалось запустить plot_results.py (код " << plot_rc << ")\n";
    }
}

}  // namespace

/**
 * @brief program entry point supporting interactive and cli batch modes.
 * @param argc argument count.
 * @param argv argument vector.
 * @return exit status code.
 */
int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    AppConfig cfg;
    parseCliArgs(argc, argv, cfg);

    if (cfg.batch) {
        applyModelPresets(cfg);
    } else {
        configureInteractive(cfg);
        cfg.run_plot = true;
    }

    unique_ptr<Model> plant(
        createModel(resolveModelType(cfg.model_choice), cfg.model_a, cfg.model_b, cfg.model_dt, cfg.y0));
    PIDController pid(cfg.kp, cfg.ki, cfg.kd, cfg.dt, cfg.u_min, cfg.u_max, cfg.anti_windup);

    SimulationConfig config;
    config.mode = (cfg.mode_choice == 2) ? SimulationMode::STEADY_STATE : SimulationMode::FIXED_STEPS;
    config.steps = cfg.steps;
    config.epsilon = cfg.epsilon;
    config.setpoint = cfg.setpoint;
    config.dt = cfg.dt;

    Simulator::printSummary(config, plant.get(), pid, cfg.model_a, cfg.model_b, cfg.model_dt, cfg.y0);

    SimulationResult result = Simulator::run(plant.get(), pid, config);
    Simulator::printTable(result, plant->getName());

    if (config.mode == SimulationMode::STEADY_STATE) {
        cout << "Установившийся режим достигнут: " << (result.converged ? "ДА" : "НЕТ")
             << " (выполнено шагов: " << result.count << ")\n";
    }

    if (Simulator::exportCsv(result, cfg.out_file, plant->getName())) {
        cout << "Результаты сохранены в файл: " << cfg.out_file << "\n";
    } else {
        cerr << "Ошибка сохранения файла: " << cfg.out_file << "\n";
    }

    if (cfg.run_plot) {
        launchPlotScript(argc, argv, cfg);
    }

    Simulator::freeResult(result);

    if (!cfg.batch) {
        cout << "\nНажмите Enter для выхода...";
        string pause_line;
        getline(cin, pause_line);
    }

    return 0;
}