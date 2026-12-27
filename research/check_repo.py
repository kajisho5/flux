"""Offline handoff checks. Run from any directory with Python 3.12."""
import re
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
docs = sorted(root.glob("*.md")) + sorted((root / "docs").rglob("*.md"))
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
if errors:
    raise SystemExit("\n".join(errors))
print(f"OK: survey={len(ids)} local_links={links} model=matched")
