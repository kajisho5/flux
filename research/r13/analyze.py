"""Validate each raw CSV and summarize paired cumulative times (NumPy 2.3)."""
import csv
from pathlib import Path
import sys

import numpy as np

METHODS = "B0 B1 B1L B2 B2L H1 B3C B3V".split()
POINTS = ["init_ns", "t1_ns", "t8_ns", "t64_ns", "t256_ns"]
BOOT = np.random.default_rng(0).integers(0, 30, size=(10_000, 30))


def interval(ratios):
    simulated = np.median(ratios[BOOT], axis=1)
    return (np.median(ratios), *np.quantile(simulated, [0.025, 0.975]))


def verify(condition, message):
    if not condition:
        raise ValueError(message)


def analyze(path):
    with path.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    verify(len(rows) == 301, "expected 1 warmup + 60 AA + 240 paired")
    keys = {tuple(int(r[f]) for f in ("k","input","global","cycle")) for r in rows}
    verify(len(keys) == 1, "mixed scenarios")
    k, kind, global_change, cycle = keys.pop()
    verify(k in (4,16,64) and kind in (0,1,2) and global_change in (0,1)
           and cycle in (2,k), "invalid scenario")
    verify(rows[0]["phase"] == "warm" and rows[0]["method"] == "H1", "missing warmup")
    for row in rows:
        t = [int(row[x]) for x in POINTS]
        verify(t[0] > 0 and t == sorted(t), "invalid time sequence")
    aa = []
    timings = {m: [] for m in METHODS}
    states = {m: set() for m in METHODS}
    for i in range(30):
        pair = rows[1+2*i:3+2*i]
        for j,r in enumerate(pair):
            verify((r["phase"], r["method"], int(r["round"]), int(r["slot"])) ==
                   ("aa","H1",i,j), "invalid A/A")
        aa.append(int(pair[1]["t256_ns"]) / int(pair[0]["t256_ns"]))
        trial = rows[61+8*i:69+8*i]
        order = [r["method"] for r in trial]
        verify(sorted(order) == sorted(METHODS), "missing/duplicate method")
        if i%2:
            verify(order == last[::-1], "order not reversed")
        last = order
        for j,r in enumerate(trial):
            verify((r["phase"],int(r["round"]),int(r["slot"])) == ("paired",i,j), "bad round")
            m = r["method"]
            timings[m].append([int(r[x]) for x in POINTS])
            states[m].add((int(r["updated"]), int(r["bytes"])))
    verify(all(len(s) == 1 for s in states.values()), "inconsistent counts or memory")
    costs = {m: next(iter(s)) for m,s in states.items()}
    verify(len({costs[m][0] for m in METHODS[1:6]}) == 1, "skip disagreement")
    aa_mid, lo, hi = interval(np.array(aa))
    print(f"\n### {path.stem}\n")
    print(f"A/A {aa_mid:.4f} [{lo:.4f}, {hi:.4f}] ・ " +
          ("1を含む" if lo <= 1 <= hi else "要再点検") + "\n")
    print("| 方式 | 初期 | 1 | 8 | 64 | 256 | H1/方式 [95%] | 更新タイル | 追加B |")
    print("|---|---:|---:|---:|---:|---:|---:|---:|---:|")
    keep = lo <= 1 <= hi
    for m in METHODS:
        times = np.array(timings[m])
        medians = " | ".join(f"{x:.3f}" for x in np.median(times,axis=0)/1e6)
        ratio, left, right = interval(np.array(timings["H1"])[:,-1] / times[:,-1])
        updated, size = costs[m]
        print(f"| {m} | {medians} | {ratio:.4f} [{left:.4f}, {right:.4f}] | {updated} | {size} |")
        if m not in ("H1","B3V") and size <= 2**20 and right >= 1:
            keep = False
    if (k,kind,global_change,cycle)==(16,0,0,16):
        print("\n主要条件の判定　" + ("通過" if keep else "通過せず"))


if __name__ == "__main__":
    if len(sys.argv)<2:
        raise SystemExit("Usage: python3 analyze.py file.csv ...")
    print("# R13 集計\n\n初期化を含む累積時間の中央値（ms）。比は256回時点で同一ラウンドの時間を割った値の中央値と95%区間。1を超えるとH1が遅い。")
    for path in sorted(map(Path,sys.argv[1:])):
        analyze(path)
