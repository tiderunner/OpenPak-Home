#!/usr/bin/env python3
"""The start screen's two pictures, from the project's console screenshots (games and profile
picture already blurred): romfs/start_{openpak,switch}.rgb.z, 512x288 RGB, zlib."""
import os
import zlib
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
for name, src in (("openpak", "home-new-openpak.jpg"), ("switch", "home-new.jpg")):
    im = Image.open(os.path.join(ROOT, "docs", src)).convert("RGB").resize((512, 288), Image.LANCZOS)
    out = os.path.join(ROOT, "romfs", f"start_{name}.rgb.z")
    with open(out, "wb") as f:
        f.write(zlib.compress(im.tobytes(), 9))
    print(out, os.path.getsize(out))
