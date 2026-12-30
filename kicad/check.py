"""Verify the revision 0.4 reconstruction, including the pins still to trace."""

import base64
import csv
import json
import re
import subprocess
import xml.etree.ElementTree as ET
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUTPUT = HERE / ".local"

# Numbered in package order. U2 pad 49 is the KiCad exposed pad.
ICS = {
    "U1": ("N76E003AT20", """
        P0.5 P0.6/TXD P0.7/RXD P2.0/~{RST} P3.0/INT0 P1.7/INT1 GND P1.6/ICPDA VDD P1.5
        P1.4/SDA P1.3/SCL P1.2 P1.1 P1.0 P0.0 P0.1 P0.2/ICPCK P0.3 P0.4"""),
    "U2": ("ICN6211", """
        DATA18 DATA19 VDD3 DATA20 DATA21 DATA22 DATA23 TEST SCL SDA EN VDD1
        REF_CLK DA0P DA0N DA1P DA1N DACP DACN DA2P DA2N DA3P DA3N VDD2
        PCLK HSYNC VSYNC DATA_EN DATA0 DATA1 DATA2 DATA3 DATA4 DATA5 GND DATA6
        DATA7 DATA8 DATA9 VCORE DATA10 DATA11 DATA12 DATA13 DATA14 DATA15 DATA16 DATA17 EP"""),
    "U3": ("AP3032KTR-G1", "SW GND FB CTRL OV VIN"),
}

# Includes the documented and optical connections identified in MEASUREMENTS.md.
NETS = {
    "VDD": "C1.1 R3.1 R8.2 TP6.1 U1.9 U3.6",
    "GND": "C1.2 C2.2 TP4.1 TP5.1 U1.7 U3.2 U2.35 J1.1 J1.4 J1.7 J1.10 J1.13 J2.3",
    "MCU_P20": "C2.1 R8.1 TP7.1 TP8.1 U1.4",
    "LOCAL_SCL": "TP1.1 U1.12",
    "BRIDGE_EN": "TP2.1 U1.14 U2.11",
    "BL_MCU": "R1.1 TP3.1 U1.3",
    "BL_LINK": "R1.2 R2.1",
    "BL_CTRL": "R2.2 R3.2 U3.4",
    "+3V3": "J1.14 J1.15",
    "J_D1N": "J1.2 RN1.1",
    "J_D1P": "J1.3 RN1.2",
    "J_CLKN": "J1.5 RN2.1",
    "J_CLKP": "J1.6 RN2.2",
    "J_D0N": "J1.8 RN3.1",
    "J_D0P": "J1.9 RN3.2",
    "RX_D1N": "RN1.4 U2.17",
    "RX_D1P": "RN1.3 U2.16",
    "RX_D0N": "RN3.4 U2.15",
    "RX_D0P": "RN3.3 U2.14",
    "HOST_SCL": "J1.11 R4.2",
    "HOST_SDA": "J1.12 R5.2",
    "FPC_SCL": "J2.6 R4.1",
    "FPC_SDA": "J2.5 R5.1",
    "OPT_SCL": "R6.1 U2.9",
    "OPT_SDA": "R7.1 U2.10",
}


def compare(name, actual, expected):
    if actual != expected:
        raise SystemExit(f"{name} mismatch\nExpected {expected}\nFound {actual}")


def check_pins(xml):
    unresolved = set("J2.1 J2.2 J2.4 R6.2 R7.2 RN2.3 RN2.4".split())
    for ref, (part, names) in ICS.items():
        comp = xml.find(f"components/comp[@ref='{ref}']/libsource")
        compare(ref, (comp.get("lib"), comp.get("part")), ("35H", part))
        pins = xml.findall(f"libparts/libpart[@lib='35H'][@part='{part}']/pins/pin")
        ordered = sorted((int(pin.get("num")), pin.get("name")) for pin in pins)
        compare(ref, ordered, list(enumerate(names.split(), 1)))
        unresolved.update(f"{ref}.{number}" for number, _ in ordered)
        if ref == "U2":
            with (HERE / "RGB.csv").open(newline="", encoding="utf-8") as table:
                rgb = [(int(row["icn6211_pin"]), row["data"]) for row in csv.DictReader(table)]
            data = [p for p in ordered if p[1].startswith("DATA") and p[1][4:].isdigit()]
            compare("RGB.csv", sorted(rgb), data)
    return unresolved.difference(" ".join(NETS.values()).split())


def check_board(xml):
    subprocess.run([
        "kicad-cli", "pcb", "drc", "--schematic-parity", "--format", "json",
        "-o", ".local/drc.json", "35H.kicad_pcb",
    ], cwd=HERE, check=True)
    drc = json.loads((OUTPUT / "drc.json").read_text(encoding="utf-8"))
    compare("Schematic parity", drc["schematic_parity"], [])
    compare("Board violations", drc["violations"], [])
    compare("Unrouted connections", len(drc["unconnected_items"]), 42)

    board = (HERE / "35H.kicad_pcb").read_text(encoding="utf-8")
    # KiCad 10 stores the reference image as chunks of base64 in the board.
    images = re.findall(r"\(image\s+.*?\(data\s+([^)]+)\)", board, re.S)
    compare("Photo count", len(images), 1)
    photo = base64.b64decode("".join(re.findall(r'"([^"]+)"', images[0])), validate=True)
    if photo != (HERE / "35H.jpg").read_bytes():
        raise SystemExit("The PCB reference image differs from 35H.jpg")

    # DRC checks the electrical assignment. Check the actual selection paths
    # too, since references can survive a move to a different sheet.
    paths = {}
    aliases = []
    for comp in xml.findall("components/comp"):
        ref = comp.get("ref")
        if comp.find("property[@name='exclude_from_board']") is not None:
            aliases.append(ref)
        else:
            paths[ref] = comp.find("sheetpath").get("tstamps") + comp.findtext("tstamps")
    compare("Probe aliases", sorted(aliases), ["TP1", "TP2", "TP6", "TP8"])
    compare("Footprint count", len(paths), 22)
    blocks = re.split(r'\(footprint\s+"', board)[1:]
    mechanical = {}
    models = {}
    for block in blocks:
        ref = re.search(r'\(property\s+"Reference"\s+"([^"]+)"', block)[1]
        model = re.search(r'\(model\s+"([^"]+)"', block)
        if model:
            models[ref] = model[1]
        if re.search(r'\(attr\s+[^)]*\bboard_only\b', block):
            if ref in mechanical or "(path " in block or "(net " in block:
                raise SystemExit(f"Duplicate or electrically assigned mechanical item {ref}")
            mechanical[ref] = block
            continue
        path = re.search(r'\(path\s+"([^"]+)"', block)[1]
        compare(ref, path, paths.pop(ref, None))
    compare("Missing footprints", paths, {})
    compare("Board-only footprints", len(mechanical), 69)
    compare("Model placements", len(models), 60)
    for ref, model in models.items():
        if model.startswith("${KIPRJMOD}/"):
            part = HERE / model.split("/", 1)[1]
            if not part.is_file():
                raise SystemExit(f"Missing local model for {ref} at {part}")

    compare("Grid origin", "(grid_origin 105.25 133)" in board, True)
    centres = [(25, 52.5), (83, 52.5), (83, 3.5), (25, 3.5)]
    for i, (x, y) in enumerate(centres, 1):
        ref = f"MH{i}"
        pos = re.search(r"\(at\s+([\d.]+)\s+([\d.]+)", mechanical[ref])
        compare(ref, (float(pos[1]), float(pos[2])), (105.25 + x, 133 - y))
        compare(f"{ref} collar", "(drill 4.3)" in mechanical[ref], True)
        compare(f"{ref} model", Path(models[ref]).name, "SMTSO_M25_4ET.step")


def main():
    OUTPUT.mkdir(exist_ok=True)
    for args in (
        ["export", "netlist", "--format", "kicadxml", "-o", ".local/net.xml"],
        ["erc", "--format", "json", "-o", ".local/erc.json"],
    ):
        subprocess.run(["kicad-cli", "sch", *args, "35H.kicad_sch"], cwd=HERE, check=True)

    xml = ET.parse(OUTPUT / "net.xml")
    pages = {int(s.get("number")): s.get("name") for s in xml.findall("design/sheet")}
    compare("Sheet order", pages, {
        1: "/", 2: "/Power/", 3: "/MIPI DSI/", 4: "/ICN6211/",
        5: "/Nuvoton/", 6: "/Backlight/", 7: "/Touch/",
    })
    check_board(xml)
    expected_open = check_pins(xml)
    connected = {}
    open_pins = []
    for net in xml.findall("nets/net"):
        name = net.get("name").lstrip("/")
        pins = sorted(f"{node.get('ref')}.{node.get('pin')}" for node in net)
        if name.startswith("unconnected-"):
            compare(name, len(pins), 1)
            open_pins.extend(pins)
        else:
            name = name.rsplit("/", 1)[-1]
            if name in connected:
                raise SystemExit(f"Duplicate net name across sheets: {name}")
            compare(name, pins, sorted(NETS.get(name, "").split()))
            connected[name] = pins
    compare("Net names", sorted(connected), sorted(NETS))
    compare("Open pins", sorted(open_pins), sorted(expected_open))

    erc = json.loads((OUTPUT / "erc.json").read_text(encoding="utf-8"))
    issues = Counter(v["type"] for sheet in erc["sheets"] for v in sheet["violations"])
    compare("ERC categories", issues, {
        "pin_not_connected": len(open_pins),
        "pin_not_driven": 10,
        "power_pin_not_driven": 3,
    })
    print(f"Revision 0.4 matches: 7 sheets, 22 schematic and 69 board-only placements, "
          f"{len(connected)} nets, {len(open_pins)} open pins, "
          f"{sum(issues.values())} outstanding ERC findings.")


if __name__ == "__main__":
    main()
