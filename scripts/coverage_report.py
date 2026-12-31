# Copyright (c) 2026-2027 Andrea Ballestrazzi
# SPDX-License-Identifier: MIT
"""Summarise the engine's line coverage and compare it against a baseline.

Reads what ``llvm-cov export -summary-only`` prints, keeps the files under ``--source-dir`` and
adds their lines up per module (the first folder below it). The totals are written to ``--output``,
which is also the format ``--baseline`` reads back.

Any drop from the baseline is a warning; a drop of more than ``--max-drop`` percentage points is an
error and exits 1. A missing baseline is not a failure: there is just nothing to compare against.

Run by ``.github/workflows/coverage.yml``. See ``docs/testing/coverage.md``.
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

# {module: {"covered": lines run by a test, "count": executable lines}}
Modules = dict[str, dict[str, int]]


def collect(export: dict, source_dir: Path) -> Modules:
    """Add up the line counts of an llvm-cov export per module of ``source_dir``."""
    root = source_dir.resolve()
    modules: Modules = {}
    for file in export["data"][0]["files"]:
        path = Path(file["filename"]).resolve()
        if not path.is_relative_to(root):
            continue
        lines = file["summary"]["lines"]
        module = modules.setdefault(path.relative_to(root).parts[0], {"covered": 0, "count": 0})
        module["covered"] += lines["covered"]
        module["count"] += lines["count"]
    return dict(sorted(modules.items()))


def percent(lines: dict[str, int]) -> float:
    """Rounded to the two decimals that are shown, so a verdict never contradicts the report."""
    return round(100 * lines["covered"] / lines["count"], 2) if lines["count"] else 0.0


def total(modules: Modules) -> dict[str, int]:
    return {key: sum(lines[key] for lines in modules.values()) for key in ("covered", "count")}


def markdown(name: str, modules: Modules, baseline: Modules | None) -> str:
    """The report as a Markdown table, with a change column when there is a baseline."""

    def row(label: str, lines: dict[str, int], before: dict[str, int] | None) -> str:
        cells = [label, f"{percent(lines):.2f}%", f"{lines['covered']} / {lines['count']}"]
        if baseline is not None:
            cells.append(f"{percent(lines) - percent(before):+.2f}" if before else "new")
        return f"| {' | '.join(cells)} |"

    header = ["Module", "Line coverage", "Lines"] + (["Change"] if baseline is not None else [])
    rows = [f"| {' | '.join(header)} |", "|---" + "|---:" * (len(header) - 1) + "|"]
    for module, lines in modules.items():
        rows.append(row(f"`{module}`", lines, (baseline or {}).get(module)))
    rows.append(row("**Total**", total(modules), total(baseline) if baseline else None))
    return f"## Code coverage: {name}\n\n" + "\n".join(rows) + "\n"


def verdict(name: str, now: float, before: float, max_drop: float) -> tuple[str, bool]:
    """Return the message to print and whether the job passes."""
    drop = round(before - now, 2)
    change = f"{name} line coverage went from {before:.2f}% to {now:.2f}%"
    if drop > max_drop:
        return (
            f"::error title=Coverage dropped too much::{change}, "
            f"{drop:.2f} points down; at most {max_drop:g} are allowed.",
            False,
        )
    if drop > 0:
        return f"::warning title=Coverage decreased::{change}.", True
    return f"{change}.", True


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--name", required=True, help="what was measured, e.g. Linux")
    parser.add_argument("--llvm-cov", type=Path, required=True, help="llvm-cov's JSON export")
    parser.add_argument("--source-dir", type=Path, required=True, help="folder holding the modules")
    parser.add_argument("--output", type=Path, help="where to write the totals")
    parser.add_argument("--markdown", type=Path, help="file to append the Markdown report to")
    parser.add_argument("--baseline", type=Path, help="an earlier --output to compare against")
    parser.add_argument("--max-drop", type=float, default=20, help="points that may be lost")
    args = parser.parse_args(argv)

    modules = collect(json.loads(args.llvm_cov.read_text(encoding="utf-8")), args.source_dir)
    if not total(modules)["count"]:
        print(f"::error title=No coverage data::llvm-cov reported no lines under {args.source_dir}.")
        return 1

    baseline = None
    if args.baseline and args.baseline.is_file():
        baseline = json.loads(args.baseline.read_text(encoding="utf-8"))

    report = markdown(args.name, modules, baseline)
    print(report)
    if args.output:
        args.output.write_text(json.dumps(modules, indent=2) + "\n", encoding="utf-8")
    if args.markdown:
        with args.markdown.open("a", encoding="utf-8") as file:
            file.write(report)

    if baseline is None:
        print("No baseline to compare against.")
        return 0
    now, before = percent(total(modules)), percent(total(baseline))
    message, passed = verdict(args.name, now, before, args.max_drop)
    print(message)
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())
