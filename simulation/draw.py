"""Draws a run from trace.cpp as docs/simulation.gif.

Needs rsvg-convert and ffmpeg. Usage: python3 simulation/draw.py build/trace
"""
import csv
import io
import math
import pathlib
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

W, H, SCALE = 760, 480, 230
CX, CY = 270, 300
FIRES = [(0.75, 0.55), (-0.45, 0.75)]
LABELS = {
    "calibrate": "Learning the room's light",
    "search": "Searching",
    "watch": "Resting, still watching",
    "approach": "Driving to the fire",
    "spray": "Spraying",
    "check": "Checking if it is out",
}


def px(x, y):
    return CX + x * SCALE, CY - y * SCALE


def flame(x, y, burning, t):
    a, b = px(x, y)
    if not burning:
        return f'<circle cx="{a}" cy="{b}" r="13" fill="#c9c4bb"/>'
    s = 1 + 0.08 * math.sin(t * 17)
    return (f'<g transform="translate({a},{b}) scale({s})">'
            '<path d="M0,-24 C14,-8 16,2 12,11 C8,19 -8,19 -12,11 C-16,2 -4,-6 0,-24Z" fill="#e4572e"/>'
            '<path d="M0,-6 C7,2 7,8 4,12 C1,15 -3,15 -5,11 C-7,6 -1,2 0,-6Z" fill="#ffc145"/></g>')


def frame(rows, i):
    r = rows[i]
    t, x, y, heading = (float(r[k]) for k in ("time", "x", "y", "heading"))
    path = " ".join("%.1f,%.1f" % px(float(q["x"]), float(q["y"])) for q in rows[: i + 1])
    a, b = px(x, y)
    turn = 90 - math.degrees(heading)
    jet = ""
    if r["pump"] == "1":
        aim = int(r["servo"]) - 90
        jet = (f'<g transform="translate(0,-28) rotate({aim})">'
               '<path d="M0,0 L-7,-105 Q0,-116 7,-105Z" fill="#3a86c8" opacity=".55"/></g>')
    wheels = "".join(f'<rect x="{wx}" y="{wy}" width="9" height="19" rx="3" fill="#23272b"/>'
                     for wx in (-26, 17) for wy in (-24, 7))
    car = (f'<g transform="translate({a:.1f},{b:.1f}) rotate({turn:.1f})">{jet}{wheels}'
           '<rect x="-17" y="-28" width="34" height="57" rx="4" fill="#b98a5e"/>'
           '<rect x="-9" y="8" width="18" height="17" rx="8" fill="#f4f1ea"/>'
           '<rect x="-8" y="-13" width="16" height="15" fill="#2a6fb0"/>'
           '<circle cx="-11" cy="-26" r="3" fill="#d0342c"/><circle cx="0" cy="-28" r="3" fill="#d0342c"/>'
           '<circle cx="11" cy="-26" r="3" fill="#d0342c"/></g>')
    bars = ""
    for n, key in enumerate(("left", "centre", "right")):
        v = min(1, int(r[key]) / 1023) * 150
        bx = 575 + n * 55
        bars += (f'<rect x="{bx}" y="230" width="34" height="150" fill="#e3ded3"/>'
                 f'<rect x="{bx}" y="{380 - v:.1f}" width="34" height="{v:.1f}" fill="#e4572e"/>'
                 f'<text x="{bx + 17}" y="400" text-anchor="middle" font-size="14">{key}</text>')
    fires = "".join(flame(*FIRES[n], r[f"fire{n + 1}"] == "1", t + n) for n in range(2))
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" font-family="DejaVu Sans, sans-serif" fill="#23272b">'
            f'<rect width="{W}" height="{H}" fill="#faf8f3"/><rect x="20" y="20" width="510" height="440" rx="8" fill="#efebe2"/>'
            f'<polyline points="{path}" fill="none" stroke="#8d8576" stroke-width="2" stroke-dasharray="4 4"/>'
            f'{fires}{car}'
            f'<text x="555" y="55" font-size="14" fill="#6b6558">Simulation, {t:.0f} s</text>'
            f'<text x="555" y="85" font-size="15" font-weight="bold">{LABELS[r["state"]]}</text>'
            f'<text x="555" y="210" font-size="14" fill="#6b6558">Flame sensors</text>{bars}</svg>')


def main():
    out = subprocess.run([sys.argv[1]], capture_output=True, text=True, check=True).stdout
    rows = list(csv.DictReader(io.StringIO(out)))
    with tempfile.TemporaryDirectory() as tmp:
        def render(i):
            subprocess.run(["rsvg-convert", "-o", f"{tmp}/{i:04}.png"], input=frame(rows, i).encode(), check=True)
        with ThreadPoolExecutor(6) as pool:
            list(pool.map(render, range(len(rows))))
        target = pathlib.Path(__file__).parent.parent / "docs" / "simulation.gif"
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-framerate", "12.5", "-i", f"{tmp}/%04d.png",
                        "-vf", "split[a][b];[a]palettegen=max_colors=64[p];[b][p]paletteuse=dither=none", str(target)], check=True)
    print(len(rows), "frames, states:", sorted({r["state"] for r in rows}), "ends", rows[-1]["time"])


main()
