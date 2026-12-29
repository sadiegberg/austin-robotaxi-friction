#!/usr/bin/env python3
"""Fetch Austin's public AV incident log and rebuild site/data.js.

Usage: python3 update_data.py      (standard library only)

snapshots/  dated raw copies, INCLUDING free-text narratives. Keep private:
            they contain addresses, plates and names.
reviews.json  a type for each report, plus private words to hide.
            Text appears on the site only if the exact text was reviewed.
site/       the publishable page. Holds coded fields, rounded locations and
            redacted descriptions.
"""
import collections
import csv
import datetime as dt
import hashlib
import json
import pathlib
import re
import sys
import urllib.error
import urllib.parse
import urllib.request
from zoneinfo import ZoneInfo

LAYER = ("https://services.arcgis.com/0L95CJ0VTaxqcmED/arcgis/rest/services/"
         "TPW_AV_Incidents_Reports_view/FeatureServer/0")
ROOT = pathlib.Path(__file__).resolve().parent
AUSTIN = ZoneInfo("America/Chicago")
WAYMO_CSV = ("https://storage.googleapis.com/waymo-uploads/files/documents/safety/safety-impact-data/"
             "CSV1%20-%20RO%20Miles%20per%20Location%20202009-{}-2022benchmark.csv")
GRID = 0.005  # degrees, about 500 m

COMPANIES = {"waymo": "Waymo", "tesla": "Tesla", "cruise": "Cruise",
             "zoox": "Zoox", "av ride": "Avride", "avride": "Avride"}
REPORTERS = {"resident feedback": "Residents", "apd": "City police",
             "afd": "Fire and EMS", "ems": "Fire and EMS",
             "aisd police": "School district police", "city employee": "City staff"}
ISSUES = {"safety concern": "Safety concern", "nuisance": "Nuisance",
          "blocking traffic": "Blocking traffic", "near miss": "Near miss",
          "ignore apd direction": "Ignored police direction",
          "school bus stop arm violation": "Passed a stopped school bus",
          "collision": "Collision", "safety issue - school": "School safety issue"}


TYPES = {"emergency": "Got in the way of emergency crews", "direction": "Ignored someone directing traffic",
         "closure": "Entered a closed road or work zone", "school": "School zone or crossing guard",
         "bus": "Passed a stopped school bus", "stuck": "Stalled or blocked traffic",
         "pickup": "Stopped badly for a pickup or drop-off", "person": "Close call with a person or pet",
         "signal": "Ran a red light or stop sign", "wrongway": "Drove on the wrong side",
         "move": "Unsafe move around other cars", "bikelane": "Drove or parked in a bike lane",
         "crash": "Crash", "speed": "Too fast for the street", "parked": "Parked or idled on a street",
         "street": "Heavy traffic on quiet streets", "private": "Used private property or blocked a driveway",
         "other": "Something else"}

STREET = (r"(?:St|Street|Ave|Avenue|Rd|Road|Dr|Drive|Ln|Lane|Blvd|Boulevard|Way|Ct|Court|Cir|Circle|Pkwy|Parkway|"
          r"Hwy|Pl|Place|Bend|Trail|Cove|Loop|Run)")
REDACT = [
    (r"https?://\S+", "[link removed]"),
    (r"\S+@\S+\.\w+", "[email removed]"),
    (r"\(?\b\d{3}\)?[-. ]\d{3}[-. ]\d{4}\b", "[phone removed]"),
    # Plates: letters then digits, or a mixed code after LP / plate / License
    (r"(?i)\b(?!(?:the|and|for|hwy|eng|afd|apd|mlk|jul|sep|nov|dec|oct|aug|jan|feb|mar|apr|may|jun)[ -]?\d)[a-z]{3}[ -]?\d{4}\b", "[plate removed]"),
    (r"(?i)((?:\bLPs?\b|plates?(?: number)?|TXLP)\s*(?:is|was|are|were|#|:|\[|of the vehicle is)*\s*(?:TX\s+)?)(?=[A-Z0-9-]*\d)[A-Z0-9-]{5,8}\b", r"\1[plate removed]"),
    # Case and call numbers
    (r"\b(?:c?#\s?)?\d{2}-\d{6,8}\b|\b(?!(?:0[1-9]|1[0-2])[0-3]\d20[23]\d\b)c?#?\d{8,9}\b(?!-)", "[case number removed]"),
    # House numbers, but not "600 block"
    (rf"\b\d{{2,5}}(?:\s*(?:&|and)\s*\d{{2,5}})?(?=\s+(?:[NSEW]\.?\s+|North\s+|South\s+|East\s+|West\s+)?(?:(?!Block|Blk)[A-Z][\w.']*\s+){{1,3}}(?i:{STREET})\b)", "[number removed]"),
]


def redact(text, hide):
    for word in hide:
        text = re.sub(rf"(?<!\w){re.escape(word)}(?!\w)", "[removed]", text)
    for pattern, new in REDACT:
        text = re.sub(pattern, new, text)
    return re.sub(r"[ \t]+", " ", re.sub(r"\s*\n\s*", "\n", text)).strip()


def get(path, **params):
    url = f"{LAYER}{path}?{urllib.parse.urlencode({**params, 'f': 'json'})}"
    with urllib.request.urlopen(url, timeout=60) as r:
        data = json.load(r)
    if "error" in data:
        sys.exit(f"City server returned an error: {data['error']}")
    return data


def fetch():
    rows = []
    while True:
        page = get("/query", where="1=1", outFields="*", outSR=4326,
                   orderByFields="OBJECTID", resultOffset=len(rows))
        rows += page["features"]
        if not page.get("exceededTransferLimit") or not page["features"]:
            return rows


def local_date(ms):
    """Midnight-UTC values are bare dates; the rest are real timestamps."""
    t = dt.datetime.fromtimestamp(ms / 1000, dt.timezone.utc)
    if (t.hour, t.minute, t.second) != (0, 0, 0):
        t = t.astimezone(AUSTIN)
    return t.date().isoformat()


def coded(value, mapping, unknown):
    key = (value or "").strip().lower()
    if not key:
        return "Not listed"
    if key not in mapping:
        unknown[value] += 1
    return mapping.get(key, "Not listed")


def update_exposure(today):
    """Pick up new Waymo mileage releases and rebuild site/exposure.js."""
    path = ROOT / "exposure.json"
    exp = json.loads(path.read_text())
    miles = exp["waymoMiles"]["cumulative"]
    while True:
        y, q = map(int, max(miles).split("-"))
        y, q = (y + 1, 1) if q == 4 else (y, q + 1)
        if f"{y}{q * 3:02d}" >= today[:7].replace("-", ""):
            break  # that quarter has not finished
        try:
            with urllib.request.urlopen(WAYMO_CSV.format(f"{y}{q * 3:02d}"), timeout=60) as r:
                rows = dict(row[:2] for row in csv.reader(r.read().decode().splitlines()) if len(row) > 1)
        except urllib.error.URLError as e:
            print(f"Waymo miles for {y} Q{q} not available yet ({e})")
            break
        if "Travis" not in rows or float(rows["Travis"]) < miles[max(miles)]:
            print("Waymo's mileage file has changed. Check it by hand.")
            break
        miles[f"{y}-{q}"] = float(rows["Travis"])
        path.write_text(json.dumps(exp, indent=1))
        print(f"Added Waymo miles for {y} Q{q}")
    (ROOT / "site" / "exposure.js").write_text("window.AV_EXPOSURE = " + json.dumps(exp) + ";\n")
    print(f"Update by hand in exposure.json: Tesla miles (last week {exp['teslaMiles']['weeks'][-1][0]}), "
          f"Texas fleet (last {exp['texasFleet']['dates'][-1]}), Austin fleet")


def main():
    today = dt.datetime.now(AUSTIN).date().isoformat()
    rows = fetch()
    snaps = ROOT / "snapshots"
    snaps.mkdir(exist_ok=True)

    earlier = sorted(p for p in snaps.glob("*.json") if p.stem < today)
    if earlier:
        old = {r["attributes"]["OBJECTID"]: r for r in json.loads(earlier[-1].read_text())}
        new = {r["attributes"]["OBJECTID"]: r for r in rows}
        if len(new) < 0.9 * len(old):
            sys.exit(f"Stopped: only {len(new)} rows, was {len(old)}. Nothing was changed.")
        edited = sum(old[k]["attributes"] != new[k]["attributes"] for k in old.keys() & new.keys())
        print(f"Since {earlier[-1].stem}: {len(new.keys() - old.keys())} added, "
              f"{len(old.keys() - new.keys())} removed, {edited} edited")

    reviews, waiting = json.loads((ROOT / "reviews.json").read_text()), {}
    unknown, records, skipped = collections.Counter(), [], 0
    texts = collections.Counter()
    for r in rows:
        a, g = r["attributes"], r.get("geometry") or {}
        if not a.get("Date"):
            skipped += 1
            continue
        text = (a.get("Feedback") or "").strip()
        if len(text) > 40:  # ignore short boilerplate such as the school bus label
            texts[text] += 1
        x, y = g.get("x"), g.get("y")
        has_xy = isinstance(x, (int, float)) and isinstance(y, (int, float))
        raw = a.get("Feedback") or ""
        rev = reviews.get(str(a["OBJECTID"]), {})
        if a.get("Issue") == "School bus stop arm violation" and len(raw) < 60:  # label only, no story
            kind, shown = "bus", ""
        elif rev.get("text") == hashlib.sha256(raw.encode()).hexdigest()[:16]:
            kind, shown = rev["type"], rev.get("summary") or redact(raw, rev.get("hide", []))
        else:
            kind, shown = rev.get("type"), None  # new or edited since review
            waiting[a["OBJECTID"]] = {"type": kind or "", "text": hashlib.sha256(raw.encode()).hexdigest()[:16],
                                      "hide": rev.get("hide", []), "report": raw}
        records.append({
            "k": TYPES.get(kind, "Not sorted yet"),
            "t": shown,
            "d": local_date(a["Date"]),
            "c": coded(a.get("AV_Company"), COMPANIES, unknown),
            "r": coded(a.get("Type"), REPORTERS, unknown),
            "i": coded(a.get("Issue"), ISSUES, unknown),
            "p": [round(round(y / GRID) * GRID, 3), round(round(x / GRID) * GRID, 3)] if has_xy and "summary" not in rev else None,
        })
    records.sort(key=lambda r: (r["d"], r["c"], r["i"], r["r"]))
    if not records:
        sys.exit("Stopped: no usable records. Nothing was changed.")

    (snaps / f"{today}.json").write_text(json.dumps(rows))
    out = {"fetched": today, "sourceRows": len(rows), "skipped": skipped,
           "repeats": sum(n - 1 for n in texts.values() if n > 1), "records": records}
    (ROOT / "site" / "data.js").write_text("window.AV_DATA = " + json.dumps(out) + ";\n")

    print(f"{len(records)} records written, {skipped} without a date skipped, "
          f"{sum(r['p'] is None for r in records)} without a location")
    (ROOT / "to_review.json").write_text(json.dumps(waiting, indent=1, ensure_ascii=False))
    if waiting:
        print(f"NEEDS REVIEW: {len(waiting)} new or edited reports are counted but their text is hidden. See to_review.json")
    update_exposure(today)
    if unknown:
        print("NEW LABELS to add to the mappings at the top:", dict(unknown))


if __name__ == "__main__":
    main()
