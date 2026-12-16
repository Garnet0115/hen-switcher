#!/usr/bin/env python3
"""Generate icon.jpg (256x256) for hen-switcher.

Motif: two stacked layers (profiles) with swap arrows between them,
on the same dark card palette as the GUI. Pure PIL geometry.
"""
import math
import os

from PIL import Image, ImageDraw

S = 256
BG = (11, 14, 20)
CARD = (35, 45, 66)
CARD2 = (26, 33, 49)
LINE = (70, 88, 120)
ACCENT = (230, 0, 18)
GREEN = (46, 196, 107)
BLUE = (61, 155, 245)
WHITE = (242, 245, 250)


def rounded(draw, box, r, fill, outline=None, width=1):
    draw.rounded_rectangle(box, radius=r, fill=fill, outline=outline,
                           width=width)


def layer(draw, cx, cy, w, h, fill, outline):
    # Diamond-ish stacked layer (isometric plate).
    pts = [(cx, cy - h // 2), (cx + w // 2, cy), (cx, cy + h // 2),
           (cx - w // 2, cy)]
    draw.polygon(pts, fill=fill, outline=outline)


def arrow(draw, x0, y0, x1, y1, color, width=13):
    draw.line([(x0, y0), (x1, y1)], fill=color, width=width)
    ang = math.atan2(y1 - y0, x1 - x0)
    for da in (2.65, -2.65):
        hx = x1 + 30 * math.cos(ang + da)
        hy = y1 + 30 * math.sin(ang + da)
        draw.line([(x1, y1), (hx, hy)], fill=color, width=width)


def main():
    img = Image.new("RGB", (S, S), BG)
    d = ImageDraw.Draw(img)
    rounded(d, (10, 10, S - 10, S - 10), 44, CARD2, LINE, 3)
    # Two profile layers.
    layer(d, 128, 84, 168, 64, CARD, BLUE)
    layer(d, 128, 172, 168, 64, CARD, GREEN)
    # Swap arrows on the sides.
    arrow(d, 52, 108, 52, 150, ACCENT)
    arrow(d, 204, 150, 204, 108, WHITE)
    out = os.path.join(os.path.dirname(__file__), "..", "icon.jpg")
    img.save(out, "JPEG", quality=92)
    print("wrote", os.path.normpath(out))


if __name__ == "__main__":
    main()
