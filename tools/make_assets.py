#!/usr/bin/env python3
"""Builds the RUNFLOW visual assets.

Outputs (resources/):
  rf_body.fnt / rf_body.png      Inter Regular BMFont (40 px base)
  rf_head.fnt / rf_head.png      Inter SemiBold BMFont (40 px base)
  rf_round_sharp|med|soft.png    9-slice rounded rectangles (white, alpha)
  rf_shadow.png                  9-slice soft drop shadow
  rf_gradient_v.png              vertical fade (white -> transparent)
  rf_glow.png                    radial glow
  icons/rf_<name>.png            64x64 white line icons

Run with the tools venv:  .tools/venv/bin/python tools/make_assets.py
"""
from __future__ import annotations

import math
import os
import sys
import zipfile

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RES = os.path.join(ROOT, "resources")
ICONS = os.path.join(RES, "icons")
FONT_ZIP = os.path.join(ROOT, ".tools", "fonts", "inter.zip")
FONT_DIR = os.path.join(ROOT, ".tools", "fonts")

os.makedirs(ICONS, exist_ok=True)


def ensure_font(name: str) -> str:
    target = os.path.join(FONT_DIR, name + ".ttf")
    if not os.path.exists(target) and os.path.exists(FONT_ZIP):
        with zipfile.ZipFile(FONT_ZIP) as z:
            with z.open("extras/ttf/" + name + ".ttf") as src, open(target, "wb") as dst:
                dst.write(src.read())
    if not os.path.exists(target):
        sys.exit("missing font " + name)
    return target


# --------------------------------------------------------------------------- BMFont


def build_bmfont(ttf: str, base_name: str, px: int = 40) -> None:
    font = ImageFont.truetype(ttf, px)
    ascent, descent = font.getmetrics()
    chars = [chr(c) for c in range(32, 127)]

    glyphs = {}
    for ch in chars:
        bbox = font.getbbox(ch, anchor="ls")
        adv = font.getlength(ch)
        l, t, r, b = bbox
        w, h = max(0, r - l), max(0, b - t)
        glyphs[ch] = dict(l=l, t=t, w=w, h=h, adv=adv)

    atlas_w = 512
    pad = 3
    x = pad
    y = pad
    row_h = 0
    placed = {}
    for ch in chars:
        g = glyphs[ch]
        w, h = g["w"], g["h"]
        if x + w + pad > atlas_w:
            x = pad
            y += row_h + pad
            row_h = 0
        placed[ch] = (x, y)
        x += w + pad
        row_h = max(row_h, h)
    atlas_h = y + row_h + pad
    # round up to power of two
    ph = 1
    while ph < atlas_h:
        ph *= 2

    atlas = Image.new("L", (atlas_w, ph), 0)
    for ch in chars:
        g = glyphs[ch]
        if g["w"] <= 0 or g["h"] <= 0:
            continue
        img = Image.new("L", (g["w"], g["h"]), 0)
        d = ImageDraw.Draw(img)
        d.text((-g["l"], -g["t"]), ch, font=font, fill=255, anchor="ls")
        atlas.paste(img, placed[ch])

    rgba = Image.merge("RGBA", (Image.new("L", atlas.size, 255),) * 3 + (atlas,))
    rgba.save(os.path.join(RES, base_name + ".png"))

    line_height = int(round(px * 1.28))
    base = int(round(ascent))
    lines = []
    lines.append(
        f'info face="Inter" size={px} bold=0 italic=0 charset="" unicode=1 stretchH=100 '
        f'smooth=1 aa=1 padding={pad},{pad},{pad},{pad} spacing=1,1'
    )
    lines.append(f"common lineHeight={line_height} base={base} scaleW={atlas_w} scaleH={ph} pages=1 packed=0")
    lines.append(f'page id=0 file="{base_name}.png"')
    lines.append(f"chars count={len(chars)}")
    for ch in chars:
        g = glyphs[ch]
        gx, gy = placed[ch]
        yoff = int(round(ascent + g["t"]))
        lines.append(
            f"char id={ord(ch)} x={gx} y={gy} width={g['w']} height={g['h']} "
            f"xoffset={int(round(g['l']))} yoffset={yoff} xadvance={int(round(g['adv']))} page=0 chnl=15"
        )
    lines.append("kernings count=0")
    with open(os.path.join(RES, base_name + ".fnt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print("font", base_name, atlas.size, "line", line_height, "base", base)


# --------------------------------------------------------------------------- shapes


def rounded_panel(radius: int, size: int = 96, ss: int = 4) -> Image.Image:
    big = Image.new("L", (size * ss, size * ss), 0)
    d = ImageDraw.Draw(big)
    d.rounded_rectangle(
        (0, 0, size * ss - 1, size * ss - 1), radius=radius * ss, fill=255
    )
    img = big.resize((size, size), Image.LANCZOS)
    return Image.merge("RGBA", (Image.new("L", img.size, 255),) * 3 + (img,))


def shadow_panel(size: int = 128, radius: int = 20, blur: int = 14) -> Image.Image:
    margin = size // 4
    big = Image.new("L", (size, size), 0)
    d = ImageDraw.Draw(big)
    d.rounded_rectangle(
        (margin, margin, size - margin, size - margin), radius=radius, fill=255
    )
    big = big.filter(ImageFilter.GaussianBlur(blur))
    return Image.merge("RGBA", (Image.new("L", big.size, 255),) * 3 + (big,))


def gradient_v(w: int = 8, h: int = 256) -> Image.Image:
    img = Image.new("RGBA", (w, h))
    px = img.load()
    for y in range(h):
        a = int(round(255 * (1.0 - y / (h - 1)) ** 1.4))
        for x in range(w):
            px[x, y] = (255, 255, 255, a)
    return img


def glow(size: int = 256) -> Image.Image:
    img = Image.new("L", (size, size), 0)
    px = img.load()
    c = (size - 1) / 2
    for y in range(size):
        for x in range(size):
            d = math.hypot(x - c, y - c) / c
            a = max(0.0, 1.0 - d) ** 2.2
            px[x, y] = int(round(255 * a))
    return Image.merge("RGBA", (Image.new("L", img.size, 255),) * 3 + (img,))


# --------------------------------------------------------------------------- icons

S = 64  # output size
SS = 6  # supersampling
U = S * SS / 24.0  # one icon-grid unit in supersampled pixels
STROKE = int(2.1 * U)


def canvas():
    img = Image.new("L", (S * SS, S * SS), 0)
    return img, ImageDraw.Draw(img)


def P(x, y):
    return (x * U, y * U)


def line(d, pts, width=STROKE):
    pts = [P(x, y) for x, y in pts]
    d.line(pts, fill=255, width=width, joint="curve")
    r = width / 2
    for x, y in (pts[0], pts[-1]):
        d.ellipse((x - r, y - r, x + r, y + r), fill=255)


def circle(d, cx, cy, rad, width=STROKE):
    box = (P(cx - rad, cy - rad), P(cx + rad, cy + rad))
    box = (box[0][0], box[0][1], box[1][0], box[1][1])
    d.ellipse(box, outline=255, width=width)


def disc(d, cx, cy, rad):
    box = (P(cx - rad, cy - rad), P(cx + rad, cy + rad))
    d.ellipse((box[0][0], box[0][1], box[1][0], box[1][1]), fill=255)


def poly(d, pts):
    d.polygon([P(x, y) for x, y in pts], fill=255)


def arc(d, cx, cy, rad, start, end, width=STROKE):
    b = P(cx - rad, cy - rad) + P(cx + rad, cy + rad)
    d.arc(b, start=start, end=end, fill=255, width=width)


def rrect(d, x0, y0, x1, y1, rad, fill=True, width=STROKE):
    box = (P(x0, y0)[0], P(x0, y0)[1], P(x1, y1)[0], P(x1, y1)[1])
    if fill:
        d.rounded_rectangle(box, radius=rad * U, fill=255)
    else:
        d.rounded_rectangle(box, radius=rad * U, outline=255, width=width)


def icon_home(d):
    line(d, [(3.5, 11.5), (12, 4), (20.5, 11.5)])
    line(d, [(5.8, 10.2), (5.8, 19.5), (18.2, 19.5), (18.2, 10.2)])
    line(d, [(10, 19.5), (10, 14.2), (14, 14.2), (14, 19.5)])


def icon_stats(d):
    line(d, [(3, 20), (21, 20)])
    for i, h in enumerate([7, 12, 9, 15]):
        x = 5 + i * 4.2
        line(d, [(x, 20), (x, 20 - h)], width=int(STROKE * 1.25))


def icon_clock(d):
    circle(d, 12, 12, 8.6)
    line(d, [(12, 6.8), (12, 12), (15.6, 14.2)])


def icon_customize(d):
    for y, kx in [(6.5, 9.0), (12.0, 15.0), (17.5, 7.5)]:
        line(d, [(3.5, y), (20.5, y)], width=int(STROKE * 0.9))
        disc(d, kx, y, 2.3)
        disc(d, kx, y, 2.3)


def icon_gear(d):
    cx = cy = 12
    for i in range(8):
        a = i * math.pi / 4
        x0, y0 = cx + math.cos(a) * 6.4, cy + math.sin(a) * 6.4
        x1, y1 = cx + math.cos(a) * 9.6, cy + math.sin(a) * 9.6
        line(d, [(x0, y0), (x1, y1)], width=int(STROKE * 1.4))
    circle(d, cx, cy, 6.3, width=int(STROKE * 1.2))
    disc(d, cx, cy, 2.0)


def icon_trophy(d):
    line(d, [(7.5, 4), (16.5, 4)])
    line(d, [(8, 4), (8.6, 10.2), (10.4, 13), (13.6, 13), (15.4, 10.2), (16, 4)])
    arc(d, 6.0, 8.2, 3.4, 90, 270)
    arc(d, 18.0, 8.2, 3.4, -90, 90)
    line(d, [(12, 13), (12, 17)])
    line(d, [(8.2, 19.8), (15.8, 19.8)])
    line(d, [(10, 17), (14, 17)])


def icon_star(d):
    pts = []
    for i in range(10):
        a = -math.pi / 2 + i * math.pi / 5
        rad = 9.6 if i % 2 == 0 else 4.4
        pts.append((12 + math.cos(a) * rad, 12 + math.sin(a) * rad))
    poly(d, pts)


def icon_target(d):
    circle(d, 12, 12, 9.0)
    circle(d, 12, 12, 5.2)
    disc(d, 12, 12, 1.8)


def icon_check(d):
    line(d, [(4.5, 12.5), (9.8, 17.6), (19.5, 6.6)], width=int(STROKE * 1.25))


def icon_close(d):
    line(d, [(6, 6), (18, 18)], width=int(STROKE * 1.2))
    line(d, [(18, 6), (6, 18)], width=int(STROKE * 1.2))


def icon_plus(d):
    line(d, [(12, 4.5), (12, 19.5)], width=int(STROKE * 1.2))
    line(d, [(4.5, 12), (19.5, 12)], width=int(STROKE * 1.2))


def icon_up(d):
    poly(d, [(12, 6), (19.5, 16.5), (4.5, 16.5)])


def icon_down(d):
    poly(d, [(12, 18), (19.5, 7.5), (4.5, 7.5)])


def icon_lock(d):
    rrect(d, 5.2, 10.6, 18.8, 20.2, 2.6, fill=False, width=STROKE)
    arc(d, 12, 10.4, 4.6, 180, 360)
    line(d, [(7.4, 10.4), (7.4, 11.2)])
    line(d, [(16.6, 10.4), (16.6, 11.2)])
    disc(d, 12, 15.2, 1.5)


def icon_play(d):
    poly(d, [(8, 4.8), (19.5, 12), (8, 19.2)])


def icon_flag(d):
    line(d, [(6.5, 3.5), (6.5, 20.5)], width=int(STROKE * 1.1))
    line(d, [(6.5, 5.2), (19, 5.2), (16.4, 8.6), (19, 12), (6.5, 12)], width=int(STROKE * 1.05))


def icon_bolt(d):
    poly(d, [(13.4, 2.5), (5.2, 13.4), (11.2, 13.4), (10.2, 21.5), (18.8, 10.2), (12.8, 10.2)])


def icon_export(d):
    line(d, [(12, 3.8), (12, 14.2)])
    line(d, [(7.4, 9.8), (12, 14.4), (16.6, 9.8)])
    line(d, [(4.2, 15.8), (4.2, 20), (19.8, 20), (19.8, 15.8)])


def icon_folder(d):
    line(d, [(3.6, 6.8), (9.4, 6.8), (11.2, 9.0), (20.4, 9.0), (20.4, 18.8), (3.6, 18.8), (3.6, 6.8)], width=int(STROKE * 0.95))


def icon_fire(d):
    # flame
    pts = [(12, 2.6), (16.8, 8.2), (17.8, 13.2), (15.6, 18.0), (12, 20.6),
           (8.2, 18.2), (6.2, 13.6), (7.4, 9.6), (9.6, 11.4), (9.4, 7.2)]
    poly(d, pts)
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))


def icon_spark(d):
    # four point sparkle
    pts = []
    for i in range(8):
        a = -math.pi / 2 + i * math.pi / 4
        rad = 10.0 if i % 2 == 0 else 3.2
        pts.append((12 + math.cos(a) * rad, 12 + math.sin(a) * rad))
    poly(d, pts)


ICON_DRAWERS = {
    "home": icon_home, "stats": icon_stats, "clock": icon_clock, "customize": icon_customize,
    "gear": icon_gear, "trophy": icon_trophy, "star": icon_star, "target": icon_target,
    "check": icon_check, "close": icon_close, "plus": icon_plus, "up": icon_up, "down": icon_down,
    "lock": icon_lock, "play": icon_play, "flag": icon_flag, "bolt": icon_bolt,
    "export": icon_export, "folder": icon_folder, "spark": icon_spark,
}


def build_icons() -> None:
    for name, fn in ICON_DRAWERS.items():
        img, d = canvas()
        fn(d)
        alpha = img.resize((S, S), Image.LANCZOS)
        white = Image.new("L", alpha.size, 255)
        Image.merge("RGBA", (white, white, white, alpha)).save(os.path.join(ICONS, "rf_" + name + ".png"))

    # contact sheet for visual review (not shipped in resources/)
    sheet = Image.new("RGBA", (S * 10, S * 2), (22, 26, 36, 255))
    for i, name in enumerate(ICON_DRAWERS):
        im = Image.open(os.path.join(ICONS, "rf_" + name + ".png"))
        sheet.alpha_composite(im, ((i % 10) * S, (i // 10) * S))
    review = os.path.join(ROOT, ".tools", "icon_sheet.png")
    sheet.save(review)
    print("icons", len(ICON_DRAWERS), "sheet", review)


def main() -> None:
    build_bmfont(ensure_font("Inter-Regular"), "rf_body")
    build_bmfont(ensure_font("Inter-SemiBold"), "rf_head")
    rounded_panel(5).save(os.path.join(RES, "rf_round_sharp.png"))
    rounded_panel(14).save(os.path.join(RES, "rf_round_med.png"))
    rounded_panel(24).save(os.path.join(RES, "rf_round_soft.png"))
    shadow_panel().save(os.path.join(RES, "rf_shadow.png"))
    gradient_v().save(os.path.join(RES, "rf_gradient_v.png"))
    glow().save(os.path.join(RES, "rf_glow.png"))
    build_icons()
    print("assets written to", RES)


if __name__ == "__main__":
    main()
