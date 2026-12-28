#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 durchgemacht, Ethan Solace
//
// The web patcher (docs/patcher.js) has to give the same bytes as tools/build_mnf.py.
//
// Usage (from the repository root, needs Node 18 and Python 3):
//     node tools/check_web_patcher.js <official-5.0.1-package.mnf> [number of random combinations, default 40]
//
// Compares every mod alone, every pair that shares code, all mods, and random combinations.
"use strict";

const fs = require("fs"), os = require("os"), path = require("path");
const { spawnSync } = require("child_process");

const ROOT = path.resolve(__dirname, "..");
const PYTHON = process.env.PYTHON || "python";
const patcher = require(path.join(ROOT, "docs", "patcher.js"));
const SITE = new Function(fs.readFileSync(path.join(ROOT, "docs", "mods.js"), "utf8") + "return SITE;")();

async function main() {
  const [file, count = "40"] = process.argv.slice(2);
  if (!file) { console.error("usage: node tools/check_web_patcher.js <official-5.0.1-package.mnf> [count]"); process.exit(2); }
  const fresh = spawnSync(PYTHON, ["-I", path.join(ROOT, "tools", "build_site_data.py"), "--check"], { encoding: "utf8" });
  if (fresh.status) throw new Error(fresh.stderr || String(fresh.error));
  const pkg = new Uint8Array(fs.readFileSync(file));
  if ((await patcher.sha256(pkg)) !== SITE.firmware.sha256) throw new Error("this is not the official 5.0.1 package");

  const mods = SITE.groups.flatMap((g) => g.mods).sort((a, b) => (a.id < b.id ? -1 : 1));
  const sets = mods.map((m) => [m]);
  for (const m of mods) for (const other in m.combined) sets.push([m, mods.find((x) => x.folder === other)]);
  sets.push(mods);
  let seed = 1;
  const random = () => (seed = (seed * 48271) % 2147483647) / 2147483647;
  for (let i = 0; i < +count; i++) sets.push(mods.filter(() => random() < 0.5));

  const out = path.join(os.tmpdir(), `ultifreak_check_${process.pid}.mnf`);
  let bad = 0;
  for (const set of sets) {
    if (!set.length) continue;
    const files = set.map((m) => path.join(ROOT, "mods", m.folder, "patch.json"));
    const r = spawnSync(PYTHON, ["-I", path.join(ROOT, "tools", "build_mnf.py"), "--allow-fx-chip", file, ...files, out], { encoding: "utf8" });
    if (r.status) throw new Error(r.stderr || String(r.error));
    const want = await patcher.sha256(new Uint8Array(fs.readFileSync(out)));
    const got = await patcher.sha256(patcher.build(pkg, set)), back = await patcher.sha256(patcher.build(pkg, [...set].reverse()));
    const ok = got === want && back === want;
    if (!ok) bad++;
    console.log(`${ok ? "same" : "DIFFERENT"}  ${want.slice(0, 16)}  ${set.map((m) => m.id).join(" ")}`);
  }
  fs.unlinkSync(out);
  const all = await patcher.sha256(patcher.build(pkg, mods));
  if (all !== SITE.builds.find((b) => b.mods === "all").sha256) { bad++; console.log("DIFFERENT  all mods against mods/catalog.json"); }
  if (bad) { console.error(`${bad} difference(s)`); process.exit(1); }
  console.log(`OK: ${sets.length} combinations, each in both orders, are identical to build_mnf.py`);
}

main().catch((e) => { console.error(`ERROR: ${e.message}`); process.exit(1); });
