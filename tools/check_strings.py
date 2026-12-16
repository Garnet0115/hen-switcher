#!/usr/bin/env python3
"""Verify every non-ASCII char in strings.h exists in the font atlas
charset (font_data.h FONT_CHARSET). Missing glyphs render as boxes."""
import re
import sys
import os

root = os.path.join(os.path.dirname(__file__), "..", "source")
fd = open(os.path.join(root, "font_data.h")).read()
cps = set(int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]+)", fd))
s = open(os.path.join(root, "strings.h")).read()
missing = sorted(set(ch for ch in s if ord(ch) > 127 and ord(ch) not in cps))
if missing:
    print("missing glyphs:", "".join(missing))
    sys.exit(1)
print("strings OK: all glyphs in atlas")
