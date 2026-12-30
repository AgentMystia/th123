# Text on game textures

[Font setup](../src/input/font.cpp) owns the base color ramp and style. The
[draw loop](../src/text/draw.cpp) writes into the texture buffer supplied by
the caller. `stride` counts 32-bit pixels. Bind both `pixels` and `destination`
before every draw. Outline mode temporarily replaces `pixels` with a scratch
image and frees it after writing the result to `destination`.

```sh
python tools/match.py --module input --module text
python tools/test_cpp.py --module text
```

When the text module is selected, its LTCG group also compiles
[font.cpp](../src/input/font.cpp). VC8 can then see that destroying a
temporary font does not throw. The input-only file list and profile
tests link the standalone `input/font.obj` from the same source. This
keeps the exception cleanup of other font users unchanged. The font and
image tests use the text group directly. Linking the input group ahead of
it can select a private calling convention for string assignment when
parsing a tag.

## Layout and coverage

The [rasterizer](../src/text/glyph.cpp) asks GDI for a `GGO_GRAY4_BITMAP`
mask. Each byte holds a coverage from 0 through 16. Each scan line starts on a
DWORD boundary. Ink begins at the cell origin plus the left bearing, with the
top aligned to the font ascent minus the vertical glyph bearing. The pen
advances by the cell increment and the configured spacing.

The bottom bound is exclusive. A glyph whose right edge equals the texture
width still fits. If the right edge exceeds the width and wrapping is
enabled, the pen moves down one line. The returned extents still use the
bounds computed before that move. The caller must supply enough rows for
any wrapped line and leave space for bearings, annotations and accents.

The outline pass skips the outer border. Covered pixels become opaque and
their color channels are multiplied by `min(alpha + 33, 256) / 256` with
integer truncation. Empty pixels retain their RGB values and pick up the
largest alpha among the four immediate horizontal and vertical neighbors.

## Shift JIS input

At `004129c6` the game loads four bytes at a Shift JIS lead byte and uses
the low word. It passes the lead byte to GDI in the high half of the
character code. Only two bytes are consumed. A final lead byte without a
trail byte produces no glyph.

The matching build defines `TH123_MATCH_RETAIL_LAYOUT` for this module.
Provide four readable bytes starting at every lead byte, including a
truncated one. The tests pad short inputs and check the following glyph
separately. With the macro unset, the draw loop reads only two bytes,
which can include the string terminator.

## Markup

[The tag parser](../src/text/tags.cpp) accepts the following forms. A tag
name is required. Spaces, tabs, newlines and equals signs separate fields.
An opening angle bracket without a closing bracket consumes the remaining
text. Color values require six characters.

| Form | Effect |
| --- | --- |
| `<br>` | Reset the horizontal pen to the left margin and advance a line. |
| `<color=RRGGBB>` | Set the solid color, or replace the lower endpoint of a gradient. Non-hex digits contribute zero. |
| `</color>` | Discard all nested overrides and restore the style colors. |
| `<accent>...</accent>` | Draw a period above each glyph, centered on the cell. For gradients the dot uses the top color. |
| `<ruby=reading>...</ruby>` | Draw a reading above the span at one third of the base font height if space permits. |

Ruby width is estimated from the byte length. Spacing uses the number of
Shift JIS characters. The reading draws through another `CFont` with the same
optional measurement pointers, so it can replace the reported text bounds.
Both endpoints of the reading's color ramp inherit the base font's top
color. The inner target starts at the saved horizontal pen and one
reading height above the saved vertical pen. The original
width, height and row stride are passed through to `00411a00`.

## Verification

[The x86 test](../tests/text/font_test.cpp) measures the locally available
face through GDI and checks every bitmap and outline pixel, including row
padding. It exercises single and double-byte characters, a trailing lead
byte, markup, clipping and the different bounds for automatic and explicit
line breaks. The test compares each accent pixel with GDI's period mask.
It also checks the positions, colors and measured bounds of mixed-width
and long ruby readings against a separately drawn font. It runs without
game assets or a Direct3D device.

A 20-field color tag exercises repeated growth of the string deque. The
test checks its pixels against the two-field case and verifies the
providers of `_Growmap` and `_Xlen` in the LINK map. It also checks that
the private `CFont` methods for drawing and markup come from
`text_ltcg.obj`. The [image test](../tests/image/image_text_test.cpp) checks
the requested RGB value after drawing into a texture with padded rows.

[The manifest](../config/text.csv) records exact functions for font
setup, binding the annotation target, setting and resetting colors,
acquiring and releasing GDI state, walking the input string, parsing
markup, drawing glyphs, applying outlines and decoding hex digits.
It verifies the tag strings and both identity matrices. The exception
handler and unwind table for `CFont::ParseTag` at `00412240` are checked in the
[full build](../config/metadata/exceptions.csv).

`DrawAccent` at `00412090` remains a reference. Its 416 generated bytes
differ in register allocation from the 417-byte original and contribute
no matched game bytes.
