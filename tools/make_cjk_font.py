#!/usr/bin/env python3
"""
Make assets/font_cjk.otf and assets/font_cjk_sc.otf: Noto Sans CJK JP Bold and Noto Sans CJK SC Bold (SIL Open Font
License 1.1), cut down to the characters of the game's texts (include/pikaball/common.hpp): the Japanese and Korean
ones in the first, the Chinese ones (simplified) in the second, with the shapes of each language. The full fonts are
over 16 MB; these, a few KB.
The game uses it for the characters that its main font (assets/font.ttf, only Latin letters) doesn't have.
Noto Sans CJK has every CJK script, Korean hangul included: one font is enough for both languages.
Run it again after changing the Japanese or Korean texts.

Usage: python3 tools/make_cjk_font.py [NotoSansCJK-Bold.ttc]
       (default: /usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc, from the fonts-noto-cjk package)
"""
import re
import sys
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTCollection

root = Path(__file__).resolve().parent.parent
source = sys.argv[1] if len(sys.argv) > 1 else '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc'
text_file = (root / 'include/pikaball/common.hpp').read_text(encoding='utf-8')


def is_cjk(c):
    """Japanese, Chinese and Korean characters (and full-width marks): what the main font lacks"""
    o = ord(c)
    return 0x3000 <= o <= 0x9FFF or 0xAC00 <= o <= 0xD7AF or 0x3130 <= o <= 0x318F or 0xFF00 <= o <= 0xFFEF


# Each Text is {es, en, ja, ko, zh}
texts = [re.findall(r'"((?:[^"\\]|\\.)*)"', body)
         for body in re.findall(r'inline constexpr Text \w+ \{(.*?)\};', text_file, re.S)]
jp_chars = sorted({c for t in texts for s in t[2:4] for c in s if is_cjk(c)})
sc_chars = sorted({c for t in texts for s in t[4:5] for c in s if is_cjk(c)})
collection = TTCollection(source)


def make(font_name, chars, out):
    font = next(f for f in collection.fonts if f['name'].getDebugName(4) == font_name)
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
    font.save(out)
    print(f'{out}: {len(chars)} characters, {out.stat().st_size} bytes')
    # The collection's fonts share tables: read it again for the next one
    return font


make('Noto Sans CJK JP Bold', jp_chars, root / 'assets/font_cjk.otf')
collection = TTCollection(source)
make('Noto Sans CJK SC Bold', sc_chars, root / 'assets/font_cjk_sc.otf')
