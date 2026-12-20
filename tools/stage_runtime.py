#!/usr/bin/env python3
"""Copy runtime data, licenses, and the example pack next to an exported game."""

from __future__ import annotations

import argparse
import shutil
from pathlib import Path


LICENSE_FILES = [
    "LICENSE",
    "NOTICE",
    "CHANGELOG.md",
]


def copy_tree(src: Path, dst: Path) -> None:
    if dst.exists():
        shutil.rmtree(dst)
    shutil.copytree(
        src,
        dst,
        symlinks=False,
        ignore=shutil.ignore_patterns("*.import", "__pycache__"),
    )


def stage(repo: Path, dest: Path) -> None:
    dest.mkdir(parents=True, exist_ok=True)
    copy_tree(repo / "data", dest / "data")
    copy_tree(repo / "schemas", dest / "schemas")
    (dest / "examples").mkdir(exist_ok=True)
    shutil.copy2(repo / "examples" / "rules.yaml", dest / "examples" / "rules.yaml")
    copy_tree(repo / "examples" / "briarwatch_manor", dest / "examples" / "briarwatch_manor")
    copy_tree(repo / "examples" / "briarwatch_manor", dest / "campaigns" / "briarwatch_manor")
    copy_tree(repo / "assets", dest / "assets")
    copy_tree(repo / "sample" / "maps", dest / "maps")
    copy_tree(repo / "docs", dest / "docs")
    credits = dest / "assets"
    for name in LICENSE_FILES:
        src = repo / name
        if src.exists():
            shutil.copy2(src, dest / name)
    for name in ("CREDITS.md", "LICENSES.md"):
        src = repo / "assets" / name
        if src.exists():
            shutil.copy2(src, dest / name)
            shutil.copy2(src, credits / name)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--repo", required=True)
    parser.add_argument("--dest", required=True)
    args = parser.parse_args()
    stage(Path(args.repo), Path(args.dest))


if __name__ == "__main__":
    main()
