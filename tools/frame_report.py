"""Summarize a completed Omega Kit frame benchmark. No game or network access."""
import argparse
from pathlib import Path
import statistics

LABELS = ("warm-up", "field", "F8 scroll", "assists", "F8 idle")
SEQUENCES = ((3, 9, 6, 9, 6), (2, 4, 3, 4, 3))


def samples(log):
    rows = []
    done = False
    for line in log.splitlines():
        if "[OKTest] DONE" in line:
            done = True
        if "Virtual Machine Exception" in line or "Can't compile" in line:
            raise ValueError("engine reported a script failure")
        if "[OKTest] search passed " in line and line.split()[-1] not in ("1", "true"):
            raise ValueError("catalog search regression")
        if "[OKBench] " not in line:
            continue
        values = tuple(map(int, line.split("[OKBench] ", 1)[1].split()))
        phase, ms, frames, p95, p99, worst, slow, tick, opened = values
        if (ms < 10000 or not 0 <= slow <= frames or frames <= 0 or tick < 0 or
                not 0 <= p95 <= p99 <= worst or opened != (phase in (2, 4))):
            raise ValueError(f"invalid window {values}")
        rows.append(values)
    phases = [row[0] for row in rows]
    if not done or not any(phases == [i for i, n in enumerate(seq) for _ in range(n)]
                           for seq in SEQUENCES):
        raise ValueError(f"incomplete or unexpected benchmark ({len(rows)} windows)")
    return rows


def summarize(rows):
    for phase in (1, 2, 3, 4, None):
        batch = [row for row in rows if row[0] and phase in (None, row[0])]
        _, ms, frames, p95, _, worst, slow, tick, _ = zip(*batch)
        yield (
            LABELS[phase] if phase else "overall", round(sum(ms) / 1000, 1),
            round(1000 * sum(frames) / sum(ms), 2), statistics.median(p95),
            max(worst), sum(slow), round(sum(tick) / sum(frames), 3),
        )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path)
    for path in parser.parse_args().logs:
        try:
            data = samples(path.read_text(encoding="utf-8", errors="replace"))
        except (ValueError, OSError) as error:
            parser.error(f"{path}: {error}")
        print(path)
        print("phase | seconds | updates/s | median window p95 ms | worst ms | >=50 ms | kit ms/update")
        for result in summarize(data):
            print(" | ".join(map(str, result)))
