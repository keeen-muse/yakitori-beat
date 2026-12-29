// Writes the songs, the sounds and the charts from one score, so the cue times
// in the games always match the audio. Run: node tools/make_song.mjs
import fs from "node:fs";
const SR = 22050;

// ===== YAKITORI ===== 120 BPM: exactly 11025 samples a beat
let BEAT = SR / 2;
const BARS = 30, N = BARS * 4 * BEAT;
const FIRST = 1, STAGE = 10, MAIN = 12;   // bars
// 0-9 is the lesson. The game stops there, and plays on from STAGE (a two-bar
// prelude, then the main part) when the player is ready.
let seed = 7; const rnd = () => ((seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x40000000) - 1;
const hz = (m) => 440 * 2 ** ((m - 69) / 12);
let song = new Float64Array(N);
// The lessons have no music, only the cues and the hit that closes them (TAIKO keeps its
// band: it carries the beat into the answer). What starts before `quiet` is worked out but not heard. Set it once the cues are in; finish(song) clears it.
let quiet = 0;
const add = (out, at, len, f) => { const s = Math.round(at); for (let i = 0; i < len * SR && s + i < out.length; i++) { const v = f(i / SR, i); if (out !== song || s >= quiet) out[s + i] += v; } };

// -- instruments ------------------------------------------------------------
function pluck(out, at, m, amp, dec = 0.35, bright = 0.5) {     // string (Karplus-Strong)
  const p = SR / hz(m), L = Math.floor(p), fr = p - L, buf = Array.from({ length: L + 1 }, rnd);
  for (let k = 0; k < 2; k++) for (let i = L; i > 0; i--) buf[i] = buf[i] * bright + buf[i - 1] * (1 - bright);
  const g = Math.pow(0.001, 1 / (hz(m) * dec * 2.2)); let i0 = 0, prev = 0; const size = L + 1;
  add(out, at, dec * 2.2, (t) => { const a = buf[i0], b = buf[(i0 + 1) % size]; const v = a * (1 - fr) + b * fr; buf[i0] = g * 0.5 * (v + prev); prev = v; i0 = (i0 + 1) % size; return amp * v * Math.min(1, t * 900) * Math.min(1, (dec * 2.2 - t) * 60); });
}
const flute = (at, m, beats, amp) => { const d = beats * (BEAT / SR) * 0.92; add(song, at, d, (t) => { const vib = 0.006 * Math.min(1, t * 4) * Math.sin(2 * Math.PI * 5.5 * t), ph = 2 * Math.PI * hz(m) * (t + vib / 34.5); return amp * Math.min(1, t * 45) * Math.min(1, (d - t) * 30) * (Math.sin(ph) + 0.28 * Math.sin(2 * ph) + 0.1 * Math.sin(3 * ph) + 0.03 * rnd()); }); };
const bass = (at, m, beats, amp) => { const d = beats * (BEAT / SR) * 0.85; add(song, at, d, (t) => { const p = 2 * Math.PI * hz(m) * t; return amp * Math.min(1, t * 200) * Math.min(1, (d - t) * 60) * Math.exp(-t * 3) * (Math.sin(p) + 0.7 * Math.sin(2 * p) + 0.45 * Math.sin(3 * p) + 0.2 * Math.sin(4 * p)); }); };
const taiko = (at, amp, base = 95) => { let ph = 0; add(song, at, 0.28, (t) => { ph += (2 * Math.PI * (base + 170 * Math.exp(-t * 38))) / SR; return amp * Math.exp(-t * 13) * (Math.sin(ph) + 0.5 * Math.sin(2.1 * ph)) + amp * 0.5 * Math.exp(-t * 130) * rnd(); }); };
const rim = (at, amp) => add(song, at, 0.05, (t) => amp * Math.exp(-t * 95) * (Math.sin(2 * Math.PI * 1150 * t) + 0.5 * rnd()));
const shaker = (at, amp) => { let p = 0; add(song, at, 0.06, (t) => { const n = rnd(), h = n - p; p = n; return amp * Math.exp(-t * 65) * h; }); };
const clap = (at, amp) => { let p = 0; add(song, at, 0.13, (t) => { const n = rnd(), h = n - 0.6 * p; p = n; return amp * h * (Math.exp(-t * 34) * (t > 0.018 ? 1 : 0) + Math.exp(-((t % 0.009) * 380)) * (t < 0.018 ? 1 : 0)); }); };
const wood = (at, m, amp) => add(song, at, 0.12, (t) => amp * Math.exp(-t * 38) * (Math.sin(2 * Math.PI * hz(m) * t) + 0.45 * Math.sin(2 * Math.PI * hz(m) * 2.76 * t) * Math.exp(-t * 45)));

const drum = (out, at, amp, base) => { let ph = 0; add(out, at, 0.34, (t) => { ph += (2 * Math.PI * (base + 210 * Math.exp(-t * 42))) / SR; return amp * Math.exp(-t * 11) * (Math.sin(ph) + 0.55 * Math.sin(1.59 * ph) + 0.35 * Math.sin(2.3 * ph) * Math.exp(-t * 20)) + amp * 0.6 * Math.exp(-t * 110) * rnd(); }); };
const kane = (out, at, amp, dec = 22) => add(out, at, 0.2, (t) => amp * Math.exp(-t * dec) * (Math.sin(2 * Math.PI * 2640 * t) + 0.6 * Math.sin(2 * Math.PI * 3910 * t) + 0.3 * Math.sin(2 * Math.PI * 5230 * t)));

// -- chart ------------------------------------------------------------------
// Every phrase is one bar of four even beats, so it is felt and not reacted to.
// N: chi, chi, chi, FLIP     W: hai, hai, FLIP, FLIP (its own, higher sound)
const WORD = { chi: 0, hai: 1, ton: 2, ot: 3, tot: 4, to: 5, choi: 6, don: 7, do: 8, away: 10, back: 11, tired: 12, fired: 13, calm: 14, tick: 15, one: 17, party: 40, closing: 41, drink: 42 };   // one..one+3: the beats of a bar with a clink   // as in Scene.h
const notes = [], demos = [], said = [];
function cue(type, bar, list = notes) {
  const b = bar * 4, calls = type === "N" ? 3 : 2;
  for (let k = 0; k < calls; k++) {
    said.push([b + k, type === "N" ? WORD.chi : WORD.hai]);
    if (type === "N") wood((b + k) * BEAT, 81, 0.62);
    else { wood((b + k) * BEAT, 88, 0.55); wood((b + k + 0.12) * BEAT, 93, 0.5); }
  }
  for (let k = calls; k < 4; k++) list.push({ cue: b, hit: b + k, type });
}
for (const b of [1, 2, 3, 4, 5]) cue("N", b);   // no demo: the game stops at the first of each and shows when
for (const b of [6, 7, 8]) cue("W", b);
const PRACTICE = notes.length;
const FORM = "NNNNWNNWNWNWNNWW";
[...FORM].forEach((t, i) => cue(t, MAIN + i));

// -- band -------------------------------------------------------------------
const at = (bar, beat) => (bar * 4 + beat) * BEAT;
for (let b = 0; b < 4; b++) { rim(at(0, b), 0.6); if (b === 3) taiko(at(0, 3.5), 0.5); }
quiet = at(STAGE - 1, 0);
const roots = { D: 50, G: 55, A: 57, B: 47, E: 52 };
const chords = { D: [62, 66, 69], G: [62, 67, 71], A: [61, 64, 69], B: [62, 66, 71], E: [64, 67, 71] };
const prog = "D D G D A D G A D D A D B G A D B E A G A D B G A D A D".split(" ");
prog.forEach((c, i) => {
  const bar = FIRST + i, r = roots[c], main = bar >= STAGE, last = bar === MAIN + 16;
  taiko(at(bar, 0), 0.6); if (last) return;
  if (bar === STAGE - 1) { for (const m of [50, 62, 66, 69, 74]) pluck(song, at(bar, 0), m, 0.2, 0.6, 0.5); return; }   // the lesson closes
  if (bar === MAIN - 1) for (let k = 0; k < 4; k++) rim(at(bar, k), 0.5);   // count in
  taiko(at(bar, 2), 0.42); if (main) taiko(at(bar, 1.5), 0.24, 130);
  clap(at(bar, 1), 0.22); clap(at(bar, 3), 0.22);
  for (let k = 0; k < 8; k++) shaker(at(bar, k / 2), k % 2 ? 0.2 : 0.11);
  if (bar >= MAIN + 8) for (let k = 0; k < 8; k++) shaker(at(bar, k / 2 + 0.25), 0.07);
  bass(at(bar, 0), r, 0.9, 0.3); bass(at(bar, 1.5), r + 7 > 62 ? r - 5 : r + 7, 0.45, 0.22); bass(at(bar, 2), r, 0.9, 0.27); bass(at(bar, 3), r + 7 > 62 ? r - 5 : r + 7, 0.9, 0.22);
  for (const k of main ? [0.5, 1.5, 2.5, 3.5] : [1.5, 3.5]) for (const m of chords[c]) pluck(song, at(bar, k), m, 0.1, 0.16, 0.6);
  if (bar === MAIN - 1 || bar === MAIN + 7 || bar === MAIN + 15) for (let k = 0; k < 4; k++) taiko(at(bar, 3 + k / 4), 0.22 + 0.07 * k, 120 + 12 * k);
});
// Melody, D major without 4th and 7th. It stops where the flips begin, so the
// player's own sound completes the phrase.
const P = (bar, list, amp = 0.34) => list.forEach(([b, m, l]) => pluck(song, at(bar, b), m, amp, 0.2 + 0.2 * l, 0.62));
const F = (bar, list, amp = 0.13) => list.forEach(([b, m, l]) => flute(at(bar, b), m, l, amp));
const mel = [
  [[0, 74, .5], [.5, 76, .5], [1, 78, .9], [2, 76, .5], [2.5, 74, .4]], [[0, 71, .5], [.5, 74, .5], [1, 76, .9], [2, 74, .5], [2.5, 71, .4]],
  [[0, 74, .5], [.5, 71, .5], [1, 69, .9], [2, 71, .5], [2.5, 74, .4]], [[0, 76, .9], [1, 78, .5], [1.5, 76, .5], [2, 73, .9]],
  [[0, 78, .5], [.5, 81, .5], [1, 78, .9]], [[0, 83, .5], [.5, 81, .5], [1, 78, .9], [2, 76, .5], [2.5, 78, .4]],
  [[0, 76, .5], [.5, 74, .5], [1, 71, .9], [2, 74, .5], [2.5, 76, .4]], [[0, 76, .5], [.5, 78, .5], [1, 81, .9]],
  [[0, 83, 1.4], [1.5, 81, .4], [2, 78, .9]], [[0, 81, 1.4], [1.5, 78, .4]],
  [[0, 78, 1.4], [1.5, 76, .4], [2, 74, .9]], [[0, 78, .9], [1, 74, .9]],
  [[0, 78, .5], [.5, 81, .5], [1, 83, .9], [2, 81, .5], [2.5, 78, .4]], [[0, 76, .5], [.5, 78, .5], [1, 81, .9], [2, 78, .5], [2.5, 76, .4]],
  [[0, 74, .5], [.5, 78, .5], [1, 81, .9]], [[0, 81, .5], [.5, 83, .5], [1, 81, .9]],
];
mel.forEach((l, i) => {
  if (i >= 8 && i < 12) { F(MAIN + i, l); P(MAIN + i, l.map(([b, m, x]) => [b, m - 12, x]), 0.2); }
  else P(MAIN + i, l);
  if (i >= 12) F(MAIN + i, l, 0.08);
});
P(STAGE, [[0, 74, .5], [.5, 78, .5], [1, 81, .9], [2, 83, .5], [2.5, 81, .5], [3, 78, .9]], 0.32); F(STAGE, [[0, 74, .9], [1, 81, .9], [2, 83, .9], [3, 78, .9]], 0.09);
P(MAIN - 1, [[0, 69, .5], [.5, 71, .5], [1, 74, .5], [1.5, 76, .5], [2, 78, .5], [2.5, 81, .9]], 0.3);
{ const b = MAIN + 16; P(b, [[0, 74, .5], [.5, 78, .5], [1, 81, .7]], 0.36); for (const m of [50, 62, 66, 69, 74, 78]) pluck(song, at(b, 2), m, 0.24, 0.9, 0.5); taiko(at(b, 2), 0.6); clap(at(b, 2), 0.3); for (const m of [62, 69, 74]) pluck(song, at(b, 3), m, 0.2, 0.7, 0.5); taiko(at(b, 3), 0.5); }

// -- mix --------------------------------------------------------------------
function finish(x, peak) {
  if (x === song) quiet = 0;   // cut what a 1 W speaker cannot play, then limit softly
  let lp = 0; const k = 1 - Math.exp((-2 * Math.PI * 110) / SR);
  for (let i = 0; i < x.length; i++) { lp += k * (x[i] - lp); x[i] = Math.tanh((x[i] - lp) * 1.25); }
  let m = 0; for (const v of x) m = Math.max(m, Math.abs(v));
  return Int16Array.from(x, (v) => Math.round((v / m) * peak * 32767));
}
const sfx = (sec, f) => { const x = new Float64Array(Math.round(sec * SR)); f(x); return x; };
const guestClap = () => finish(sfx(0.16, (y) => { let lp = 0; for (const d of [0, 0.011, 0.02]) add(y, d * SR, 0.12, (u) => { const n = rnd(); lp += 0.25 * (n - lp); return (n - lp) * Math.exp(-u * 38); }); }), 0.5);
const noise = (x, amp, dec, hp) => { let p = 0; add(x, 0, x.length / SR, (t) => { const n = rnd(), h = n - hp * p; p = n; return amp * h * Math.exp(-t * dec); }); };
const files = {
  song: finish(song, 0.8),
  perfect: finish(sfx(0.5, (x) => { noise(x, 0.3, 14, 0.9); for (const [m, a] of [[74, .5], [81, .5], [86, .55], [90, .3]]) pluck(x, 0, m, a, 0.22, 0.75); add(x, 0, 0.3, (t) => 0.2 * Math.exp(-t * 14) * Math.sin(2 * Math.PI * 2349 * t)); }), 0.92),
  good: finish(sfx(0.3, (x) => { noise(x, 0.3, 20, 0.85); pluck(x, 0, 74, .7, 0.14, 0.6); pluck(x, 0, 81, .3, 0.12, 0.6); }), 0.8),
  near: finish(sfx(0.2, (x) => { noise(x, 0.25, 40, 0.3); pluck(x, 0, 63, .7, 0.07, 0.4); pluck(x, 0, 64, .5, 0.07, 0.4); }), 0.7),
  whiff: finish(sfx(0.12, (x) => { let p = 0; add(x, 0, 0.12, (t) => { const n = rnd(); p += 0.35 * (n - p); return p * Math.sin((Math.PI * t) / 0.12); }); }), 0.35),
  burn: finish(sfx(0.35, (x) => { noise(x, 0.35, 12, 0.5); let ph = 0; add(x, 0, 0.35, (t) => { ph += (2 * Math.PI * (330 - 420 * t)) / SR; return 0.5 * Math.exp(-t * 8) * Math.sign(Math.sin(ph)); }); }), 0.55),
};
for (const n of demos) files.perfect.forEach((v, i) => { const k = n.hit * BEAT + i; files.song[k] = Math.max(-32768, Math.min(32767, files.song[k] + Math.round(v * 0.45))); });   // the cook's own flips
for (const [n, d] of Object.entries(files)) if (n !== "song") fs.writeFileSync(`assets/${n}.pcm`, Buffer.from(d.buffer));

// The song is stored as IMA ADPCM, a quarter of the size. Same tables as src/game/Adpcm.h.
const table = (name) => fs.readFileSync("src/game/Adpcm.h", "utf8").split(name)[1].split("{")[1].split("}")[0].split(",").map(Number);
const STEP = table("kImaStep[89]"), INDEX = table("kImaIndex[8]");
function adpcm(x) {
  const data = Buffer.alloc((x.length + 1) >> 1), back = new Int16Array(x.length);
  let pred = 0, idx = 0, hash = 2166136261;
  for (let i = 0; i < x.length; i++) {
    const step = STEP[idx]; let e = x[i] - pred, c = 0;
    if (e < 0) { c = 8; e = -e; }
    let d = step >> 3, s = step;
    for (const bit of [4, 2, 1]) { if (e >= s) { c |= bit; e -= s; d += s; } s >>= 1; }
    pred = Math.max(-32768, Math.min(32767, pred + (c & 8 ? -d : d)));
    idx = Math.max(0, Math.min(88, idx + INDEX[c & 7]));
    data[i >> 1] |= c << (i & 1 ? 4 : 0);
    back[i] = pred; hash = Math.imul(hash ^ (pred & 0xffff), 16777619) >>> 0;
  }
  return { data, back, hash };
}
const packed = adpcm(files.song);
fs.writeFileSync("assets/song.adp", packed.data);
{ let s = 0, e = 0; files.song.forEach((v, i) => { s += v * v; e += (v - packed.back[i]) ** 2; }); console.log(`packed ${files.song.length * 2} -> ${packed.data.length} bytes, signal to noise ${(10 * Math.log10(s / e)).toFixed(1)} dB`); }

// A WAV to listen to on the PC: the song alone, and with every flip perfect.
const wav = (d) => { const h = Buffer.alloc(44); h.write("RIFF"); h.writeUInt32LE(36 + d.length * 2, 4); h.write("WAVEfmt ", 8); h.writeUInt32LE(16, 16); h.writeUInt16LE(1, 20); h.writeUInt16LE(1, 22); h.writeUInt32LE(SR, 24); h.writeUInt32LE(SR * 2, 28); h.writeUInt16LE(2, 32); h.writeUInt16LE(16, 34); h.write("data", 36); h.writeUInt32LE(d.length * 2, 40); return Buffer.concat([h, Buffer.from(d.buffer)]); };
const demo = Float64Array.from(files.song, (v) => v * 0.62);
for (const n of notes) files.perfect.forEach((v, i) => { const k = n.hit * BEAT + i; if (k < demo.length) demo[k] += v * 0.45; });
fs.mkdirSync("dist", { recursive: true });   // listening copies
fs.writeFileSync("dist/yakitori-song.wav", wav(files.song));
fs.writeFileSync("dist/yakitori-song-packed.wav", wav(packed.back));   // what the device plays
fs.writeFileSync("dist/yakitori-song-with-hits.wav", wav(Int16Array.from(demo, (v) => Math.max(-32768, Math.min(32767, v)))));

const tracks = [{ id: "Yakitori", title: "やきとり", beatUs: 500000, bars: BARS, stage: STAGE, main: MAIN, notes, demos, said, practice: PRACTICE, samples: N, hash: packed.hash }];

// ===== BEER ===== 100 BPM, swung: press to pour, let go when the glass is full
// L: ton, ton, ton, PRESS, ot, tot, to, LET GO     S: choi, choi, PRESS, LET GO
{
  BEAT = 13230;
  const BARS = 31, STAGE = 11, MAIN = 13, T = 2 / 3;
  song = new Float64Array(BARS * 4 * BEAT);
  const notes = [], demos = [], said = [];
  const cue = (type, bar, list = notes) => {
    const b = bar * 4, on = type === "L" ? 3 : 2, off = type === "L" ? 7 : 3;
    const say = (k, w, m) => { said.push([b + k, w]); wood((b + k) * BEAT, m, 0.62); };
    if (type === "L") { for (let k = 0; k < 3; k++) say(k, WORD.ton, 79); say(4, WORD.ot, 86); say(5, WORD.tot, 88); say(6, WORD.to, 91); }
    else for (let k = 0; k < 2; k++) { say(k, WORD.choi, 91); wood((b + k + 0.14) * BEAT, 95, 0.45); }
    list.push({ cue: b, hit: b + on, type }, { cue: b, hit: b + off, type, up: true });
  };
  cue("L", 1); cue("L", 3); cue("L", 5); cue("S", 7); cue("S", 8); cue("S", 9);
  const practice = notes.length, form = [];
  let bar = MAIN;
  for (const t of "LLSSLSSLSSL") { form.push([t, bar]); cue(t, bar); bar += t === "L" ? 2 : 1; }

  // an accordion-like reed for the tune
  const reed = (at, m, beats, amp) => { const d = beats * (BEAT / SR) * 0.9; add(song, at, d, (t) => { let v = 0; for (const [q, a] of [[0.997, .5], [1.003, .5]]) for (let h = 1; h < 8; h++) v += (a * Math.sin(2 * Math.PI * hz(m) * q * h * t)) / h; return amp * v * Math.min(1, t * 60) * Math.min(1, (d - t) * 35) * (0.85 + 0.15 * Math.sin(2 * Math.PI * 5 * t)); }); };
  const roots = { G: 55, E: 52, C: 48, D: 50, A: 57 };
  const chords = { G: [62, 67, 71], E: [64, 67, 71], C: [64, 67, 72], D: [62, 66, 69], A: [61, 64, 69] };
  for (let b = 0; b < 4; b++) rim(at(0, b), 0.6);
  quiet = at(STAGE - 1, 0);
  "G G C G D G C D G G C D G E C D G C A D G C E A D D C D G".split(" ").forEach((c, i) => {
    const bar = i + 1, r = roots[c], full = bar >= STAGE;
    taiko(at(bar, 0), 0.55); if (bar === MAIN + 16) return;
    if (bar === STAGE - 1) { for (const m of [55, 62, 67, 71, 79]) pluck(song, at(bar, 0), m, 0.2, 0.6, 0.5); return; }
    if (bar === MAIN - 1) for (let k = 0; k < 4; k++) rim(at(bar, k), 0.5);
    taiko(at(bar, 2), 0.4); clap(at(bar, 1), 0.22); clap(at(bar, 3), 0.22);
    for (let k = 0; k < 4; k++) { shaker(at(bar, k), 0.12); shaker(at(bar, k + T), 0.19); }
    bass(at(bar, 0), r, 0.9, 0.3); bass(at(bar, 1), chords[c][0] - 12 + (c === "D" ? 4 : 0), 0.9, 0.2); bass(at(bar, 2), r < 53 ? r + 7 : r - 5, 0.9, 0.26); bass(at(bar, 3), r, 0.6, 0.2);
    for (const k of full ? [0 + T, 1 + T, 2 + T, 3 + T] : [1 + T, 3 + T]) for (const m of chords[c]) pluck(song, at(bar, k), m, 0.1, 0.14, 0.55);
    if (bar === MAIN - 1 || bar === MAIN + 7 || bar === MAIN + 15) for (let k = 0; k < 3; k++) taiko(at(bar, 3 + k / 3), 0.24 + 0.08 * k, 120 + 14 * k);
  });
  const tune = (bar, list, amp = 0.17) => list.forEach(([b, m, l]) => reed(at(bar, b), m, l, amp));
  tune(STAGE, [[0, 76, T], [T, 79, 1 / 3], [1, 84, .9], [2, 83, T], [2 + T, 81, 1 / 3], [3, 79, .9]]);
  tune(MAIN - 1, [[0, 78, T], [T, 81, 1 / 3], [1, 86, .9], [2, 84, T], [2 + T, 81, .3]]);
  // The tune leaves the pour and the let-go open, like the flips in YAKITORI.
  const big = [
    [[0, 79, T], [T, 78, 1 / 3], [1, 79, T], [1 + T, 83, 1 / 3], [2, 86, .9]], [[0, 84, T], [T, 83, 1 / 3], [1, 84, T], [1 + T, 79, 1 / 3], [2, 76, .9]],
    [[0, 81, T], [T, 79, 1 / 3], [1, 76, T], [1 + T, 79, 1 / 3], [2, 81, .9]], [[0, 83, T], [T, 79, 1 / 3], [1, 76, T], [1 + T, 79, 1 / 3], [2, 83, .9]],
    [[0, 84, T], [T, 83, 1 / 3], [1, 84, T], [1 + T, 86, 1 / 3], [2, 88, .9]]];
  const small = [[[0, 83, T], [T, 86, 1 / 3], [1, 83, .9]], [[0, 84, T], [T, 88, 1 / 3], [1, 84, .9]], [[0, 86, T], [T, 83, 1 / 3], [1, 79, .9]], [[0, 88, T], [T, 84, 1 / 3], [1, 79, .9]], [[0, 86, T], [T, 81, 1 / 3], [1, 78, .9]], [[0, 81, T], [T, 86, 1 / 3], [1, 90, .9]]];
  let nb = 0, ns = 0;
  for (const [t, bar] of form) tune(bar, t === "L" ? big[nb++] : small[ns++]);
  { const b = MAIN + 16; tune(b, [[0, 79, T], [T, 83, 1 / 3], [1, 86, .8]]); for (const m of [55, 62, 67, 71, 79, 83]) pluck(song, at(b, 2), m, 0.24, 0.8, 0.5); taiko(at(b, 2), 0.6); clap(at(b, 2), 0.3); }

  // -- sounds
  const beatSec = BEAT / SR, pourSec = 4 * beatSec + 0.35;
  const pour = finish(sfx(pourSec, (x) => {   // the note rises as the glass fills
    let lo = 0, bp = 0, ph = 0;
    add(x, 0, pourSec, (t) => {
      const u = Math.min(1, t / (4 * beatSec)), fc = 520 * 3.2 ** u, w = 2 * Math.sin((Math.PI * fc) / SR);
      lo += w * bp; const hi = rnd() - lo - 0.16 * bp; bp += w * hi;
      ph += (2 * Math.PI * fc * (1 + 0.05 * Math.sin(2 * Math.PI * 13 * t))) / SR;
      return (0.35 * bp + 0.16 * Math.sin(ph) * (0.6 + 0.4 * Math.sin(2 * Math.PI * 17 * t))) * Math.min(1, t * 80);
    });
  }), 0.62);
  const bell = (x, m, a, dec) => add(x, 0, x.length / SR, (t) => a * Math.exp(-t * dec) * (Math.sin(2 * Math.PI * hz(m) * t) + 0.4 * Math.sin(2 * Math.PI * hz(m) * 2.76 * t) * Math.exp(-t * 14)) * Math.min(1, (x.length / SR - t) * 40));
  const beer = {
    tap: finish(sfx(0.1, (x) => { noise(x, 0.5, 60, 0.4); add(x, 0, 0.1, (t) => 0.6 * Math.exp(-t * 55) * Math.sin(2 * Math.PI * 420 * t)); }), 0.75),
    ting: finish(sfx(0.6, (x) => { noise(x, 0.22, 16, 0.9); bell(x, 91, .5, 6); bell(x, 98, .4, 8); bell(x, 86, .3, 7); }), 0.9),
    clink: finish(sfx(0.3, (x) => { bell(x, 86, .6, 15); noise(x, 0.1, 40, 0.8); }), 0.75),
    spill: finish(sfx(0.6, (x) => { let p = 0; add(x, 0, 0.6, (t) => { p += (0.5 - 0.6 * t) * (rnd() - p); return p * Math.min(1, t * 60) * Math.exp(-t * 4) * (0.7 + 0.3 * Math.sin(2 * Math.PI * 21 * t)); }); let ph = 0; add(x, 0, 0.5, (t) => { ph += (2 * Math.PI * (620 - 800 * t)) / SR; return 0.22 * Math.exp(-t * 5) * Math.sin(ph); }); }), 0.6),
  };
  for (const [n, d] of Object.entries(beer)) fs.writeFileSync(`assets/${n}.pcm`, Buffer.from(d.buffer));
  const pp = adpcm(pour);
  fs.writeFileSync("assets/pour.adp", pp.data);

  const x = finish(song, 0.8);
  const mix = (to, d, beat, gain, from = 0, n = d.length) => { const k = Math.round(beat * BEAT); for (let i = 0; i < n && k + i < to.length; i++) to[k + i] = Math.max(-32768, Math.min(32767, to[k + i] + Math.round(d[from + i] * gain))); };
  const serve = (to, list, gain) => { for (let i = 0; i < list.length; i += 2) { const len = (list[i + 1].hit - list[i].hit) * BEAT; mix(to, beer.tap, list[i].hit, gain); mix(to, pour, list[i].hit, gain, 4 * BEAT - len, len); mix(to, beer.ting, list[i + 1].hit, gain); } };
  serve(x, demos, 0.45);   // the cook's own glasses
  const pk = adpcm(x);
  fs.writeFileSync("assets/beer.adp", pk.data);
  const all = Int16Array.from(pk.back, (v) => Math.round(v * 0.62)); serve(all, notes, 0.45);
  fs.writeFileSync("dist/beer-song-packed.wav", wav(pk.back)); fs.writeFileSync("dist/beer-song-with-hits.wav", wav(all));
  tracks.push({ id: "Beer", title: "ビール", beatUs: 600000, bars: BARS, stage: STAGE, main: MAIN, notes, demos, said, practice, samples: x.length, hash: pk.hash, extra: `constexpr uint32_t kPourSamples = ${pour.length}, kPourHash = ${pp.hash}u;\nconstexpr uint32_t kPourFull = ${4 * BEAT};   // samples until a large glass is full` });
}

// ===== TAIKO ===== 107 BPM: one bar to listen, the next to play it back
{
  BEAT = 12348;   // exactly 560 ms
  const BARS = 30, STAGE = 10, MAIN = 12;
  const REPLY = 4, PHRASE = 8;   // beats from the call to the answer, and to the next call
  song = new Float64Array(BARS * 4 * BEAT);
  const notes = [], demos = [], said = [];
  // Beats of the bar. The shortest step is half a beat, and all of it is heard first.
  const RHYTHM = { a: [0, 1, 2], b: [0, 1, 1.5, 2], c: [0, 0.5, 1, 2], d: [0, 1, 2, 2.5, 3], e: [0, 0.5, 1, 2, 2.5, 3] };
  const cue = (r, b, list = notes) => {   // b: beat
    const on = RHYTHM[r];
    on.forEach((k, i) => { drum(song, (b + k) * BEAT, 0.62, 128); said.push([b + k, on[i + 1] === k + 0.5 ? WORD.do : WORD.don]); });
    for (const k of on) list.push({ cue: b, hit: b + REPLY + k, type: r });
  };
  cue("a", 4, demos); ["a", "b", "c"].forEach((r, i) => cue(r, 4 + PHRASE * (i + 1)));
  const practice = notes.length;
  [..."abcbdcde"].forEach((r, i) => cue(r, MAIN * 4 + PHRASE * i));

  const roots = { D: 50, G: 55, A: 57, B: 47, E: 52 };
  const chords = { D: [62, 66, 69], G: [62, 67, 71], A: [62, 64, 69], B: [62, 66, 71], E: [64, 67, 71] };
  for (let b = 0; b < 4; b++) rim(at(0, b), 0.6);
  // The groove is the same in both bars, so the beat carries over from the cook to the player.
  const band = (b, beats, c, full, listen) => {
    for (let k = 0; k < beats * 2; k++) shaker((b + k / 2) * BEAT, k % 2 ? 0.15 : 0.09);
    for (let k = b; k < b + beats; k += 2) {
      // No drum in the band while games are on: the only drums are the cook's and the player's.
      for (const [d, a] of [[0, .05], [0.5, .035], [1, .09], [1.5, .035]]) kane(song, (k + d) * BEAT, a);
      rim((k + 1) * BEAT, 0.16);
      bass(k * BEAT, roots[c], 0.9, (k - b) % 4 ? 0.24 : 0.28);
      if (full && (k - b) % 4 === 2) bass((k + 1) * BEAT, roots[c] > 52 ? roots[c] - 5 : roots[c] + 7, 0.8, 0.2);
      for (const d of [0.5, 1.5]) for (const m of chords[c]) pluck(song, (k + d) * BEAT, m, listen ? 0.055 : 0.09, 0.15, 0.6);
    }
  };
  const phrases = (from, list, full) => list.split(" ").forEach(([call, answer], i) => { band(from + PHRASE * i, REPLY, call, full, true); band(from + PHRASE * i + REPLY, PHRASE - REPLY, answer, full, false); });
  phrases(4, "DD DG GA AD", false);
  drum(song, at(STAGE - 1, 0), 0.5, 110); for (const m of [50, 62, 66, 69, 74]) pluck(song, at(STAGE - 1, 0), m, 0.2, 0.6, 0.5);
  band(STAGE * 4, 4, "G", true, false); band(STAGE * 4 + 4, 4, "A", true, false);
  for (const bar of [STAGE, MAIN - 1]) for (const k of [0, 1.5, 2, 3]) drum(song, at(bar, k), 0.4, 105);
  for (let k = 0; k < 4; k++) rim(at(MAIN - 1, k), 0.5);
  phrases(MAIN * 4, "DD GG BB AA DD GG EE AA", true);
  F(STAGE, [[0, 74, .9], [1, 78, .5], [1.5, 81, .5], [2, 83, .9], [3, 81, .9]], 0.17); F(MAIN - 1, [[0, 78, .9], [1, 76, .5], [1.5, 74, .5], [2, 76, .9], [3, 81, .9]], 0.17);
  // The flute sings long notes over the player's bars and stays quiet while the cook plays.
  const reply = [[[0, 78, 1.9], [2, 81, 1.8]], [[0, 83, 1.9], [2, 79, 1.8]], [[0, 78, 1.9], [2, 74, 1.8]], [[0, 76, 1.9], [2, 81, 1.8]], [[0, 86, 1.9], [2, 83, 1.8]], [[0, 83, 1.9], [2, 79, 1.8]], [[0, 79, 1.9], [2, 83, 1.8]], [[0, 81, 1.9], [2, 86, 1.8]]];
  reply.forEach((l, i) => F(MAIN + (PHRASE * i + REPLY) / 4, l, i < 4 ? 0.09 : 0.11));
  { const b = MAIN + 16; P(b, [[0, 74, .5], [.5, 78, .5], [1, 81, .7]], 0.36); F(b, [[0, 86, 1.6]], 0.12); for (const k of [0, 1, 1.5, 2]) drum(song, at(b, k), 0.45, 105); kane(song, at(b, 2), 0.25, 7); for (const m of [50, 62, 66, 69, 74, 78]) pluck(song, at(b, 2), m, 0.24, 0.8, 0.5); }

  const taiko2 = {
    don: finish(sfx(0.36, (x) => drum(x, 0, 0.9, 165)), 0.9),
    dokan: finish(sfx(0.45, (x) => { drum(x, 0, 0.9, 165); kane(x, 0, 0.3, 9); kane(x, 0.004 * SR, 0.15, 14); }), 0.95),   // drum and bell
  };
  for (const [n, d] of Object.entries(taiko2)) fs.writeFileSync(`assets/${n}.pcm`, Buffer.from(d.buffer));
  const x = finish(song, 0.8);
  const hit = (to, list, gain) => { for (const n of list) taiko2.dokan.forEach((v, i) => { const k = Math.round(n.hit * BEAT) + i; if (k < to.length) to[k] = Math.max(-32768, Math.min(32767, to[k] + Math.round(v * gain))); }); };
  hit(x, demos, 0.45);
  const pk = adpcm(x);
  fs.writeFileSync("assets/taiko.adp", pk.data);
  const all = Int16Array.from(pk.back, (v) => Math.round(v * 0.62)); hit(all, notes, 0.45);
  fs.writeFileSync("dist/taiko-song-packed.wav", wav(pk.back)); fs.writeFileSync("dist/taiko-song-with-hits.wav", wav(all));
  tracks.push({ id: "Taiko", title: "太鼓", beatUs: 560000, bars: BARS, stage: STAGE, main: MAIN, notes, demos, said, practice, samples: x.length, hash: pk.hash });
}

// ===== KANPAI ===== from 100 BPM, one pattern from start to end: the guests clap
// three beats and the mugs meet on the fourth. The three beats are the room to find the
// beat again while the view moves to the quiet back room, the cook gets tipsy and it
// all slows down, or the party warms up and it speeds up.
{
  BEAT = 13230;   // 600 ms
  const BARS = 38, STAGE = 7, MAIN = 8;
  // Each bar of the main part: what happens, and seconds a beat at its start and end.
  // F the party, L leaving for the back room, T in it, S in it with the band out of earshot,
  // H and Z the same two with only the first clap, A in it while the tempo moves,
  // R coming back, C the tempo moves; t tipsy, f fired up.
  // I is the prelude under the banner: the band alone, no claps to count.
  const FORM = [["F"], ["F"], ["F"], ["L"], ["T"], ["H"], ["R"], ["C", 0.6, 0.7, "t"], ["C", 0.7, 0.82, "t"], ["C", 0.82, 0.92, "t"], ["F", 0.92, 0.92, "t"], ["C", 0.92, 0.74, "f"], ["C", 0.74, 0.57, "f"], ["C", 0.57, 0.44, "f"], ["F", 0.44, 0.44, "f"],
    ["L", 0.44, 0.44], ["S", 0.44, 0.44], ["Z", 0.44, 0.44], ["R", 0.44, 0.44], ["F", 0.44, 0.44], ["C", 0.44, 0.52, "t"], ["C", 0.52, 0.62, "t"], ["L", 0.62, 0.62], ["A", 0.62, 0.52, "f"], ["A", 0.52, 0.42, "f"], ["R", 0.42, 0.42, "f"], ["F", 0.42, 0.42, "f"], ["F", 0.42, 0.42, "f"]].map(([k, x = 0.6, y = 0.6, m = ""]) => [k, x, y, m]);
  const when = [0];   // seconds at which each beat falls; a bar has its new tempo from the second beat, so 2-3 tells when 4 is
  for (let b = 0; b < BARS * 4; b++) { const [, x, y] = FORM[Math.floor(b / 4) - MAIN - 1] ?? (b < MAIN * 4 + 4 ? [0, 0.6, 0.6] : [0, 0.42, 0.42]); when.push(when[b] + x + (y - x) * (b % 4 ? 1 : 0.5)); }
  const sec = (beat) => { const n = Math.floor(beat); return n < 0 ? beat * 0.6 : when[n] + (beat - n) * (when[n + 1] - when[n]); };
  const at = (bar, beat) => sec(bar * 4 + beat) * SR, unit = (beat) => sec(beat) / 0.6;
  song = new Float64Array(BARS * 4 * BEAT);
  const notes = [], demos = [], said = [], clinked = [];
  const thud = (out, a, amp, base) => { let ph = 0; add(out, a, 0.28, (t) => { ph += (2 * Math.PI * (base + 170 * Math.exp(-t * 38))) / SR; return amp * Math.exp(-t * 15) * (Math.sin(ph) + 0.45 * Math.sin(1.6 * ph)); }); };
  const kane = (out, a, amp, dec = 22) => add(out, a, 0.22, (t) => amp * Math.exp(-t * dec) * (Math.sin(2 * Math.PI * 2640 * t) + 0.6 * Math.sin(2 * Math.PI * 3910 * t)));
  const slap = (x, a, amp, dec) => { let lp = 0; add(x, a, 0.12, (u) => { lp += 0.35 * (rnd() - lp); return amp * Math.exp(-u * dec) * lp; }); };
  const hand = (a, m) => { let ph = 0; const low = m === "t" ? 190 : m === "f" ? 430 : 330; slap(song, a, 0.8, 70); add(song, a, 0.13, (u) => { ph += (2 * Math.PI * (low + (m === "t" ? -500 : 2600) * u)) / SR; return 0.3 * Math.sin((Math.PI * u) / 0.13) * Math.sin(ph); }); };
  const sigh = (a) => { let lp = 0; add(song, a, 0.7, (u) => { lp += (0.22 - 0.2 * u) * (rnd() - lp); return 0.9 * lp * Math.sin((Math.PI * u) / 0.7); }); };
  const roots = { D: 50, G: 55, A: 57, B: 47, E: 52 };
  const chords = { D: [62, 66, 69], G: [62, 67, 71], A: [61, 64, 69], B: [62, 66, 71], E: [64, 67, 71] };
  // Every tune climbs to the fourth beat and leaves it open.
  const tunes = { D: [[0, 74], [0.5, 78], [1, 81], [2, 81], [2.5, 83]], G: [[0, 79], [0.5, 83], [1, 86], [2, 83], [2.5, 86]], A: [[0, 76], [0.5, 81], [1, 85], [2, 85], [2.5, 88]], B: [[0, 78], [0.5, 83], [1, 86], [2, 81], [2.5, 83]], E: [[0, 76], [0.5, 79], [1, 83], [2, 83], [2.5, 86]] };
  const kinds = [], claps = [];
  let mood = "", far = 0;
  const level = [];   // how loud the band is on each beat, joined by straight lines
  const bar = (b, kind, c, m = "") => {
    kinds[b] = kind;
    if (m !== mood) { said.push([unit(b * 4) - 0.005, m === "t" ? WORD.tired : m === "f" ? WORD.fired : WORD.calm]); if (m === "t") sigh(at(b, 0)); if (m === "f") for (const k of [0, 0.5, 1]) kane(song, at(b, k), 0.2, 12); }
    mood = m;
    if (kind === "L") { far = FORM[b - MAIN]?.[0] === "S" ? 0 : 0.13; said.push([unit(b * 4) - 0.01, WORD.away]); }
    if (kind === "R") said.push([unit(b * 4) - 0.01, WORD.back]);
    for (let k = 0; k < 4; k++) level[b * 4 + k] = kind === "L" ? 1 - (1 - far) * (k / 4) ** 0.7 : "TSHZA".includes(kind) ? far : kind === "R" ? far + (1 - far) * Math.min(1, k / 2) : 1;
    for (let k = 0; k < 4; k++) {
      if (k < 3 && kind !== "I") { thud(song, at(b, k), 0.42, 80); if (!k || !"HZ".includes(kind)) claps.push([at(b, k), "TSHZA".includes(kind) ? 0.36 : "LR".includes(kind) ? 0.55 : 0.75]); }   // the fourth is left to the player
      bass(at(b, k), k === 2 ? (roots[c] > 52 ? roots[c] - 5 : roots[c] + 7) : roots[c], 0.8, 0.3);
      shaker(at(b, k), 0.1); shaker(at(b, k + 0.5), 0.16);
      if (k < 3) for (const n of chords[c]) pluck(song, at(b, k + 0.5), n, 0.06, 0.1, 0.6);
      if (kind === "C" && k < 3) hand(at(b, k), m);
    }
    for (const [k, n] of tunes[c]) pluck(song, at(b, k), n, 0.24, 0.2, 0.62);
  };
  // Q: the view or the tempo is moving.
  const graded = (b, kind, cue) => notes.push({ cue: unit(cue * 4), hit: unit(b * 4 + 3), type: kind === "F" ? "P" : "Q" });
  const guide = (b) => { bar(b, "F", b % 2 ? "G" : "D"); clinked.push(at(b, 3)); demos.push({ cue: unit(b * 4) - 1, hit: unit(b * 4 + 3), type: "G" }); };
  const jan = (b, amp) => { for (const m of [50, 57, 62, 66, 69, 74]) pluck(song, at(b, 0), m, amp, 0.6, 0.5); thud(song, at(b, 0), 0.5, 90); };
  quiet = at(STAGE - 1, 0);   // the claps are mixed in later
  for (const b of [0, 1]) { bar(b, "F", b % 2 ? "G" : "D"); notes.push({ cue: unit(b * 4) - 1, hit: unit(b * 4 + 3), type: "P" }); }
  [..."FLTR"].forEach((k, i) => { bar(2 + i, k, "DGAD"[i]); graded(2 + i, k, 1); });
  jan(6, 0.2);
  const practice = notes.length;
  bar(STAGE, "I", "A"); for (const [q, n] of [[3, 85], [3.5, 88]]) pluck(song, at(STAGE, q), n, 0.24, 0.2, 0.62);
  guide(MAIN);
  FORM.forEach(([k, , , m], i) => { bar(MAIN + 1 + i, k, "DGADGADGADBGADGBEADGADGEAGAA"[i], m); graded(MAIN + 1 + i, k, MAIN); });
  { const e = MAIN + 1 + FORM.length; jan(e, 0.28); kane(song, at(e, 0), 0.2, 7); flute(at(e, 0), 86, 1.6, 0.12); }

  for (let b = 0; b < BARS; b++) for (let k = 0; k < 4; k++) said.push([unit(b * 4 + k), kinds[b] && kinds[b] !== "I" ? WORD.one + k : WORD.tick]);
  said.sort((p, q) => p[0] - q[0]);

  // Two mugs: glass partials that ring when it is exact and stay short when it is not.
  const mugs = (y, ring) => { thud(y, 0, 0.5, 130); slap(y, 0, 0.5, 90); for (const [f, a, d] of [[1870, 0.5, 9], [2930, 0.42, 11], [4410, 0.3, 15], [6350, 0.2, 22]]) for (const [o, g] of ring ? [[0, 1], [0.018, 0.55]] : [[0, 0.75]]) add(y, o * SR, ring ? 0.5 : 0.14, (t) => g * a * Math.exp(-t * (ring ? d : d * 4)) * Math.sin(2 * Math.PI * f * (o ? 1.013 : 1) * t)); };
  const kachin = finish(sfx(0.55, (y) => mugs(y, true)), 0.9), kochi = finish(sfx(0.2, (y) => mugs(y, false)), 0.75);
  fs.writeFileSync("assets/kachin.pcm", Buffer.from(kachin.buffer)); fs.writeFileSync("assets/kochi.pcm", Buffer.from(kochi.buffer));
  const x = finish(song, 0.75);
  for (let b = 0; b < BARS * 4; b++) for (let i = Math.round(at(0, b)), e = Math.round(at(0, b + 1)), n = e - i, k = 0; k < n && i + k < x.length; k++) x[i + k] = Math.round(x[i + k] * ((level[b] ?? 1) + ((level[b + 1] ?? 1) - (level[b] ?? 1)) * (k / n)));
  const clap = guestClap();
  const mix = (a, clip, amp) => clip.forEach((v, i) => { const k = Math.round(a) + i; if (k < x.length) x[k] = Math.max(-32768, Math.min(32767, x[k] + Math.round(v * amp))); });
  for (const [a, amp] of claps) mix(a, clap, amp);
  for (const a of clinked) mix(a, kachin, 0.4);
  const pk = adpcm(x);
  fs.writeFileSync("assets/kanpai.adp", pk.data);
  const all = Int16Array.from(pk.back, (v) => Math.round(v * 0.62));
  for (const n of notes) kachin.forEach((v, i) => { const k = Math.round(n.hit * BEAT) + i; if (k < all.length) all[k] = Math.max(-32768, Math.min(32767, all[k] + Math.round(v * 0.45))); });
  fs.writeFileSync("dist/kanpai-song-packed.wav", wav(pk.back)); fs.writeFileSync("dist/kanpai-song-with-hits.wav", wav(all));
  tracks.push({ id: "Kanpai", title: "かんぱい", beatUs: 600000, bars: BARS, stage: STAGE, main: MAIN, notes, demos, said, practice, samples: song.length, hash: pk.hash });
}

// ===== REMIX ===== the busiest night: a festival tune with all four games in it.
// Every change of game starts on beats that are only listened to, so there is always
// room to find the beat. The cues are the same as in the games themselves.
{
  BEAT = 12348;   // 560 ms, the tempo it opens with
  const BARS = 50, STAGE = 1, MAIN = 3, SLOW = 0.56, FAST = 0.5;
  // N W yakitori, L S beer, a-d a taiko rhythm, K kanpai; ! and ? a bar without a cue.
  const PARTS = ["NNNWLSS", "NWbSScWNL", "!", "KKNWdLKK", "NSKWSK", "?", "KKKK"];
  const FROM = 2;   // the part that brings the faster tempo
  const units = [];
  PARTS.forEach((part, p) => [...part].forEach((u) => { for (let h = 0; h < ("Labcd".includes(u) ? 2 : 1); h++) units.push({ u, h, p }); }));
  const when = [0];
  for (let b = 0; b < BARS; b++) when.push(when[b] + 4 * (b <= MAIN + units.length && (units[b - MAIN] ?? { p: b < MAIN ? 0 : 9 }).p >= FROM ? FAST : SLOW));
  const sec = (bar, k) => when[bar] + ((when[bar + 1] - when[bar]) * k) / 4, at = (bar, k) => sec(bar, k) * SR, unit = (bar, k) => (k < 4 ? sec(bar, k) : sec(bar + 1, k - 4)) / SLOW;
  song = new Float64Array(BARS * 4 * BEAT);
  const notes = [], said = [], claps = [];
  const RHYTHM = { a: [0, 1, 2], b: [0, 1, 1.5, 2], c: [0, 0.5, 1, 2], d: [0, 1, 2, 2.5, 3] };
  const cue = (b, u) => {
    const say = (k, w, ...m) => { said.push([unit(b, k), w]); m.forEach(([d, n, a]) => wood((unit(b, k) * SLOW + d) * SR, n, a)); };
    const push = (k, type, up) => notes.push({ cue: unit(b, 0), hit: unit(b, k), type, ...(up ? { up } : {}) });
    if (u === "N") { for (const k of [0, 1, 2]) say(k, WORD.chi, [0, 81, 0.62]); push(3, "N"); }
    if (u === "W") { for (const k of [0, 1]) say(k, WORD.hai, [0, 88, 0.55], [0.06, 93, 0.5]); push(2, "W"); push(3, "W"); }
    if (u === "L") { for (const k of [0, 1, 2]) say(k, WORD.ton, [0, 79, 0.62]); say(4, WORD.ot, [0, 86, 0.62]); say(5, WORD.tot, [0, 88, 0.62]); say(6, WORD.to, [0, 91, 0.62]); push(3, "L"); push(7, "L", true); }
    if (u === "S") { for (const k of [0, 1]) say(k, WORD.choi, [0, 91, 0.62], [0.084, 95, 0.45]); push(2, "S"); push(3, "S", true); }
    if (u === "K") { for (const k of [0, 1, 2]) claps.push(at(b, k)); push(3, "P"); }
    if ("abcd".includes(u)) { const on = RHYTHM[u]; on.forEach((k, i) => { drum(song, at(b, k), 0.62, 128); said.push([unit(b, k), on[i + 1] === k + 0.5 ? WORD.do : WORD.don]); }); for (const k of on) push(4 + k, u); }
  };

  const roots = { D: 50, G: 55, A: 57, B: 47, E: 52 };
  const chords = { D: [62, 66, 69], G: [62, 67, 71], A: [62, 64, 69], B: [62, 66, 71], E: [64, 67, 71] };
  // Two answers for every chord, in the five notes of a festival flute.
  const riffs = {
    D: [[[0, 86, .5], [.5, 83, .5], [1, 81, .5], [1.5, 83, .5], [2, 86, .9], [3, 81, .9]], [[0, 78, .5], [.5, 81, .5], [1, 86, .9], [2, 83, .5], [2.5, 81, .5], [3, 86, .9]]],
    G: [[[0, 83, .5], [.5, 86, .5], [1, 83, .5], [1.5, 81, .5], [2, 79, .9], [3, 83, .9]], [[0, 79, .5], [.5, 83, .5], [1, 86, .9], [2, 88, .5], [2.5, 86, .5], [3, 83, .9]]],
    A: [[[0, 81, .5], [.5, 83, .5], [1, 81, .5], [1.5, 78, .5], [2, 76, .9], [3, 81, .9]], [[0, 88, .5], [.5, 86, .5], [1, 83, .5], [1.5, 86, .5], [2, 88, .9], [3, 81, .9]]],
    B: [[[0, 78, .5], [.5, 81, .5], [1, 83, .9], [2, 81, .5], [2.5, 78, .5], [3, 83, .9]], [[0, 86, .5], [.5, 83, .5], [1, 86, .5], [1.5, 88, .5], [2, 90, .9], [3, 86, .9]]],
    E: [[[0, 76, .5], [.5, 79, .5], [1, 83, .9], [2, 79, .5], [2.5, 83, .5], [3, 88, .9]], [[0, 83, .5], [.5, 88, .5], [1, 86, .9], [2, 83, .5], [2.5, 79, .5], [3, 76, .9]]],
  };
  // Where the player's own sound begins, the tune stops.
  const OPEN = { N: 3, W: 2, L: 3, S: 2, K: 3, "!": 4, "?": 4 };
  const band = (b, c, u, h, p) => {
    const len = (when[b + 1] - when[b]) / 4 / SLOW, drums = "abcd".includes(u), loud = p >= FROM && p !== 5;
    for (let k = 0; k < 8; k++) { shaker(at(b, k / 2), k % 2 ? 0.17 : 0.1); kane(song, at(b, k / 2), k % 4 === 2 ? 0.075 : 0.035); }
    if (loud && !drums) for (const k of [0.75, 2.75]) kane(song, at(b, k), 0.045);
    const r = roots[c], fifth = r > 52 ? r - 5 : r + 7;
    bass(at(b, 0), r, 0.9 * len, 0.3); bass(at(b, 1.5), fifth, 0.45 * len, 0.2); bass(at(b, 2), r, 0.9 * len, 0.26); bass(at(b, 3), fifth, 0.9 * len, 0.2);
    if (u !== "?") for (const k of [0.5, 1.5, 2.5, 3.5]) for (const m of chords[c]) pluck(song, at(b, k), m, drums ? 0.055 : 0.09, 0.15, 0.6);
    if (!drums && u !== "?") {   // don, don-don, kakka: the only drums in a taiko phrase are the cook's and the player's
      taiko(at(b, 0), 0.52); taiko(at(b, 1.5), 0.24, 125); taiko(at(b, 2), 0.4); for (const k of [2.5, 3, 3.5]) rim(at(b, k), k === 3 ? 0.2 : 0.12);
      if (loud && u !== "K") { clap(at(b, 1), 0.2); clap(at(b, 3), 0.2); }
    }
    if (drums) { if (h) for (const [k, i] of [[0, 0], [2, 2]]) flute(at(b, k), chords[c][i] + 12, 1.8 * len, 0.09); return; }
    const until = u === "L" && h ? 3 : OPEN[u];
    for (const [k, m, l] of riffs[c][(b >> 2) % 2]) if (k + l <= until) { flute(at(b, k), m, l * len, 0.125); pluck(song, at(b, k), m - 12, loud ? 0.26 : 0.18, 0.2 + 0.2 * l, 0.62); }
  };
  // Prelude: drums alone, then the tune.
  for (const [k, a] of [[0, 0.6], [0.5, 0.3], [1, 0.45], [2, 0.6], [2.5, 0.3], [3, 0.45], [3.5, 0.45]]) taiko(at(1, k), a, k % 1 ? 125 : 95);
  for (let k = 0; k < 8; k++) kane(song, at(1, k / 2), k % 2 ? 0.05 : 0.1);
  for (const [k, m, l] of [[2, 81, .5], [2.5, 83, .5], [3, 86, .9]]) flute(at(1, k), m, l, 0.13);
  band(2, "A", "!", 0, 0); for (let k = 0; k < 4; k++) rim(at(2, k), 0.45);
  const cycle = "DGDADBGA";
  units.forEach(({ u, h, p }, i) => {
    const b = MAIN + i;
    band(b, u === "?" ? "A" : cycle[i % 8], u, h, p);
    if (u === "!") { said.push([unit(b, 0), WORD.party], [unit(b, 0) - 0.01, WORD.fired]); for (let k = 0; k < 8; k++) taiko(at(b, k / 2), 0.2 + 0.05 * k, 95 + 8 * k); }
    if (u === "?") { said.push([unit(b, 0), WORD.closing]); for (const k of [2, 2.5, 3, 3.5]) taiko(at(b, k), 0.25 + 0.1 * (k - 2), 110); }
    if (!h && u !== "!" && u !== "?") cue(b, u);
  });
  for (let b = 0; b < BARS; b++) for (let k = 0; k < 4; k++) said.push([unit(b, k), units[b - MAIN]?.u === "K" ? WORD.one + k : WORD.tick]);
  { const b = MAIN + units.length; for (const m of [50, 57, 62, 66, 69, 74, 78]) pluck(song, at(b, 0), m, 0.26, 0.9, 0.5); taiko(at(b, 0), 0.65); kane(song, at(b, 0), 0.25, 7); flute(at(b, 0), 86, 1.8, 0.13); for (const [k, a] of [[1, 0.35], [1.5, 0.35], [2, 0.6]]) { taiko(at(b, k), a, k === 2 ? 95 : 120); } kane(song, at(b, 2), 0.25, 7); for (const m of [62, 69, 74, 81]) pluck(song, at(b, 2), m, 0.22, 0.8, 0.5); }

  // The guests are gone and the cook has one himself: three gulps, and out it comes on the fourth.
  const out = MAIN + units.length + 1;
  said.push([unit(out, 0), WORD.drink]);
  [[50, [62, 69, 74, 78]], [55, [62, 67, 71, 74]], [50, [62, 66, 69, 74]]].forEach(([r, c], i) => { bass(at(out + i, 0), r, 3, 0.2); c.forEach((m, k) => pluck(song, at(out + i, k / 2 + (i === 1 ? 2.5 : 0)), m, i === 1 ? 0.07 : 0.16, 0.6, 0.55)); });
  for (const [b, k, m, l] of [[0, 0, 81, 1.4], [0, 1.5, 83, .5], [0, 2, 78, 1.4], [2, 1, 78, .9], [2, 2, 81, .9], [2, 3, 86, 2.6]]) flute(at(out + b, k), m, l, 0.1);
  for (const k of [0, 1, 2]) { let ph = 0; add(song, at(out + 1, k), 0.19, (t) => { ph += (2 * Math.PI * (190 + 330 * Math.sin((Math.PI * t) / 0.19))) / SR; return 0.75 * Math.sin((Math.PI * t) / 0.19) * (Math.sin(ph) + 0.4 * Math.sin(2 * ph)); }); }
  { let lo = 0, bp = 0; add(song, at(out + 1, 3), 0.75, (t) => { const w = 2 * Math.sin((Math.PI * (1150 - 500 * t)) / SR); lo += w * bp; const hi = rnd() - lo - 0.35 * bp; bp += w * hi; return 0.75 * bp * Math.min(1, t * 90) * Math.exp(-t * 5); }); }
  wood(at(out + 2, 0), 62, 0.6); taiko(at(out + 2, 0), 0.2, 130);   // the empty mug goes down
  for (const m of [50, 57, 62, 66, 69, 74]) pluck(song, at(out + 3, 0), m, 0.16, 0.9, 0.5);

  const x = finish(song, 0.8), clapped = guestClap();
  for (const a of claps) clapped.forEach((v, i) => { const k = Math.round(a) + i; x[k] = Math.max(-32768, Math.min(32767, x[k] + Math.round(v * 0.75))); });
  const pk = adpcm(x);
  fs.writeFileSync("assets/remix.adp", pk.data);
  const all = Int16Array.from(pk.back, (v) => Math.round(v * 0.62)), pcm = (n) => { const d = fs.readFileSync(`assets/${n}.pcm`); return new Int16Array(d.buffer.slice(d.byteOffset, d.byteOffset + d.length)); };
  const own = { N: "perfect", W: "perfect", L: "tap", S: "tap", P: "kachin" }, clips = {};
  for (const n of notes) { const name = n.up ? "ting" : own[n.type] ?? "dokan"; (clips[name] ??= pcm(name)).forEach((v, i) => { const k = Math.round(n.hit * BEAT) + i; if (k < all.length) all[k] = Math.max(-32768, Math.min(32767, all[k] + Math.round(v * 0.45))); }); }
  fs.writeFileSync("dist/remix-song-packed.wav", wav(pk.back)); fs.writeFileSync("dist/remix-song-with-hits.wav", wav(all));
  tracks.push({ id: "Remix", title: "リミックス", beatUs: 560000, bars: BARS, stage: STAGE, main: MAIN, notes, demos: [], said, practice: 0, samples: x.length, hash: pk.hash, outro: when[out + 4] - notes.at(-1).hit * SLOW });
}

// ===== BEAT CHECK ===== before the games: one bar that repeats until eight taps are in
{
  BEAT = SR / 2;
  const BEATS = 4;
  song = new Float64Array(BEATS * BEAT);
  for (let b = 0; b < BEATS; b++) { taiko(b * BEAT, b % 4 ? 0.45 : 0.65, b % 4 ? 120 : 95); wood(b * BEAT, b % 4 ? 81 : 86, 0.5); shaker((b + 0.5) * BEAT, 0.16); }
  const pk = adpcm(finish(song, 0.8));
  fs.writeFileSync("assets/tune.adp", pk.data);
  tracks.push({ id: "Tune", title: "リズム合わせ", beatUs: 500000, bars: BEATS / 4, stage: 0.25, main: 0, notes: [], demos: [], said: [], practice: 0, samples: song.length, hash: pk.hash });
}

// ===== charts =====
const list = (t, a) => a.map((n) => `    {${Math.round(n.cue * t.beatUs)}, ${Math.round(n.hit * t.beatUs)}, '${n.type}', ${n.up ? "true" : "false"}},`).join("\n");
fs.writeFileSync("src/game/Chart.h", `#pragma once
// Written by tools/make_song.mjs together with the songs in assets/. Do not edit.
#include <cstdint>
namespace sd {
struct Note { int32_t cueUs, hitUs; char type; bool up; };   // up: let go here
struct Call { int32_t us; uint8_t word; };                   // what the cook says, and when
struct Track {
    const char* title;
    const Note* notes; int n, practice;     // the first \`practice\` notes are the lesson
    const Note* demos; int nDemos;          // played by the cook, already in the song
    const Call* calls; int nCalls;
    int32_t beatUs, stageUs, mainUs, songUs;   // stageUs: one silent beat, then the prelude
    int32_t outroUs;                        // from the last note to the result
    uint32_t samples, hash;                 // of the unpacked song
};
${tracks.map((t) => `
${t.notes.length ? `constexpr Note k${t.id}Notes[] = {
${list(t, t.notes)}
};` : ""}
${t.demos.length ? `constexpr Note k${t.id}Demos[] = {
${list(t, t.demos)}
};` : ""}
${t.said.length ? `constexpr Call k${t.id}Calls[] = {
    ${t.said.sort((a, b) => a[0] - b[0]).map(([b, w]) => `{${Math.round(b * t.beatUs)}, ${w}}`).join(", ")}
};` : ""}
constexpr Track k${t.id}{"${t.title}", ${t.notes.length ? `k${t.id}Notes` : "nullptr"}, ${t.notes.length}, ${t.practice}, ${t.demos.length ? `k${t.id}Demos` : "nullptr"}, ${t.demos.length}, ${t.said.length ? `k${t.id}Calls` : "nullptr"}, ${t.said.length},
    ${t.beatUs}, ${(t.stage * 4 - 1) * t.beatUs}, ${t.main * 4 * t.beatUs}, ${t.bars * 4 * t.beatUs}, ${Math.round((t.outro ?? 0.5) * 1e6)}, ${t.samples}u, ${t.hash}u};
${t.extra ?? ""}`).join("\n")}
}  // namespace sd
`);
for (const t of tracks) console.log(`${t.id}: ${t.notes.length} notes (${t.notes.length - t.practice} in the main part), ${t.samples / SR}s, hash ${t.hash}`);
for (const n of fs.readdirSync("assets")) console.log(n, fs.statSync("assets/" + n).size);
