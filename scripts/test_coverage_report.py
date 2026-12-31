# Copyright (c) 2026-2027 Andrea Ballestrazzi
# SPDX-License-Identifier: MIT
"""Tests for coverage_report.py. Standard library only -- see .github/workflows/test-scripts.yml."""

from __future__ import annotations

import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path

from coverage_report import collect, main, markdown, verdict


def export(files: dict[Path, tuple[int, int]]) -> dict:
    """An llvm-cov export holding ``{path: (covered, count)}``."""
    return {
        "data": [
            {
                "files": [
                    {"filename": str(path), "summary": {"lines": {"covered": c, "count": n}}}
                    for path, (c, n) in files.items()
                ]
            }
        ]
    }


class CollectTests(unittest.TestCase):
    def test_adds_up_modules_and_ignores_files_outside_the_source_dir(self) -> None:
        root = Path("src/engine").resolve()
        files = {
            root / "input" / "key.cpp": (1, 2),
            root / "core" / "a.cpp": (3, 4),
            root / "core" / "math" / "b.hpp": (5, 10),
            root.parent / "engine-other" / "c.cpp": (7, 7),
            root.parent.parent / "tests" / "a.tests.cpp": (9, 9),
        }
        self.assertEqual(
            collect(export(files), Path("src/engine")),
            {"core": {"covered": 8, "count": 14}, "input": {"covered": 1, "count": 2}},
        )


class VerdictTests(unittest.TestCase):
    def test_same_or_higher_coverage_passes_silently(self) -> None:
        for now in (70.0, 70.01, 100.0):
            with self.subTest(now=now):
                message, passed = verdict("Linux", now, 70.0, 20)
                self.assertTrue(passed)
                self.assertNotIn("::", message)

    def test_a_drop_up_to_the_limit_warns(self) -> None:
        for now in (69.99, 50.0):
            with self.subTest(now=now):
                message, passed = verdict("Linux", now, 70.0, 20)
                self.assertTrue(passed)
                self.assertTrue(message.startswith("::warning"))

    def test_a_drop_past_the_limit_fails(self) -> None:
        message, passed = verdict("Linux", 49.99, 70.0, 20)
        self.assertFalse(passed)
        self.assertTrue(message.startswith("::error"))


class MarkdownTests(unittest.TestCase):
    MODULES = {"core": {"covered": 1, "count": 2}, "web": {"covered": 1, "count": 2}}

    def test_without_a_baseline_there_is_no_change_column(self) -> None:
        report = markdown("Linux", self.MODULES, None)
        self.assertNotIn("Change", report)
        self.assertIn("| **Total** | 50.00% | 2 / 4 |", report)

    def test_changes_and_new_modules(self) -> None:
        report = markdown("Linux", self.MODULES, {"core": {"covered": 3, "count": 4}})
        self.assertIn("| `core` | 50.00% | 1 / 2 | -25.00 |", report)
        self.assertIn("| `web` | 50.00% | 1 / 2 | new |", report)
        self.assertIn("| **Total** | 50.00% | 2 / 4 | -25.00 |", report)


class MainTests(unittest.TestCase):
    def setUp(self) -> None:
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)

    def run_main(self, covered: int, count: int = 100, output: str = "coverage.json") -> int:
        exported = export({self.root / "src" / "core" / "a.cpp": (covered, count)})
        (self.root / "llvm-cov.json").write_text(json.dumps(exported), encoding="utf-8")
        arguments = {
            "--llvm-cov": "llvm-cov.json",
            "--source-dir": "src",
            "--baseline": "baseline.json",
            "--output": output,
            "--markdown": "summary.md",
        }
        with contextlib.redirect_stdout(io.StringIO()):
            return main(
                ["--name", "Linux"]
                + [part for k, v in arguments.items() for part in (k, str(self.root / v))]
            )

    def test_passes_without_a_baseline(self) -> None:
        self.assertEqual(self.run_main(10), 0)

    def test_output_is_a_valid_baseline_and_a_large_drop_still_reports(self) -> None:
        self.assertEqual(self.run_main(90, output="baseline.json"), 0)
        self.assertEqual(self.run_main(70), 0)
        self.assertEqual(self.run_main(69), 1)
        self.assertIn("-21.00", (self.root / "summary.md").read_text(encoding="utf-8"))

    def test_fails_when_nothing_was_measured(self) -> None:
        self.assertEqual(self.run_main(0, count=0), 1)


if __name__ == "__main__":
    unittest.main()
