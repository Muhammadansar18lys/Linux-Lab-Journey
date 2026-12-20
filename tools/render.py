#!/usr/bin/env python3
"""Render real program transcripts and source code into screenshot images.

Output screenshots: Ubuntu GNOME-Terminal style window, text taken verbatim
from the transcripts in outputs/ (produced by running ./toolkit on Ubuntu).
Code screenshots: editor-style window with syntax highlighting.
"""
import os, re, sys
from PIL import Image, ImageDraw, ImageFont
from pygments import lex
from pygments.lexers import CppLexer, MakefileLexer
from pygments.styles import get_style_by_name

ROOT = "/mnt/c/Users/ASUS/Claude Code/Major assignment completion/OSProject"
OUT = os.path.join(ROOT, "screenshots")
os.makedirs(OUT, exist_ok=True)

MONO = "/usr/share/fonts/truetype/ubuntu/UbuntuMono[wght].ttf"
MONO_B = MONO
SANS = None
for cand in ["/usr/share/fonts/truetype/ubuntu/Ubuntu[wdth,wght].ttf",
             "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
             "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"]:
    if os.path.exists(cand):
        SANS = cand
        break

FS = 19            # font size
LH = 23            # line height
PAD = 16
TITLE_H = 40

ENV = open(os.path.join(ROOT, "outputs", "env_uname.txt")).read().split("\n")
USER, HOST = ENV[1].strip(), ENV[2].strip()
PROMPT_USER = f"{USER}@{HOST}"

font = ImageFont.truetype(MONO, FS)
fontb = ImageFont.truetype(MONO_B, FS)
try:
    fontb.set_variation_by_name("Bold")
except Exception:
    pass
tfont = ImageFont.truetype(SANS, 15) if SANS else font
CW = font.getlength("M")


def window(width, height, title, body_bg, bar_bg="#2b2b2b", title_fg="#e6e6e6"):
    img = Image.new("RGB", (width + 2, height + 2), "#1a1a1a")
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([0, 0, width + 1, height + 1], radius=10, fill=bar_bg)
    d.rectangle([1, TITLE_H, width, height], fill=body_bg)
    tw = d.textlength(title, font=tfont)
    d.text(((width - tw) / 2, (TITLE_H - 17) / 2), title, font=tfont, fill=title_fg)
    # GNOME style buttons (minimise, maximise, close) on the right
    cx = width - 22
    d.ellipse([cx - 10, 10, cx + 10, 30], fill="#e95420")           # close (Ubuntu orange)
    d.line([cx - 4, 16, cx + 4, 24], fill="white", width=2)
    d.line([cx + 4, 16, cx - 4, 24], fill="white", width=2)
    for i, sym in ((1, "max"), (2, "min")):
        x = cx - 32 * i
        d.ellipse([x - 10, 10, x + 10, 30], fill="#444444")
        if sym == "max":
            d.rectangle([x - 4, 16, x + 4, 24], outline="#dddddd", width=2)
        else:
            d.line([x - 4, 24, x + 4, 24], fill="#dddddd", width=2)
    return img, d


# ----------------------------------------------------------------- terminal
MENU_START = "========================================"


def clean_transcript(text, keep_menu):
    lines = text.split("\n")
    out, i = [], 0
    while i < len(lines):
        if (not keep_menu and lines[i] == MENU_START and i + 1 < len(lines)
                and "LINUX SYSTEM ADMINISTRATION TOOLKIT" in lines[i + 1]):
            j = i
            while j < len(lines) and not lines[j].startswith("9. Exit"):
                j += 1
            i = j + 2            # skip "9. Exit" and the blank line after it
            continue
        out.append(lines[i])
        i += 1
    # collapse runs of blank lines
    res = []
    for l in out:
        if l.strip() == "" and res and res[-1].strip() == "":
            continue
        res.append(l.rstrip())
    while res and res[0].strip() == "":
        res.pop(0)
    while res and res[-1].strip() == "":
        res.pop()
    return res


def split_lines(lines, maxl=72):
    if len(lines) <= maxl:
        return [lines]
    parts, cur = [], []
    for l in lines:
        cur.append(l)
        if len(cur) >= maxl - 12 and l.strip() == "":
            parts.append(cur)
            cur = []
        elif len(cur) >= maxl:
            parts.append(cur)
            cur = []
    if cur:
        parts.append(cur)
    return parts


def render_terminal(lines, path, command="./toolkit", show_prompt=True, end_prompt=True, cwd="~/OSProject"):
    cols = max([len(l) for l in lines] + [90]) + 2
    nlines = len(lines) + (1 if show_prompt else 0) + (1 if end_prompt else 0)
    W = int(cols * CW) + 2 * PAD
    H = TITLE_H + PAD * 2 + nlines * LH
    img, d = window(W, H, f"{PROMPT_USER}: {cwd}", "#300a24")
    y = TITLE_H + PAD

    def prompt(y, cmd):
        x = PAD
        d.text((x, y), PROMPT_USER, font=fontb, fill="#8ae234"); x += d.textlength(PROMPT_USER, font=fontb)
        d.text((x, y), ":", font=font, fill="white"); x += d.textlength(":", font=font)
        d.text((x, y), cwd, font=fontb, fill="#729fcf"); x += d.textlength(cwd, font=fontb)
        d.text((x, y), "$ " + cmd, font=font, fill="white")
        return x + d.textlength("$ " + cmd, font=font)

    if show_prompt:
        prompt(y, command)
        y += LH
    for l in lines:
        tag = f"{PROMPT_USER}:{cwd}$ "
        if l.startswith(tag):                    # a shell command line in a transcript
            prompt(y, l[len(tag):])
        else:
            d.text((PAD, y), l, font=font, fill="#ffffff")
        y += LH
    if end_prompt:
        x = prompt(y, "")
        d.rectangle([x, y + 2, x + CW, y + LH - 2], fill="#ffffff")   # cursor
    img.save(path)


# ---------------------------------------------------------------- code view
STYLE = get_style_by_name("monokai")


def token_color(tt):
    while tt is not None:
        s = STYLE.styles.get(tt)
        if s:
            m = re.search(r"#([0-9a-fA-F]{6})", s)
            if m:
                return "#" + m.group(1)
        tt = tt.parent
    return "#f8f8f2"


def render_code(code_lines, first_no, path, filename, lexer):
    text = "\n".join(code_lines)
    width_cols = max(len(l.expandtabs(4)) for l in code_lines) + 8
    width_cols = max(width_cols, 100)
    W = int(width_cols * CW) + 2 * PAD
    H = TITLE_H + 34 + PAD * 2 + len(code_lines) * LH
    img, d = window(W, H, f"{filename} - OSProject - Visual Studio Code", "#272822", bar_bg="#1e1e1e")
    # editor tab
    d.rectangle([1, TITLE_H, W, TITLE_H + 34], fill="#1e1f1c")
    d.rectangle([1, TITLE_H, 20 + d.textlength(filename, font=tfont) + 30, TITLE_H + 34], fill="#272822")
    d.line([1, TITLE_H + 33, 20 + d.textlength(filename, font=tfont) + 30, TITLE_H + 33], fill="#e95420", width=2)
    d.text((20, TITLE_H + 8), filename, font=tfont, fill="#f8f8f2")
    gutter = int(CW * 6)
    y0 = TITLE_H + 34 + PAD
    for i in range(len(code_lines)):
        num = str(first_no + i).rjust(5)
        d.text((PAD - 6, y0 + i * LH), num, font=font, fill="#75715e")
    x, y = PAD + gutter, y0
    for ttype, value in lex(text, lexer):
        col = token_color(ttype)
        parts = value.split("\n")
        for k, part in enumerate(parts):
            if k > 0:
                y += LH
                x = PAD + gutter
            if part:
                part = part.expandtabs(4)
                d.text((x, y), part, font=font, fill=col)
                x += d.textlength(part, font=font)
    img.save(path)


def code_sections(src_lines):
    """Split main.cpp at its section banners; long sections are cut at blank lines."""
    starts = [0]
    for i, l in enumerate(src_lines):
        if re.match(r"//\s+(SECTION|MODULE|OPTION|INTEGRATION|MAIN MENU|GLOBAL)", l):
            starts.append(i - 1)            # include the ===== line above
    starts = sorted(set(s for s in starts if s >= 0))
    starts.append(len(src_lines))
    chunks = []
    for a, b in zip(starts, starts[1:]):
        seg = list(range(a, b))
        while seg:
            if len(seg) <= 75:
                chunks.append(seg); break
            cut = 70
            for k in range(70, 45, -1):
                if src_lines[seg[k]].strip() == "":
                    cut = k + 1; break
            chunks.append(seg[:cut]); seg = seg[cut:]
    return chunks


def main():
    made = []
    # ---- output screenshots
    outdir = os.path.join(ROOT, "outputs")
    for name in sorted(os.listdir(outdir)):
        if not re.match(r"\d\d_.*\.txt$", name):
            continue
        base = name[:-4]
        text = open(os.path.join(outdir, name)).read()
        if base.startswith("30_"):
            lines = text.rstrip("\n").split("\n")
            render_terminal(lines, os.path.join(OUT, f"out_{base}.png"), show_prompt=False)
            made.append(f"out_{base}.png"); continue
        lines = clean_transcript(text, keep_menu=base.startswith("01_"))
        parts = split_lines(lines)
        for p, part in enumerate(parts, 1):
            suffix = f"_part{p}" if len(parts) > 1 else ""
            fn = f"out_{base}{suffix}.png"
            render_terminal(part, os.path.join(OUT, fn), show_prompt=(p == 1), end_prompt=(p == len(parts)))
            made.append(fn)
    # ---- build screenshot
    build = os.path.join(ROOT, "outputs", "build.txt")
    if os.path.exists(build):
        blines = open(build).read().rstrip("\n").split("\n")
        render_terminal(blines, os.path.join(OUT, "out_00_build.png"), show_prompt=False)
        made.append("out_00_build.png")
    # ---- code screenshots
    src = open(os.path.join(ROOT, "src", "main.cpp")).read().split("\n")
    for n, seg in enumerate(code_sections(src), 1):
        lines = [src[i] for i in seg]
        fn = f"code_main_{n:02d}.png"
        render_code(lines, seg[0] + 1, os.path.join(OUT, fn), "main.cpp", CppLexer())
        made.append(fn)
    hsrc = open(os.path.join(ROOT, "src", "helper.cpp")).read().rstrip("\n").split("\n")
    render_code(hsrc, 1, os.path.join(OUT, "code_helper.png"), "helper.cpp", CppLexer())
    msrc = open(os.path.join(ROOT, "src", "Makefile")).read().rstrip("\n").split("\n")
    render_code(msrc, 1, os.path.join(OUT, "code_makefile.png"), "Makefile", MakefileLexer())
    made += ["code_helper.png", "code_makefile.png"]
    print(len(made), "images")


if __name__ == "__main__":
    main()
