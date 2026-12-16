/**
 * @file simulation.cpp
 * @brief implementation of closed-loop simulation engine and reporting.
 */

#include "simulation.hpp"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

using namespace std;

void Simulator::printSummary(const SimulationConfig& config,
                             const Model* plant,
                             const PIDController& pid,
                             double model_a,
                             double model_b,
                             double model_dt,
                             double initial_y) {
    string model_name = (plant != nullptr) ? plant->getName() : "Unknown";
    string mode_str = (config.mode == SimulationMode::STEADY_STATE)
        ? "Режим Б (до достижения |e| <= epsilon)"
        : "Режим А (фиксированное число шагов n)";

    cout << "\n=== ПАРАМЕТРЫ СИМУЛЯЦИИ ===\n";
    cout << fixed << setprecision(4);
    cout << "  Объект управления : " << model_name << "\n";
    if (model_name == "Model 3.9") {
        cout << "  Параметры модели  : b = " << model_b << ", dt_мод = " << model_dt << ", y0 = " << initial_y << "\n";
    } else {
        cout << "  Параметры модели  : a = " << model_a << ", b = " << model_b << ", y0 = " << initial_y << "\n";
    }
    cout << "  Режим симуляции   : " << mode_str << "\n";
    if (config.mode == SimulationMode::STEADY_STATE) {
        cout << "  Точность epsilon  : " << config.epsilon << " (лимит шагов: " << config.steps << ")\n";
    } else {
        cout << "  Число шагов n     : " << config.steps << "\n";
    }
    cout << "  Уставка w         : " << config.setpoint << "\n";
    cout << "  Коэффициенты ПИД  : Kp = " << pid.getKp()
         << ", Ki = " << pid.getKi()
         << ", Kd = " << pid.getKd() << "\n";
    cout << "  Шаг квантования   : dt = " << pid.getDt() << "\n";
    cout << "  Ограничения u     : [" << pid.getUMin() << ", " << pid.getUMax() << "]\n";
    cout << "  Anti-windup       : " << (pid.isAntiWindupEnabled() ? "ВКЛ" : "ВЫКЛ") << "\n";
    cout << "===========================\n";
}

SimulationResult Simulator::run(Model* plant, PIDController& pid, const SimulationConfig& config) {
    SimulationResult result;
    result.points = nullptr;
    result.count = 0;
    result.capacity = 0;
    result.converged = false;

    if (plant == nullptr || config.steps <= 0) {
        return result;
    }

    int max_steps = config.steps;
    double dt = config.dt > 0.0 ? config.dt : 1.0;
    double eps = config.epsilon >= 0.0 ? config.epsilon : 0.01;

    result.capacity = max_steps;
    result.points = new SimulationPoint[max_steps];

    for (int k = 0; k < max_steps; ++k) {
        double y_curr = plant->getY();
        double u = pid.compute(config.setpoint, y_curr);
        double y_next = plant->step(u);
        double next_error = config.setpoint - y_next;

        SimulationPoint pt;
        pt.step = k;
        pt.time = k * dt;
        pt.setpoint = config.setpoint;
        pt.output = y_next;
        pt.control = u;
        pt.error = next_error;

        result.points[result.count] = pt;
        result.count++;

        if (config.mode == SimulationMode::STEADY_STATE && fabs(next_error) <= eps) {
            result.converged = true;
            break;
        }
    }

    return result;
}

void Simulator::freeResult(SimulationResult& result) {
    if (result.points != nullptr) {
        delete[] result.points;
        result.points = nullptr;
    }
    result.count = 0;
    result.capacity = 0;
    result.converged = false;
}

static size_t utf8Length(const string& text) {
    size_t len = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0xC0) != 0x80) {
            ++len;
        }
    }
    return len;
}

static string formatFixed(double val) {
    ostringstream ss;
    ss << fixed << setprecision(4) << val;
    return ss.str();
}

void Simulator::printTable(const SimulationResult& result, const string& model_name) {
    const int cols = 6;
    const string headers[6] = {
        "Шаг", "Время", "Уставка", "Температура", "Управление", "Ошибка"
    };

    size_t* widths = new size_t[cols];
    for (int c = 0; c < cols; ++c) {
        widths[c] = utf8Length(headers[c]);
    }

    string* cells = new string[result.count * cols];
    for (int i = 0; i < result.count; ++i) {
        const SimulationPoint& p = result.points[i];
        int base = i * cols;
        cells[base + 0] = to_string(p.step);
        cells[base + 1] = formatFixed(p.time);
        cells[base + 2] = formatFixed(p.setpoint);
        cells[base + 3] = formatFixed(p.output);
        cells[base + 4] = formatFixed(p.control);
        cells[base + 5] = formatFixed(p.error);

        for (int c = 0; c < cols; ++c) {
            size_t len = utf8Length(cells[base + c]);
            if (len > widths[c]) {
                widths[c] = len;
            }
        }
    }

    cout << "\nРезультаты симуляции (" << model_name << "):\n";

    // print horizontal border
    auto printBorder = [&]() {
        cout << "+";
        for (int c = 0; c < cols; ++c) {
            cout << string(widths[c] + 2, '-') << "+";
        }
        cout << "\n";
    };

    auto printRow = [&](const string* row_cells, bool is_header) {
        cout << "|";
        for (int c = 0; c < cols; ++c) {
            size_t vis = utf8Length(row_cells[c]);
            size_t pad = widths[c] - vis;
            cout << " ";
            if (is_header || c == 0) {
                cout << row_cells[c] << string(pad, ' ');
            } else {
                cout << string(pad, ' ') << row_cells[c];
            }
            cout << " |";
        }
        cout << "\n";
    };

    printBorder();
    printRow(headers, true);
    printBorder();
    for (int i = 0; i < result.count; ++i) {
        printRow(&cells[i * cols], false);
    }
    printBorder();

    delete[] cells;
    delete[] widths;
}

bool Simulator::exportCsv(const SimulationResult& result, const string& filename, const string& model_name) {
    ofstream out(filename);
    if (!out.is_open()) {
        return false;
    }

    out << "step,time,setpoint,output,control,error,model_name\n";
    out << fixed << setprecision(6);
    for (int i = 0; i < result.count; ++i) {
        const SimulationPoint& p = result.points[i];
        out << p.step << ","
            << p.time << ","
            << p.setpoint << ","
            << p.output << ","
            << p.control << ","
            << p.error << ","
            << model_name << "\n";
    }

    out.close();
    return true;
}
