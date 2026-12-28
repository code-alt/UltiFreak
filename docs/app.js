// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Ethan Solace
// The page. The patching is in patcher.js, the mods are in mods.js.
"use strict";

const $ = (id) => document.getElementById(id);
const mods = SITE.groups.flatMap((g) => g.mods);
let firmware = null;      // bytes of the checked official file
let turn = 0;             // the newest file wins when two are chosen quickly

function el(tag, props = {}, ...children) {
  const e = Object.assign(document.createElement(tag), props);
  e.append(...children);
  return e;
}
function say(id, text, kind = "") { $(id).textContent = text; $(id).className = "status " + kind; }

$("sign").innerHTML = PICTURES.sign("ULTIFREAK");

/* ---------- sounds ---------- */

const audio = { context: null, data: {}, playing: null, turn: 0 };
function clip(id, text) { audio.data[id].done(Uint8Array.from(atob(text), (c) => c.charCodeAt(0)).buffer); } // called by sounds/*.js
function recording(id) { // a script and not an MP3 file, so that it also works from the disk
  return (audio.data[id] ||= (() => {
    let done, failed;
    const p = new Promise((a, b) => { done = a; failed = b; }).then((b) => audio.context.decodeAudioData(b));
    p.done = done;
    document.head.append(el("script", { src: `sounds/${id}.js`, onerror: () => { delete audio.data[id]; failed(new Error("missing")); } }));
    return p;
  })());
}
function stop() {
  audio.turn++;
  const p = audio.playing;
  audio.playing = null;
  if (!p) return;
  try { p.source?.stop(); } catch { /* has not started yet */ }
  p.button.setAttribute("aria-pressed", "false");
  p.pic.classList.remove("playing");
}
async function play(button, pic, id) {
  const again = audio.playing?.button === button;
  stop();
  if (again) return;
  const mine = audio.turn, p = (audio.playing = { button, pic });
  button.setAttribute("aria-pressed", "true");
  audio.context ||= new AudioContext();
  audio.context.resume();
  try {
    const buffer = await recording(id);
    if (mine !== audio.turn) return;
    p.source = new AudioBufferSourceNode(audio.context, { buffer });
    p.source.connect(audio.context.destination);
    p.source.onended = () => { if (mine === audio.turn) stop(); };
    p.source.start();
    pic.style.setProperty("--time", buffer.duration + "s");
    pic.classList.add("playing");
  } catch {
    if (mine !== audio.turn) return;
    stop();
    button.title = "This sound could not be loaded.";
    button.classList.add("lost");
  }
}
function sounds(mod, pic) {
  const box = el("div", { className: "sounds" });
  for (const [title, without, ids] of PICTURES.sounds[mod]) {
    let last = ids[0];
    const row = el("div", { className: "chips", role: "group" });
    row.setAttribute("aria-label", title || "Listen");
    const add = (name, run) => {
      const b = el("button", { type: "button", className: "chip", onclick: () => run(b) }, name);
      b.setAttribute("aria-pressed", "false");
      row.append(b);
      return b;
    };
    if (without) add(without, (b) => { const id = CLIPS[last].dry; pic.innerHTML = PICTURES.draw(mod, id, `Without ${CLIPS[last].name}`); play(b, pic, id); }).classList.add("dry");
    for (const id of ids) {
      const name = PICTURES.names[id] || CLIPS[id].name;
      add(name, (b) => { last = id; pic.innerHTML = PICTURES.draw(mod, id); play(b, pic, id); });
    }
    if (title) box.append(el("p", {}, title));
    box.append(row);
  }
  return box;
}

/* ---------- mods ---------- */

for (const g of SITE.groups) {
  const list = el("ul", { className: "cards" });
  for (const m of g.mods) {
    m.box = el("input", { type: "checkbox", checked: true, onchange: count });
    const text = el("span", { className: "text" }, m.text);
    if (m.untested) text.append(el("span", { className: "new" }, "New: this version is only tested in the emulator so far."));
    const pic = el("span", { className: "pic", innerHTML: PICTURES.draw(m.id) });
    const card = el("li", { className: "card m" + m.id }, el("label", {}, pic, el("span", { className: "head" }, m.box, el("b", {}, m.title)), el("span", { className: "use" }, m.use), text));
    if (PICTURES.sounds[m.id]) card.append(sounds(m.id, pic));
    list.append(card);
  }
  $("mods").append(el("h3", {}, g.title), list);
}
const chosen = () => mods.filter((m) => m.box.checked).sort((a, b) => (a.id < b.id ? -1 : 1));
function count() {
  $("count").textContent = `${chosen().length} of ${mods.length}`;
  say("result", "");
}
$("all").onclick = () => { mods.forEach((m) => { m.box.checked = true; }); count(); };
$("none").onclick = () => { mods.forEach((m) => { m.box.checked = false; }); count(); };
$("ack").onchange = () => say("result", "");

/* ---------- firmware ---------- */

// Why is it not the official file? As exact as possible
function reason(bytes) {
  let version;
  try {
    const info = MnfPatcher.readZip(bytes).entries.find((e) => e.name === "info.json");
    version = JSON.parse(new TextDecoder().decode(info.data)).version_number;
  } catch { return "This is not a MiniFreak firmware file."; }
  return version === SITE.firmware.version
    ? "This 5.0.1 file is already modded or damaged. Use the unchanged one from Arturia."
    : `This is firmware ${version}. The mods only fit 5.0.1.`;
}

async function load(file) {
  if (!file) return;
  const mine = ++turn;
  firmware = null;
  $("drop").classList.remove("ok");
  $("drop-title").textContent = file.name;
  $("drop-sub").textContent = "Checking ...";
  say("file-status", ""); say("result", "");
  let problem = "", bytes = null;
  try {
    bytes = new Uint8Array(await file.arrayBuffer());
    if ((await MnfPatcher.sha256(bytes)) !== SITE.firmware.sha256) problem = reason(bytes);
  } catch { problem = "This file could not be read."; }
  if (mine !== turn) return;
  $("drop-sub").textContent = problem ? "Click to choose another file" : "Official firmware 5.0.1";
  if (problem) return say("file-status", problem, "bad");
  firmware = bytes;
  $("drop").classList.add("ok");
}
$("firmware").onchange = (e) => { load(e.target.files[0]); e.target.value = ""; };
// a file can be dropped anywhere on the page
addEventListener("dragover", (e) => { e.preventDefault(); document.body.classList.add("over"); });
addEventListener("dragleave", (e) => { if (!e.relatedTarget) document.body.classList.remove("over"); });
addEventListener("drop", (e) => { e.preventDefault(); document.body.classList.remove("over"); load(e.dataTransfer.files[0]); });

/* ---------- build ---------- */

function missing(id, text) {
  say("result", text, "bad");
  $(id).focus({ preventScroll: true });
  $(id).closest("label, section").scrollIntoView({ block: "center" });
}

$("go").onclick = async () => {
  if ($("go").getAttribute("aria-busy") === "true") return;
  const set = chosen(), source = firmware;
  if (!source) return missing("firmware", "Add the official firmware first.");
  if (!set.length) return missing("all", "Pick at least one mod.");
  if (!$("ack").checked) return missing("ack", "Tick the box above first.");
  $("go").setAttribute("aria-busy", "true");
  say("result", "Building ...");
  await new Promise((r) => setTimeout(r, 30));            // let the page show it
  try {
    const out = MnfPatcher.build(source, set);            // reads its result back and checks it
    const name = `minifreak_5_0_1_ultifreak_${set.length === mods.length ? "all" : set.map((m) => m.id).join("_")}.mnf`;
    const url = URL.createObjectURL(new Blob([out], { type: "application/octet-stream" }));
    const a = el("a", { href: url, download: name });
    document.body.append(a); a.click(); a.remove();
    setTimeout(() => URL.revokeObjectURL(url), 60000);
    say("result", `Built and checked: ${name}, with ${set.length} ${set.length === 1 ? "mod" : "mods"}. Next: put it on the synth, see below.`, "good");
  } catch (e) {
    say("result", `This did not work, and nothing was saved. ${e.message}`, "bad");
  }
  $("go").removeAttribute("aria-busy");
};

count();
