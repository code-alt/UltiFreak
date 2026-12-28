// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Ethan Solace
// One small drawing per mod: the synth's screen (128 x 64 pixels) and the controls below it.
"use strict";

const PICTURES = (() => {
  // 5 x 7 letters, one byte per column, lowest bit on top; from the space to "z"
  const FONT = ("0000000000 00005F0000 0007000700 147F147F14 242A7F2A12 2313086462 3649562050 0008070300 001C224100 0041221C00 2A1C7F1C2A 08083E0808 0080703000 0808080808 0000606000 2010080402 " +
    "3E5149453E 00427F4000 7249494946 2141494D33 1814127F10 2745454539 3C4A494931 4121110907 3649494936 464949291E 0000140000 0040340000 0008142241 1414141414 0041221408 0201590906 3E415D594E " +
    "7C1211127C 7F49494936 3E41414122 7F4141413E 7F49494941 7F09090901 3E41415173 7F0808087F 00417F4100 2040413F01 7F08142241 7F40404040 7F021C027F 7F0408107F 3E4141413E 7F09090906 3E4151215E 7F09192946 2649494932 03017F0103 3F4040403F 1F2040201F 3F4038403F 6314081463 0304780403 6159494D43 " +
    "007F414141 0204081020 004141417F 0402010204 4040404040 0003070800 2054547840 7F28444438 3844444428 384444287F 3854545418 00087E0902 18A4A49C78 7F08040478 00447D4000 2040403D00 7F10284400 00417F4000 7C04780478 7C08040478 3844444438 FC18242418 18242418FC 7C08040408 4854545424 04043F4424 3C4040207C 1C2040201C 3C4030403C 4428102844 4C9090907C 4464544C44").split(" ");
  const columns = (c) => (FONT[c.charCodeAt(0) - 32] || FONT[31]).match(/../g).map((x) => parseInt(x, 16));

  // A screen: pixels in white and in orange (what the mod adds)
  class Screen {
    constructor(h = 64) { this.h = h; this.p = [new Set(), new Set()]; }
    dot(x, y, k = 0) { x = Math.round(x); y = Math.round(y); if (x >= 0 && x < 128 && y >= 0 && y < this.h) { this.p[1 - k].delete(y * 128 + x); this.p[k].add(y * 128 + x); } }
    box(x, y, w, h, k = 0) { for (let i = 0; i < w; i++) for (let j = 0; j < h; j++) this.dot(x + i, y + j, k); }
    clear(x, y, w, h) { for (let i = 0; i < w; i++) for (let j = 0; j < h; j++) this.p.forEach((s) => s.delete((y + j) * 128 + x + i)); }
    frame(x, y, w, h, k = 0) { this.box(x, y, w, 1, k); this.box(x, y + h - 1, w, 1, k); this.box(x, y, 1, h, k); this.box(x + w - 1, y, 1, h, k); }
    line(points, k = 0) {
      for (let i = 1; i < points.length; i++) {
        const [a, b] = points[i - 1], [c, d] = points[i], n = Math.max(1, Math.ceil(Math.max(Math.abs(c - a), Math.abs(d - b))));
        for (let j = 0; j <= n; j++) this.dot(a + (c - a) * j / n, b + (d - b) * j / n, k);
      }
    }
    text(t, x, y, size = 1, k = 0, off = false) { // x = "c": centered. off: dark letters on a lit bar
      if (x === "c") x = Math.round((128 - (t.length * 6 - 1) * size) / 2);
      [...t].forEach((c, i) => columns(c).forEach((bits, cx) => {
        for (let j = 0; j < 8; j++) if (bits >> j & 1) (off ? this.clear : this.box).call(this, x + (i * 6 + cx) * size, y + j * size, size, size, k);
      }));
    }
    svg(x, y) {
      const path = (s) => [...s].sort((a, b) => a - b).map((v) => `M${v % 128} ${v >> 7}h1v1h-1z`).join("");
      return `<g transform="translate(${x} ${y})"><rect class="glass" x="-6" y="-5" width="140" height="${this.h + 10}" rx="4"/><path class="px" d="${path(this.p[0])}"/><path class="px hot" d="${path(this.p[1])}"/></g>`;
    }
  }

  // The controls, on a drawing of 160 x 112
  const label = (t, x, y, cls = "") => `<text x="${x}" y="${y}" class="${cls}">${t}</text>`;
  const button = (t, x, w, on) => `<g class="btn${on ? " on" : ""}"><rect x="${x}" y="87" width="${w}" height="14" rx="3"/>${label(t, x + w / 2, 96.5)}</g>`;
  const knob = (x, angle, cls = "") => `<g class="knob ${cls}"><circle cx="${x}" cy="94" r="9"/><path d="M${x} 94m0-3.5v-4.5" transform="rotate(${angle} ${x} 94)"/></g>`;
  const arrow = (x) => `<path class="turn" d="M${x - 12} 88a13.5 13.5 0 0 1 8-7.2M${x + 12} 88a13.5 13.5 0 0 0-8-7.2m8 7.2l1-4.6m-1 4.6l-4.4-1.4"/>`;
  const pads = (x, w, color) => Array.from({ length: 16 }, (_, i) => `<rect class="pad" x="${(x + i * w / 16).toFixed(2)}" y="88" width="${(w / 16 - 1.4).toFixed(2)}" height="12" rx="1.6"${color(i) ? ` style="fill:${color(i)}"` : ""}/>`).join("");
  const lamps = (names, on, x) => names.map((n, i) => `<circle class="lamp${on[i] ? " on" : ""}" cx="${x + i * 26}" cy="90" r="3"/>${label(n, x + i * 26, 101.5)}`).join("");
  const art = (...parts) => `<svg viewBox="0 0 160 112" aria-hidden="true">${parts.join("")}</svg>`;
  const on = "var(--hot)";

  /* ---------- clips: the wave or the envelope of the recording itself ---------- */

  function wave(c, title) {
    const s = new Screen();
    s.text(title, "c", 4);
    s.line(c.wave.map((v, x) => [x, 38 - v * 0.2]), 1);
    return s;
  }
  function envelope(c, title) {
    const s = new Screen(), px = (t) => t / c.sec * 128, top = Math.max(...CLIPS.env_hold.level), l = c.level;
    s.text(title, "c", 2);
    for (let x = 0; x < 128; x++) {
      const i = Math.min(119, Math.floor(x * 120 / 128)), v = Math.max(l[i - 1] || 0, l[i], l[i + 1] || 0) * 38 / top; // a little smoother
      for (let y = 0; y < v; y += (y > v - 2 ? 1 : 2)) if (y > v - 2 || (x + Math.floor(y / 2)) % 2) s.dot(x, 53 - y, 1);
    }
    s.box(0, 57, Math.round(px(c.held)), 3); // the key is down
    return s;
  }

  /* ---------- the mods ---------- */

  const curve = (type) => { // how loud the seven filter types let each frequency through
    const p = [];
    for (let x = 0; x < 25; x++) {
      const f = 2 ** ((x - 12) / 3), w = f * f, d = Math.hypot(1 - w, 0.55 * f), a = type.includes("l") ? 1 : 0, b = type.includes("b") ? (type === "lbh" ? 1.7 : 0.55) * f : 0, c = type.includes("h") ? w : 0;
      const db = 20 * Math.log10(Math.hypot(a - c, b) / d + 1e-3);
      p.push([x, 15 - Math.max(0, Math.min(15, (db + 22) * 0.55))]);
    }
    return p;
  };

  const DRAW = {
    "001"() {
      const page = (xs, bar, w, k) => {
        const s = new Screen(29);
        const [a, b, c] = xs;
        s.line([[a, 3], [a + 10, 3]]); s.line([[a + 2, 3], [a + 2, 23], [a + 4, 26], [a + 6, 26], [a + 8, 23], [a + 8, 3]]); s.box(a + 4, 14, 3, 11);
        s.line([[b + 5, 3], [b + 13, 3]]); s.line([[b + 7, 3], [b + 7, 9], [b, 14], [b, 26], [b + 18, 26], [b + 18, 14], [b + 11, 9], [b + 11, 3]]); s.box(b + 2, 19, 15, 6);
        s.line([[c + 8, 3], [c + 16, 3]]); s.line([[c + 10, 3], [c + 10, 10], [c, 26], [c + 24, 26], [c + 14, 10], [c + 14, 3]]);
        for (let y = 20; y < 25; y++) s.box(c + 25 - y + 1, y, 2 * (y - 14) + 1, 1);
        s.frame(bar, 0, w, 29); s.box(bar + 1, 11, w - 2, 17, k);
        return s;
      };
      return art(label("Before", 16, 9, "left"), page([17, 56, 95], 125, 3, 0).svg(16, 17), label("After", 16, 63, "left hot"), page([10, 38, 72], 112, 6, 1).svg(16, 71));
    },
    "002"() {
      const s = new Screen();
      s.frame(12, 8, 104, 48); s.text("Midi CH", "c", 14); s.text("5", "c", 28, 3, 1);
      return art(s.svg(16, 9), button("Shift", 10, 22, true), pads(37, 114, (i) => i === 4 && on));
    },
    "004"() {
      const s = new Screen();
      [["LP", "l"], ["BP", "b"], ["HP", "h"], ["Notch", "lh"], ["LP1", "lb"], ["HP1", "bh"], ["Notch2", "lbh"]].forEach(([n, t], i) => {
        const x = i < 3 ? 6 + i * 43 : 4 + (i - 3) * 32, y = i < 3 ? 3 : 35, k = i < 3 ? 0 : 1;
        s.line(curve(t).map(([a, b]) => [x + a, y + b]), k);
        if (n.length < 6) s.text(n, x + Math.round((26 - n.length * 6) / 2), y + 18, 1, k); else s.text("N2", x + 7, y + 18, 1, k);
      });
      return art(s.svg(16, 9), lamps(["LP", "BP", "HP"], [1, 0, 1], 54));
    },
    "005"() { // slow, then faster than the stock limit
      const s = new Screen();
      s.text("LFO Rate", "c", 3); s.text("440 Hz", "c", 14, 2, 1);
      let phase = 0, before = null;
      for (let x = 0; x < 128; x += 0.25) {
        phase += 0.25 * (0.12 + 1.1 * (x / 128) ** 2.2);
        const at = [x, 48 - 11 * Math.sin(phase)];
        if (before) s.line([before, at], x > 64 ? 1 : 0);
        before = at;
      }
      return art(s.svg(16, 9), knob(80, 130), arrow(80));
    },
    "007"() {
      const s = new Screen();
      s.text("FX 4", "c", 6, 2);
      [1, 2, 3, 4].forEach((n, i) => { const x = 7 + i * 30, k = n === 4 ? 1 : 0; if (k) s.box(x, 32, 24, 24, 1); else s.frame(x, 32, 24, 24); s.text(String(n), x + 7, 37, 2, k, !!k); if (i < 3) s.box(x + 25, 43, 4, 2); });
      return art(s.svg(16, 9), lamps(["1", "2", "3"], [1, 1, 1], 54));
    },
    "008"() {
      const s = new Screen();
      s.text("Next sound", "c", 5); s.frame(13, 20, 102, 36); s.text("Seq + Tempo", "c", 27, 1, 1); s.text("Kept", "c", 40, 1, 1);
      return art(s.svg(16, 9), knob(22, 40), arrow(22), pads(43, 108, (i) => [0, 3, 4, 7, 10, 12, 14].includes(i) && on));
    },
    "009"() {
      const s = new Screen();
      [["1", "Tape"], ["2", "Reverb"], ["3", "Chorus"]].forEach(([n, t], i) => { const y = 5 + i * 19, k = i === 1 ? 1 : 0; s.text(n, 6, y + 4); if (k) { s.box(18, y, 62, 15, 1); s.text(t, 24, y + 4, 1, 1, true); } else { s.frame(18, y, 62, 15); s.text(t, 24, y + 4); } });
      s.line([[92, 50], [104, 50], [104, 31], [92, 31]], 1); s.line([[96, 27], [92, 31], [96, 35]], 1);
      return art(s.svg(16, 9), button("FX slot", 46, 30, true), knob(98, -30), arrow(98));
    },
    "010"() {
      const s = new Screen();
      s.box(0, 0, 64, 64, 1); s.text("Edited", 14, 7, 1, 1, true); s.text("Saved", 82, 7);
      for (let x = 6; x < 58; x++) { const y = 38 - 14 * Math.asin(Math.sin(x / 4.2)) / 1.57; s.clear(x, Math.round(y), 1, 2); }
      s.line(Array.from({ length: 52 }, (_, x) => [x + 70, 38 - 13 * Math.sin(x / 8.2)]));
      return art(s.svg(16, 9), button("Shift", 48, 24, true), knob(96, 0, "press"));
    },
    "011"() {
      const s = new Screen();
      s.text("Cutoff", "c", 6); s.text("=", 13, 24, 3, 1); s.text("51.4", 39, 24, 3);
      return art(s.svg(16, 9), knob(80, 6), arrow(80));
    },
    "012"() {
      const s = new Screen();
      s.frame(18, 3, 92, 34); s.text("Semi tones", "c", 8); s.text("+3", "c", 19, 2, 1);
      const w = 14; for (let i = 0; i < 9; i++) s.frame(i * w, 42, w + 1, 22); // C to D# in the next octave up
      [0, 1, 3, 4, 5, 7, 8].forEach((i) => { const x = (i + 1) * w - 3; s.clear(x, 43, 7, 12); s.frame(x - 1, 42, 9, 13); if (i === 1) s.box(x, 43, 7, 11, 1); });
      s.box(4, 57, 7, 4);
      return art(s.svg(16, 9), button("Shift", 38, 24, true), button("Oct -", 68, 24), button("Oct +", 98, 24, true));
    },
    "013"() {
      const hue = (i) => `hsl(${i * 22} 95% 60%)`, rows = ["0011000", "0111100", "0111100", "0011001", "0000000", "1000110", "0000110"];
      const dots = rows.map((r, y) => [...r].map((c, x) => `<circle class="lamp${c === "1" ? " on" : ""}" cx="${50 + x * 10}" cy="${12 + y * 10}" r="3.1"/>`).join("")).join("");
      const glow = [0.35, 0.5, 0.75, 1, 1, 0.75, 0.5, 0.35, 0.3, 0.4, 0.65, 0.95, 1, 0.7, 0.45, 0.35];
      return art(dots, `<g class="show">${pads(10, 141, (i) => `${hue(i)};opacity:${glow[i]}`)}</g>`);
    },
    "014"() {
      const s = new Screen();
      s.text("Mod Settings", "c", 2); s.box(0, 12, 128, 1);
      [["Keeps", "Seq+Tempo"], ["Filters", "7"], ["Saved =", "On"], ["Lights", "Rainbow"]].forEach(([a, b], i) => { const y = 15 + i * 12, k = i === 3; if (k) s.box(0, y, 128, 12, 1); s.text(a, 4, y + 2, 1, 1 * k, k); s.text(b, 124 - b.length * 6, y + 2, 1, 1 * k, k); });
      return art(s.svg(16, 9), knob(80, 40), arrow(80));
    },
  };

  const type = (x) => knob(x, 125) + arrow(x);
  return {
    // Sounds on the page: [heading, first button, clips]
    sounds: {
      "003": [["New oscillators", null, ["hard_sync", "organ", "strings", "e_piano", "phase_dist", "choir", "chip", "fm4", "chord_stack", "mallet", "blown", "bowed", "drum"]],
        ["New effects for oscillator 1", "Without effect", ["wavefolder", "freq_shift", "vowel", "harmonizer", "resonator", "erosion", "stutter"]]],
      "006": [["", "Without effect", ["shimmer", "spring", "reverse", "cloud", "rotary", "tremolo", "tape"]]],
      "015": [["", null, ["env_plain", "env_delay", "env_hold", "env_fade", "env_rise", "env_release"]]],
    },
    names: { env_plain: "Off", env_delay: "Delay", env_hold: "Hold", env_fade: "Fade", env_rise: "Rise", env_release: "Late release" },
    first: { "003": "hard_sync", "006": "shimmer", "015": "env_hold" },
    draw(id, clip = this.first[id], title = this.names[clip]) {
      if (DRAW[id]) return DRAW[id]();
      const c = CLIPS[clip], s = (id === "015" ? envelope : wave)(c, title || c.name);
      const run = `<rect class="run" x="16" y="75" width="128" height="1.5"/>`;
      if (id === "015") {
        const lit = { env_delay: 0, env_hold: 1, env_fade: 2, env_rise: 2, env_release: 3 }[clip];
        return art(s.svg(16, 9), run, button("Shift", 12, 24, lit !== undefined), [0, 1, 2, 3].map((i) => knob(58 + i * 26, i === lit ? (clip === "env_fade" ? -60 : 60) : 0, i === lit ? "hot" : "")).join(""));
      }
      return art(s.svg(16, 9), run, type(80));
    },
    // The name of the page in lights, seven rows like the synth's matrix
    sign(t) {
      let r = "", n = 0;
      [...t].forEach((c, i) => [...columns(c), 0].forEach((bits, cx) => {
        if (i === t.length - 1 && cx === 5) return;
        const x = i * 6 + cx;
        for (let y = 0; y < 7; y++) r += `<circle cx="${x * 10 + 5}" cy="${y * 10 + 5}" r="4"${bits >> y & 1 ? ` class="on" style="fill:hsl(${(x * 6.8 + y * 5 + 14) % 360} 95% 62%)"` : ""}/>`;
        n = x + 1;
      }));
      return `<svg viewBox="0 0 ${n * 10} 70" aria-hidden="true">${r}</svg>`;
    },
  };
})();
