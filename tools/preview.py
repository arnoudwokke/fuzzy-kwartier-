"""Draws the face as src/c/main.c does, for previews and the screenshot.
"""
import math

from PIL import Image, ImageDraw, ImageFont

import gen


def face(hour, minute, quarters, days=None, place='top', rise=516, sets=989, moon=20):
    s = Image.new('L', (144, 168), 0)
    d = ImageDraw.Draw(s)
    d.fontmode = '1'
    rounded = (minute + 7) // 15 * 3 if quarters else (minute + 2) // 5
    if rounded == 12:
        rounded, hour = 0, hour + 1
    spoken = (hour + (rounded >= 4)) % 12
    s.paste(255, (0, 25), gen.phrase(rounded, spoken))

    width = 138 if days is None or place != 'top' else (113 if days < 10 else 101)
    d.rectangle([3, 5, 3 + width - 1, 20], outline=255)
    a, b = 3 + rise * width // 1440, 3 + sets * width // 1440
    d.rectangle([a, 5, b - 1, 20], fill=255)
    turn = math.cos(2 * math.pi * moon / 1000)
    for dy in range(-6, 7):
        w = [6, 6, 6, 5, 4, 3, 0][abs(dy)]
        edge = int(w * turn)
        lo, hi = (edge, w) if moon < 500 else (-w, -edge)
        if hi > lo:
            d.line([12 + lo, 13 + dy, 12 + hi, 13 + dy], fill=255)
    d.ellipse([6, 7, 18, 19], outline=255)
    now = 3 + (NOW[0] * 60 + NOW[1]) * (width - 1) // 1440
    d.rectangle([now - 2, 6, now + 2, 19], fill=0)
    d.rectangle([now, 2, now + 1, 23], fill=255)

    if days is not None:
        x0, y0 = (109, 3) if place == 'top' else (109, 130)
        size = 33
        if days < 10 and place == 'top':
            x0, size = 121, 21
            d.ellipse([121, 3, 141, 23], fill=255)
        else:
            d.rounded_rectangle([x0, y0, x0 + 32, y0 + 19], 4, fill=255)
        sheet = gen.digits().convert('L')
        text = str(days)
        wide = sum((5 if c == '1' else 9) + 2 for c in text) - 2
        x = x0 + (size - wide) // 2
        for c in text:
            w = 5 if c == '1' else 9
            left = int(c) * 14 + (9 - w) // 2
            s.paste(0, (x, y0 + 3), sheet.crop((left, 0, left + w, 14)))
            x += w + 2

    parts = (minute + 7) % 15 + 1 if quarters else (minute + 2) % 5 + 1
    if not quarters:
        d.rectangle([0, 164, parts * 144 // 5 - 1, 165], fill=255)
    else:
        for i in range(15):
            a, b = i * 144 // 15 + 1, (i + 1) * 144 // 15 - 1
            d.rectangle([a, 161 if i < parts else 166, b, 167], fill=255)
        for part, tall in ((2, 5), (7, 9), (12, 5)):
            x = (part * 144 // 15 + (part + 1) * 144 // 15) // 2
            d.rectangle([x - 1, 158 - tall, x, 158], fill=255)
    return s


NOW = (15, 0)


def at(hour, minute, *args, **kwargs):
    global NOW
    NOW = (hour, minute)
    return face(hour, minute, *args, **kwargs)


def sheet(items, path, columns=2, s=3):
    rows = (len(items) + columns - 1) // columns
    out = Image.new('L', (columns * (144 * s + 14) + 14, rows * (168 * s + 46) + 14), 200)
    d = ImageDraw.Draw(out)
    for n, (label, image) in enumerate(items):
        x, y = 14 + (n % columns) * (144 * s + 14), 14 + (n // columns) * (168 * s + 46)
        out.paste(image.resize((144 * s, 168 * s), Image.NEAREST), (x, y))
        d.text((x + 72 * s, y + 168 * s + 20), label, font=gen.font(22), fill=0, anchor='mm')
    out.save(path)
