#!/usr/bin/env python3
"""Draw the application flowchart and the integration sequence diagram."""
from PIL import Image, ImageDraw, ImageFont
import os

ROOT = "/mnt/c/Users/ASUS/Claude Code/Major assignment completion/OSProject"
OUT = os.path.join(ROOT, "screenshots")
SANS = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
SANSB = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
F = ImageFont.truetype(SANS, 20)
FB = ImageFont.truetype(SANSB, 20)
FS = ImageFont.truetype(SANS, 17)

BLUE, ORANGE, GREEN, GREY, RED = "#dbe9f8", "#fde3cf", "#dff3dc", "#eeeeee", "#f9d6d5"
LINE = "#333333"


def center_text(d, box, text, font=F):
    x0, y0, x1, y1 = box
    lines = text.split("\n")
    h = len(lines) * (font.size + 6)
    y = (y0 + y1) / 2 - h / 2
    for l in lines:
        w = d.textlength(l, font=font)
        d.text(((x0 + x1) / 2 - w / 2, y), l, font=font, fill="black")
        y += font.size + 6


def rect(d, cx, cy, w, h, text, fill=BLUE, rounded=False, font=F):
    box = (cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2)
    if rounded:
        d.rounded_rectangle(box, radius=h / 2, fill=fill, outline=LINE, width=3)
    else:
        d.rectangle(box, fill=fill, outline=LINE, width=3)
    center_text(d, box, text, font)
    return box


def diamond(d, cx, cy, w, h, text, fill=ORANGE):
    pts = [(cx, cy - h / 2), (cx + w / 2, cy), (cx, cy + h / 2), (cx - w / 2, cy)]
    d.polygon(pts, fill=fill, outline=LINE, width=3)
    center_text(d, (cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2), text, FS)


def arrow(d, pts, label=None, lpos=None):
    d.line(pts, fill=LINE, width=3, joint="curve")
    (x1, y1), (x2, y2) = pts[-2], pts[-1]
    import math
    a = math.atan2(y2 - y1, x2 - x1)
    s = 14
    p1 = (x2 - s * math.cos(a - 0.4), y2 - s * math.sin(a - 0.4))
    p2 = (x2 - s * math.cos(a + 0.4), y2 - s * math.sin(a + 0.4))
    d.polygon([(x2, y2), p1, p2], fill=LINE)
    if label:
        d.text(lpos, label, font=FB, fill="#b5361c")


def main_flowchart():
    W, H = 1700, 1900
    img = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(img)
    d.text((W / 2 - d.textlength("Figure: Application Flowchart", font=FB) / 2, 20),
           "Figure: Application Flowchart", font=FB, fill="black")
    cx = 560
    rect(d, cx, 100, 260, 70, "START", GREEN, rounded=True)
    arrow(d, [(cx, 135), (cx, 175)])
    rect(d, cx, 225, 520, 100, "Initialise: getcwd() -> project dir,\ndetect input mode, write log entry")
    arrow(d, [(cx, 275), (cx, 320)])
    rect(d, cx, 370, 520, 100, "Reap finished test processes\n(waitpid WNOHANG) & show MAIN MENU")
    arrow(d, [(cx, 420), (cx, 460)])
    rect(d, cx, 500, 420, 80, "Read choice (getline)")
    arrow(d, [(cx, 540), (cx, 590)])
    diamond(d, cx, 670, 360, 160, "Numeric and\nbetween 1 and 9?")
    # invalid branch
    arrow(d, [(cx - 180, 670), (150, 670), (150, 560)], "No", (300, 635))
    rect(d, 150, 500, 240, 110, "Show\n'Invalid choice'\nmessage", RED, font=FS)
    arrow(d, [(150, 445), (150, 370), (cx - 260, 370)])
    arrow(d, [(cx, 750), (cx, 800)], "Yes", (cx + 10, 755))
    diamond(d, cx, 880, 300, 150, "Choice = 9 ?")
    arrow(d, [(cx + 150, 880), (1300, 880), (1300, 1660)], "Yes", (cx + 170, 845))
    arrow(d, [(cx, 955), (cx, 1010)], "No", (cx + 10, 960))
    rect(d, cx, 1060, 520, 90, "Dispatch to selected module function\n(switch statement)")
    # module boxes
    mods = ["1 System Information", "2 Process Monitoring", "3 File & Directory Mgmt",
            "4 Process Creation fork()", "5 Process Execution exec()", "6 Termination & Sync",
            "7 File Permissions", "8 Advanced + Integration"]
    y0 = 1150
    for i, m in enumerate(mods):
        col, row = i % 2, i // 2
        bx = cx - 140 + col * 280
        by = y0 + 30 + row * 68
        rect(d, bx, by, 270, 56, m, GREY, font=FS)
    arrow(d, [(cx, 1105), (cx, 1150)])
    arrow(d, [(cx, 1150 + 4 * 68), (cx, 1470)])
    rect(d, cx, 1520, 560, 100, "Sub-menu -> validate input -> perform\noperation -> success/error message -> LOG")
    arrow(d, [(cx, 1570), (cx, 1620)])
    rect(d, cx, 1665, 440, 80, "Press Enter to continue")
    arrow(d, [(cx + 220, 1665), (1000, 1665), (1000, 370), (cx + 260, 370)])
    d.text((1010, 1000), "return to\nmain menu", font=FS, fill="#555555")
    rect(d, 1300, 1720, 420, 100, "Terminate test processes,\nlog exit, print Goodbye")
    arrow(d, [(1300, 1770), (1300, 1800)])
    rect(d, 1300, 1840, 260, 70, "END", GREEN, rounded=True)
    img.save(os.path.join(OUT, "diagram_flowchart.png"))


def integration_sequence():
    W, H = 1600, 1180
    img = Image.new("RGB", (W, H), "white")
    d = ImageDraw.Draw(img)
    title = "Figure: Integration Challenge - process sequence"
    d.text((W / 2 - d.textlength(title, font=FB) / 2, 20), title, font=FB, fill="black")
    P, C = 420, 1150
    rect(d, P, 100, 420, 70, "Parent  (toolkit)", BLUE)
    rect(d, C, 100, 420, 70, "Child  (forked)", ORANGE)
    d.line([(P, 135), (P, 1120)], fill="#999999", width=3)
    d.line([(C, 520), (C, 960)], fill="#999999", width=3)
    steps = [
        (190, "1. mkdir(\"StudentRecords\", 0755)"),
        (260, "2. create StudentRecords/student.txt"),
        (330, "3. chmod(file, 0644)"),
        (400, "4. pid = fork()"),
    ]
    for y, t in steps:
        rect(d, P, y, 520, 54, t, GREY, font=FS)
    arrow(d, [(P + 260, 400), (C - 30, 400), (C, 470)], "fork()", (760, 360))
    rect(d, C, 520, 520, 64, "fork() returned 0 -> child", ORANGE, font=FS)
    rect(d, C, 620, 560, 80, "5. execl(\"./helper\", \"helper\",\n   \"StudentRecords/student.txt\")", ORANGE, font=FS)
    rect(d, C, 740, 560, 80, "Process image replaced by helper\n(same PID) - prints student report", GREEN, font=FS)
    rect(d, C, 860, 420, 64, "helper returns 0  -> exit(0)", ORANGE, font=FS)
    rect(d, P, 600, 520, 90, "6. waitpid(pid, &status, 0)\n   (parent BLOCKED)", BLUE, font=FS)
    arrow(d, [(C - 210, 860), (P + 40, 860), (P, 690)], "SIGCHLD / exit status", (640, 820))
    rect(d, P, 960, 560, 70, "7. WIFEXITED / WEXITSTATUS -> status 0", BLUE, font=FS)
    rect(d, P, 1060, 560, 70, "8. backup -> backup/student.txt.<time>.bak", GREEN, font=FS)
    img.save(os.path.join(OUT, "diagram_integration.png"))


main_flowchart()
integration_sequence()
print("diagrams done")
