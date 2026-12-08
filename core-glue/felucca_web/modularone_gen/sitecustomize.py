# SPDX-License-Identifier: GPL-3.0-only
# Modular One's generate step (core_modularone.cmake GEN_PYTHON puts this folder first on PYTHONPATH, so every
# generator build.py starts imports it): Pillow's BASIC text layout for every font. tools/gen_font.py renders Silkscreen
# (a pixel font: no kerning, no OpenType features asked for) over Latin-1, 32..255; with libraqm (the build's Pillow)
# raqm_layout() fails on U+0085 (NEL, a line-break control), where the BASIC layout gives its plain advance, as a
# Pillow without libraqm (gen_font.py's own fallback: "without it, none") does. The fonts and their pixels are
# otherwise the same.
try:
    from PIL import ImageFont as _IF

    _truetype = _IF.truetype

    def _basic_truetype(font=None, size=10, index=0, encoding="", layout_engine=None):
        return _truetype(font, size, index, encoding, _IF.Layout.BASIC if layout_engine is None else layout_engine)

    _IF.truetype = _basic_truetype
except Exception:  # (no Pillow here: nothing to change)
    pass
