# Austin Robotaxi Friction Tracker

Robotaxi incidents reported to the City of Austin, in black and white: https://austin-robotaxi-friction.vercel.app

This repository leaves out `snapshots/`, `to_review.json` and `reviews.json` because they contain private details from the city's log. The site itself runs without them; `update_data.py` needs `reviews.json`.

- `update_data.py` fetches the city's public log and rebuilds `site/data.js`. Run it weekly; the city updates on Mondays.
- `site/` is the website. Publish this folder only.
- `snapshots/` keeps dated raw copies so later edits and removals can be spotted. Do not publish it: the text contains addresses, plates and names.

Refresh: `python3 update_data.py`
Preview: `python3 preview.py`, then open http://localhost:8765

## Skyline picture
`art/` holds the program that renders the skyline and robotaxi. It is only needed to change the picture:
`clang -O3 -ffast-math -o render art/render.c -lm`, then `./render city city.f32 windows.json 84` or `./render car car.f32 1 170` (use -1 to face left).
`art/tone.py` turns each result into an image (exposure 1.9 was used) and `art/windows.py` picks the windows.

## New reports
Text appears on the site only after its exact wording has been reviewed. New or edited reports are counted as "Not sorted yet" and listed in `to_review.json`.
For each one, copy the entry into `reviews.json` without its `report` line, set `type` to a key from `TYPES` in `update_data.py`, and list any names or other private words in `hide`. Then run the update again.
Plates, phone numbers, emails, links, case numbers and most house numbers are removed automatically; still read the result. Do not publish `to_review.json` or `reviews.json`, because both contain private words.

## Fleet and mileage figures
`exposure.json` holds the fleet and mileage numbers with a source link for each. `update_data.py` adds new Waymo quarters by itself.
Update these by hand: Tesla miles (tesla.com/robotaxi/safety), Texas fleet (txdmv.gov/AVprogram) and the Austin fleet counts.
