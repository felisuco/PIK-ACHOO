#!/usr/bin/env python3
"""
Add the Spanish accented vowels (á é í ó ú, upper and lower case) to assets/font.ttf (Raster Forge, CC0).

The font has a standalone acute accent and Ñ, but no accented vowels. Each new glyph is a composite of the base
capital letter and the acute accent, placed at the height of the tilde of Ñ and centred over the letter.
The font only has capitals: lower case letters map to the same glyphs, as the rest of the font does.

Usage: python3 tools/add_font_accents.py [font.ttf]   (default: assets/font.ttf, changed in place)
"""
import sys

from fontTools.ttLib import TTFont
from fontTools.ttLib.tables._g_l_y_f import Glyph, GlyphComponent

path = sys.argv[1] if len(sys.argv) > 1 else 'assets/font.ttf'
font = TTFont(path)
glyf, hmtx = font['glyf'], font['hmtx']
cmap = font.getBestCmap()

def bounds(name):
    glyph = glyf[name]
    glyph.recalcBounds(glyf)
    return glyph.xMin, glyph.yMin, glyph.xMax, glyph.yMax

# The accent goes where the tilde of Ñ is: its lowest point, above the capital letters
ntilde = glyf['Ntilde']
coords, ends, _ = ntilde.getCoordinates(glyf)
cap_top = bounds('N')[3]
tilde_bottom = min(y for _, y in coords if y > cap_top)
acute_x_min, acute_y_min, acute_x_max, _ = bounds('acute')

new_glyphs = {'Aacute': ('A', 'áÁ'), 'Eacute': ('E', 'éÉ'), 'Iacute': ('I', 'íÍ'),
              'Oacute': ('O', 'óÓ'), 'Uacute': ('U', 'úÚ')}
for name, (base, chars) in new_glyphs.items():
    if name not in glyf:
        x_min, _, x_max, _ = bounds(base)
        # Centre the accent over the letter, snapped to the font's pixel grid (256 units, 8 pixels per em)
        dx = round(((x_min + x_max) - (acute_x_min + acute_x_max)) / 2 / 256) * 256
        dy = tilde_bottom - acute_y_min
        glyph = Glyph()
        glyph.numberOfContours = -1
        glyph.components = []
        for component_name, x, y in ((base, 0, 0), ('acute', dx, dy)):
            component = GlyphComponent()
            component.glyphName, component.x, component.y, component.flags = component_name, x, y, 0
            glyph.components.append(component)
        glyph.components[0].flags = 0x0200  # USE_MY_METRICS: same advance as the base letter
        glyf[name] = glyph  # Also adds it to the glyph order
        hmtx[name] = hmtx[base]
    for char in chars:
        for table in font['cmap'].tables:
            if table.isUnicode():
                table.cmap[ord(char)] = name

font.setGlyphOrder(glyf.glyphOrder)
font.save(path)  # Recalculates maxp and the bounding boxes
print(f'{path}: added {", ".join(new_glyphs)}')
