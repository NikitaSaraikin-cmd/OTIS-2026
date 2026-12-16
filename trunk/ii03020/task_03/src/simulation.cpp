/**
 * @file simulation.cpp
 * @brief implementation of closed-loop simulation engine and reporting.
 */

#include "simulation.hpp"
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>

void Simulator::printSummary(const SimulationConfig& config,
                             const Model* plant,
                             const PIDController& pid,
                             double model_a,
                             double model_b,
                             double model_dt,
                             double initial_y) {
    std::string model_name = (plant != nullptr) ? plant->getName() : "Unknown";
    std::string mode_str = (config.mode == SimulationMode::STEADY_STATE)
        ? "Режим Б (до достижения |e| <= epsilon)"
        : "Режим А (фиксированное число шагов n)";

    std::cout << "\n=== ПАРАМЕТРЫ СИМУЛЯЦИИ ===\n";
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "  Объект управления : " << model_name << "\n";
    if (model_name == "Model 3.9") {
        std::cout << "  Параметры модели  : b = " << model_b << ", dt_мод = " << model_dt << ", y0 = " << initial_y << "\n";
    } else {
        std::cout << "  Параметры модели  : a = " << model_a << ", b = " << model_b << ", y0 = " << initial_y << "\n";
    }
    std::cout << "  Режим симуляции   : " << mode_str << "\n";
    if (config.mode == SimulationMode::STEADY_STATE) {
        std::cout << "  Точность epsilon  : " << config.epsilon << " (лимит шагов: " << config.steps << ")\n";
    } else {
        std::cout << "  Число шагов n     : " << config.steps << "\n";
    }
    std::cout << "  Уставка w         : " << config.setpoint << "\n";
    std::cout << "  Коэффициенты ПИД  : Kp = " << pid.getKp()
              << ", Ki = " << pid.getKi()
              << ", Kd = " << pid.getKd() << "\n";
    std::cout << "  Шаг квантования   : dt = " << pid.getDt() << "\n";
    std::cout << "  Ограничения u     : [" << pid.getUMin() << ", " << pid.getUMax() << "]\n";
    std::cout << "  Anti-windup       : " << (pid.isAntiWindupEnabled() ? "ВКЛ" : "ВЫКЛ") << "\n";
    std::cout << "===========================\n";
}

SimulationResult Simulator::run(Model* plant, PIDController& pid, const SimulationConfig& config) {
    SimulationResult result;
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
    result.points.reserve(max_steps);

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

        result.points.push_back(pt);
        result.count++;

        if (config.mode == SimulationMode::STEADY_STATE && std::fabs(next_error) <= eps) {
            result.converged = true;
            break;
        }
    }

    return result;
}

void Simulator::freeResult(SimulationResult& result) {
    result.points.clear();
    result.count = 0;
    result.capacity = 0;
    result.converged = false;
}

static size_t utf8Length(const std::string& text) {
    size_t len = 0;
    for (char ch : text) {
        auto b = static_cast<std::byte>(static_cast<unsigned char>(ch));
        if ((b & std::byte{0xC0}) != std::byte{0x80}) {
            ++len;
        }
    }
    return len;
}

static std::string formatFixed(double val) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(4) << val;
    return ss.str();
}

void Simulator::printTable(const SimulationResult& result, const std::string& model_name) {
    const int cols = 6;
    const std::array<std::string, 6> headers = {
        "Шаг", "Время", "Уставка", "Температура", "Управление", "Ошибка"
    };

    std::vector<size_t> widths(cols);
    for (int c = 0; c < cols; ++c) {
        widths[c] = utf8Length(headers[c]);
    }

    std::vector<std::array<std::string, 6>> rows;
    rows.reserve(result.points.size());
    for (const auto& p : result.points) {
        std::array<std::string, 6> row = {
            std::to_string(p.step),
            formatFixed(p.time),
            formatFixed(p.setpoint),
            formatFixed(p.output),
            formatFixed(p.control),
            formatFixed(p.error)
        };
        for (int c = 0; c < cols; ++c) {
            size_t len = utf8Length(row[c]);
            if (len > widths[c]) {
                widths[c] = len;
            }
        }
        rows.push_back(std::move(row));
    }

    std::cout << "\nРезультаты симуляции (" << model_name << "):\n";

    auto printBorder = [&]() {
        std::cout << "+";
        for (size_t w : widths) {
            std::cout << std::string(w + 2, '-') << "+";
        }
        std::cout << "\n";
    };

    auto printRow = [&](const std::array<std::string, 6>& row_cells, bool is_header) {
        std::cout << "|";
        for (int c = 0; c < cols; ++c) {
            size_t vis = utf8Length(row_cells[c]);
            size_t pad = widths[c] - vis;
            std::cout << " ";
            if (is_header || c == 0) {
                std::cout << row_cells[c] << std::string(pad, ' ');
            } else {
                std::cout << std::string(pad, ' ') << row_cells[c];
            }
            std::cout << " |";
        }
        std::cout << "\n";
    };

    printBorder();
    printRow(headers, true);
    printBorder();
    for (const auto& row : rows) {
        printRow(row, false);
    }
    printBorder();
}

bool Simulator::exportCsv(const SimulationResult& result, const std::string& filename, const std::string& model_name) {
    if (filename.empty() || filename.find("..") != std::string::npos) {
        return false;
    }
    std::string safe_path;
    safe_path.reserve(filename.size());
    for (size_t i = 0; i < filename.size(); ++i) {
        const char ch = filename[i];
        const auto uch = static_cast<unsigned char>(ch);
        const bool is_drive_colon = (i == 1 && ch == ':' && std::isalpha(static_cast<unsigned char>(filename[0])));
        if (std::isalnum(uch) || ch == '_' || ch == '-' || ch == '.' || ch == '/' || ch == '\\' || is_drive_colon) {
            safe_path.push_back(ch);
        }
    }
    if (safe_path.empty()) {
        return false;
    }

    std::error_code ec;
    const std::filesystem::path fs_path(safe_path);
    if (fs_path.has_parent_path() && !fs_path.parent_path().empty()) {
        std::filesystem::create_directories(fs_path.parent_path(), ec);
    }

    std::ofstream out(fs_path);
    if (!out.is_open()) {
        return false;
    }

    out << "step,time,setpoint,output,control,error,model_name\n";
    out << std::fixed << std::setprecision(6);
    for (const auto& p : result.points) {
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