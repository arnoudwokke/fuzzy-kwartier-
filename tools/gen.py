"""Draws every phrase as large as it fits, and the digits of the countdown.

Run from the project root: python3 tools/gen.py (needs Pillow and Montserrat).
"""
import glob
import json

from PIL import Image, ImageDraw, ImageFont

FONT = [p for p in glob.glob('/usr/share/fonts/truetype/google-fonts/ofl/montserrat/*.ttf')
        if 'Italic' not in p][0]
WIDE, HIGH = 144, 122          # the room for the words
GAP = 6
S = 4                          # drawn this much larger, then reduced

HOURS = ['twaalf', 'een', 'twee', 'drie', 'vier', 'vijf', 'zes', 'zeven', 'acht', 'negen',
         'tien', 'elf']
STEPS = [['{}', 'uur'], ['vijf', 'over', '{}'], ['tien', 'over', '{}'], ['kwart', 'over', '{}'],
         ['tien voor', 'half', '{}'], ['vijf voor', 'half', '{}'], ['half', '{}'],
         ['vijf over', 'half', '{}'], ['tien over', 'half', '{}'], ['kwart', 'voor', '{}'],
         ['tien', 'voor', '{}'], ['vijf', 'voor', '{}']]


def font(size):
    f = ImageFont.truetype(FONT, size)
    f.set_variation_by_name('ExtraBold')
    return f


def ink(text, size):
    return font(size).getbbox(text)


def widest(text):
    """The largest size at which the line fits the width."""
    size = 20
    while ink(text, size + 1)[2] - ink(text, size + 1)[0] <= (WIDE - 3) and size < 90:
        size += 1
    return size


def sizes(lines):
    """Every line as wide as can be, but no taller than the block allows."""
    most = [widest(t) for t in lines]
    for cap in range(90, 10, -1):
        chosen = [min(cap, m) for m in most]
        tall = sum(ink(t, s)[3] - ink(t, s)[1] for t, s in zip(lines, chosen))
        if tall + GAP * (len(lines) - 1) <= HIGH:
            return chosen
    raise ValueError(lines)


def spread(d, text, f, width, left, y, box):
    """The line from edge to edge: the letters are stretched wider, not spaced out."""
    w, h = box[2] - box[0], box[3] - box[1]
    line = Image.new('L', (w, h), 0)
    ImageDraw.Draw(line).text((-box[0], -box[1]), text, font=f, fill=255)
    d._image.paste(255, (left, y), line.resize((width, h), Image.BOX).point(lambda v: 255 if v > 120 else 0))


def phrase(step, hour):
    lines = [t.format(HOURS[hour]) for t in STEPS[step]]
    chosen = sizes(lines)
    boxes = [ink(t, s * S) for t, s in zip(lines, chosen)]
    tall = sum(b[3] - b[1] for b in boxes) + GAP * S * (len(lines) - 1)
    im = Image.new('L', (WIDE * S, HIGH * S), 0)
    d = ImageDraw.Draw(im)
    y = (HIGH * S - tall) // 2
    for text, size, box in zip(lines, chosen, boxes):
        spread(d, text, font(size * S), (WIDE - 3) * S, (WIDE * S - (WIDE - 3) * S) // 2, y, box)
        y += box[3] - box[1] + GAP * S
    return im.resize((WIDE, HIGH), Image.BOX).point(lambda v: 255 if v > 120 else 0).convert('1')


def digits():
    """0..9, each 9 x 14, in slots of 14 pixels."""
    im = Image.new('L', (144, 14), 0)
    f = font(19 * S)
    for n in range(10):
        box = f.getbbox(str(n))
        glyph = Image.new('L', (box[2] - box[0], box[3] - box[1]), 0)
        ImageDraw.Draw(glyph).text((-box[0], -box[1]), str(n), font=f, fill=255)
        wide = 5 if n == 1 else 9
        glyph = glyph.resize((wide, 14), Image.BOX).point(lambda v: 255 if v > 110 else 0)
        im.paste(glyph, (n * 14 + (9 - wide) // 2, 0))
    return im.convert('1', dither=Image.Dither.NONE)


def rows(image):
    """The picture as the watch keeps it: rows of 20 bytes, leftmost pixel lowest bit."""
    px = image.load()
    out = []
    for y in range(image.height):
        row = bytearray(20)
        for x in range(image.width):
            if px[x, y]:
                row[x // 8] |= 1 << (x % 8)
        out.append(row)
    return out


def pack_bytes(image):
    """Each row XOR the one above, then run lengths (src/c/unpack.c)."""
    previous, flat = bytes(20), bytearray()
    for row in rows(image):
        flat += bytes(a ^ b for a, b in zip(row, previous))
        previous = row
    out, i = bytearray(), 0

    def run_at(i):
        n = 1
        while i + n < len(flat) and n < 130 and flat[i + n] == flat[i]:
            n += 1
        return n

    while i < len(flat):
        n = run_at(i)
        if n >= 3:                      # 128..255: the next byte, 3..130 times
            out += bytes([128 + n - 3, flat[i]])
            i += n
        else:                           # 0..127: 1..128 bytes as they are
            j = i
            while j < len(flat) and j - i < 128 and run_at(j) < 3:
                j += 1
            out += bytes([j - i - 1]) + flat[i:j]
            i = j
    return bytes(out)


def pictures():
    for step in range(len(STEPS)):
        for hour in range(12):
            yield f'p{step:02d}_{hour:02d}', f'P{step:02d}_{hour:02d}', phrase(step, hour)
    yield 'digits', 'DIGITS', digits()


def main():
    media = [{'type': 'bitmap', 'name': 'MENU_ICON', 'file': 'images/menu_icon.png',
              'menuIcon': True}]
    names, total = [], 0
    for file, name, image in pictures():
        data = pack_bytes(image)
        open(f'resources/phrases/{file}.bin', 'wb').write(data)
        total += len(data)
        media.append({'type': 'raw', 'name': name, 'file': f'phrases/{file}.bin'})
        names.append(name)
    phrases = names[:-1]
    open('src/c/phrases.h', 'w').write('\n'.join(
        ['// Generated by tools/gen.py', '#pragma once', '', f'#define WORDS_HEIGHT {HIGH}', '',
         'static const uint32_t PHRASES[12][12] = {']
        + ['  {' + ', '.join('RESOURCE_ID_' + n for n in phrases[i:i + 12]) + '},'
           for i in range(0, 144, 12)] + ['};', '']))
    icon = Image.new('1', (25, 25), 0)
    d = ImageDraw.Draw(icon)
    d.ellipse([1, 1, 23, 23], outline=1, width=2)
    d.line([12, 12, 12, 5], fill=1, width=2)
    d.line([12, 12, 18, 12], fill=1, width=2)
    icon.save('resources/images/menu_icon.png')
    package = json.load(open('package.json'))
    package['pebble']['resources']['media'] = media
    json.dump(package, open('package.json', 'w'), indent=2)
    print(len(phrases), 'phrases,', total, 'bytes packed')


if __name__ == '__main__':
    main()
