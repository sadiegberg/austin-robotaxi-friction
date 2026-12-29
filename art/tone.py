"""Turn a raw render into an image. python3 tone.py in.f32 out.(jpg|webp|png) exposure"""
import sys, numpy as np
from PIL import Image
raw = open(sys.argv[1], "rb").read(); w, h = np.frombuffer(raw, "<i4", 2); a = np.frombuffer(raw, "<f4", offset=8).reshape(2, h, w)
L, A = a[0].copy() * float(sys.argv[3]), a[1]
if A.max() > 0: L = L / np.maximum(A, 1e-3)
L = L * (1 + L / 9) / (1 + L); L = np.clip(L, 0, 1) ** (1 / 2.2)
L = np.clip(L * 1.1 - .03, 0, 1); L = .45 * L + .55 * L * L * (3 - 2 * L)  # gentle contrast curve
if A.max() > 0: im = Image.merge("LA", [Image.fromarray((c * 255 + .5).astype("u1")) for c in (L, A)])
else:
    y, x = np.mgrid[0:h, 0:w] / np.array([h, w]).reshape(2, 1, 1)
    L *= np.clip(y / .22, 0, 1) ** .8 * np.clip((1 - y) / .03, 0, 1) ** .7 * np.clip(np.minimum(x, 1 - x) / .05, 0, 1) ** .8  # fade to the black page
    L += np.random.default_rng(1).normal(0, .006, L.shape) * (L > .01); im = Image.fromarray((np.clip(L, 0, 1) * 255 + .5).astype("u1"))
im.save(sys.argv[2], quality=84)
