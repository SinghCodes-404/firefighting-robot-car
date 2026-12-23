"""Draws docs/wiring.svg. The pins match firebot/config.h."""
import pathlib

INK, RED, BLACK = "#23272b", "#d0342c", "#23272b"
out = []


def text(x, y, s, size=14, anchor="start", fill=INK, bold=False):
    w = ' font-weight="bold"' if bold else ""
    out.append(f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" fill="{fill}"{w}>{s}</text>')


def box(x, y, w, h, fill, title, sub="", ink="#fff"):
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="{fill}"/>')
    text(x + w / 2, y + 26, title, 16, "middle", ink, True)
    if sub:
        text(x + w / 2, y + 45, sub, 12, "middle", ink)


def wire(points, colour, width=3):
    p = " ".join(f"{a},{b}" for a, b in points)
    out.append(f'<polyline points="{p}" fill="none" stroke="{colour}" stroke-width="{width}" stroke-linejoin="round"/>')


def tag(x, y, s, colour, anchor="start"):
    """A named power connection: everything with the same name is joined."""
    w = 44
    x0 = x if anchor == "start" else x - w
    out.append(f'<rect x="{x0}" y="{y - 10}" width="{w}" height="20" rx="4" fill="{colour}"/>')
    text(x0 + w / 2, y + 5, s, 12, "middle", "#fff", True)


# Uno
box(430, 90, 220, 470, "#2a6fb0", "Arduino Uno")
for n, name in enumerate(["A0", "A1", "A2"]):
    text(442, 175 + n * 95, name, 14, fill="#fff")
RIGHT = [("5 (PWM)", 150), ("2", 180), ("4", 210), ("7", 240), ("8", 270), ("6 (PWM)", 300), ("9", 400), ("10", 480)]
for name, y in RIGHT:
    text(638, y + 5, name, 14, "end", "#fff")
for name, y, colour, label in [("5V", 440, "#e07b00", "5V U"), ("GND", 480, BLACK, "GND"), ("VIN", 520, RED, "BAT")]:
    text(442, y + 5, name, 14, fill="#fff")
    wire([(430, y), (400, y)], colour)
    tag(400, y, label, colour, "end")

# Flame sensors
COLOURS = ["#2e9e5b", "#d9a400", "#7a4fb5"]
for n, side in enumerate(["left", "centre", "right"]):
    y = 130 + n * 95
    box(40, y, 170, 78, "#a8322b", f"Flame sensor, {side}")
    text(200, y + 45, "AO", 13, "end", "#fff")
    text(200, y + 66, "+     G", 13, "end", "#fff")
    wire([(210, y + 40), (430, y + 40)], COLOURS[n])
    tag(222, y + 62, "5V U", "#e07b00")
    tag(272, y + 62, "GND", BLACK)

# Motor driver
box(800, 110, 190, 270, "#c0392b", "L298N")
for label, pin_y, y, c in [("ENA", 150, 150, "#2e9e5b"), ("IN1", 180, 180, "#d9a400"), ("IN2", 210, 210, "#7a4fb5"),
                           ("IN3", 240, 240, "#3a86c8"), ("IN4", 270, 270, "#e07b00"), ("ENB", 300, 300, "#8a5a3b")]:
    text(812, y + 5, label, 14, fill="#fff")
    wire([(650, pin_y), (800, y)], c)
text(812, 335, "12V", 14, fill="#fff")
wire([(800, 330), (770, 330)], RED)
tag(770, 330, "BAT", RED, "end")
text(812, 365, "GND", 14, fill="#fff")
wire([(800, 360), (770, 360)], BLACK)
tag(770, 360, "GND", BLACK, "end")
for y, a, b, side in [(150, "OUT1", "OUT2", "Left"), (260, "OUT3", "OUT4", "Right")]:
    text(980, y + 25, a, 13, "end", "#fff")
    text(980, y + 55, b, 13, "end", "#fff")
    wire([(990, y + 20), (1060, y + 20)], RED)
    wire([(990, y + 50), (1060, y + 50)], BLACK)
    box(1060, y, 160, 75, "#f2c200", f"{side} motors", "front and back, in parallel", INK)

# Servo
box(800, 410, 190, 70, "#6b6558", "Nozzle servo")
wire([(650, 400), (720, 400), (720, 430), (800, 430)], "#d9a400")
wire([(990, 435), (1010, 435)], "#c2185b")
tag(1010, 435, "5V B", "#c2185b")
wire([(990, 463), (1010, 463)], BLACK)
tag(1010, 463, "GND", BLACK)

# Pump
box(1060, 515, 160, 70, "#8fa3ad", "Water pump")
box(800, 575, 130, 95, "#3b4248", "MOSFET", "IRLZ44N")
wire([(650, 480), (690, 480), (690, 622), (715, 622)], "#3a86c8")
out.append('<rect x="715" y="613" width="46" height="18" rx="3" fill="#d8c7a0" stroke="#23272b"/>')
text(738, 604, "220 Ω", 12, "middle")
wire([(761, 622), (800, 622)], "#3a86c8")
text(808, 650, "G", 13, fill="#fff")
text(922, 612, "D", 13, "end", "#fff")
text(922, 657, "S", 13, "end", "#fff")
wire([(780, 622), (780, 650)], "#3a86c8")
out.append('<rect x="771" y="650" width="18" height="40" rx="3" fill="#d8c7a0" stroke="#23272b"/>')
text(764, 674, "10 kΩ", 12, "end")
wire([(780, 690), (780, 705)], BLACK)
tag(758, 715, "GND", BLACK)
wire([(930, 607), (1100, 607), (1100, 585)], BLACK)
wire([(930, 652), (950, 652)], BLACK)
tag(950, 652, "GND", BLACK)
wire([(1180, 585), (1180, 640)], "#c2185b")
tag(1158, 650, "5V B", "#c2185b")
# Diode across the pump
wire([(1100, 607), (1125, 607)], BLACK, 2)
wire([(1155, 607), (1180, 607)], "#c2185b", 2)
out.append('<path d="M1125,598 L1125,616 L1150,607Z" fill="#23272b"/><rect x="1150" y="598" width="5" height="18" fill="#23272b"/>')
text(1140, 632, "1N4007", 11, "middle")
for x, y in [(1100, 607), (1180, 607), (780, 622)]:
    out.append(f'<circle cx="{x}" cy="{y}" r="4" fill="#23272b"/>')

# Power
box(40, 600, 170, 80, "#3b7a57", "Battery", "7.4 V, two 18650 cells")
wire([(210, 625), (235, 625)], RED)
out.append(f'<rect x="235" y="613" width="62" height="24" rx="4" fill="#fff" stroke="{INK}"/>')
text(266, 630, "switch", 12, "middle")
wire([(297, 625), (320, 625)], RED)
tag(320, 625, "BAT", RED)
wire([(210, 660), (235, 660)], BLACK)
tag(235, 660, "GND", BLACK)
box(470, 605, 150, 85, "#5b6770", "5 V converter", "buck, 2 A or more")
wire([(470, 630), (450, 630)], RED)
tag(450, 630, "BAT", RED, "end")
wire([(470, 668), (450, 668)], BLACK)
tag(450, 668, "GND", BLACK, "end")
wire([(620, 668), (635, 668)], "#c2185b")
tag(635, 668, "5V B", "#c2185b")

text(40, 50, "Wiring for version 2", 24, bold=True)
text(40, 76, "Coloured tags with the same name are joined together. This is a new layout, not a record of how the first car was wired.", 14, fill="#6b6558")

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1260 740" font-family="DejaVu Sans, Arial, sans-serif">'
       f'<rect width="1260" height="740" fill="#faf8f3"/>{"".join(out)}</svg>\n')
pathlib.Path(__file__).with_name("wiring.svg").write_text(svg)
