"""Pick well-spaced windows for the page. python3 windows.py windows.json ../site/skyline-windows.js"""
import json, random, sys
w = json.load(open(sys.argv[1])); random.Random(7).shuffle(w); keep = []
for a in w:
    if 26 < a[0] < 1090 and all(abs(a[0] - b[0]) > 7.5 or abs(a[1] - b[1]) > 7.5 for b in keep): keep.append(a)
open(sys.argv[2], "w").write("window.SKY=" + json.dumps(sorted(keep), separators=(",", ":")) + ";\n"); print(len(keep), "windows")
