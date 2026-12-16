import argparse
import csv
import os
import subprocess
import sys
import matplotlib.pyplot as plt


def read_csv(path):
    steps, times, setpoints, outputs, controls, errors = [], [], [], [], [], []
    with open(path, "r", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            steps.append(int(row["step"]))
            times.append(float(row["time"]))
            setpoints.append(float(row["setpoint"]))
            outputs.append(float(row["output"]))
            controls.append(float(row["control"]))
            errors.append(float(row["error"]))
    return steps, times, setpoints, outputs, controls, errors


def print_error_stats(times, errors):
    if not errors:
        return
    max_abs_err = max(abs(e) for e in errors)
    final_err = errors[-1]
    final_t = times[-1]
    print(
        f"Ошибка e(t): старт = {errors[0]:.4f}, "
        f"конец (t={final_t:.2f}) = {final_err:.4f}, "
        f"max |e| = {max_abs_err:.4f}"
    )


def run_sim(exe_path, model, mode, steps, setpoint, kp, ki, kd, out_csv, epsilon=0.01):
    cmd = [
        exe_path,
        "--batch",
        "--model", str(model),
        "--mode", str(mode),
        "--steps", str(steps),
        "--setpoint", str(setpoint),
        "--kp", str(kp),
        "--ki", str(ki),
        "--kd", str(kd),
        "--epsilon", str(epsilon),
        "--out", out_csv,
    ]
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
    return read_csv(out_csv)


def plot_tuning_comparison(exe_path, img_dir, tmp_dir):
    configs = [
        ("P (Kp=0.9, Ki=0, Kd=0)", 0.9, 0.0, 0.0, "--"),
        ("PI (Kp=0.9, Ki=0.35, Kd=0)", 0.9, 0.35, 0.0, "-."),
        ("PID (Kp=0.9, Ki=0.35, Kd=0.08)", 0.9, 0.35, 0.08, "-"),
    ]
    fig, ax = plt.subplots(figsize=(10, 6))
    for label, kp, ki, kd, ls in configs:
        csv_path = os.path.join(tmp_dir, f"tune_{kp}_{ki}_{kd}.csv")
        steps, _, _, y, _, e = run_sim(exe_path, 1, 1, 45, 25.0, kp, ki, kd, csv_path)
        ax.plot(steps, y, linestyle=ls, linewidth=2, label=f"y(t) {label}")
        ax.plot(steps, e, linestyle=":", linewidth=1.3, label=f"e(t) {label}")

    ax.axhline(25.0, color="black", linestyle="--", linewidth=1.3, label="Уставка w = 25.0")
    ax.axhline(0.0, color="gray", linestyle="-", linewidth=0.8, alpha=0.6)
    ax.set_xlabel("Шаг k")
    ax.set_ylabel("Значение (температура / ошибка)")
    ax.set_title("Model 1.1: Совмещённые графики y(t) и ошибки e(t) при настройке ПИД")
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8, ncol=2)

    plt.tight_layout()
    plt.savefig(os.path.join(img_dir, "pid_tuning_comparison.png"), dpi=150)
    plt.close(fig)


def plot_model_setpoints(exe_path, model_id, title, setpoints, steps, kp, ki, kd, out_png, img_dir, tmp_dir):
    fig, ax = plt.subplots(figsize=(10, 6))
    for w in setpoints:
        csv_path = os.path.join(tmp_dir, f"m{model_id}_w{w}.csv")
        st, _, _, y, u, e = run_sim(exe_path, model_id, 1, steps, w, kp, ki, kd, csv_path)
        line = ax.plot(st, y, linewidth=2, label=f"y(t), w={w}")
        color = line[0].get_color()
        ax.axhline(w, color=color, linestyle="--", linewidth=1.0, alpha=0.6)
        ax.plot(st, u, color=color, linestyle="-.", linewidth=1.3, alpha=0.85, label=f"u(t), w={w}")
        ax.plot(st, e, color=color, linestyle=":", linewidth=1.5, label=f"e(t), w={w}")

    ax.axhline(0.0, color="black", linestyle="-", linewidth=0.8, alpha=0.5)
    ax.set_xlabel("Шаг k")
    ax.set_ylabel("Величины y(t), u(t), e(t)")
    ax.set_title(title)
    ax.grid(True, alpha=0.3)
    ax.legend(fontsize=8, ncol=3)

    plt.tight_layout()
    plt.savefig(os.path.join(img_dir, out_png), dpi=150)
    plt.close(fig)


def plot_single_csv(csv_path, out_png, show=False):
    if not os.path.exists(csv_path):
        print("Error: CSV file not found:", csv_path)
        sys.exit(1)

    steps, times, setpoints, outputs, controls, errors = read_csv(csv_path)
    if not steps:
        print("Error: CSV file is empty:", csv_path)
        sys.exit(1)

    model_name = "Plant"
    with open(csv_path, "r", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            if "model_name" in row and row["model_name"]:
                model_name = row["model_name"]
            break

    print_error_stats(times, errors)

    fig, ax = plt.subplots(figsize=(10, 6.5))
    ax.plot(times, setpoints, linestyle="--", color="black", linewidth=1.5, label="Уставка w(t)")
    ax.plot(times, outputs, color="tab:blue", linewidth=2.2, label=f"Температура y(t) [{model_name}]")
    ax.plot(times, controls, color="tab:red", linewidth=1.8, label="Управление u(t)")
    ax.plot(times, errors, color="tab:green", linestyle="-.", linewidth=1.8, label="Ошибка e(t) = w(t) - y(t)")
    ax.axhline(0.0, color="gray", linestyle=":", linewidth=1.0)

    ax.set_title(f"Совмещённый переходный процесс [{model_name}]")
    ax.set_xlabel("Время t")
    ax.set_ylabel("Значение")
    ax.grid(True, alpha=0.3)
    ax.legend()

    plt.tight_layout()
    plt.savefig(out_png, dpi=150)
    print("График сохранён в", out_png)
    if show:
        plt.show()
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description="Plot PID simulation results")
    parser.add_argument("--csv", help="Path to single simulation CSV file to plot")
    parser.add_argument("--show", action="store_true", help="Display plot window interactively")
    args = parser.parse_args()

    base_dir = os.path.dirname(os.path.abspath(__file__))
    img_dir = os.path.join(base_dir, "doc", "img")
    os.makedirs(img_dir, exist_ok=True)

    if args.csv:
        out_png = os.path.join(os.path.dirname(os.path.abspath(args.csv)), "pid_plot.png")
        plot_single_csv(args.csv, out_png, show=args.show)
        return

    tmp_dir = os.path.join(base_dir, "build", "plot_tmp")
    os.makedirs(tmp_dir, exist_ok=True)

    exe_path = os.path.join(base_dir, "build", "src", "ii03020_task_03_app.exe")
    if not os.path.exists(exe_path):
        exe_path = os.path.join(base_dir, "build", "src", "ii03020_task_03_app")
    if not os.path.exists(exe_path):
        print("Error: compiled executable not found at", exe_path)
        sys.exit(1)

    plot_tuning_comparison(exe_path, img_dir, tmp_dir)
    plot_model_setpoints(exe_path, 1, "Model 1.1: y(t), u(t), e(t) at Different Setpoints", [15.0, 25.0, 40.0], 45, 0.9, 0.35, 0.08, "model1_setpoints.png", img_dir, tmp_dir)
    plot_model_setpoints(exe_path, 2, "Model 2.5: y(t), u(t), e(t) at Different Setpoints", [0.8, 1.2, 1.6], 50, 1.2, 0.5, 0.05, "model2_setpoints.png", img_dir, tmp_dir)
    plot_model_setpoints(exe_path, 3, "Model 3.9: y(t), u(t), e(t) at Different Setpoints", [10.0, 25.0, 40.0], 160, 1.5, 0.2, 0.05, "model3_setpoints.png", img_dir, tmp_dir)

    print("Plots successfully generated in", img_dir)


if __name__ == "__main__":
    main()