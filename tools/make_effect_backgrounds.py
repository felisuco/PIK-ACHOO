#!/usr/bin/env python3
"""
Make the backgrounds with effects, from the pictures in assets/images/backgrounds/source/:
- karaoke.png (the karaoke of the Murcia LAN Party) and karaoke_neon.png (the light of its neon sign)
- lan_party.png (the Murcia LAN Party) and lan_party_leds.png, lan_party_screens.png (its RGB lights and screens)
- effects.png: the small sprites of the effects (music notes and a phone flash), see view::BackgroundEffects
The pictures are cut to the field's shape (432x304, here at 2x: 864x608), darkened and blurred a bit so the
Pikachus and the ball stand out, and get a floor (a stage, a sports hall floor). The light layers keep only the
bright parts of the original picture: the game draws them glowing (added light) and changing over time.
Usage: python3 tools/make_effect_backgrounds.py
"""
import colorsys
import random
from pathlib import Path
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter

root = Path(__file__).resolve().parent.parent
out = root / 'assets/images/backgrounds'
S = 2                       # Scale of the images: 2x the field
W, H = 432 * S, 304 * S
FLOOR_Y = 258 * S           # Top of the floor (the Pikachus stand on y = 273)


def field_crop(path):
    im = Image.open(path).convert('RGB')
    w, h = im.width, round(im.width * 304 / 432)
    if h > im.height:
        h, w = im.height, round(im.height * 432 / 304)
    left, top = (im.width - w) // 2, (im.height - h) // 2
    return im.crop((left, top, left + w, top + h)).resize((W, H), Image.LANCZOS)


def darken(im):
    return ImageEnhance.Brightness(im.filter(ImageFilter.GaussianBlur(1.2))).enhance(0.58)


def light_layer(im, keep, region=None, skip=()):
    """
    The bright pixels for which keep(h, s, v) is true, with their brightness as opacity (the rest clear)
    region: where to look (x0, y0, x1, y1); skip: boxes left out (in field coordinates, 432x304)
    """
    layer = Image.new('RGBA', im.size, (0, 0, 0, 0))
    src, dst = im.load(), layer.load()
    x0, y0, x1, y1 = region or (0, 0, im.width, im.height)
    for y in range(y0, y1):
        for x in range(x0, x1):
            if any(a * S <= x < c * S and b * S <= y < d * S for a, b, c, d in skip):
                continue
            r, g, b = src[x, y]
            h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
            if keep(h, s, v):
                dst[x, y] = (r, g, b, int(255 * min(1.0, (v - 0.55) / 0.35)))
    return layer.filter(ImageFilter.GaussianBlur(1.5))


def white(layer):
    """The same layer in white: the game tints it (color modulation)"""
    alpha = layer.getchannel('A')
    return Image.merge('RGBA', (*Image.new('L', layer.size, 255).split() * 3, alpha))


def stage_floor(im):
    d = ImageDraw.Draw(im)
    rnd = random.Random(7)
    plank_h = 7 * S
    for i, y in enumerate(range(FLOOR_Y, H, plank_h)):
        shade = 112 + (i % 2) * 10
        d.rectangle((0, y, W, y + plank_h), fill=(shade, 66 + (i % 2) * 6, 34))
        d.line((0, y, W, y), fill=(70, 38, 18), width=S)
        x = rnd.randrange(0, 60 * S)
        while x < W:
            d.line((x, y, x, y + plank_h), fill=(78, 42, 20), width=S)
            x += rnd.randrange(50 * S, 90 * S)
    # The front edge of the stage, lit
    d.rectangle((0, FLOOR_Y - 2 * S, W, FLOOR_Y + S), fill=(196, 130, 70))
    d.line((0, FLOOR_Y + 2 * S, W, FLOOR_Y + 2 * S), fill=(60, 30, 14), width=S)


def hall_floor(im):
    d = ImageDraw.Draw(im)
    for y in range(FLOOR_Y, H):
        t = (y - FLOOR_Y) / (H - FLOOR_Y)
        d.line((0, y, W, y), fill=(int(58 + 22 * t), int(84 + 20 * t), int(122 + 18 * t)))
    # A line of the court where the Pikachus stand, and the edge of the floor
    d.rectangle((0, 276 * S, W, 277 * S), fill=(225, 225, 210))
    d.rectangle((0, FLOOR_Y - S, W, FLOOR_Y + S), fill=(30, 40, 60))


def effects_sheet():
    """32x32 cells: two music notes and a flash (white, the game tints them)"""
    sheet = Image.new('RGBA', (96, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(sheet)
    black = (0, 0, 0, 255)
    # A quaver (eighth note)
    d.ellipse((4, 20, 16, 29), fill=(255, 255, 255, 255), outline=black, width=2)
    d.rectangle((13, 4, 16, 25), fill=(255, 255, 255, 255), outline=black)
    d.polygon([(16, 4), (26, 11), (26, 16), (16, 10)], fill=(255, 255, 255, 255), outline=black)
    # Two beamed notes
    for x in (34, 50):
        d.ellipse((x, 21, x + 11, 29), fill=(255, 255, 255, 255), outline=black, width=2)
        d.rectangle((x + 8, 6, x + 11, 25), fill=(255, 255, 255, 255), outline=black)
    d.rectangle((42, 4, 61, 9), fill=(255, 255, 255, 255), outline=black)
    # A flash: a soft white light
    for r in range(16, 0, -1):
        a = int(255 * (1 - r / 16) ** 1.5)
        d.ellipse((80 - r, 16 - r, 80 + r, 16 + r), fill=(255, 255, 255, a))
    return sheet


karaoke = field_crop(root / 'assets/images/backgrounds/source/karaoke.png')
neon = light_layer(karaoke, lambda h, s, v: v > 0.72 and s > 0.3, (0, 15 * S, 150 * S, 90 * S))
bg = darken(karaoke)
stage_floor(bg)
bg.save(out / 'karaoke.png', optimize=True)
neon.save(out / 'karaoke_neon.png', optimize=True)

lan = field_crop(root / 'assets/images/backgrounds/source/lan_party.png')
# Not lights: the flag of the Murcia LAN Party, and the people in front (their clothes)
not_lights = ((100, 40, 152, 190), (130, 100, 175, 165), (320, 160, 432, 258))
# RGB lights: bright cyan, blue, purple, pink and green (not skin, wood or clothes: red, orange, yellow)
leds = light_layer(lan, lambda h, s, v: v > 0.65 and s > 0.6 and 0.25 < h < 0.95, (0, 50 * S, W, FLOOR_Y),
                   not_lights)
screens = light_layer(lan, lambda h, s, v: v > 0.88 and s < 0.25, (0, 50 * S, W, FLOOR_Y), not_lights)
bg = darken(lan)
hall_floor(bg)
bg.save(out / 'lan_party.png', optimize=True)
white(leds).save(out / 'lan_party_leds.png', optimize=True)
screens.save(out / 'lan_party_screens.png', optimize=True)

effects_sheet().save(out / 'effects.png', optimize=True)
for name in ('karaoke', 'karaoke_neon', 'lan_party', 'lan_party_leds', 'lan_party_screens', 'effects'):
    p = out / (name + '.png')
    print(p.relative_to(root), Image.open(p).size, p.stat().st_size // 1024, 'KB')
