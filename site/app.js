(() => {
const D = window.AV_DATA, X = window.AV_EXPOSURE, ALL = D.records, $ = id => document.getElementById(id);
// Black and white only, so shade is backed up by pattern, outline, legend and tooltip
const INK = "var(--ink)", MID = "var(--mid)";
const SERIES = [["Waymo",INK],["Tesla",MID],["Cruise","url(#hatch)"],["Other","var(--surface)"]];
const series = c => ["Waymo","Tesla","Cruise"].includes(c) ? c : "Other";
const OFFICIAL = ["City police","Fire and EMS","School district police","City staff"];
const state = { c:"", r:"", i:"", k:"" };

const el = (tag, props={}, ...kids) => { const n = Object.assign(document.createElement(tag), props); n.append(...kids); return n; };
const svg = (tag, a={}, text) => { const n = document.createElementNS("http://www.w3.org/2000/svg", tag); for (const k in a) n.setAttribute(k, a[k]); if (text != null) n.textContent = text; return n; };
const count = (rows, k) => rows.reduce((m, r) => m.set(r[k], (m.get(r[k]) || 0) + 1), new Map());
const day = s => new Date(s + "T12:00:00Z");
const nice = s => day(s).toLocaleDateString("en-US", { month:"long", day:"numeric", year:"numeric", timeZone:"UTC" });
const plural = (n, w) => `${n} ${w}${n === 1 ? "" : "s"}`;
const back = n => { const d = day(D.fetched); d.setUTCDate(d.getUTCDate() - n); return d.toISOString().slice(0, 10); };

// Tooltip, for mouse and keyboard
const tip = $("tip");
function tell(text, x, y) {
    tip.textContent = text; tip.hidden = false;
    tip.style.left = Math.max(8, Math.min(x + 14, innerWidth - tip.offsetWidth - 8)) + "px";
    tip.style.top = Math.max(8, y - tip.offsetHeight - 10) + "px";
}
function hover(node, text) {
  const show = e => { const b = node.getBoundingClientRect(); tell(text, e.clientX || b.left + b.width / 2, e.clientY || b.top); };
  node.addEventListener("pointermove", show); node.addEventListener("focus", show);
  for (const e of ["pointerleave", "blur"]) node.addEventListener(e, () => tip.hidden = true);
  node.setAttribute("tabindex", "0"); node.setAttribute("aria-label", text.replace(/\n/g, ", "));
}

addEventListener("scroll", () => tip.hidden = true, { passive:true, capture:true });

// Columns, stacked when there is more than one series
function columns(host, data, keys, tickLabel, fmt = String, describe) {
  const W = Math.max(300, host.clientWidth), H = 260, L = 30, B = 40, T = 20, pw = W - L, ph = H - B - T;
  const max = Math.max(1, ...data.map(d => d.total)), step = [1,2,5,10,20,25,50,100,200,500,1000].find(s => max / s <= 5) || Math.ceil(max / 5);
  const top = Math.ceil(max / step) * step, y = v => T + ph - v / top * ph, band = pw / data.length, bw = Math.min(24, band * .66);
  const s = svg("svg", { viewBox:`0 0 ${W} ${H}`, role:"group" });
  for (let v = 0; v <= top; v += step) { s.append(svg("line", { x1:L, x2:W, y1:y(v), y2:y(v), stroke:v ? "var(--grid)" : "var(--axis)" }), svg("text", { x:L - 8, y:y(v) + 4, "text-anchor":"end" }, v)); }
  const peak = data.findIndex(d => d.total === max);
  data.forEach((d, n) => {
    const x = L + band * n + (band - bw) / 2, used = keys.filter(([k]) => d[k]); let base = 0;
    used.forEach(([k, col], j) => {
      const last = j === used.length - 1, y0 = y(base) - (j ? 2 : 0), y1 = y(base + d[k]), h = Math.max(1, y0 - y1), r = last ? Math.min(4, h) : 0;
      s.append(svg("path", { d:`M${x},${y1 + h}V${y1 + r}Q${x},${y1} ${x + r},${y1}H${x + bw - r}Q${x + bw},${y1} ${x + bw},${y1 + r}V${y1 + h}Z`, fill:col, class:col === INK || col === MID ? "" : "outlined" }));
      base += d[k];
    });
    if (d.total && (n === peak || n === data.length - 1)) s.append(svg("text", { x:x + bw / 2, y:y(d.total) - 6, "text-anchor":"middle", class:"cap" }, fmt(d.total)));
    const t = tickLabel(d, n, band);
    if (t) t.forEach((line, j) => s.append(svg("text", { x:x + bw / 2, y:H - B + 16 + j * 15, "text-anchor":"middle" }, line)));
    const hit = svg("rect", { x:L + band * n, y:T, width:band, height:ph, class:"hit" });
    hover(hit, describe ? describe(d) : [d.name + ": " + plural(d.total, "report"), ...(keys.length > 1 ? used.map(([k]) => `${k}: ${d[k]}`) : [])].join("\n"));
    s.append(hit);
  });
  host.replaceChildren(s);
}

const quarters = (() => {
  const out = [], end = D.fetched; let y = +ALL[0].d.slice(0, 4), q = Math.ceil(+ALL[0].d.slice(5, 7) / 3);
  const last = [+end.slice(0, 4), Math.ceil(+end.slice(5, 7) / 3)];
  while (y < last[0] || (y === last[0] && q <= last[1])) { out.push([y, q]); if (++q > 4) { q = 1; y++; } }
  return out;
})();

function byQuarter(rows) {
  const m = new Map(quarters.map(([y, q]) => [`${y}-${q}`, { name:`Q${q} ${y}`, y, q, total:0, Waymo:0, Tesla:0, Cruise:0, Other:0 }]));
  for (const r of rows) { const o = m.get(`${r.d.slice(0, 4)}-${Math.ceil(+r.d.slice(5, 7) / 3)}`); if (o) { o[series(r.c)]++; o.total++; } }
  return [...m.values()];
}

function bars(host, rows, key) {
  const list = [...count(rows, key)].sort((a, b) => b[1] - a[1]), max = list[0]?.[1] || 1;
  host.replaceChildren(...list.map(([name, n]) => {
    const bar = el("div", { className:"bar" }); bar.style.width = `calc((100% - 40px) * ${n / max})`;
    const row = el("button", { type:"button", className:"row" }, el("span", { textContent:name }), el("span", { className:"track" }, bar, el("span", { textContent:n })));
    hover(row, `${name}\n${n} of ${plural(rows.length, "report")} (${Math.round(n / rows.length * 100)}%)\nSelect to read ${n === 1 ? "it" : "them"}`);
    row.setAttribute("aria-haspopup", "dialog"); row.onclick = () => openPanel(name, rows.filter(r => r[key] === name), key); return row;
  }));
  if (!list.length) host.textContent = "No reports match these filters.";
}

// Side panel with the reports behind a bar
const panel = $("panel");
function report(r) {
  const text = el("p", { className:"text" }), box = el("li", {}, el("div", { className:"when" }, el("time", { dateTime:r.d, textContent:nice(r.d) }), el("strong", { textContent:r.c })),
    el("div", { className:"tags" }, ...[r.k, r.i, "From: " + r.r].map(t => el("span", { textContent:t }))), text);
  text.textContent = r.t || (r.t === null ? "This report is new or was edited. Its text appears once private details have been checked." : "The log says only that a robotaxi broke the law on passing a stopped school bus.");
  if (!r.t) text.classList.add("none");
  if (r.t && r.t.length > 520) {
    const more = el("button", { type:"button", className:"more", textContent:"Show full report" }); text.classList.add("clamp"); more.setAttribute("aria-expanded", "false");
    more.onclick = () => { const closed = text.classList.toggle("clamp"); more.textContent = closed ? "Show full report" : "Show less"; more.setAttribute("aria-expanded", String(!closed)); };
    box.append(more);
  }
  return box;
}
function openPanel(name, rows, key) {
  tip.hidden = true;
  const other = key === "k" ? "i" : "k", pick = $("panel-pick"), sorted = [...rows].reverse();
  const list = () => { const show = sorted.filter(r => !pick.value || r[other] === pick.value); $("panel-list").replaceChildren(...show.map(report)); $("panel-count").textContent = plural(show.length, "report") + (show.length > 1 ? ", newest first" : ""); panel.scrollTop = 0; };
  $("panel-title").textContent = name;
  const on = Object.entries(state).filter(([k, v]) => v && k !== key).map(([, v]) => v);
  $("panel-filters").textContent = on.length ? "Page filters: " + on.join(", ") : ""; $("panel-filters").hidden = !on.length;
  const kinds = [...count(rows, other)].sort((a, b) => b[1] - a[1]);
  pick.replaceChildren(new Option(other === "k" ? "All incident types" : "All city categories", ""), ...kinds.map(([v, n]) => new Option(`${v} (${n})`, v)));
  pick.parentElement.hidden = kinds.length < 2; pick.onchange = list;
  $("panel-pick-label").textContent = other === "k" ? "Incident type" : "City category";
  list(); panel.showModal();
}
$("panel-close").onclick = () => panel.close();
panel.addEventListener("close", () => setTimeout(() => tip.hidden = true));
panel.addEventListener("click", e => { if (e.target === panel) panel.close(); });

function tiles(rows) {
  const a = back(90), b = back(180), now = rows.filter(r => r.d > a), prev = rows.filter(r => r.d > b && r.d <= a);
  const off = rows.filter(r => OFFICIAL.includes(r.r)).length, places = count(rows.filter(r => r.p).map(r => ({ p:r.p.join() })), "p");
  const most = Math.max(0, ...places.values());
  const t = [
    ["Reports in the last 90 days", now.length, `${prev.length} in the 90 days before`],
    ["Reports since July 2023", rows.length, `across ${plural(places.size, "area")}, at most ${most} in one`],
    ["Reported by officials", rows.length ? Math.round(off / rows.length * 100) + "%" : "–", "police, fire, EMS, and city staff"]];
  $("tiles").replaceChildren(...t.map(([l, v, d]) => el("div", { className:"tile" }, el("div", { className:"l", textContent:l }), el("div", { className:"v", textContent:v }), el("div", { className:"d", textContent:d }))));
}

function grid(host, head, body) {
  const tr = (cells, tag) => el("tr", {}, ...cells.map(c => el(tag, {}, c instanceof Node ? c : String(c))));
  host.replaceChildren(el("table", {}, el("thead", {}, tr(head, "th")), el("tbody", {}, ...body.map(r => tr(r, "td")))));
}
const table = q => grid($("table-q"), ["Quarter","Waymo","Tesla","Cruise","Other","All"], q.map(d => [d.name, d.Waymo, d.Tesla, d.Cruise, d.Other, d.total]));

// Rates. Mileage comes from exposure.json.
const DAY = 864e5, qStart = (y, q) => Date.UTC(y, (q - 1) * 3, 1);
const waymoQuarters = (() => {
  const c = X.waymoMiles.cumulative, k = Object.keys(c).sort();
  return k.slice(1).map((key, n) => { const [y, q] = key.split("-").map(Number); return { y, q, name:`Q${q} ${y}`, miles:c[key] - c[k[n]] }; });
})();
// Tesla's cumulative miles at the start of a day, spreading each week's miles evenly over its days
function teslaAt(t) {
  const w = X.teslaMiles.weeks.map(([d, m], n) => [n ? Date.parse(d) + 7 * DAY : Date.parse(d), m]);
  if (t > w.at(-1)[0]) return null;
  const n = w.findIndex(([e]) => e >= t); if (n <= 0) return 0;
  const s = Math.max(w[n - 1][0], w[n][0] - 7 * DAY);
  return w[n - 1][1] + (w[n][1] - w[n - 1][1]) * Math.max(0, t - s) / (w[n][0] - s);
}
const teslaMiles = (y, q) => { const a = teslaAt(qStart(y, q)), b = teslaAt(qStart(y, q + 1)); return b == null ? null : (b - a) / 1e6; };
const inQuarter = (r, y, q) => +r.d.slice(0, 4) === y && Math.ceil(+r.d.slice(5, 7) / 3) === q;
// 95% range for a count (Byar's approximation to the exact Poisson interval)
const range = n => [n ? n * (1 - 1 / (9 * n) - 1.96 / (3 * Math.sqrt(n))) ** 3 : 0, (n + 1) * (1 - 1 / (9 * (n + 1)) + 1.96 / (3 * Math.sqrt(n + 1))) ** 3];

function rates(rows) { // rows are filtered by reporter and problem, never by company
  const both = waymoQuarters.filter(w => teslaMiles(w.y, w.q) >= .5).at(-1), n = (c, w) => rows.filter(r => r.c === c && inQuarter(r, w.y, w.q)).length;
  if (both) {
    const list = [["Waymo",INK,both.miles],["Tesla",INK,teslaMiles(both.y, both.q)]].map(([c, col, miles]) => { const k = n(c, both), [lo, hi] = range(k); return { c, col, miles, k, v:k / miles, lo:lo / miles, hi:hi / miles }; });
    const max = Math.max(...list.map(d => d.hi)) * 1.03, pc = v => v / max * 100 + "%";
    $("rate-sub").textContent = `${both.name}, the latest quarter with published miles for both. The shaded band is the 95% range: the fewer the reports, the wider it gets. The company filter does not apply here.`;
    $("rate-compare").replaceChildren(...list.map(d => {
      const band = el("i"), dot = el("u"); band.style.cssText = `left:${pc(d.lo)};width:${pc(d.hi - d.lo)};background:${d.col}`; dot.style.cssText = `left:${pc(d.v)};background:${d.col}`;
      return el("div", { className:"rate" }, el("b", { textContent:d.c }), el("div", { className:"range" }, band, dot),
        el("div", { className:"n" }, el("strong", { textContent:d.v.toFixed(1) }), `${plural(d.k, "report")} in ${d.miles.toFixed(2)}M miles. Range ${d.lo.toFixed(1)} to ${d.hi.toFixed(1)}`));
    }));
    const [a, b] = list;
    $("rate-verdict").textContent = a.lo <= b.hi && b.lo <= a.hi ? "The ranges overlap, so there are too few reports to say which company does worse." : "The ranges do not overlap, so chance alone is unlikely to explain the gap. Differences in where and when the cars drive, and who reports them, still could.";
  }
  const w = waymoQuarters.map(d => { const k = n("Waymo", d); return { ...d, k, total:k / d.miles, Rate:k / d.miles }; });
  columns($("chart-w"), w, [["Rate",INK]], (d, i) => [`Q${d.q}`, ...(d.q === 1 || i === 0 ? [String(d.y)] : [])], v => v.toFixed(1), d => `${d.name}: ${d.total.toFixed(1)} per million miles\n${plural(d.k, "report")}, ${d.miles.toFixed(2)}M miles`);
  grid($("table-w"), ["Quarter","Reports","Million miles","Per million miles"], w.map(d => [d.name, d.k, d.miles.toFixed(2), d.total.toFixed(1)]));

  const F = X.austinFleet, P = F.period;
  grid($("table-f"), ["Company","Cars in Austin","Reports per 100 cars",`Reports, ${P.name}`,"Fleet count from","Source"], ["Waymo","Tesla"].map(c => {
    const f = F[c], k = rows.filter(r => r.c === c && r.d >= P.from && r.d <= P.to).length, hi = (k / f.low * 100).toFixed(1), lo = (k / f.high * 100).toFixed(1);
    return [c, f.text, f.minimum && k ? `under ${hi}` : lo === hi ? hi : `${lo} to ${hi}`, k, f.asOf, el("a", { href:f.source, textContent:f.label })];
  }));
}

function fleets() {
  $("fleet-note").textContent = "Tesla's Austin fleet more than doubled within the period, so its figure is a span. Robotaxi Tracker takes that count from Tesla's own vehicle lookup, and Waymo's minimum from a Waymo fact sheet. Cars are a rougher yardstick than miles, because a parked car and a busy one count the same. Reporter and problem filters apply; the company filter does not.";
  const T = X.texasFleet, short = s => day(s).toLocaleDateString("en-US", { month:"short", day:"numeric", year:"numeric", timeZone:"UTC" });
  grid($("table-t"), ["Company", ...T.dates.map(short)], ["Tesla","Waymo","Avride","Zoox"].map(c => [c, ...T[c].map(v => v.toLocaleString("en-US"))]));
}

// Map
let map, layer;
if (window.L) {
  map = L.map("map", { scrollWheelZoom:false }).setView([30.275, -97.74], 12);
  L.tileLayer("https://tile.openstreetmap.org/{z}/{x}/{y}.png", { maxZoom:16, attribution:'&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors' }).addTo(map);
  map.attributionControl.setPrefix('<a href="https://leafletjs.com">Leaflet</a>');
  layer = L.layerGroup().addTo(map);
} else { $("map").className = "map-off"; $("map").textContent = "The map needs an internet connection to load."; }

function drawMap(rows) {
  const missing = rows.filter(r => !r.p).length;
  $("map-note").textContent = missing ? `${plural(missing, "report")} with no location to show ${missing === 1 ? "is" : "are"} left off the map.` : "";
  if (!map) return;
  layer.clearLayers();
  const cells = new Map(); for (const r of rows) if (r.p) { const k = r.p.join(); cells.has(k) ? cells.get(k).push(r) : cells.set(k, [r]); }
  const css = getComputedStyle(document.documentElement), fill = css.getPropertyValue("--ink").trim(), ring = css.getPropertyValue("--surface").trim();
  [...cells.values()].sort((a, b) => b.length - a.length).forEach(rs => {
    const box = el("div", {}, el("strong", { textContent:plural(rs.length, "report") }));
    [...count(rs, "i")].sort((a, b) => b[1] - a[1]).slice(0, 4).forEach(([k, n]) => box.append(el("div", { textContent:`${k}: ${n}` })));
    L.circleMarker(rs[0].p, { radius:4 + 3 * Math.sqrt(rs.length), color:ring, weight:2, fillColor:fill, fillOpacity:.75 }).bindTooltip(box).bindPopup(box.cloneNode(true)).addTo(layer);
  });
}

// The page still works if the skyline files fail to load
const lights = !window.makeSkyline || !window.SKY ? () => {} : makeSkyline({ stage:$("skyline"), all:ALL, tell, hush:() => tip.hidden = true,
  label:r => `${r.k}\n${r.c}, ${nice(r.d)}\nSelect to read it`, open:r => openPanel(r.k, [r], "k") });

function draw() {
  const rows = ALL.filter(r => (!state.c || r.c === state.c) && (!state.r || r.r === state.r) && (!state.i || r.i === state.i) && (!state.k || r.k === state.k)), q = byQuarter(rows);
  lights(rows); tiles(rows); table(q); bars($("bars-i"), rows, "i"); bars($("bars-k"), rows, "k"); bars($("bars-r"), rows, "r"); drawMap(rows);
  rates(ALL.filter(r => (!state.r || r.r === state.r) && (!state.i || r.i === state.i) && (!state.k || r.k === state.k)));
  $("legend").replaceChildren(...SERIES.map(([k, c]) => { const i = svg("svg", { width:12, height:12, "aria-hidden":"true" }); i.append(svg("rect", { x:.5, y:.5, width:11, height:11, fill:c, stroke:"var(--ink2)" })); return el("span", {}, i, k === "Other" ? "Other or not listed" : k); }));
  columns($("chart-q"), q, SERIES, (d, n, band) => band < 34 && n % 2 ? null : [`Q${d.q}`, ...(d.q === 1 || n === 0 ? [String(d.y)] : [])]);
  $("reset").hidden = !Object.values(state).some(Boolean);
}

// School buses: always the full log, whatever the filters say
function bus() {
  const rows = ALL.filter(r => r.i === "Passed a stopped school bus");
  if (!rows.length) { $("bus").hidden = true; return; }
  const months = []; let [y, m] = rows[0].d.split("-").map(Number); const end = D.fetched.slice(0, 7);
  for (let k; (k = `${y}-${String(m).padStart(2, "0")}`) <= end; ++m > 12 && (m = 1, y++)) {
    const date = day(k + "-01"); months.push({ k, m, y, short:date.toLocaleDateString("en-US", { month:"short", timeZone:"UTC" }), name:date.toLocaleDateString("en-US", { month:"long", year:"numeric", timeZone:"UTC" }), total:0, Reports:0 }); }
  for (const r of rows) { const o = months.find(x => x.k === r.d.slice(0, 7)); if (o) { o.total++; o.Reports++; } }
  const who = [...count(rows, "c").keys()];
  $("bus-text").textContent = `${plural(rows.length, "report")} of a robotaxi passing a stopped school bus${who.length === 1 ? `, all ${who[0]}` : ""}. The latest is dated ${nice(rows.at(-1).d)}. The log does not say whether the cars improved or the reports stopped coming in. Filters do not apply here.`;
  columns($("chart-b"), months, [["Reports",INK]], (d, n, band) => band < 34 && n % 3 ? null : [d.short, ...(d.m === 1 || n === 0 ? [String(d.y)] : [])]);
}

$("meta").textContent = `Data fetched ${nice(D.fetched)}. Latest entry ${nice(ALL.at(-1).d)}.`;
$("notes").append(...[
  ["Not verified", "The city says it does not validate these reports, and the log covers only what was reported to it."],
  ["Rates have gaps", "Miles count only driving with no one at the wheel, but the log does not say whether a safety monitor was aboard. That inflates the early rates of both companies, which is why Tesla is compared only once its driverless miles pass half a million in a quarter."],
  ["Miles are self-reported", "Waymo and Tesla publish their own mileage. Waymo switched from counting by Austin depot to counting by Travis County at the end of 2025. Tesla's weekly miles are split evenly by day at quarter edges."],
  ["No rate for others", "Zoox, Avride, and Cruise are left out because no Austin mileage was found for them."],
  ["Dates are approximate", "Many entries appear to carry the date staff logged the report, which can be weeks after the event."],
  ["Some double counting", `${D.repeats} entries repeat the text of another entry. Some describe one event involving two companies, so they are kept.`],
  ["Company gaps", "Cruise suspended its driverless service in October 2023, so its reports end there. The quiet stretch that follows probably reflects fewer robotaxis, not safer ones."],
  ["Incident types", "The city files every report under one broad category. The incident types are this site's own: Claude, an AI model, read every report and gave each the one type that fits its main complaint. No person has checked each one, and some could fit two types."],
  ["Descriptions", "The words are those of the person who reported it, typos included. Each is one side of the story."],
  ["Privacy", "Names, house numbers, license plates, and other identifying details are replaced with [removed]. Locations are rounded. New or edited reports are counted right away, but their text stays hidden until it has been checked."],
].flatMap(([t, d]) => [el("dt", { textContent:t }), el("dd", { textContent:d })]));

for (const [k, all] of [["c","All companies"],["r","Everyone"],["i","All categories"],["k","All types"]]) {
  const s = $("f-" + k); s.append(new Option(all, ""), ...[...count(ALL, k)].sort((a, b) => b[1] - a[1]).map(([v]) => new Option(v, v)));
  s.onchange = () => { state[k] = s.value; draw(); };
}
$("reset").onclick = () => { for (const k in state) { state[k] = ""; $("f-" + k).value = ""; } draw(); $("f-c").focus(); };
let t; addEventListener("resize", () => { clearTimeout(t); t = setTimeout(() => { draw(); bus(); }, 150); });
draw(); bus(); fleets();
})();
