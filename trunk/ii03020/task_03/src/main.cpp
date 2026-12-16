/**
 * @file main.cpp
 * @brief entry point for closed-loop pid temperature control simulation.
 */

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
#include "models.hpp"
#include "pid_controller.hpp"
#include "simulation.hpp"

using namespace std;

/**
 * @brief read a double value from stdin with a fallback default.
 * @param prompt text prompt shown to user.
 * @param default_val default value if input is empty or invalid.
 * @return parsed double or default_val.
 */
double readDouble(const string& prompt, double default_val) {
    cout << prompt << " [по умолчанию " << default_val << "]: ";
    string line;
    if (getline(cin, line) && !line.empty()) {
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
    string line;
    if (getline(cin, line) && !line.empty()) {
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
    string line;
    if (getline(cin, line) && !line.empty()) {
        if (line == "1" || line == "y" || line == "Y") {
            return true;
        }
        if (line == "0" || line == "n" || line == "N") {
            return false;
        }
    }
    return default_val;
}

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

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--batch") {
            batch = true;
        } else if (arg == "--plot") {
            run_plot = true;
        } else if (arg == "--model" && i + 1 < argc) {
            model_choice = stoi(argv[++i]);
        } else if (arg == "--a" && i + 1 < argc) {
            model_a = stod(argv[++i]);
            custom_a = true;
        } else if (arg == "--b" && i + 1 < argc) {
            model_b = stod(argv[++i]);
            custom_b = true;
        } else if (arg == "--model-dt" && i + 1 < argc) {
            model_dt = stod(argv[++i]);
            custom_model_dt = true;
        } else if (arg == "--mode" && i + 1 < argc) {
            mode_choice = stoi(argv[++i]);
        } else if (arg == "--steps" && i + 1 < argc) {
            steps = stoi(argv[++i]);
        } else if (arg == "--epsilon" && i + 1 < argc) {
            epsilon = stod(argv[++i]);
        } else if (arg == "--setpoint" && i + 1 < argc) {
            setpoint = stod(argv[++i]);
        } else if (arg == "--dt" && i + 1 < argc) {
            dt = stod(argv[++i]);
        } else if (arg == "--kp" && i + 1 < argc) {
            kp = stod(argv[++i]);
        } else if (arg == "--ki" && i + 1 < argc) {
            ki = stod(argv[++i]);
        } else if (arg == "--kd" && i + 1 < argc) {
            kd = stod(argv[++i]);
        } else if (arg == "--u-min" && i + 1 < argc) {
            u_min = stod(argv[++i]);
        } else if (arg == "--u-max" && i + 1 < argc) {
            u_max = stod(argv[++i]);
        } else if (arg == "--anti-windup" && i + 1 < argc) {
            anti_windup = (stoi(argv[++i]) != 0);
        } else if (arg == "--y0" && i + 1 < argc) {
            y0 = stod(argv[++i]);
        } else if (arg == "--out" && i + 1 < argc) {
            out_file = argv[++i];
        }
    }

    if (!batch) {
        cout << "========================================================\n";
        cout << "  ЛР №3 (ОТИС): Дискретный ПИД-регулятор температуры\n";
        cout << "========================================================\n\n";

        cout << "1. Выбор объекта управления (модели ЛР №1, вариант 11):\n"
             << "   1) Model 1.1 — линейная дискретная: y[k+1] = a*y[k] + b*u[k]\n"
             << "   2) Model 2.5 — нелинейная дискретная: y[k+1] = a*y[k] + b*sign(u)*(1 - exp(-|u|))\n"
             << "   3) Model 3.9 — дифференциальное уравнение: dy/dt = b*tanh(u)\n";
        model_choice = readInt("Выберите модель (1-3)", 1, 1, 3);

        if (model_choice == 2) {
            model_a = 0.7;
            model_b = 0.6;
            setpoint = 1.2;
            kp = 1.2;
            ki = 0.5;
            kd = 0.05;
        } else if (model_choice == 3) {
            model_b = 0.8;
            model_dt = 0.2;
            setpoint = 25.0;
            kp = 1.5;
            ki = 0.2;
            kd = 0.05;
            steps = 160;
        }

        cout << "\n2. Параметры выбранной модели и начальные условия:\n";
        if (model_choice == 3) {
            model_b = readDouble("  Коэффициент b", model_b);
            model_dt = readDouble("  Шаг интегрирования модели dt_мод", model_dt);
        } else {
            model_a = readDouble("  Коэффициент инерции a", model_a);
            model_b = readDouble("  Коэффициент усиления b", model_b);
        }
        y0 = readDouble("  Начальная температура y0", 0.0);
        setpoint = readDouble("  Целевая температура (уставка) w", setpoint);

        cout << "\n3. Настройка ПИД-регулятора и ограничений актуатора:\n";
        kp = readDouble("  Пропорциональный коэффициент Kp", kp);
        ki = readDouble("  Интегральный коэффициент Ki", ki);
        kd = readDouble("  Дифференциальный коэффициент Kd", kd);
        dt = readDouble("  Шаг квантования регулятора dt (T0)", dt);
        u_min = readDouble("  Нижний предел управления u_min", u_min);
        u_max = readDouble("  Верхний предел управления u_max", u_max);
        anti_windup = readBool("  Включить защиту от интегрального насыщения (Anti-windup)", anti_windup);

        cout << "\n4. Выбор режима симуляции:\n"
             << "   1) Режим А — фиксированное количество шагов n\n"
             << "   2) Режим Б — до достижения установившегося режима |e| <= epsilon\n";
        mode_choice = readInt("Выберите режим (1-2)", 1, 1, 2);

        if (mode_choice == 1) {
            steps = readInt("  Количество шагов n", steps, 1, 10000);
        } else {
            epsilon = readDouble("  Допустимая ошибка epsilon", epsilon);
            steps = readInt("  Максимальный лимит шагов (предохранитель)", 500, 1, 10000);
        }
    } else {
        // apply model-specific defaults in batch mode if not overridden
        if (model_choice == 2) {
            if (!custom_a) { model_a = 0.7; }
            if (!custom_b) { model_b = 0.6; }
        } else if (model_choice == 3) {
            if (!custom_b) { model_b = 0.8; }
            if (!custom_model_dt) { model_dt = 0.2; }
        }
    }

    ModelType mtype = ModelType::LINEAR_1_1;
    if (model_choice == 2) {
        mtype = ModelType::NONLINEAR_2_5;
    } else if (model_choice == 3) {
        mtype = ModelType::DIFF_EQ_3_9;
    }

    Model* plant = createModel(mtype, model_a, model_b, model_dt, y0);
    PIDController pid(kp, ki, kd, dt, u_min, u_max, anti_windup);

    SimulationConfig config;
    config.mode = (mode_choice == 2) ? SimulationMode::STEADY_STATE : SimulationMode::FIXED_STEPS;
    config.steps = steps;
    config.epsilon = epsilon;
    config.setpoint = setpoint;
    config.dt = dt;

    Simulator::printSummary(config, plant, pid, model_a, model_b, model_dt, y0);

    SimulationResult result = Simulator::run(plant, pid, config);
    Simulator::printTable(result, plant->getName());

    if (config.mode == SimulationMode::STEADY_STATE) {
        cout << "Установившийся режим достигнут: " << (result.converged ? "ДА" : "НЕТ")
             << " (выполнено шагов: " << result.count << ")\n";
    }

    if (Simulator::exportCsv(result, out_file, plant->getName())) {
        cout << "Результаты сохранены в файл: " << out_file << "\n";
    } else {
        cerr << "Ошибка сохранения файла: " << out_file << "\n";
    }

    if (!batch) {
        run_plot = true;
    }
    if (run_plot) {
        string script_path;
        const char* candidates[3] = {"plot_results.py", "..\\plot_results.py", "..\\..\\plot_results.py"};
        for (int i = 0; i < 3; ++i) {
            ifstream f(candidates[i]);
            if (f.good()) {
                script_path = candidates[i];
                break;
            }
        }
        if (script_path.empty() && argc > 0 && argv[0] != nullptr) {
            string exe_path = argv[0];
            size_t pos = exe_path.find_last_of("\\/");
            if (pos != string::npos) {
                string alt = exe_path.substr(0, pos + 1) + "..\\..\\plot_results.py";
                ifstream f(alt);
                if (f.good()) {
                    script_path = alt;
                }
            }
        }
        if (script_path.empty()) {
            script_path = "plot_results.py";
        }
        cout << "\nПостроение графика...\n";
        string cmd = "py -3 \"" + script_path + "\" --csv \"" + out_file + "\"";
        if (!batch) {
            cmd += " --show";
        }
        int plot_rc = system(cmd.c_str());
        if (plot_rc != 0) {
            cerr << "Не удалось запустить plot_results.py (код " << plot_rc << ")\n";
        }
    }

    Simulator::freeResult(result);
    delete plant;

    if (!batch) {
        cout << "\nНажмите Enter для выхода...";
        string pause_line;
        getline(cin, pause_line);
    }

    return 0;
}
