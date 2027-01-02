#!/usr/bin/env python3
"""Makes the PDF of the manual from the chapters of one language.

Usage: build.py [--final] CHAPTERS_FOLDER... OUTPUT.pdf

With several folders, their chapters are put together in the order of their file names.

--final leaves out the draft line and stops if a chapter still has a "pending"
or "untested" box. Needs pandoc and Chromium or Chrome (path in CHROME).
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
BROWSERS = ("chromium", "chromium-browser", "google-chrome")


def browser() -> str:
    path = os.environ.get("CHROME") or next(filter(None, map(shutil.which, BROWSERS)), None)
    if not path:
        sys.exit("No Chromium or Chrome found: give its path in CHROME")
    return path


def unfinished(chapters: list[Path]) -> list[str]:
    return [f"{c.name}:{n}: {line}" for c in chapters
            for n, line in enumerate(c.read_text(encoding="utf-8").splitlines(), 1)
            if re.match(r":::+ *(pending|untested)\b", line)]


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--final", action="store_true")
    ap.add_argument("chapters", type=Path, nargs="+")
    ap.add_argument("output", type=Path)
    args = ap.parse_args()

    chapters = sorted((c for folder in args.chapters for c in folder.glob("*.md")), key=lambda c: c.name)
    if not chapters:
        sys.exit("No chapters in " + ", ".join(map(str, args.chapters)))
    left = unfinished(chapters)
    if args.final and left:
        sys.exit("Not ready for the final PDF:\n" + "\n".join(left))

    with tempfile.TemporaryDirectory() as tmp:
        html, pdf = Path(tmp) / "manual.html", Path(tmp) / "manual.pdf"
        subprocess.run(
            ["pandoc", *map(str, chapters), "-o", str(html), "--standalone", "--embed-resources",
             "--from", "markdown-implicit_figures+link_attributes", "--toc", "--toc-depth=2",
             "--resource-path", str(HERE), "--template", str(HERE / "template.html"),
             "--css", str(HERE / "style.css"), *(["-V", "final=1"] if args.final else [])],
            check=True)
        subprocess.run(
            [browser(), "--headless", "--no-sandbox", "--disable-gpu", "--no-pdf-header-footer",
             "--generate-pdf-document-outline", f"--print-to-pdf={pdf}", html.as_uri()],
            check=True, stderr=subprocess.DEVNULL)
        shutil.copyfile(pdf, args.output)
    print(f"{args.output}: {len(chapters)} files, {len(left)} pending or untested boxes")


if __name__ == "__main__":
    main()
