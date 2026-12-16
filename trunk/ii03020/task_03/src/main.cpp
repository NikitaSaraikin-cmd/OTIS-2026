/**
 * @file main.cpp
 * @brief entry point for closed-loop pid temperature control simulation.
 */

#include <array>
#include <cctype>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#ifdef _WIN32
#include <windows.h>
#endif
#include "models.hpp"
#include "pid_controller.hpp"
#include "simulation.hpp"

using namespace std;

namespace {

struct ModelParams {
    int choice = 1;
    double y0 = 0.0;
    double a = 0.8;
    double b = 0.5;
    double dt = 0.2;
    bool custom_a = false;
    bool custom_b = false;
    bool custom_dt = false;
};

struct PidParams {
    double kp = 0.9;
    double ki = 0.35;
    double kd = 0.08;
    double dt = 1.0;
    double u_min = -100.0;
    double u_max = 100.0;
    bool anti_windup = true;
};

struct SimParams {
    int mode_choice = 1;
    int steps = 50;
    double epsilon = 0.01;
    double setpoint = 25.0;
};

struct AppConfig {
    ModelParams model;
    PidParams pid;
    SimParams sim;
    string out_file = "results.csv";
    bool batch = false;
    bool run_plot = false;
};

string sanitizeFilePath(string_view raw) {
    if (raw.empty() || raw.find("..") != string_view::npos) {
        return "results.csv";
    }
    string clean;
    clean.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i) {
        const char ch = raw[i];
        const auto uch = static_cast<unsigned char>(ch);
        const bool is_drive_colon = (i == 1 && ch == ':' && isalpha(static_cast<unsigned char>(raw[0])));
        if (isalnum(uch) || ch == '_' || ch == '-' || ch == '.' || ch == '/' || ch == '\\' || is_drive_colon) {
            clean.push_back(ch);
        }
    }
    return clean.empty() ? "results.csv" : clean;
}

double readDouble(string_view prompt, double default_val) {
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

int readInt(string_view prompt, int default_val, int min_val, int max_val) {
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

bool readBool(string_view prompt, bool default_val) {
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

bool parseOptionWithValue(string_view arg, const string& val, AppConfig& cfg) {
    if (arg == "--model") { cfg.model.choice = stoi(val); return true; }
    if (arg == "--a") { cfg.model.a = stod(val); cfg.model.custom_a = true; return true; }
    if (arg == "--b") { cfg.model.b = stod(val); cfg.model.custom_b = true; return true; }
    if (arg == "--model-dt") { cfg.model.dt = stod(val); cfg.model.custom_dt = true; return true; }
    if (arg == "--mode") { cfg.sim.mode_choice = stoi(val); return true; }
    if (arg == "--steps") { cfg.sim.steps = stoi(val); return true; }
    if (arg == "--epsilon") { cfg.sim.epsilon = stod(val); return true; }
    if (arg == "--setpoint") { cfg.sim.setpoint = stod(val); return true; }
    if (arg == "--dt") { cfg.pid.dt = stod(val); return true; }
    if (arg == "--kp") { cfg.pid.kp = stod(val); return true; }
    if (arg == "--ki") { cfg.pid.ki = stod(val); return true; }
    if (arg == "--kd") { cfg.pid.kd = stod(val); return true; }
    if (arg == "--u-min") { cfg.pid.u_min = stod(val); return true; }
    if (arg == "--u-max") { cfg.pid.u_max = stod(val); return true; }
    if (arg == "--anti-windup") { cfg.pid.anti_windup = (stoi(val) != 0); return true; }
    if (arg == "--y0") { cfg.model.y0 = stod(val); return true; }
    if (arg == "--out") { cfg.out_file = sanitizeFilePath(val); return true; }
    return false;
}

void parseCliArgs(int argc, char* argv[], AppConfig& cfg) {
    int i = 1;
    while (i < argc) {
        const string_view arg = argv[i];
        if (arg == "--batch") {
            cfg.batch = true;
            ++i;
            continue;
        }
        if (arg == "--plot") {
            cfg.run_plot = true;
            ++i;
            continue;
        }
        if (i + 1 < argc && parseOptionWithValue(arg, argv[i + 1], cfg)) {
            i += 2;
        } else {
            ++i;
        }
    }
}

void applyModelPresets(AppConfig& cfg) {
    if (cfg.model.choice == 2) {
        cfg.model.a = cfg.model.custom_a ? cfg.model.a : 0.7;
        cfg.model.b = cfg.model.custom_b ? cfg.model.b : 0.6;
        if (!cfg.batch) {
            cfg.sim.setpoint = 1.2;
            cfg.pid.kp = 1.2;
            cfg.pid.ki = 0.5;
            cfg.pid.kd = 0.05;
        }
        return;
    }
    if (cfg.model.choice == 3) {
        cfg.model.b = cfg.model.custom_b ? cfg.model.b : 0.8;
        cfg.model.dt = cfg.model.custom_dt ? cfg.model.dt : 0.2;
        if (!cfg.batch) {
            cfg.sim.setpoint = 25.0;
            cfg.pid.kp = 1.5;
            cfg.pid.ki = 0.2;
            cfg.pid.kd = 0.05;
            cfg.sim.steps = 160;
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
    cfg.model.choice = readInt("Выберите модель (1-3)", 1, 1, 3);
    applyModelPresets(cfg);

    cout << "\n2. Параметры выбранной модели и начальные условия:\n";
    if (cfg.model.choice == 3) {
        cfg.model.b = readDouble("  Коэффициент b", cfg.model.b);
        cfg.model.dt = readDouble("  Шаг интегрирования модели dt_мод", cfg.model.dt);
    } else {
        cfg.model.a = readDouble("  Коэффициент инерции a", cfg.model.a);
        cfg.model.b = readDouble("  Коэффициент усиления b", cfg.model.b);
    }
    cfg.model.y0 = readDouble("  Начальная температура y0", 0.0);
    cfg.sim.setpoint = readDouble("  Целевая температура (уставка) w", cfg.sim.setpoint);

    cout << "\n3. Настройка ПИД-регулятора и ограничений актуатора:\n";
    cfg.pid.kp = readDouble("  Пропорциональный коэффициент Kp", cfg.pid.kp);
    cfg.pid.ki = readDouble("  Интегральный коэффициент Ki", cfg.pid.ki);
    cfg.pid.kd = readDouble("  Дифференциальный коэффициент Kd", cfg.pid.kd);
    cfg.pid.dt = readDouble("  Шаг квантования регулятора dt (T0)", cfg.pid.dt);
    cfg.pid.u_min = readDouble("  Нижний предел управления u_min", cfg.pid.u_min);
    cfg.pid.u_max = readDouble("  Верхний предел управления u_max", cfg.pid.u_max);
    cfg.pid.anti_windup = readBool("  Включить защиту от интегрального насыщения (Anti-windup)", cfg.pid.anti_windup);

    cout << "\n4. Выбор режима симуляции:\n"
         << "   1) Режим А — фиксированное количество шагов n\n"
         << "   2) Режим Б — до достижения установившегося режима |e| <= epsilon\n";
    cfg.sim.mode_choice = readInt("Выберите режим (1-2)", 1, 1, 2);

    if (cfg.sim.mode_choice == 1) {
        cfg.sim.steps = readInt("  Количество шагов n", cfg.sim.steps, 1, 10000);
    } else {
        cfg.sim.epsilon = readDouble("  Допустимая ошибка epsilon", cfg.sim.epsilon);
        cfg.sim.steps = readInt("  Максимальный лимит шагов (предохранитель)", 500, 1, 10000);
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

string findPlotScript() {
    const array<const char*, 3> candidates = {"plot_results.py", "..\\plot_results.py", "..\\..\\plot_results.py"};
    for (const char* candidate : candidates) {
        ifstream f(candidate);
        if (f.good()) {
            return candidate;
        }
    }
    return "plot_results.py";
}

void launchPlotScript(bool interactive_show) {
    const string script_path = findPlotScript();
    cout << "\nПостроение графика...\n";
#ifdef _WIN32
    string cmd = "py -3 \"" + script_path + "\" --csv \"plot_temp.csv\"";
    if (interactive_show) {
        cmd += " --show";
    }
    STARTUPINFOA si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (CreateProcessA(nullptr, cmd.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD exit_code = 0;
        GetExitCodeProcess(pi.hProcess, &exit_code);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
        if (exit_code != 0) {
            cerr << "Не удалось запустить plot_results.py (код " << exit_code << ")\n";
        }
    } else {
        cerr << "Не удалось запустить процесс Python\n";
    }
#else
    (void)script_path;
    (void)interactive_show;
    cout << "Для построения графика выполните: python3 plot_results.py --csv plot_temp.csv\n";
#endif
}

}  // namespace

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
        createModel(resolveModelType(cfg.model.choice), cfg.model.a, cfg.model.b, cfg.model.dt, cfg.model.y0));
    PIDController pid(cfg.pid.kp, cfg.pid.ki, cfg.pid.kd, cfg.pid.dt, cfg.pid.u_min, cfg.pid.u_max, cfg.pid.anti_windup);

    SimulationConfig config;
    config.mode = (cfg.sim.mode_choice == 2) ? SimulationMode::STEADY_STATE : SimulationMode::FIXED_STEPS;
    config.steps = cfg.sim.steps;
    config.epsilon = cfg.sim.epsilon;
    config.setpoint = cfg.sim.setpoint;
    config.dt = cfg.pid.dt;

    Simulator::printSummary(config, plant.get(), pid, cfg.model.a, cfg.model.b, cfg.model.dt, cfg.model.y0);

    SimulationResult result = Simulator::run(plant.get(), pid, config);
    Simulator::printTable(result, plant->getName());

    if (config.mode == SimulationMode::STEADY_STATE) {
        cout << "Установившийся режим достигнут: " << (result.converged ? "ДА" : "НЕТ")
             << " (выполнено шагов: " << result.count << ")\n";
    }

    if (const string safe_out = sanitizeFilePath(cfg.out_file);
        Simulator::exportCsv(result, safe_out, plant->getName())) {
        cout << "Результаты успешно сохранены в CSV-файл.\n";
    } else {
        cerr << "Ошибка сохранения CSV-файла.\n";
    }

    if (cfg.run_plot) {
        if (Simulator::exportCsv(result, "plot_temp.csv", plant->getName())) {
            launchPlotScript(!cfg.batch);
        }
    }

    Simulator::freeResult(result);

    if (!cfg.batch) {
        cout << "\nНажмите Enter для выхода...";
        string pause_line;
        getline(cin, pause_line);
    }

    return 0;
}