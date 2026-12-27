# Draws the pixel art in art/
#   py tools/pixels.py art                 everything
#   py tools/pixels.py art fire box        just those two
#   py tools/pixels.py art --sheet x.png   also saves one big picture of all of it
# Needs Pillow (py -m pip install pillow)
import os
import sys
from PIL import Image

# one letter per color, same as art/palette.gpl. A dot is see-through
COLORS = {
    'K': (18, 53, 43), 'G': (72, 99, 90), 'E': (138, 143, 134), 'M': (197, 203, 192), 'W': (245, 249, 243),
    'N': (42, 22, 38), 'D': (67, 36, 58), 'R': (185, 47, 22), 'O': (255, 122, 26), 'S': (232, 207, 154),
    'B': (122, 74, 42), 'C': (201, 138, 75), 'U': (47, 109, 181), 'L': (124, 196, 232), 'P': (79, 163, 124),
    'Y': (255, 201, 31),  # only for things with power
}


def grid(text):
    return [list(row) for row in text.split()]


def blank(w, h, color='.'):
    return [[color] * w for _ in range(h)]


def rect(pic, x, y, w, h, color):
    for j in range(max(y, 0), min(y + h, len(pic))):
        for i in range(max(x, 0), min(x + w, len(pic[0]))):
            pic[j][i] = color


def stamp(pic, x, y, text):
    for j, row in enumerate(text.split()):
        for i, color in enumerate(row):
            if color != '.' and 0 <= y + j < len(pic) and 0 <= x + i < len(pic[0]):
                pic[y + j][x + i] = color
    return pic


# ---- Pebble ----

PEBBLE = """
................
................
................
.....KKKKKK.....
...KKPPPPPPKK...
..KEEPPPPPEEEK..
..KEEEEPEEEEEK..
.KEEEEEEEEEEEEK.
.KEEEEEEEEEEEEK.
.KEEEEEEEEEEEEK.
.KEEEEEEEEEEEEK.
.KEEEEEEEEEEEEK.
.KGEEEEEEEEEEGK.
..KGGGGGGGGGGK..
...KKKKKKKKKK...
................
"""


def pebble(eyes, mouth, mouth_at, extra=None):
    def draw(frame):
        pic = grid(PEBBLE)
        if extra:
            stamp(pic, *extra)
        for x in (4, 10):
            if frame:
                stamp(pic, x, 9, 'KK')
            else:
                stamp(pic, x, 8, eyes)
        return stamp(pic, *mouth_at, mouth)
    return draw


pebble_ask = pebble('WK KK', 'KK KK', (7, 11))
pebble_think = pebble('KW KK', 'KKK', (8, 11), (12, 1, '.GG .GG G..'))
pebble_tired = pebble('EE KK', 'KKKK', (6, 11), (13, 1, 'L. LU UU'))
pebble_wow = pebble('WK KK', 'KKKK KRRK .KK.', (6, 10))
icon = pebble('WK KK', 'K..K .KK.', (6, 10))


# ---- things you make in part 1 ----

FIRE = ["""
................
.......KK.......
......KOK.......
.....KOOK..K....
.....KOOOKKOK...
....KOOOOOOOK...
...KOOOOOOOOOK..
...KOOOSOOOOOK..
..KOOOSSSOOOOK..
..KOOSSSSOOSOK..
..KOOSSSSSSSOK..
..KOOSSSSSSOOK..
...KOOSSSSOOK...
....KOOOOOOK....
.....KKKKKK.....
................
""", """
................
................
........KK......
...K....KOK.....
..KOK..KOOK.....
..KOOKKOOOOK....
..KOOOOOOOOOK...
..KOOOOOSOOOK...
..KOOOOSSSOOOK..
..KOSOOSSSSOOK..
..KOSSSSSSSOOK..
..KOOSSSSSSOOK..
...KOOSSSSOOK...
....KOOOOOOK....
.....KKKKKK.....
................
"""]


def fire(frame):
    pic = grid(FIRE[frame % 2])
    return [row[::-1] for row in pic] if frame > 1 else pic


def water(frame):
    return grid("""
................
.......KK.......
......KUUK......
......KUUK......
.....KUUUUK.....
.....KULUUK.....
....KUULUUUK....
....KULUUUUK....
...KUULUUUUUK...
...KULUUUUUUK...
...KULUUUUUUK...
...KUULUUUUUK...
....KUULUUUK....
.....KUUUUK.....
......KKKK......
................
""")


def rock(frame):
    return grid("""
................
................
................
.....KKKKK......
....KMMMEEK.....
...KMMEEEEEK....
..KMMEEEEEEEK...
..KMEEEEEEEEK...
.KMEEEEEEKEEEK..
.KMEEEEEKEEEEGK.
.KEEEEEEEEEEGGK.
.KEEEEEEEEEGGGK.
.KEGGGGGGGGGGGK.
..KKKKKKKKKKKK..
................
................
""")


def copper(frame):
    return grid("""
................
................
................
................
....KKKKKKKK....
...KSSSSSSSSK...
..KSSSSSSSSSSK..
..KKKKKKKKKKKK..
.KCCCCCCCCCCCCK.
.KCCCCCCCCCCCCK.
.KCCCCCCCCCCCCK.
.KBBBBBBBBBBBBK.
.KKKKKKKKKKKKKK.
................
................
................
""")


def sand(frame):
    return grid("""
................
................
................
................
................
.......KK.......
......KSSK......
.....KSSSSK.....
....KSSSSCSK....
...KSSCSSSSSK...
..KSSSSSSSCSSK..
.KSSSCSSSSSSSSK.
.KSSSSSSCSSSCSK.
.KKKKKKKKKKKKKK.
................
................
""")


def wire(frame):
    return grid("""
................
..KKKKKKKKKKKK..
..KMMMMMMMMMMK..
..KKKKKKKKKKKK..
....KCCCCCCK....
....KBBBBBBK....
....KCCCCCCK....
....KBBBBBBK....
....KCCCCCCKCC..
....KBBBBBBK.C..
....KCCCCCCK.C..
....KBBBBBBK.C..
..KKKKKKKKKKKK..
..KMMMMMMMMMMK..
..KKKKKKKKKKKK..
................
""")


def battery(frame):
    return grid("""
................
...KKKKKKKKKK...
...KCCCCCCCCK...
...KCCCCCCCCK...
...KMMMMMMMMK...
...KMMMMMMMMK...
...KKKKKKKKKK...
...KCCCCCCCCK...
...KCCCCCCCCK...
...KMMMMMMMMK...
...KMMMMMMMMK...
...KKKKKKKKKK...
.KKKBBBBBBBBKKK.
.KBBBBBBBBBBBBK.
.KKKKKKKKKKKKKK.
................
""")


def magnet(frame):
    pic = grid("""
................
....KKKKKKKK....
...KRRRRRRRRK...
..KRRRRRRRRRRK..
..KRRRKKKKRRRK..
..KCCCK..KCCCK..
..KBBBK..KBBBK..
..KCCCK..KCCCK..
..KBBBK..KBBBK..
..KMMMK..KMMMK..
..KKKKK..KKKKK..
................
................
................
................
................
""")
    # a bit of iron that sticks to it, then drops
    return stamp(pic, 2, 12 if frame else 10, 'KKKKKKKKKKKK KEEEEEEEEEEK KKKKKKKKKKKK')


def relay(frame):
    pic = grid("""
................
................
................
................
................
................
.KMK......KMMK..
.KMKKKKKK.KKKK..
.KMKCCCCK..KMK..
.KMKBBBBK..KMK..
.KMKCCCCK..KMK..
.KMKBBBBK..KMK..
.KKKKKKKKKKKKKK.
.KBBBBBBBBBBBBK.
.KKKKKKKKKKKKKK.
................
""")
    if frame:  # off, the arm is up
        return stamp(pic, 1, 1, '.........KKKK .....KKKKMMK .KKKKMMMKKKK KKMMMKKKK.... KMKKK........ KMK......KKKK')
    return stamp(pic, 1, 3, 'KKKKKKKKKKKKK KMMMMMMMMMMMK KMKKKKKKKYYKK KMK.....KKYYK KMKKKKKK.KKKK')


def silicon(frame):
    return grid("""
................
.......KKK......
......KLLEK.....
.....KLLEEEK....
....KLLLEEEEK...
...KLLLLEEEEGK..
...KLLLEEEEEGK..
...KLLLEEEEGGK..
...KLLEEEEEGGK..
...KLLEEEEGGGK..
....KLEEEEGGK...
.....KEEEGGK....
......KEEGK.....
.......KKK......
................
................
""")


def transistor(frame):
    pic = grid("""
................
....KKKKKKKK....
...KGGGGGGGGK...
..KGGGGGGGGGGK..
..KGMMMMMGGGGK..
..KGGGGGGGGGGK..
..KGMMMGGGGGGK..
..KGGGGGGGGGGK..
..KKKKKKKKKKKK..
..KMK.KMMK.KMK..
..KMK.KMMK.KMK..
..KMK.KMMK.KMK..
..KMK.KMMK.KMK..
..KMK.KMMK.KMK..
..KKK.KKKK.KKK..
................
""")
    if frame:  # a little power on the middle leg lets it through the other two
        rect(pic, 7, 9, 2, 5, 'Y')
    if frame == 2:
        rect(pic, 3, 9, 1, 5, 'Y')
        rect(pic, 12, 9, 1, 5, 'Y')
    return pic


def hand(frame):
    pic = grid("""
................
.KKKKKK.........
.KMMMMK.........
.KMKKMK.........
.KMKKMK.........
.KMKKMK.........
.KMKKMK.........
.KMKKMK.........
.KMKKMK.........
.KMMMMK.........
.KMGGMK.........
.KMGGMK.........
.KMMMMK.........
.KKKKKK.........
................
................
""")
    if not frame:
        rect(pic, 3, 10, 2, 2, 'Y')
    y = 6 if frame else 3
    rect(pic, 3, y, 2, 3, 'W')
    return stamp(pic, 5, y - 1, '...KKKK... KKKCCCKKK. CCCCCCCKUK KKKBCCCKUK ..KCCCCKUK ..KBCCCKKK ...KKKK...')


# ---- the compiler, 20 x 20, and the box, 48 x 40 ----

def compiler(frame):
    pic = blank(20, 20)
    if frame < 3:  # the paper goes in at the top
        stamp(pic, 3, 1 + 2 * frame, 'KKKKKK KWWWWK KWKKWK KWWWWK KWKKWK KWWWWK')
    stamp(pic, 1, 5, 'KKKKKKKKKK KCCCCCCCCK .KCCCCCCK. ..KCCCCK..')
    stamp(pic, 1, 9, 'KKKKKKKKKK ' + 'KPPPPPPPPK ' * 7 + 'KKKKKKKKKK .KK....KK.')
    rect(pic, 3, 11, 4, 4, 'N')
    x, y = [(3, 11), (5, 11), (5, 13), (3, 13)][frame]
    rect(pic, x, y, 2, 2, 'S')
    rect(pic, 8, 11, 1, 2, 'Y')
    # and 1s and 0s come out of the side, as holes
    stamp(pic, 11, 11, 'KKKKKKKK WWWWWWWK WWWWWWWK WWWWWWWK KKKKKKKK')
    for i in range(3):
        if '110100'[(i - frame) % 6] == '1':
            pic[13][12 + 2 * i] = 'K'
    return pic


def box(frame):
    pic = blank(48, 40)
    rect(pic, 2, 2, 44, 32, 'K')
    rect(pic, 3, 3, 42, 30, 'P')
    rect(pic, 3, 3, 42, 1, 'M')
    rect(pic, 7, 34, 5, 2, 'K')
    rect(pic, 36, 34, 5, 2, 'K')
    # screen
    rect(pic, 6, 6, 24, 16, 'K')
    rect(pic, 7, 7, 22, 14, 'N')
    heights = [1, 3, 6, 9, 11, 9, 6, 3]
    for i in range(7):
        h = heights[(i + 2 * frame) % 8]
        rect(pic, 8 + 3 * i, 20 - h, 2, h, 'Y')
    # lamps, the last bar in binary
    for i in range(4):
        rect(pic, 33 + 3 * i, 7, 2, 2, 'Y' if h >> (3 - i) & 1 else 'G')
    # switches
    for i, up in enumerate((1, 0, 1, 1)):
        rect(pic, 33 + 3 * i, 14, 2, 5, 'K')
        rect(pic, 33 + 3 * i, 14 if up else 17, 2, 2, 'W')
    # paper
    rect(pic, 9, 26, 18, 1, 'K')
    rect(pic, 10, 27, 16, 11, 'K')
    rect(pic, 11, 27, 14, 10, 'W')
    for y, row in enumerate(('K.KK.K', 'KK..K.', '.K.KKK')):
        for x, hole in enumerate(row):
            if hole == 'K':
                pic[29 + 3 * y][12 + 2 * x] = 'K'
    return pic


# ---- the planet, 160 x 80 ----

def planet(frame):
    pic = blank(160, 80, 'N')
    # not behind the words
    stars = [(9, 5), (28, 6), (48, 4), (66, 6), (87, 5), (108, 4), (124, 8), (4, 26), (8, 45), (66, 47), (131, 24), (154, 38)]
    for i, (x, y) in enumerate(stars):
        pic[y][x] = 'E' if (i + frame) % 4 == 0 else 'M'

    # moon
    for y, half in enumerate((3, 5, 6, 7, 7, 8, 8, 8, 8, 7, 7, 6, 5, 3)):
        rect(pic, 143 - half, 11 + y, half * 2, 1, 'S')
    rect(pic, 138, 15, 3, 3, 'C')
    rect(pic, 145, 20, 3, 2, 'C')
    rect(pic, 146, 14, 2, 2, 'C')

    # volcano
    x, top, bottom = 116, 28, 62
    for y in range(top, bottom):
        d = y - top
        half = 6 + d * 2 // 3 + d * d // 70
        rect(pic, x - half, y, half * 2, 1, 'B')
        rect(pic, x + 2 + d // 3, y, half - 2 - d // 3, 1, 'D')

    # sea
    rect(pic, 0, 58, 160, 22, 'U')
    waves = [(4, 61, 7), (24, 60, 5), (41, 63, 8), (13, 66, 6), (55, 61, 5), (33, 69, 7), (5, 71, 5), (58, 67, 4)]
    for i, (wx, y, w) in enumerate(waves):
        rect(pic, wx + (0, 1, 2, 1)[(frame + i) % 4], y, w, 1, 'L')

    # ground
    shore = [76, 74, 73, 71, 70, 69, 68, 66, 65, 63, 60, 58, 55, 50, 44, 38, 30, 20, 8, 0, 0, 0]
    for i, left in enumerate(shore):
        rect(pic, left, 58 + i, 160 - left, 1, 'D' if i < 15 else 'N')
    for rx, y, w in [(84, 65, 5), (103, 69, 4), (126, 66, 6), (146, 70, 5), (76, 70, 3)]:
        rect(pic, rx, y, w, 1, 'B')

    # lava
    rect(pic, x - 5, top, 10, 2, 'O')
    for lx, w, length in [(-6, 3, 5), (-2, 4, 15), (3, 3, 9)]:
        length += frame in (1, 2)
        rect(pic, x + lx, top + 1, w, length, 'O')
        rect(pic, x + lx + 1, top + 1 + length, w - 2, 1, 'O')

    return stamp(pic, 90, 60, '.PPPP. EPPPEE EKEEKE EEEEEE GEEEEG')


# ---- saving ----

PICTURES = {  # name: (drawing, frames)
    'pebble-ask': (pebble_ask, 2), 'pebble-think': (pebble_think, 2), 'pebble-tired': (pebble_tired, 2), 'pebble-wow': (pebble_wow, 2),
    'fire': (fire, 4), 'water': (water, 1), 'rock': (rock, 1), 'copper': (copper, 1), 'sand': (sand, 1), 'wire': (wire, 1),
    'battery': (battery, 1), 'magnet': (magnet, 2), 'relay': (relay, 2), 'silicon': (silicon, 1), 'transistor': (transistor, 3),
    'hand': (hand, 2), 'icon': (icon, 1), 'compiler': (compiler, 4), 'box': (box, 4), 'planet': (planet, 4),
}


def image(name, pic):
    if len({len(row) for row in pic}) > 1:
        sys.exit(f'{name} has a row that is too long or too short: ' + str([len(row) for row in pic]))
    img = Image.new('RGBA', (len(pic[0]), len(pic)))
    img.putdata([COLORS[c] + (255,) if c != '.' else (0, 0, 0, 0) for row in pic for c in row])
    return img


def sheet(images, path):
    page = Image.new('RGBA', (1310, 1500), COLORS['W'])
    x = y = tallest = 0
    for name, img in images.items():
        big = img.resize([n * (8 if name == 'planet' else 4 if name[:3] == 'box' or name[:6] == 'planet' else 5) for n in img.size], Image.NEAREST)
        if name[:6] == 'planet' and name not in ('planet', 'planet-2'):
            continue
        if x + big.width > page.width:
            x, y, tallest = 0, y + tallest + 8, 0
        page.alpha_composite(big, (x, y))
        x, tallest = x + big.width + 8, max(tallest, big.height)
    page.save(path)


def main():
    args = sys.argv[1:]
    if not args:
        sys.exit('py tools/pixels.py art [names]')
    sheet_path = None
    if '--sheet' in args:
        i = args.index('--sheet')
        sheet_path = args[i + 1]
        del args[i:i + 2]
    images = {}
    for name in args[1:] or PICTURES:
        draw, frames = PICTURES[name]
        for frame in range(frames):
            file = name + (f'-{frame + 1}' if frame else '')
            images[file] = image(file, draw(frame))
            images[file].save(os.path.join(args[0], file + '.png'), optimize=True)
    if sheet_path:
        sheet(images, sheet_path)
    print(f'Drew {len(images)} pictures')


if __name__ == '__main__':
    main()
