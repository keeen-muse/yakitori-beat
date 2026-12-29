// Draws src/game/Scene.h on the PC: node tools/preview.mjs > out.html
// Fonts differ from the device; positions and colours are the same.
import fs from "node:fs";
let src = fs.readFileSync(new URL("../src/game/Scene.h", import.meta.url), "utf8").split("// [preview-begin]")[1].split("// [preview-end]")[0];
src = src.replace(/inline void (\w+)\(([^)]*)\) \{/g, (_, n, a) => `function ${n}(${a.split(",").map((p) => p.match(/(\w+)\s*$/)[1]).join(", ")}) {`)
  .replace(/static_cast<int>/g, "Math.trunc").replace(/&ja::f(\d+)/g, "$1").replace(/\b(const (?:float|int|bool)|uint16_t|int|float) (?=\w+ =)/g, "let ").replace(/(\d)f\b/g, "$1").replace(/\b(sin|cos|floor)f\(/g, "Math.$1(").replace(/fabsf\(/g, "Math.abs(");
{   // a character missing from the cut-down fonts would show as a gap on the device
  const font = fs.readFileSync(new URL("../src/game/Fonts.h", import.meta.url), "utf8"), has = new Set();
  const b = font.match(/kFont12\[\d+\] = \{([^}]*)\}/)[1].split(",").map(Number);
  for (let p = 23 + b[21] * 256 + b[22] + 4; b[p] * 256 + b[p + 1]; p += b[p + 2]) has.add(String.fromCodePoint(b[p] * 256 + b[p + 1]));
  const all = ["src/game/Scene.h", "src/apps/GameApp.cpp", "src/game/Chart.h"].map((f) => fs.readFileSync(new URL("../" + f, import.meta.url), "utf8").replace(/\/\/.*$/gm, "")).join("");
  const gone = [...new Set(all)].filter((ch) => ch.codePointAt(0) > 255 && !has.has(ch));
  if (gone.length) throw new Error("run tools/make_fonts.mjs, missing: " + gone.join(""));
}
let out;
const p = (s) => out.push(s), R = (v) => Math.trunc(v);
const c = {
  fillRect: (x, y, w, h, f) => p(`<rect x="${R(x)}" y="${R(y)}" width="${Math.max(0, R(w))}" height="${Math.max(0, R(h))}" fill="${f}"/>`),
  fillRectAlpha: (x, y, w, h, a, f) => p(`<rect x="${R(x)}" y="${R(y)}" width="${R(w)}" height="${R(h)}" fill="${f}" fill-opacity="${a / 255}"/>`),
  fillRoundRect: (x, y, w, h, r, f) => p(`<rect x="${R(x)}" y="${R(y)}" width="${R(w)}" height="${R(h)}" rx="${r}" fill="${f}"/>`),
  fillEllipse: (x, y, a, b, f) => p(`<ellipse cx="${R(x)}" cy="${R(y)}" rx="${R(a)}" ry="${R(b)}" fill="${f}"/>`),
  fillCircle: (x, y, r, f) => p(`<circle cx="${R(x)}" cy="${R(y)}" r="${R(r)}" fill="${f}"/>`),
  fillTriangle: (a, b, d, e, g, h, f) => p(`<path d="M${R(a)} ${R(b)}L${R(d)} ${R(e)}L${R(g)} ${R(h)}Z" fill="${f}"/>`),
  drawWideLine: (a, b, d, e, r, f) => p(`<path d="M${R(a)} ${R(b)}L${R(d)} ${R(e)}" stroke="${f}" stroke-width="${2 * r}" stroke-linecap="round"/>`),
  textAt: (x, y, s, f, size, d) => p(`<text x="${R(x)}" y="${R(y)}" fill="${f}" font-size="${size}" dominant-baseline="central" text-anchor="${d}">${s}</text>`),
};
const draw = new Function("rgb", "middle_center", "middle_left", "middle_right", src + "\nreturn { drawYakitori, drawBeer, drawTune, drawTaiko, drawMenuPage, drawKanpai, drawFestival, drawDrink, drawStop };")((r, g, b) => `rgb(${R(r)},${R(g)},${R(b)})`, "middle", "start", "end");
const base = { beat: 0.1, phrase: 0.1, itemX: 88, grade: 0, gradeAge: 9, word: 0, wordAge: 9, lesson: 0, kind: 1, banner: false, progress: 0.5, flip: -1, cook: 0, level: 0, pouring: false, taps: 0, mine: false, heard: 0, hitOk: 0, hitBad: 0, slot: -1, away: 0, awayAge: 0, mood: 0, moodAge: 9, open: false, listen: 0, shout: 0, party: false, drink: -1, sweep: -9, page: 0, age: 9, volume: 3, best: "", note: "", noted: false };
const Y = "drawYakitori", B = "drawBeer", T = "drawTune";
const K = "drawTaiko";
const M = "drawMenuPage";
const O = "drawKanpai";
const shots = [
  ["stop: yakitori 1", Y, { lesson: 2, phrase: 3, stop: [1, 64, 0.1] }], ["stop: yakitori 2, second", Y, { lesson: 2, kind: 2, phrase: 3, cook: 1, stop: [1, 64, 0.6] }],
  ["stop: large, press", B, { lesson: 2, phrase: 3, stop: [2, 116, 0.1] }], ["stop: large, let go", B, { lesson: 2, phrase: 7, level: 1, pouring: true, stop: [3, 116, 0.1] }],
  ["stop: large, too soon", B, { lesson: 2, phrase: 4.4, level: 0.35, pouring: true, stop: [4, 116, 0.1] }], ["stop: small, press", B, { lesson: 2, kind: 2, phrase: 2, stop: [2, 116, 0.1] }],
  ["stop: small, let go", B, { lesson: 2, kind: 2, phrase: 3, level: 1, pouring: true, stop: [3, 116, 0.1] }], ["stop: kanpai", O, { lesson: 2, listen: 4, beat: 3, stop: [1, 64, 0.1] }],
  ["remix, the party", B, { shout: 1, party: true, beat: 1.3 }], ["remix, the last toast", O, { shout: 2, party: true }],
  ["drink 1", "drawDrink", { drink: 1 }], ["drink 4.4", "drawDrink", { drink: 4.4 }], ["drink 6.5", "drawDrink", { drink: 6.5 }], ["drink 7.3", "drawDrink", { drink: 7.3 }], ["drink 10", "drawDrink", { drink: 10 }],
  ["kanpai lesson, clap 2", O, { lesson: 2, open: true, listen: 2, beat: 1.05 }], ["kanpai lesson, clink shown", O, { lesson: 2, open: true, listen: 4, beat: 3.05 }],
  ["kanpai, about to meet", O, { listen: 3, beat: 2.85 }], ["kanpai, exact", O, { listen: 4, beat: 3.1, grade: 1, gradeAge: 0.05 }],
  ["kanpai, leaving", O, { away: 0.5, awayAge: 0.6, listen: 2, beat: 1.05 }], ["kanpai, back room", O, { away: 1, awayAge: 1.2, listen: 3, beat: 2.05 }], ["kanpai, hush, good", O, { away: 1, awayAge: 2.5, listen: 4, beat: 3.1, grade: 2, gradeAge: 0.05 }],
  ["kanpai, tipsy, exact", O, { mood: 1, moodAge: 5, listen: 4, beat: 3.1, grade: 1, gradeAge: 0.05 }], ["kanpai, tipsy", O, { mood: 1, moodAge: 1, listen: 2, beat: 1.4 }], ["kanpai, fired up", O, { mood: 2, moodAge: 1, listen: 4, beat: 3.1, grade: 1, gradeAge: 0.08 }],
  ["menu 4 kanpai", "drawMenuPage", { page: 3 }],
  ["taiko lesson, listen", K, { lesson: 1, word: 7, wordAge: 0.03, heard: 0b101, slot: 2, sweep: -9.8 }], ["taiko lesson, stick comes in", K, { lesson: 2, word: 7, wordAge: 0.05, heard: 0b1110101, slot: 6, sweep: -1.9 }],
  ["taiko, on the first drum", K, { mine: true, heard: 0b11101, hitOk: 0b1, slot: 0, sweep: 0.1, grade: 1, gradeAge: 0.04 }], ["taiko, missed one", K, { mine: true, heard: 0b1110101, hitOk: 0b1, hitBad: 0b100, slot: 3, sweep: 3.2, grade: 5, gradeAge: 0.2 }],
  ["yakitori, good", Y, { kind: 1, phrase: 3.2, cook: 1, grade: 2, gradeAge: 0.4 }],
  ["taiko, last drum", K, { lesson: 2, mine: true, heard: 0b1110111, hitOk: 0b1110111, slot: 6, sweep: 6.1, grade: 2, gradeAge: 0.05 }], ["taiko prelude", K, { banner: true }],
  ["menu 1", M, { best: "ベスト 96点" }], ["menu 2", M, { page: 1, best: "ベスト 92点" }], ["menu 3, never played", M, { page: 2 }],
  ["menu 5", M, { page: 4, best: "ベスト 80点" }], ["menu 6", M, { page: 5, beat: 0.4 }], ["menu 6, check failed", M, { page: 5, beat: 1.5, noted: true, note: "測れず前回の値のまま" }], ["menu 7", M, { page: 6 }],
  ["beat check, waiting", T, { beat: 1.1 }], ["beat check, tapping", T, { beat: 9.3, taps: 0b11111 }], ["beat check, done", T, { beat: 12.2, taps: 255 }],
  ["yakitori lesson, perfect", Y, { lesson: 2, kind: 2, phrase: 2.2, cook: 1, grade: 1, gradeAge: 0.09, flip: 0.35 }], ["yakitori burnt", Y, { cook: 3, grade: 5, gradeAge: 0.2 }],
  ["beer lesson, ton", B, { lesson: 1, word: 2, wordAge: 0.05, phrase: 2.1 }], ["beer lesson, pouring", B, { lesson: 2, word: 4, wordAge: 0.05, phrase: 5.1, level: 0.55, pouring: true, beat: 5.4 }],
  ["beer perfect", B, { grade: 1, gradeAge: 0.1, level: 1 }], ["beer over", B, { grade: 5, gradeAge: 0.2, level: 1.15 }],
  ["small, lesson", B, { lesson: 2, kind: 2, word: 6, wordAge: 0.05, phrase: 1.1 }], ["small, early", B, { kind: 2, grade: 3, gradeAge: 0.2, level: 0.5 }],
];
console.log(`<body style="margin:8px;background:#888;font:14px sans-serif">` + shots.map(([n, f, o]) => { out = []; draw[f](c, { ...base, ...o }); if (o.shout || o.party) draw.drawFestival(c, { ...base, ...o }); if (o.stop) draw.drawStop(c, ...o.stop); return `<div style="display:inline-block;margin:4px"><div>${n}</div><svg width="480" height="270" viewBox="0 0 240 135" font-family="MS Gothic" style="overflow:hidden">${out.join("")}</svg></div>`; }).join(""));
