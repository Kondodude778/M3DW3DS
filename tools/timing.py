"""Summarize headerless R6 timing records using only the Python standard library."""
import argparse
import csv
import math
from collections import defaultdict


def summarize(rows):
    stats = defaultdict(list)
    for line, row in enumerate(rows, 1):
        if not row:
            continue
        try:
            level, frames, fps, cpu, gpu, worst, slow = row
            level, frames, slow = map(int, (level, frames, slow))
            fps, cpu, gpu, worst = map(float, (fps, cpu, gpu, worst))
            if not all(math.isfinite(v) and v >= 0 for v in (fps, cpu, gpu, worst)):
                raise ValueError
            if fps <= 0 or frames <= 0 or not 0 <= slow <= frames:
                raise ValueError
        except ValueError:
            raise ValueError(f"Invalid timing record at line {line}") from None
        stats[level].append((frames, frames / fps, worst, slow))
    for level, runs in sorted(stats.items()):
        frames, seconds, worst, slow = zip(*runs)
        yield level, len(runs), sum(frames) / sum(seconds), max(worst), sum(slow)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log")
    args = parser.parse_args()
    try:
        with open(args.log, encoding="utf-8-sig", newline="") as stream:
            print("Level  Runs      FPS  Worst(ms)  Over34ms")
            for level, runs, fps, worst, slow in summarize(csv.reader(stream)):
                print(f"{level:5} {runs:5} {fps:8.2f} {worst:10.2f} {slow:9}")
    except (OSError, ValueError) as error:
        parser.error(str(error))
