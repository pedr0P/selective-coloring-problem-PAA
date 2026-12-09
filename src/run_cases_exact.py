import argparse
import statistics
import subprocess
import time
from pathlib import Path

import matplotlib.pyplot as plt

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cases", default="test_cases")
    parser.add_argument("--source", default="main-exact.cpp")
    parser.add_argument("--executable", default="solution-exact")
    parser.add_argument("--repeats", type=int, default=5)
    parser.add_argument("--chart", default="analysis-exact.png")
    args = parser.parse_args()

    cases_dir = Path(args.cases)
    executable = Path(args.executable).resolve()

    subprocess.run(
        [
            "g++", "-O2", "-std=c++17",
            str(Path(args.source).resolve()),
            "-o", str(executable),
        ],
        check=True,
    )

    results = []

    for case_path in sorted(cases_dir.glob("groups_*_density_*.txt")):
        parts = case_path.stem.split("_")
        groups = int(parts[1])
        density = float(parts[3])
        vertices = groups * 3

        runtimes, worker_counts = [], []

        for _ in range(args.repeats):
            start = time.perf_counter()
            result = subprocess.run(
                [str(executable)],
                input=case_path.read_text(),
                text=True,
                capture_output=True,
                check=True,
            )
            runtimes.append(time.perf_counter() - start)

            for line in result.stdout.splitlines():
                if line.startswith("Workers needed:"):
                    worker_counts.append(int(line.split(":")[1].strip()))
                    break
            else:
                raise RuntimeError(
                    f"Missing 'Workers needed:' in {case_path}"
                )

        runtime = statistics.median(runtimes)
        workers = statistics.median(worker_counts)
        results.append((density, vertices, runtime, workers))

        print(
            f"{case_path.name}: {runtime:.6f} seconds, "
            f"{workers:g} workers"
        )

    fig, (runtime_ax, workers_ax) = plt.subplots(1, 2, figsize=(12, 5))

    for density in sorted({row[0] for row in results}):
        data = sorted(row for row in results if row[0] == density)
        x = [row[1] for row in data]
        runtime_ax.plot(x, [row[2] for row in data], "o-", label=f"{density:.2f}")
        workers_ax.plot(x, [row[3] for row in data], "o-", label=f"{density:.2f}")

    for ax, title, ylabel in (
        (runtime_ax, "Exact algorithm runtime by graph size", "Median runtime (seconds)"),
        (workers_ax, "Workers found by exact algorithm", "Median workers"),
    ):
        ax.set(title=title, xlabel="Number of task vertices", ylabel=ylabel)
        ax.grid(True)
        ax.legend(title="Density")

    fig.tight_layout()
    fig.savefig(args.chart, dpi=150)
    print(f"Saved chart to {args.chart}")


if __name__ == "__main__":
    main()


