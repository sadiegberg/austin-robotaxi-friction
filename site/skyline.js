// Austin at night: a rendered scene where every lit window is one report. The robotaxi follows the pointer.
// The picture and window positions come from art/ (see README).
window.makeSkyline = ({ stage, all, tell, hush, open, label }) => {
  const W = 1120, H = 560, HORIZON = 374, SHORE = 418, RAIL = 496, ROAD = 541;
  const frame = document.createElement("div"), pic = new Image(), make = () => { const c = document.createElement("canvas"); frame.append(c); return c; };
  frame.className = "scene"; pic.src = "austin-night.webp"; pic.alt = ""; pic.width = W * 2; pic.height = H * 2; frame.append(pic);
  const glow = make(), live = make(), G = glow.getContext("2d"), C = live.getContext("2d"); stage.append(frame);
  const cars = { 1:new Image(), [-1]:new Image() }; cars[1].src = "robotaxi-right.webp"; cars[-1].src = "robotaxi-left.webp";

  // Give each report a window, oldest on the left
  const slots = [...window.SKY].sort((a, b) => a[0] - b[0]), shown = all.slice(-slots.length);
  const wins = shown.map((r, i) => { const [x, y, w, h] = slots[Math.floor(i * slots.length / shown.length)]; return { r, x, y, w, h, cx:x + w / 2, cy:y + h / 2, on:true, a:0, lum:.72 + .28 * ((i * 73) % 97) / 97 }; });

  // One soft light, reused for every glow
  const spot = document.createElement("canvas"); spot.width = spot.height = 64;
  { const c = spot.getContext("2d"), g = c.createRadialGradient(32, 32, 0, 32, 32, 32); g.addColorStop(0, "rgba(255,255,255,1)"); g.addColorStop(.25, "rgba(255,255,255,.42)"); g.addColorStop(.6, "rgba(255,255,255,.09)"); g.addColorStop(1, "rgba(255,255,255,0)"); c.fillStyle = g; c.fillRect(0, 0, 64, 64); }
  const blob = (c, x, y, rx, ry, a) => { c.globalAlpha = a; c.drawImage(spot, x - rx, y - ry, rx * 2, ry * 2); };

  function paintLights() {
    G.clearRect(0, 0, W, H); G.globalCompositeOperation = "lighter"; G.fillStyle = "#fff";
    for (const w of wins) if (w.a > .01) {
      const a = w.a * w.lum; G.globalAlpha = a; G.fillRect(w.x, w.y, w.w, w.h);
      blob(G, w.cx, w.cy, 11, 10, a * .5);
      const m = 2 * HORIZON - w.cy + 40; // its reflection on the lake
      if (m > SHORE - 6 && m < RAIL + 26) { G.save(); G.beginPath(); G.rect(0, SHORE, W, RAIL - SHORE); G.clip(); blob(G, w.cx, m, 4.5, 22, a * .34); G.restore(); }
    }
    G.globalAlpha = 1;
  }

  const still = matchMedia("(prefers-reduced-motion: reduce)");
  let x = still.matches ? W / 2 : -100, goal = W / 2, dir = 1, roll = 0, busy = false, pick = null, last = 0;
  function paintCar() {
    C.clearRect(0, 0, W, H); const img = cars[dir]; if (!img.complete || !img.naturalWidth) return;
    // Shadow, then headlights on the road, then the car
    C.save(); C.globalCompositeOperation = "source-over"; const s = C.createRadialGradient(0, 0, 0, 0, 0, 1); s.addColorStop(0, "rgba(0,0,0,.85)"); s.addColorStop(.7, "rgba(0,0,0,.6)"); s.addColorStop(1, "rgba(0,0,0,0)");
    C.translate(x, ROAD + 1); C.scale(74, 7); C.fillStyle = s; C.beginPath(); C.arc(0, 0, 1, 0, 7); C.fill(); C.restore();
    C.globalCompositeOperation = "lighter"; blob(C, x + dir * 128, ROAD - 1, 78, 9, .5); blob(C, x + dir * 105, ROAD - 14, 52, 15, .16); C.globalAlpha = 1; C.globalCompositeOperation = "source-over";
    const left = x - 80, top = HORIZON + 100; C.drawImage(img, left, top, 160, 80);
    for (const wx of dir > 0 ? [38.5, 122] : [38, 121.5]) { // turn the rims
      C.save(); C.beginPath(); C.arc(left + wx, top + 60.5, 7.1, 0, 7); C.clip(); C.translate(left + wx, top + 60.5); C.rotate(roll); C.drawImage(img, -wx, -60.5, 160, 80); C.restore(); }
    C.globalCompositeOperation = "lighter"; blob(C, x + dir * 62, top + 48.5, 15, 11, .8); blob(C, x - dir * 63, top + 44.5, 7, 6, .3);
    if (pick) {
      const lx = x - dir * 6, ly = top + 14, g = C.createLinearGradient(lx, ly, pick.cx, pick.cy); g.addColorStop(0, "rgba(255,255,255,.95)"); g.addColorStop(1, "rgba(255,255,255,.4)");
      C.globalAlpha = 1; C.strokeStyle = g; C.lineWidth = 1; C.beginPath(); C.moveTo(lx, ly); C.lineTo(pick.cx, pick.y + pick.h + 4); C.stroke();
      blob(C, lx, ly, 12, 10, .8); blob(C, pick.cx, pick.cy, 30, 28, .75);
      C.globalAlpha = 1; C.strokeStyle = "#fff"; C.lineWidth = 1.4; C.strokeRect(pick.x - 4, pick.y - 4, pick.w + 8, pick.h + 8);
    }
    C.globalAlpha = 1; C.globalCompositeOperation = "source-over";
  }

  const tick = now => {
    const dt = Math.min(50, now - last || 16), gap = goal - x; last = now;
    const step = Math.sign(gap) * Math.min(Math.abs(gap), Math.abs(gap) * .0032 * dt + .015 * dt, .7 * dt); x += step; roll += step / 10.2;
    if (Math.abs(gap) > 4) dir = Math.sign(gap);
    let fading = false; for (const w of wins) { const to = +w.on; if (w.a !== to) { fading = true; w.a = Math.abs(to - w.a) < .02 ? to : w.a + (to - w.a) * Math.min(1, dt * .009); } }
    if (fading) paintLights(); paintCar();
    if (fading || Math.abs(goal - x) > .3) requestAnimationFrame(tick); else busy = false;
  };
  const wake = () => { if (still.matches) { if (goal !== x) dir = goal < x ? -1 : 1; x = goal; for (const w of wins) w.a = +w.on; paintLights(); paintCar(); } else if (!busy) { busy = true; last = 0; requestAnimationFrame(tick); } };
  const go = to => { goal = Math.max(84, Math.min(W - 84, to)); wake(); };
  const fit = () => { const k = Math.min(3, frame.clientWidth / W * (devicePixelRatio || 1)); if (!k) return; for (const [c, t] of [[glow, G], [live, C]]) { c.width = Math.round(W * k); c.height = Math.round(H * k); t.setTransform(k, 0, 0, k, 0, 0); } paintLights(); paintCar(); };

  const at = e => { const b = frame.getBoundingClientRect(), k = W / b.width; return { x:(e.clientX - b.left) * k, y:(e.clientY - b.top) * k, k }; };
  const near = p => { let best = null, d = Math.max(16, 16 * p.k) ** 2; for (const w of wins) { const q = (w.cx - p.x) ** 2 + (w.cy - p.y) ** 2; if (w.on && q < d) { d = q; best = w; } } return best; };
  const choose = w => { pick = w; stage.classList.toggle("found", !!w); wake(); if (!w) return hush(); const b = frame.getBoundingClientRect(), k = b.width / W; tell(label(w.r), b.left + w.cx * k, b.top + (w.y - 4) * k); };

  stage.addEventListener("pointermove", e => { if (e.pointerType === "touch") return; const p = at(e), w = near(p); if (w !== pick) choose(w); go(p.x); });
  stage.addEventListener("pointerleave", () => choose(null));
  stage.addEventListener("blur", () => choose(null));
  stage.addEventListener("click", e => { const p = at(e), w = near(p); go(p.x); if (w) { choose(w); open(w.r); } });
  stage.addEventListener("keydown", e => {
    const lit = wins.filter(w => w.on), i = lit.indexOf(pick), to = { ArrowRight:i + 1, ArrowLeft:i < 0 ? lit.length - 1 : i - 1, Home:0, End:lit.length - 1 }[e.key];
    if (to !== undefined && lit.length) { e.preventDefault(); const w = lit[(to + lit.length) % lit.length], k = frame.clientWidth / W; stage.scrollLeft = w.cx * k - stage.clientWidth / 2; choose(w); go(w.cx); }
    else if ((e.key === "Enter" || e.key === " ") && pick) { e.preventDefault(); open(pick.r); }
  });
  for (const c of [cars[1], cars[-1]]) c.addEventListener("load", paintCar);
  new ResizeObserver(fit).observe(frame);
  stage.scrollLeft = (stage.scrollWidth - stage.clientWidth) / 2;
  fit(); go(W / 2);
  return rows => { const on = new Set(rows); for (const w of wins) w.on = on.has(w.r); if (pick && !pick.on) choose(null); wake(); };
};
