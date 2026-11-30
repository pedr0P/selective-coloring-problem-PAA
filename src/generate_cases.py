import argparse
import random
from pathlib import Path


def make_case(groups, tasks_per_group, density, seed):
    rng = random.Random(seed)
    count = groups * tasks_per_group
    names = [f"task_{i}" for i in range(count)]
    conflicts = [[] for _ in names]

    for a in range(count):
        for b in range(a + 1, count):
            if rng.random() < density:
                conflicts[a].append(names[b])
                conflicts[b].append(names[a])

    lines = [str(groups), str(tasks_per_group), *names]
    lines.extend(" ".join(row) for row in conflicts)
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", default="test_cases")
    output = Path(parser.parse_args().output)
    output.mkdir(parents=True, exist_ok=True)

    seed = 100
    for groups in range(5, 51, 5):
        for density in (0.10, 0.30, 0.50):
            seed += 1
            name = f"groups_{groups}_density_{density:.2f}.txt"
            (output / name).write_text(
                make_case(groups, 3, density, seed)
            )

    print(f"Created test cases in {output}")


if __name__ == "__main__":
    main()

