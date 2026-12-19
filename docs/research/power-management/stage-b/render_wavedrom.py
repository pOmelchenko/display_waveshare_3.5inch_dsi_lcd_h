"""Render the embedded WaveJSON examples in the 35H stage B report."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
REPORT = HERE.parent / "ICN6211_STAGE_B.md"
FIGURE = re.compile(
    r"^!\[[^\n]*\]\(stage-b/([a-z0-9-]+\.svg)\)\s+"
    r"<details>\s+<summary>[^\n]*</summary>\s+"
    r"```wavedrom\n([\s\S]+?)\n```\s+</details>",
    re.MULTILINE,
)


def render(source):
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / "signal.json"
        path.write_text(json.dumps(json.loads(source)), encoding="utf-8")
        svg = subprocess.check_output(["wavedrom", "--input", str(path)], text=True)
    # The default timing skin has dark lines on a transparent canvas.
    background = '<rect width="100%" height="100%" fill="white"/>'
    return svg.replace("</defs>", "</defs>\n" + background + "\n", 1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="fail on stale diagrams")
    args = parser.parse_args()
    report = REPORT.read_text(encoding="utf-8")
    figures = FIGURE.findall(report)
    names = {name for name, _ in figures}
    if not figures or len(names) != len(figures) or len(figures) != report.count("```wavedrom"):
        parser.error("Expected one unique local SVG per WaveDrom block")
    for filename, source in figures:
        svg = render(source)
        path = HERE / filename
        if args.check:
            if not path.is_file() or path.read_text(encoding="utf-8") != svg:
                raise SystemExit(f"Regenerate {filename}")
        else:
            path.write_text(svg, encoding="utf-8")


if __name__ == "__main__":
    main()
