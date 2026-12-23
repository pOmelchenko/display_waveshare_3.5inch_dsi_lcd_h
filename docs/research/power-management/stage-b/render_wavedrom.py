"""Render the 35H WaveJSON files independently of the Markdown report."""

import argparse
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET

DIAGRAMS = Path(__file__).resolve().parents[1] / "diagrams"
SVG = "http://www.w3.org/2000/svg"
XLINK = "http://www.w3.org/1999/xlink"
ET.register_namespace("", SVG)
ET.register_namespace("xlink", XLINK)


def references(node):
    for elem in node.iter():
        href = elem.get(f"{{{XLINK}}}href", elem.get("href", ""))
        if href.startswith("#"):
            yield href[1:]
        for value in (*elem.attrib.values(), elem.text or ""):
            yield from re.findall(r"url\(#([^)]+)\)", value)


def compact(svg):
    """Keep the original skin and only the definitions reachable from the drawing."""
    root = ET.fromstring(svg)
    defs = root.find(f"{{{SVG}}}defs")
    index = list(root).index(defs)
    root.remove(defs)
    symbols = {elem.attrib["id"]: elem for elem in defs}
    pending = set(references(root))
    used = set()
    while pending:
        name = pending.pop()
        used.add(name)
        pending.update(set(references(symbols[name])) - used)
    defs[:] = [elem for elem in defs if elem.get("id") in used]
    root.insert(index, defs)
    # The standard skin draws dark strokes on a transparent canvas.
    root.insert(index + 1, ET.Element(f"{{{SVG}}}rect", width="100%", height="100%", fill="white"))
    return ET.tostring(root, encoding="unicode") + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="fail on missing or stale previews")
    args = parser.parse_args()
    sources = sorted(DIAGRAMS.glob("*.json"))
    extra = set(DIAGRAMS.glob("*.svg")) - {src.with_suffix(".svg") for src in sources}
    if not sources or extra:
        parser.error(f"Check WaveJSON sources in {DIAGRAMS} and orphan previews {sorted(extra)}")
    for src in sources:
        svg = compact(subprocess.check_output(["wavedrom", "--input", str(src)], text=True))
        path = src.with_suffix(".svg")
        if args.check:
            if not path.is_file() or path.read_text(encoding="utf-8") != svg:
                raise SystemExit(f"Regenerate {path.name}")
        else:
            path.write_text(svg, encoding="utf-8")


if __name__ == "__main__":
    main()
