"""Offline handoff checks. Run from any directory with Python 3.12."""
import csv
import re
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
docs = sorted(root.glob("*.md")) + sorted((root / "docs").rglob("*.md")) + sorted((root / "research").rglob("*.md"))
errors = []
ids = []
links = 0
for path in docs:
    body = path.read_text(encoding="utf-8")
    if path.name in {"01-foundations.md", "02-execution.md"}:
        ids.extend(re.findall(r"^\| (\d\d) \| \[.+?\]\(https://", body, re.M))
    for dest in re.findall(r"\]\(([^)]+)\)", body):
        if dest.startswith(("https://", "http://", "#")):
            continue
        links += 1
        target = (path.parent / dest.split("#")[0]).resolve()
        if not target.is_relative_to(root) or not target.is_file():
            errors.append(f"{path.name}: invalid local link {dest}")
if ids != [f"{i:02d}" for i in range(1, 26)]:
    errors.append(f"unexpected initial survey IDs: {ids}")
actual = subprocess.check_output(
    [sys.executable, str(root / "research/check_model.py")], text=True
)
if actual != (root / "research/model-output.txt").read_text(encoding="utf-8"):
    errors.append("finite-model output differs from recorded output")
# Check the fixed R13 record, including the deliberately unfavorable condition.
folder = root / "research/r13"
log = (folder / "check.log").read_text(encoding="utf-8").splitlines()
if len(log) != 20 or log[-1] != "PASS mismatches=0" or not log[-2].endswith("=74640"):
    errors.append("unexpected R12 verification log")
runs = {"16-0-0-16", "16-0-0-2", "16-0-1-16", "16-0-0-16-recheck"}
methods = {"B0","B1","B1L","B2","B2L","H1","B3C","B3V"}
for run in sorted(runs):
    with (folder / "results" / (run + ".csv")).open(encoding="utf-8", newline="") as f:
        records = list(csv.DictReader(f))
    if len(records) != 301:
        errors.append(f"{run}: missing trials")
        continue
    for n, row in enumerate(records):
        key = "-".join(row[x] for x in ("k","input","global","cycle"))
        m = row["method"]
        if key != run.removesuffix("-recheck") or m not in methods:
            errors.append(f"{run}: unexpected row {n}")
        # Each local switch affects 8 distinct byte values. In these K=16
        # inputs every affected value appears twice among the 510 tiles.
        changed = 510 if m == "B0" or row["global"] == "1" else 16
        if m in ("B3C","B3V"):
            changed = 0
        if int(row["updated"]) != changed*256:
            errors.append(f"{run}: incorrect update count at row {n}")
    for r in range(30):
        sequence = records[61+8*r:69+8*r]
        if {row["method"] for row in sequence} != methods:
            errors.append(f"{run}: incomplete round {r}")
if errors:
    raise SystemExit("\n".join(errors))
print(f"OK: survey={len(ids)} local_links={links} model=matched recorded_runs={len(runs)}")
