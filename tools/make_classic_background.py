#!/usr/bin/env python3
"""
Make assets/images/backgrounds/classic.png: the background of the original game (sky, mountain, sand and ground
line), built from the sprite sheet like the game used to build it. The net isn't in it: the game draws it on top of
every background. Run it again if the sprite sheet changes.
Usage: python3 tools/make_classic_background.py
"""
import re
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parent.parent
sheet = Image.open(root / 'assets/images/sprite_sheet.png').convert('RGBA')
sprites_text = (root / 'src/view/sprites.hpp').read_text(encoding='utf-8')


def sprite(name):
    m = re.search(r'constexpr SDL_FRect %s \{\s*\.x = (\d+),\s*\.y = (\d+),\s*\.w = (\d+),\s*\.h = (\d+)' % name,
                  sprites_text)
    x, y, w, h = map(int, m.groups())
    return sheet.crop((x, y, x + w, y + h))


def put(image, name, x, y, w, h):
    tile = sprite(name)
    if tile.size != (w, h):
        tile = tile.resize((w, h), Image.NEAREST)
    image.alpha_composite(tile, (x, y))


width, height = 432, 304
bg = Image.new('RGBA', (width, height), (255, 255, 255, 255))
for i in range(width // 16):
    for j in range(12):
        put(bg, 'objects_sky_blue', i * 16, j * 16, 16, 16)
put(bg, 'objects_mountain', 0, 188, 432, 64)
for i in range(width // 16):
    put(bg, 'objects_ground_red', i * 16, 248, 16, 16)
put(bg, 'objects_ground_line_leftmost', 0, 264, 16, 16)
for i in range(1, width // 16 - 1):
    put(bg, 'objects_ground_line', i * 16, 264, 16, 16)
put(bg, 'objects_ground_line_rightmost', width - 16, 264, 16, 16)
for i in range(width // 16):
    for j in range(2):
        put(bg, 'objects_ground_yellow', i * 16, 280 + j * 16, 16, 16)
bg.convert('RGB').save(root / 'assets/images/backgrounds/classic.png', optimize=True)
print('assets/images/backgrounds/classic.png', bg.size)
