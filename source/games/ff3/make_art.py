#!/usr/bin/env python3
"""Menu art. make_art.py COVER OUT_DIR

COVER: the US box, 512 px wide (libretro-thumbnails, Super Nintendo, "Final Fantasy III (USA)").
Writes icon.png (48x48, the cover's Mog under its logo) and banner.png (256x128, the
cover's gold logo with the sword, cut out, with an outline, depth and a shadow)."""
import sys
import numpy as np
from PIL import Image, ImageFilter
from scipy import ndimage as nd

cover, out = sys.argv[1:3]
c = Image.open(cover).convert("RGB")

# Icon: the logo across the top, Mog large below it, on the cover's purple.
S = 384
bg = c.crop((20, 175, 212, 312)).resize((S, 274), Image.LANCZOS)
icon = Image.new("RGB", (S, S))
icon.paste(bg, (0, S - 274))
logo = c.crop((20, 24, 398, 178)).resize((S, 156), Image.LANCZOS)
icon.paste(logo, (0, 0))
m = Image.new("L", (S, 156), 255); a = np.asarray(m).copy(); a[-46:] = np.linspace(255, 0, 46)[:, None]
under = c.crop((20, 175 - 23, 212, 175)).resize((S, 46), Image.LANCZOS)
icon.paste(under, (0, S - 274)); icon.paste(logo, (0, 0), Image.fromarray(a))
icon.resize((48, 48), Image.LANCZOS).filter(ImageFilter.UnsharpMask(0.7, 90, 0)).save(f"{out}/icon.png")

# Logo and sword: gold (green well above blue) or bright, joined and cleaned.
x0, y0, x1, y1 = 22, 20, 398, 248
a = np.asarray(c).astype(int)[y0:y1, x0:x1]
r, g, b = a[..., 0], a[..., 1], a[..., 2]
mask = ((g > b + 14) & (r > 70)) | ((r > 150) & (g > 120))
yy, xx = np.mgrid[y0:y1, x0:x1]
mask &= ~((yy > 172) & (xx < 188))                      # Mog
mask &= ~((yy < 60) & ((xx < 215) | (xx > 250)) & (yy < 56))
lab, n = nd.label(mask, np.ones((3, 3))); size = np.bincount(lab.ravel()); mask &= size[lab] > 60
mask = nd.binary_closing(np.pad(mask, 4), iterations=1)[4:-4, 4:-4]
ys, xs = np.nonzero(mask); box = (xs.min(), ys.min(), xs.max() + 1, ys.max() + 1)
face = Image.fromarray(a.astype("uint8")).crop(box); solid = Image.fromarray((mask * 255).astype("uint8")).crop(box)

K, W, H = 4, 1024, 512
k = min(116 * K / face.height, 240 * K / face.width)
size = (round(face.width * k), round(face.height * k))
face = face.resize(size, Image.LANCZOS).convert("RGBA")
solid = solid.resize(size, Image.LANCZOS).filter(ImageFilter.GaussianBlur(1.6)).point(lambda v: max(0, min(255, (v - 95) * 4)))
face.putalpha(solid)
x, y, depth = (W - size[0]) // 2 - 6, (H - size[1]) // 2 - 6, 10
canvas = Image.new("RGBA", (W, H))
shadow = Image.new("L", (W, H)); shadow.paste(solid.point(lambda v: v * 170 // 255), (x + depth + 6, y + depth + 8))
canvas.putalpha(shadow.filter(ImageFilter.GaussianBlur(8)))
fat = Image.new("L", (size[0] + 16, size[1] + 16)); fat.paste(solid, (8, 8)); fat = fat.filter(ImageFilter.MaxFilter(9))
for d in range(depth, -1, -1):
    canvas.paste(Image.new("RGBA", fat.size, (44, 8, 52, 255)), (x + d - 8, y + d - 8), fat)
canvas.alpha_composite(face, (x, y))
canvas.resize((256, 128), Image.LANCZOS).save(f"{out}/banner.png")
