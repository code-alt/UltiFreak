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

/* ---------- mods ---------- */

for (const g of SITE.groups) {
  const list = el("ul", { className: "list" });
  for (const m of g.mods) {
    m.box = el("input", { type: "checkbox", checked: true, onchange: count });
    const text = el("span", { className: "text" }, m.text);
    if (m.untested) text.append(el("span", { className: "new" }, "New: this version is only tested in the emulator so far."));
    list.append(el("li", {}, el("label", { className: "mod" }, m.box, el("b", {}, m.title), el("span", { className: "use" }, m.use), text)));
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
