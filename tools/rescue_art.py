"""Draw the screens of the rescue payload: python3 tools/rescue_art.py
Writes rescue/art.h (palette + LZ77 packed pixels), docs/rescue.png (preview) and
romfs/openpak_home_nobox.bmp (the icon of the hekate boot entry)."""
import colorsys
import re
from PIL import Image, ImageDraw, ImageFont

BG, PLATE, DIALOG, LINE = (28, 28, 28), (46, 46, 46), (52, 52, 54), (78, 78, 82)
DARK = (24, 24, 28)
FG, SUB, ACCENT, TEAL = (242, 242, 242), (164, 164, 170), (32, 204, 255), (78, 211, 196)
W, H = 1280, 720
CARDS = [(26, 230), (342, 230), (658, 230), (974, 230)]   # x, y of the four 280 x 280 cards
CARD = 280
VERSION = re.search(r'^APP_VERSION\s*:=\s*(\S+)', open('Makefile').read(), re.M).group(1)


def font(size, bold=False):
    return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans%s.ttf' % ('-Bold' if bold else ''), size)


def center(d, cx, y, text, f, fill):
    d.text((cx - d.textlength(text, font=f) / 2, y), text, font=f, fill=fill)


def logo(d, x, y, u, fill=TEAL, hole=BG):
    d.rounded_rectangle([x, y, x + 34 * u, y + 34 * u], 9 * u, fill=fill)
    for i in range(3):
        px = x + (5 + 9 * i) * u
        d.rounded_rectangle([px, y + 10 * u, px + 7 * u, y + 17 * u], 2 * u, fill=hole)
    d.rounded_rectangle([x + 5 * u, y + 22 * u, x + 30 * u, y + 26 * u], 2 * u, fill=hole)


def main_screen():
    im = Image.new('RGB', (W, H), BG)
    d = ImageDraw.Draw(im)
    logo(d, 56, 30, 1.2)
    d.text((116, 34), 'OpenPak HOME', font=font(30, True), fill=FG)
    d.text((388, 40), 'SOS', font=font(24), fill=SUB)
    d.line([30, 88, W - 30, 88], fill=LINE, width=1)
    center(d, W / 2, 130, 'HOME startet nicht mehr? / HOME does not start?', font(28), FG)
    items = [('Design abschalten', 'Disable design'),
             ('Icon-Module aus', 'sys-icon / sys-tweak off'), ('Zurück zu hekate', 'Back to hekate'),
             ('Ausschalten', 'Power off')]
    for i, ((x, y), (de, en)) in enumerate(zip(CARDS, items)):
        d.rounded_rectangle([x, y, x + CARD, y + CARD], 18, fill=PLATE)
        cx, cy = x + CARD / 2, y + 100
        if i == 0:                                    # the logo, struck through
            logo(d, cx - 51, cy - 51, 3, TEAL, PLATE)
            d.line([cx - 60, cy + 60, cx + 60, cy - 60], fill=PLATE, width=22)
            d.line([cx - 60, cy + 60, cx + 60, cy - 60], fill=FG, width=9)
        elif i == 1:                                  # four icons, struck through
            for k, c in enumerate((ACCENT, TEAL, TEAL, ACCENT)):
                tx, ty = cx - 50 + k % 2 * 54, cy - 50 + k // 2 * 54
                d.rounded_rectangle([tx, ty, tx + 46, ty + 46], 10, fill=c)
            d.line([cx - 60, cy + 60, cx + 60, cy - 60], fill=PLATE, width=22)
            d.line([cx - 60, cy + 60, cx + 60, cy - 60], fill=FG, width=9)
        elif i == 2:                                  # arrow back
            d.line([cx - 40, cy, cx + 55, cy], fill=ACCENT, width=16)
            d.polygon([(cx - 62, cy), (cx - 20, cy - 40), (cx - 20, cy + 40)], fill=ACCENT)
        else:                                         # power symbol
            d.arc([cx - 50, cy - 46, cx + 50, cy + 54], -55, 235, fill=SUB, width=12)
            d.line([cx, cy - 62, cx, cy], fill=SUB, width=12)
        center(d, cx, y + 190, de, font(26, True), FG)
        center(d, cx, y + 228, en, font(20), SUB)
    d.line([30, 646, W - 30, 646], fill=LINE, width=1)
    foot = 'Lautstärke / Volume: wählen · select      Power: OK'
    d.text((W - 56 - d.textlength(foot, font=font(22)), 668), foot, font=font(22), fill=FG)
    d.text((56, 668), 'Version ' + VERSION, font=font(22), fill=SUB)
    return im


def dialog(title, de, en, keys='Power: OK'):
    im = Image.new('RGB', (760, 280), DIALOG)
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 759, 279], outline=LINE, width=2)
    center(d, 380, 40, title, font(32, True), FG)
    center(d, 380, 112, de, font(24), FG)
    center(d, 380, 150, en, font(20), SUB)
    center(d, 380, 222, keys, font(24, True), ACCENT)
    return im


def varsize(x):
    out = [x & 127]
    while x > 127:
        x >>= 7
        out.insert(0, x & 127 | 128)
    return out


def lz77(data):
    """Pack for the BDK's LZ_Uncompress: a marker byte, then literals or (marker, length, offset)."""
    marker = min(range(256), key=data.count)
    out, i, n, seen = [marker], 0, len(data), {}

    def note(at):
        if at + 4 <= n:
            seen.setdefault(data[at:at + 4], []).append(at)

    while i < n:
        best, off = 0, 0
        for j in reversed(seen.get(data[i:i + 4], [])[-64:]):
            k = 0
            while i + k < n and data[j + k] == data[i + k]:
                k += 1
            if k > best:
                best, off = k, i - j
        if best > 7:
            out += [marker] + varsize(best) + varsize(off)
            for at in range(i, i + best):
                note(at)
            i += best
        else:
            out += [marker, 0] if data[i] == marker else [data[i]]
            note(i)
            i += 1
    return out


def unlz77(packed):
    marker, i, out = packed[0], 1, bytearray()

    def read():
        nonlocal i
        x = 0
        while True:
            b = packed[i]
            i += 1
            x = x << 7 | b & 127
            if b < 128:
                return x

    while i < len(packed):
        c = packed[i]
        i += 1
        if c != marker:
            out.append(c)
        elif packed[i] == 0:
            out.append(marker)
            i += 1
        else:
            length, offset = read(), read()
            for _ in range(length):
                out.append(out[-offset])
    return bytes(out)


def encode(name, im):
    q = im.quantize(32, dither=Image.Dither.NONE)
    pal = q.getpalette()[:32 * 3]
    px = q.tobytes()
    out = lz77(px)
    assert unlz77(out) == px
    colors = ', '.join('0xFF%02X%02X%02X' % tuple(pal[j:j + 3]) for j in range(0, len(pal), 3))
    return ('#define %s_W %d\n#define %s_H %d\n' % (name.upper(), im.width, name.upper(), im.height)
            + 'static const u32 %s_pal[] = {%s};\n' % (name, colors)
            + 'static const u8 %s_lz[] = {%s};\n' % (name, ','.join(map(str, out)))), len(out)


screens = {
    'main_screen': main_screen(),
    'dlg_ask': dialog('Design abschalten?', 'Die Dateien werden in ein Backup verschoben.', 'The files are moved into a backup.',
                      'Power: Ja / Yes      Lautstärke / Volume: Nein / No'),
    'dlg_work': dialog('Bitte warten ...', 'Nicht ausschalten.', 'Do not power off.', ''),
    'dlg_done': dialog('Design abgeschaltet', 'Die App kann das Backup wieder laden.', 'The app can load the backup again.',
                       'Zurück zu hekate / Back to hekate ...'),
    'dlg_nothing': dialog('Nichts abzuschalten', 'Keine Design-Dateien gefunden. App einmal öffnen.', 'No design files found. Open the app once.'),
    'dlg_icons_ask': dialog('Icon-Module abschalten?', 'sys-icon, sys-tweak, sys-ticon starten nicht mehr.',
                            'These modules no longer start. Nothing else changes.',
                            'Power: Ja / Yes      Lautstärke / Volume: Nein / No'),
    'dlg_icons_done': dialog('Icon-Module abgeschaltet', 'Die Module bleiben auf der SD-Karte.', 'The modules stay on the SD card.',
                             'Zurück zu hekate / Back to hekate ...'),
    'dlg_icons_nothing': dialog('Nichts abzuschalten', 'Kein sys-icon, sys-tweak oder sys-ticon aktiv.',
                                'No sys-icon, sys-tweak or sys-ticon is active.'),
    'dlg_failed': dialog('Nicht alles abgeschaltet', 'SD-Karte am PC prüfen.', 'Not everything was switched off. Check the SD card.'),
    'dlg_nohekate': dialog('hekate nicht gefunden', 'bootloader/update.bin fehlt. Bitte ausschalten.',
                           'update.bin is missing. Please power off.'),
}
parts, total = [], 0
for name, im in screens.items():
    text, size = encode(name, im)
    parts.append(text)
    total += size
open('rescue/art.h', 'w').write('// Made by tools/rescue_art.py for %s. Do not edit.\n' % VERSION + ''.join(parts))

preview = screens['main_screen'].copy()               # with the ring the payload draws
d = ImageDraw.Draw(preview)
x, y = CARDS[0]
for t in range(6):
    o = 5 + t
    x0, y0, x1, y1 = x - o, y - o, x + CARD - 1 + o, y + CARD - 1 + o
    for k in range(x0, x1 + 1):
        for yy in (y0, y1):
            d.point((k, yy), tuple(int(c * 255) for c in colorsys.hsv_to_rgb(((k - x0 + yy - y0) % 560) / 560, .7, 1)))
    for k in range(y0, y1 + 1):
        for xx in (x0, x1):
            d.point((xx, k), tuple(int(c * 255) for c in colorsys.hsv_to_rgb(((xx - x0 + k - y0) % 560) / 560, .7, 1)))
preview.save('docs/rescue.png')

# hekate wants a 192 x 192, 32 bit BMP; "_nobox" leaves out its own frame.
icon = Image.new('RGBA', (768, 768))
logo(ImageDraw.Draw(icon), 80, 80, 608 / 34, TEAL + (255,), DARK + (255,))
icon.resize((192, 192), Image.LANCZOS).save('romfs/openpak_home_nobox.bmp')
print('image bytes:', total)
