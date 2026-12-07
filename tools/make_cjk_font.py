#!/usr/bin/env python3
"""
Make assets/font_cjk.otf: Noto Sans CJK JP Bold (SIL Open Font License 1.1), cut down to the Japanese and Korean
characters of the game's texts (include/pikaball/common.hpp). The full font is over 16 MB; this one, a few KB.
The game uses it for the characters that its main font (assets/font.ttf, only Latin letters) doesn't have.
Noto Sans CJK has every CJK script, Korean hangul included: one font is enough for both languages.
Run it again after changing the Japanese or Korean texts.

Usage: python3 tools/make_cjk_font.py [NotoSansCJK-Bold.ttc]
       (default: /usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc, from the fonts-noto-cjk package)
"""
import sys
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTCollection

root = Path(__file__).resolve().parent.parent
source = sys.argv[1] if len(sys.argv) > 1 else '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc'
texts = (root / 'include/pikaball/common.hpp').read_text(encoding='utf-8')
# Japanese and Korean characters (and full-width marks): what the main font lacks
chars = sorted({c for c in texts
                if 0x3000 <= ord(c) <= 0x9FFF or 0xAC00 <= ord(c) <= 0xD7AF or 0x3130 <= ord(c) <= 0x318F
                or 0xFF00 <= ord(c) <= 0xFFEF})

collection = TTCollection(source)
font = next(f for f in collection.fonts if f['name'].getDebugName(4) == 'Noto Sans CJK JP Bold')
options = subset.Options()
options.layout_features = []  # No ligatures or vertical forms: plain horizontal text
options.name_IDs = ['*']      # Keep the copyright and license notices
options.notdef_outline = True
subsetter = subset.Subsetter(options)
subsetter.populate(unicodes=[ord(c) for c in chars])
subsetter.subset(font)
# Line height: just the characters (0.88 em up, 0.12 down), not the font's extra room (1.16 up, 0.29 down), so the
# game can use it as big as its main font's capitals without making the lines of text taller
font['hhea'].ascent, font['hhea'].descent, font['hhea'].lineGap = 880, -120, 0
os2 = font['OS/2']
os2.usWinAscent, os2.usWinDescent = 880, 120
os2.sTypoAscender, os2.sTypoDescender, os2.sTypoLineGap = 880, -120, 0
out = root / 'assets/font_cjk.otf'
font.save(out)
print(f'{out}: {len(chars)} characters, {out.stat().st_size} bytes')
