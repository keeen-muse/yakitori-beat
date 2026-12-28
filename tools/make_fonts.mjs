// Cuts the four efont sizes down to the characters the game draws, so 1.9 MB
// becomes a few KB. Run after adding a new character: node tools/make_fonts.mjs
// tools/preview.mjs refuses to run when one is missing.
import fs from "node:fs";
const LIB = (process.argv[2] ?? ".pio/libdeps/sticks3/M5GFX") + "/src/lgfx/Fonts/efont/";   // there after the first build
const text = ["src/game/Scene.h", "src/apps/GameApp.cpp", "src/game/Chart.h"].map((f) => fs.readFileSync(f, "utf8").replace(/\/\/.*$/gm, "")).join("");
const used = [...new Set(text)].map((ch) => ch.codePointAt(0)).filter((v) => v > 255).sort((a, b) => a - b);
const c = fs.readFileSync(LIB + "lgfx_efont_ja.c", "latin1");

function read(size) {   // the C string literals, decoded
  const head = c.match(new RegExp(`lgfx_efont_ja_${size}\\[(\\d+)\\] =`)), out = Buffer.alloc(+head[1]);
  let i = head.index + head[0].length, n = 0;
  for (;;) {
    while (/\s/.test(c[i])) i++;
    if (c[i] !== '"') break;
    for (i++; c[i] !== '"'; ) {
      if (c[i] !== "\\") { out[n++] = c.charCodeAt(i++); continue; }
      const o = /^[0-7]{1,3}/.exec(c.slice(i + 1, i + 4));
      if (o) { out[n++] = parseInt(o[0], 8); i += 1 + o[0].length; }
      else { const e = { n: 10, t: 9, r: 13, a: 7, b: 8, f: 12, v: 11 }[c[i + 1]]; out[n++] = e ?? c.charCodeAt(i + 1); i += 2; }
    }
    i++;
  }
  if (n !== out.length && n !== out.length - 1) throw new Error(`size ${size}: read ${n} of ${out.length}`);   // the closing zero is implied
  return out;
}
// The same walk as U8g2font::getGlyph in M5GFX. Returns the whole record.
function glyph(f, code) {
  const u16 = (p) => f[p] * 256 + f[p + 1];
  let p = 23, e;
  if (code <= 255) {
    if (code >= 97) p += u16(19); else if (code >= 65) p += u16(17);
    for (; f[p + 1]; p += f[p + 1]) if (f[p] === code) return f.subarray(p, p + f[p + 1]);
    return null;
  }
  let lut = (p += u16(21));
  do { p += u16(lut); e = u16(lut + 2); lut += 4; } while (e < code);
  for (; (e = u16(p)); p += f[p + 2]) if (e === code) return f.subarray(p, p + f[p + 2]);
  return null;
}
let out = `#pragma once
// Written by tools/make_fonts.mjs: only the characters the game draws. Do not edit.
//
// (c) Copyright 2000-2001 /efont/ The Electronic Font Open Laboratory. All rights reserved.
// Redistribution and use in source and binary forms, with or without modification, are permitted
// under the BSD terms in M5GFX/src/lgfx/Fonts/efont/COPYRIGHT.txt. Provided "AS IS", without warranty.
#include <M5GFX.h>
namespace sd::ja {
`, total = 0;
for (const size of [12, 14, 16, 24]) {
  const f = read(size), end = 23 + f[21] * 256 + f[22];
  const recs = used.map((v) => { const g = glyph(f, v); if (!g) throw new Error(`size ${size} has no ${String.fromCodePoint(v)}`); return g; });
  const small = Buffer.concat([f.subarray(0, end), Buffer.from([0, 4, 255, 255]), ...recs, Buffer.from([0, 0, 0])]);
  for (const v of [...Array(95).keys()].map((k) => k + 32).concat(used)) {   // every glyph must come out unchanged
    const a = glyph(f, v), b = glyph(small, v);
    if (!a || !b || !Buffer.from(a).equals(Buffer.from(b))) throw new Error(`size ${size}: ${String.fromCodePoint(v)} differs`);
  }
  total += small.length;
  out += `inline constexpr uint8_t kFont${size}[${small.length}] = {${[...small].join(",").replace(/(.{1,150},)/g, "\n$1")}};\ninline const lgfx::U8g2font f${size}{kFont${size}};\n`;
}
fs.writeFileSync("src/game/Fonts.h", out + "}  // namespace sd::ja\n");
console.log(`${used.length} characters, ${total} bytes: ${String.fromCodePoint(...used)}`);
