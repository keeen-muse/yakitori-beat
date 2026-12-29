#pragma once
// The play screens. Only plain statements and Canvas calls: tools/preview.mjs
// runs this same text on the PC to draw pictures of it.
#include "game/Fonts.h"
#include "ui/Canvas.h"

#include <cmath>

namespace sd {

struct SceneState {
    float beat = 0;        // song position in beats
    float phrase = 0;      // beats since this phrase began
    float itemX = 88;      // where the skewer or the glass is; 88 is its place
    int   grade = 0;       // last Grade, shown while gradeAge < 0.6
    float gradeAge = 9;    // seconds
    int   word = 0;        // Call::word, shown while wordAge < 0.18
    float wordAge = 9;     // seconds
    int   lesson = 0;      // 0 main part, 1 the cook shows it, 2 the player tries
    int   kind = 1;        // 1 or 2: which of the game's two cues
    bool  banner = false;  // "the real thing starts now"
    float progress = 0;    // 0..1
    // yakitori
    float flip = -1;       // 0..1 while the skewer is in the air
    int   cook = 0;        // 0 raw, 1 golden, 2 a bit off, 3 burnt
    // beer
    float level = 0;       // 1 is full to the brim, more spills
    bool  pouring = false;
    // taiko: the bar in 8 half beats, one bit each
    bool  mine = false;    // the player's turn
    int   heard = 0;       // struck by the cook
    int   hitOk = 0;       // answered in time
    int   hitBad = 0;      // answered badly or missed
    int   slot = -1;       // now
    float sweep = -9;      // where the player's stick is, in half beats; 0 is the first drum
    // kanpai
    float away = 0;        // 0..1, how far the view has moved to the back room
    float awayAge = 0;     // seconds since leaving
    int   mood = 0;        // 1 tipsy, 2 fired up
    float moodAge = 9;     // seconds
    bool  open = false;    // join in when you like, nothing is graded yet
    int   listen = 0;      // 1..3 the claps, 4 the clink, 0 neither
    // remix
    int   shout = 0;       // 1 the party, 2 the last toast
    float drink = -1;      // beats since the cook sat down with his own beer
    bool  party = false;   // confetti
    // beat check
    int   taps = 0;        // bit i: tap i was heard
};

struct MenuState {
    int   page = 0;        // 0 yakitori, 1 beer, 2 taiko, 3 kanpai, 4 remix, 5 beat check, 6 volume
    float beat = 0;        // half seconds, for the slow movements
    float age = 9;         // seconds since this page was turned to
    int   volume = 3;      // 1..5
    const char* best = "";
    const char* note = "";     // shown in place of the guide
    bool  noted = false;
};

using ui::rgb;
// [preview-begin]
// The curtain has a colour of its own in every game, to tell them apart at a glance.
inline void drawRoom(ui::Canvas& c, const SceneState& s, uint16_t cloth, const char* w0, const char* w1, const char* w2, const char* w3) {
    const float sway = 2.0f * sinf(s.beat * 3.14159f);
    c.fillRect(0, 0, 240, 135, rgb(58, 32, 24));
    c.fillRect(0, 88, 240, 4, rgb(120, 72, 40));
    c.fillRect(0, 0, 240, 4, rgb(150, 100, 60));
    for (int i = 0; i < 4; ++i) {   // shop curtain
        const float x = 6 + i * 27;
        c.fillTriangle(x, 4, x + 25, 4, x + sway, 25, cloth);
        c.fillTriangle(x + 25, 4, x + sway, 25, x + 25 + sway, 25, cloth);
    }
    c.textAt(18 + sway / 2, 14, w0, rgb(240, 240, 230), &ja::f16, middle_center);
    c.textAt(45 + sway / 2, 14, w1, rgb(240, 240, 230), &ja::f16, middle_center);
    c.textAt(72 + sway / 2, 14, w2, rgb(240, 240, 230), &ja::f16, middle_center);
    c.textAt(99 + sway / 2, 14, w3, rgb(240, 240, 230), &ja::f16, middle_center);
}

inline void drawProgress(ui::Canvas& c, const SceneState& s) {
    c.fillRect(134, 9, 98, 5, rgb(30, 16, 12));
    c.fillRect(134, 9, 98 * s.progress, 5, rgb(255, 179, 0));
}

inline void drawBubble(ui::Canvas& c, const char* w, int size, uint16_t col) {
    c.fillRoundRect(120, 34, 40, 26, 8, rgb(255, 255, 250));
    c.fillTriangle(156, 48, 158, 56, 168, 58, rgb(255, 255, 250));
    if (size == 24) c.textAt(140, 47, w, col, &ja::f24, middle_center);
    if (size == 16) c.textAt(140, 47, w, col, &ja::f16, middle_center);
    if (size == 12) c.textAt(140, 47, w, col, &ja::f12, middle_center);
}

inline void drawCook(ui::Canvas& c, const SceneState& s) {
    const float frac = s.beat - floorf(s.beat);
    const float hy = 60 + 3.0f * (1.0f - frac) * (1.0f - frac);
    const bool fresh = s.gradeAge < 0.6f;
    const bool happy = fresh && (s.grade == 1 || s.grade == 2);
    const bool joy = fresh && s.grade == 1;   // only an exact one reaches his eyes
    const bool upset = fresh && s.grade >= 3;
    const bool call = s.wordAge < 0.18f;
    c.fillRoundRect(166, hy + 20, 56, 50, 12, rgb(36, 66, 128));
    c.fillTriangle(184, hy + 20, 204, hy + 20, 194, hy + 36, rgb(235, 235, 225));
    c.fillCircle(194, hy, 25, rgb(246, 200, 160));
    c.fillRect(170, hy - 17, 48, 8, rgb(245, 245, 240));
    c.fillRect(178, hy - 17, 4, 8, rgb(210, 50, 45));
    c.fillRect(192, hy - 17, 4, 8, rgb(210, 50, 45));
    c.fillRect(206, hy - 17, 4, 8, rgb(210, 50, 45));
    c.fillTriangle(217, hy - 13, 228, hy - 21, 227, hy - 8, rgb(245, 245, 240));
    if (joy) {
        for (int i = 0; i < 2; ++i) {   // smiling eyes: an arc in three strokes
            const float ex = 185 + 18 * i;
            c.drawWideLine(ex - 5, hy + 3, ex - 2, hy - 1, 1.5f, rgb(40, 24, 20));
            c.drawWideLine(ex - 2, hy - 1, ex + 2, hy - 1, 1.5f, rgb(40, 24, 20));
            c.drawWideLine(ex + 2, hy - 1, ex + 5, hy + 3, 1.5f, rgb(40, 24, 20));
        }
    } else {
        c.fillCircle(185, hy - 2, upset ? 4 : 3, rgb(40, 24, 20));
        c.fillCircle(203, hy - 2, upset ? 4 : 3, rgb(40, 24, 20));
    }
    if (s.mood == 1) {   // tipsy: heavy eyelids in place of the eyebrows
        c.fillCircle(180, hy + 7, 5, rgb(240, 120, 90));
        c.fillCircle(208, hy + 7, 5, rgb(240, 120, 90));
        if (!joy) {
            c.fillRect(178, hy - 7, 14, 5, rgb(228, 178, 140));
            c.fillRect(196, hy - 7, 14, 5, rgb(228, 178, 140));
        }
    } else if (upset) {   // thick eyebrows say it all: worried, up for a call or a smile, level
        c.drawWideLine(181, hy - 6, 190, hy - 9, 1.5f, rgb(60, 40, 30));
        c.drawWideLine(198, hy - 9, 207, hy - 6, 1.5f, rgb(60, 40, 30));
    } else {
        c.fillRect(179, hy - (call || joy ? 10 : 8), 12, 3, rgb(60, 40, 30));
        c.fillRect(197, hy - (call || joy ? 10 : 8), 12, 3, rgb(60, 40, 30));
    }
    c.fillCircle(194, hy + 5, 4, s.mood == 1 ? rgb(230, 80, 60) : rgb(222, 150, 110));
    if (call || upset) c.fillCircle(194, hy + (call ? 15 : 14), call ? 6 : 4, rgb(120, 30, 30));
    else if (happy) {   // a grin, mouth shut
        c.drawWideLine(186, hy + 12, 191, hy + 15, 1, rgb(120, 60, 45));
        c.drawWideLine(191, hy + 15, 197, hy + 15, 1, rgb(120, 60, 45));
        c.drawWideLine(197, hy + 15, 202, hy + 12, 1, rgb(120, 60, 45));
    } else c.fillRect(188, hy + 13, 12, 2, rgb(120, 60, 45));
    if (call) {
        if (s.word == 0) drawBubble(c, "チ", 24, rgb(200, 40, 35));
        if (s.word == 1) drawBubble(c, "ハイ", 16, rgb(30, 90, 200));
        if (s.word == 2) drawBubble(c, "トン", 16, rgb(200, 40, 35));
        if (s.word == 3) drawBubble(c, "オッ", 16, rgb(200, 110, 0));
        if (s.word == 4) drawBubble(c, "トッ", 16, rgb(200, 110, 0));
        if (s.word == 5) drawBubble(c, "ト", 24, rgb(200, 110, 0));
        if (s.word == 6) drawBubble(c, "チョイ", 12, rgb(30, 90, 200));
        if (s.word == 7) drawBubble(c, "ドン", 16, rgb(200, 40, 35));
        if (s.word == 8) drawBubble(c, "ド", 24, rgb(200, 40, 35));
    }
}

// Always in the same place, y 34 to 64, on a plate that keeps it readable over anything.
inline void drawPlate(ui::Canvas& c, float x) {
    c.fillRectAlpha(x - 52, 34, 104, 30, 185, rgb(40, 26, 18));
}

inline void drawVerdict(ui::Canvas& c, const SceneState& s, float x, const char* missed) {
    if (s.gradeAge >= 0.6f || s.grade == 0) return;
    const int ty = 49;
    drawPlate(c, x);
    if (s.lesson == 1) {
        c.textAt(x, ty, "ポン！", rgb(255, 214, 80), &ja::f24, middle_center);
        return;
    }
    if (s.grade == 1) {
        for (int i = 0; i < 8; ++i) {
            const float a = i * 0.7854f;
            const float r = 56 + 20 * s.gradeAge;   // around the plate
            c.drawWideLine(x + r * cosf(a), ty + 0.4f * r * sinf(a), x + (r + 8) * cosf(a), ty + 0.4f * (r + 8) * sinf(a), 1.5f, rgb(255, 214, 80));
        }
        c.textAt(x, ty, "うまい！", rgb(255, 214, 80), &ja::f24, middle_center);
    }
    if (s.grade == 2) c.textAt(x, ty, "よし！", rgb(150, 230, 150), &ja::f24, middle_center);
    if (s.grade == 3) c.textAt(x, ty, "はやい", rgb(130, 200, 255), &ja::f16, middle_center);
    if (s.grade == 4) c.textAt(x, ty, "おそい", rgb(255, 160, 110), &ja::f16, middle_center);
    if (s.grade == 5) c.textAt(x, ty, missed, rgb(200, 190, 190), &ja::f16, middle_center);
}

// The beats of the phrase, with the ones to act on marked: press at `on`, and
// at `off` press again or, with `hold`, let go.
inline void drawLesson(ui::Canvas& c, const SceneState& s, int beats, int on, int off, bool hold, const char* how) {
    if (s.lesson == 0) return;
    const int now = static_cast<int>(floorf(s.phrase));
    const int gap = beats == 8 ? 14 : 25;
    const int x0 = 221 - (beats - 1) * gap;
    if (hold) c.fillRect(x0 + on * gap, 23, (off - on) * gap, 5, rgb(130, 90, 20));
    for (int i = 0; i < beats; ++i) {
        const int x = x0 + i * gap;
        const bool lit = i == now;
        const bool act = i == on || i == off;
        if (act) c.fillCircle(x, 25, 8, lit ? rgb(255, 214, 80) : rgb(176, 124, 32));
        else c.fillCircle(x, 25, 5, lit ? rgb(255, 255, 250) : rgb(110, 80, 70));
        if (act && hold && i == off) c.textAt(x, 25, "離", lit ? rgb(40, 20, 10) : rgb(255, 255, 255), &ja::f12, middle_center);
        else if (act) c.textAt(x, 25, hold ? "押" : "A", lit ? rgb(40, 20, 10) : rgb(255, 255, 255), &ja::f12, middle_center);
    }
    c.fillRect(0, 119, 240, 16, rgb(20, 12, 10));
    c.textAt(4, 127, s.lesson == 1 ? "見本" : "練習", rgb(255, 179, 0), &ja::f12, middle_left);
    c.textAt(236, 127, how, rgb(255, 255, 250), &ja::f12, middle_right);
}

// The song stands still at the moment to act. what: 1 press, 2 press and keep it
// down, 3 let go, 4 let go too soon. blink: 0..1, runs on while the song waits.
inline void drawStop(ui::Canvas& c, int what, float x, float blink) {
    uint16_t edge = blink < 0.5f ? rgb(255, 214, 80) : rgb(200, 40, 35);
    c.fillRoundRect(x - 54, 31, 108, 52, 8, edge);
    c.fillRoundRect(x - 50, 35, 100, 44, 5, rgb(40, 26, 18));
    c.textAt(x, 48, what == 4 ? "まだ！" : "いま！", rgb(255, 214, 80), &ja::f24, middle_center);
    c.textAt(x, 69, what == 1 ? "Aを押す" : what == 2 ? "押したまま" : what == 3 ? "Aを離す" : "離すのは後で", rgb(255, 255, 250), &ja::f16, middle_center);
    c.fillRect(0, 117, 240, 18, rgb(200, 40, 35));
    c.textAt(120, 126, what == 1 ? "Aボタンを押すと、つづきます" : what == 2 ? "Aを押したまま、はなさない" : what == 3 ? "Aボタンを離すと、つづきます" : "もう一度、Aを押したままに", rgb(255, 255, 250), &ja::f16, middle_center);
}

inline void drawBanner(ui::Canvas& c, const SceneState& s) {
    if (!s.banner) return;
    c.fillRect(0, 44, 240, 40, rgb(200, 40, 35));
    c.textAt(120, 64, "本番！", rgb(255, 255, 250), &ja::f24, middle_center);
}

inline void drawYakitori(ui::Canvas& c, const SceneState& s) {
    const float frac = s.beat - floorf(s.beat);
    drawRoom(c, s, rgb(168, 84, 32), "や", "き", "と", "り");
    drawProgress(c, s);
    drawCook(c, s);
    // the grill, brighter on the beat
    const int glow = static_cast<int>(200 - 90 * frac);
    c.fillRect(8, 108, 150, 27, rgb(70, 72, 80));
    c.fillRect(14, 112, 138, 8, rgb(glow, glow / 4, 10));
    for (int i = 0; i < 12; ++i) c.fillRect(16 + i * 12, 106, 3, 15, rgb(40, 42, 48));
    // the skewer: squashed while it turns over
    const bool air = s.flip >= 0;
    const float lift = air ? sinf(s.flip * 3.14159f) : 0.0f;
    const float turn = air ? fabsf(cosf(s.flip * 3.14159f)) : 1.0f;
    const float y = 98 - 26 * lift;   // stays below the verdict
    const float h = 4 + 14 * turn;
    const float x0 = s.itemX;
    c.fillRect(x0 - 62, y - 1, 116, 3, rgb(222, 184, 130));
    for (int i = 0; i < 5; ++i) {
        const bool leek = i == 1 || i == 3;
        uint16_t col = leek ? rgb(200, 226, 170) : rgb(240, 160, 150);
        if (s.cook == 1) col = leek ? rgb(170, 190, 80) : rgb(196, 112, 40);
        if (s.cook == 2) col = leek ? rgb(180, 196, 120) : rgb(176, 124, 90);
        if (s.cook == 3) col = leek ? rgb(50, 52, 40) : rgb(36, 28, 26);
        c.fillRoundRect(x0 - 46 + i * 18, y - h / 2, leek ? 14 : 17, h, 2, col);
        if (s.cook == 1) c.fillRect(x0 - 43 + i * 18, y - h / 4, 8, 2, rgb(255, 220, 140));
    }
    if (s.cook == 3) {
        for (int i = 0; i < 3; ++i) c.fillCircle(x0 - 30 + i * 28, 80 - 6 * frac - i * 4, 6 - i, rgb(110, 100, 100));
    }
    drawVerdict(c, s, 64, "こげた…");
    if (s.kind == 1) drawLesson(c, s, 4, 3, 3, false, "チ・チ・チ・ポン");
    else drawLesson(c, s, 4, 2, 3, false, "ハイ・ハイ・ポン・ポン");
    drawBanner(c, s);
}

inline void drawBeer(ui::Canvas& c, const SceneState& s) {
    drawRoom(c, s, rgb(176, 124, 32), "ビ", "ー", "ル", "！");
    drawProgress(c, s);
    drawCook(c, s);
    c.fillRect(0, 112, 164, 23, rgb(150, 96, 52));   // the counter
    c.fillRect(0, 112, 164, 3, rgb(196, 136, 80));
    // the tap
    c.fillRect(30, 24, 14, 12, rgb(190, 194, 204));
    c.fillRect(33, 36, 8, 5, rgb(140, 144, 156));
    c.drawWideLine(44, 30, 58, s.pouring ? 38 : 28, 2.5f, rgb(210, 50, 45));
    // the glass
    const bool big = s.kind == 1;
    const float w = big ? 48 : 30;
    const float h = big ? 58 : 36;
    const float x = s.itemX - 51 - w / 2;
    const float top = 112 - h;
    const float fill = s.level > 1 ? 1.0f : s.level;
    const float body = (h - 4) * 0.8f * fill;
    const float foam = (h - 4) * 0.2f * fill;
    c.fillRect(x, top, w, h, rgb(120, 116, 126));
    c.fillRect(x + 3, top, w - 6, h - 4, rgb(70, 52, 50));
    if (s.pouring) c.fillRect(35, 41, 4, 109 - body - foam - 41, rgb(255, 200, 60));
    c.fillRect(x + 3, 108 - body, w - 6, body, rgb(245, 175, 30));
    c.fillRect(x + 3, 108 - body - foam, w - 6, foam, rgb(255, 250, 235));
    if (big) {
        c.fillRect(x + w, top + 12, 10, 4, rgb(120, 116, 126));
        c.fillRect(x + w, top + 38, 10, 4, rgb(120, 116, 126));
        c.fillRect(x + w + 7, top + 12, 4, 30, rgb(120, 116, 126));
    }
    if (s.pouring) {   // bubbles
        for (int i = 0; i < 4; ++i) {
            const float up = s.beat * 1.7f + i * 0.31f;
            const float f = up - floorf(up);
            if (f * body > 4) c.fillCircle(x + 8 + i * (w - 16) / 3, 108 - f * body, 1, rgb(255, 235, 150));
        }
    }
    if (s.level >= 0.95f) {   // a round head of foam
        c.fillCircle(x + w * 0.3f, top + 1, w / 6, rgb(255, 250, 235));
        c.fillCircle(x + w * 0.6f, top, w / 5, rgb(255, 250, 235));
    }
    if (s.level > 1.05f) {   // over the side
        c.fillRoundRect(x - 5, top - 2, w + 10, 9, 4, rgb(255, 250, 235));
        c.fillRoundRect(x - 5, top, 6, h - 4, 3, rgb(255, 250, 235));
        c.fillRoundRect(x + w - 2, top, 6, h - 14, 3, rgb(255, 250, 235));
        c.fillRoundRect(x - 12, 109, w + 26, 6, 3, rgb(255, 240, 200));
    }
    drawVerdict(c, s, 118, s.level > 1 ? "あふれた…" : "からっぽ…");
    if (big) drawLesson(c, s, 8, 3, 7, true, "トン×3 押す…オットット 離す！");
    else drawLesson(c, s, 4, 2, 3, true, "チョイ・チョイ・押す・離す！");
    drawBanner(c, s);
}

inline void drawDrum(ui::Canvas& c, float x, float y, float r, float strike) {   // strike: 1 just hit .. 0 still
    c.fillRect(x - r, y + r - 4, 2 * r, 10, rgb(90, 56, 34));
    c.fillCircle(x, y, r + 3 * strike, rgb(150, 34, 30));
    c.fillCircle(x, y, r * 0.8f, strike > 0 ? rgb(255, 248, 215) : rgb(236, 220, 184));
    c.fillCircle(x, y, r * 0.24f, rgb(58, 32, 24));
    c.fillCircle(x, y, r * 0.15f, strike > 0 ? rgb(255, 248, 215) : rgb(236, 220, 184));
}

// The cook sets out a drum for every beat he strikes. Then the player's stick
// crosses the row at the speed of the song: strike when it is over a drum.
inline void drawTaiko(ui::Canvas& c, const SceneState& s) {
    drawRoom(c, s, rgb(172, 52, 44), "た", "い", "こ", "！");
    drawProgress(c, s);
    c.fillRect(44, 106, 124, 4, rgb(120, 72, 40));
    const bool struck = s.gradeAge < 0.12f && s.grade >= 1 && s.grade <= 4 && s.mine;
    const float stickX = 57 + 16 * s.sweep;   // comes into sight two beats before the first drum
    if (s.slot >= 0) {
        for (int i = 0; i < 7; ++i) {   // no rhythm uses the last half beat
            const float x = 57 + i * 16;
            const bool on = (s.heard >> i) % 2 == 1;
            const bool ok = (s.hitOk >> i) % 2 == 1;
            const bool bad = (s.hitBad >> i) % 2 == 1;
            const bool fresh = s.mine ? struck && fabsf(stickX - x) < 8 : i == s.slot && s.wordAge < 0.14f;
            if (!on) {
                c.fillCircle(x, 104, 1, rgb(150, 110, 90));
            } else {
                c.fillCircle(x, 98, fresh ? 9 : 7, ok ? rgb(255, 190, 40) : bad ? rgb(96, 104, 130) : rgb(200, 44, 36));
                c.fillCircle(x, 98, fresh ? 6 : 5, bad ? rgb(150, 150, 160) : rgb(245, 230, 195));
                c.fillCircle(x, 98, 2, ok ? rgb(255, 150, 0) : rgb(58, 32, 24));
            }
        }
        if (s.sweep > -4) {
            const float tip = struck ? 89 : 82;
            c.drawWideLine(stickX, tip, stickX + (struck ? 20 : 12), tip - (struck ? 18 : 25), 3, rgb(232, 196, 140));
            c.fillCircle(stickX, tip, 4, rgb(255, 226, 170));
        }
        if (s.sweep < 0) c.textAt(37, 38, s.sweep > -4 ? "かまえて" : "きいて", s.sweep > -4 ? rgb(255, 214, 80) : rgb(170, 160, 150), &ja::f14, middle_center);
    }
    drawCook(c, s);
    const bool cookHit = s.wordAge < 0.14f && s.word >= 7;
    drawDrum(c, 194, 112, 15, cookHit ? 1.0f - s.wordAge / 0.14f : 0.0f);
    c.drawWideLine(168, cookHit ? 100 : 92, 186, cookHit ? 108 : 98, 2, rgb(222, 184, 130));
    c.drawWideLine(220, cookHit ? 100 : 92, 202, cookHit ? 108 : 98, 2, rgb(222, 184, 130));
    drawVerdict(c, s, 64, "ぬけた…");
    if (s.lesson > 0) {
        c.fillRect(0, 119, 240, 16, rgb(20, 12, 10));
        c.textAt(4, 127, s.lesson == 1 ? "見本" : "練習", rgb(255, 179, 0), &ja::f12, middle_left);
        c.textAt(236, 127, s.sweep > -4 ? "バチが太鼓に来たら A！" : "太鼓がならびます…", rgb(255, 255, 250), &ja::f12, middle_right);
    }
    drawBanner(c, s);
}

// A guest who claps on the first three beats: apart is how far the hands are.
// look: 0 a hair clip, 1 a bun and pink cheeks, 2 glasses and a straight mouth.
inline void drawGuest(ui::Canvas& c, float x, float y, int look, uint16_t hair, uint16_t shirt, float apart, bool cheer) {
    if (look == 1) c.fillCircle(x + 12, y - 21, 8, hair);
    c.fillRoundRect(x - 21, y + 18, 42, 40, 10, shirt);
    c.fillCircle(x, y - 3, 20, hair);
    c.fillCircle(x, y + 2, 17, rgb(246, 200, 160));
    c.fillCircle(x - 6, y, 2, rgb(40, 24, 20));
    c.fillCircle(x + 6, y, 2, rgb(40, 24, 20));
    if (look == 2) {
        for (int i = 0; i < 2; ++i) {
            const float gx = x - 7 + 14 * i;
            c.fillCircle(gx, y, 5, rgb(16, 16, 30));
            c.fillCircle(gx, y, 4, rgb(250, 225, 200));
            c.fillCircle(gx, y, 1, rgb(40, 24, 20));
        }
        c.fillRect(x - 2, y - 1, 4, 2, rgb(16, 16, 30));
    }
    if (look == 0) c.fillRect(x - 15, y - 17, 7, 5, rgb(255, 210, 80));
    if (look == 1) {
        c.fillCircle(x - 11, y + 6, 3, rgb(244, 150, 140));
        c.fillCircle(x + 11, y + 6, 3, rgb(244, 150, 140));
    }
    if (look == 2) c.fillRect(x - 4, y + 9, 8, 2, rgb(150, 40, 40));
    else c.fillCircle(x, y + 9, cheer ? 5 : 2, rgb(150, 40, 40));
    c.fillCircle(x - apart, y + 28, 5, rgb(246, 200, 160));
    c.fillCircle(x + apart, y + 28, 5, rgb(246, 200, 160));
    if (apart < 7) {
        c.drawWideLine(x, y + 17, x, y + 12, 1, rgb(255, 214, 80));
        c.drawWideLine(x - 9, y + 19, x - 13, y + 15, 1, rgb(255, 214, 80));
        c.drawWideLine(x + 9, y + 19, x + 13, y + 15, 1, rgb(255, 214, 80));
    }
}

inline void drawMug(ui::Canvas& c, float x, float y, float side) {   // side: -1 or 1, where the handle is
    c.fillCircle(x + 14 * side, y + 3, 9, rgb(222, 214, 196));
    c.fillCircle(x + 14 * side, y + 3, 5, rgb(120, 84, 56));
    c.fillRoundRect(x - 14, y - 16, 28, 36, 4, rgb(240, 172, 32));
    c.fillRect(x - 9, y - 8, 3, 22, rgb(255, 206, 96));
    c.fillRect(x + 1, y - 8, 3, 22, rgb(255, 206, 96));
    c.fillRoundRect(x - 16, y - 23, 32, 11, 5, rgb(255, 252, 240));
}

// The back room slides in over the party, mugs and all: only the ear can tell when to
// clink. Nothing in here moves with the beat, but a clink half wakes the sleeper.
inline void drawBackRoom(ui::Canvas& c, const SceneState& s) {
    const float o = 240 * (1 - s.away);
    c.fillRect(o, 0, 240, 135, rgb(50, 48, 62));
    c.fillRect(o + 124, 10, 48, 78, rgb(128, 120, 104));   // paper door
    c.fillRect(o + 147, 10, 2, 78, rgb(74, 54, 40));
    for (int i = 0; i < 3; ++i) c.fillRect(o + 124, 28 + i * 20, 48, 2, rgb(74, 54, 40));
    c.fillRect(o, 88, 240, 47, rgb(104, 112, 66));
    c.fillRect(o, 0, 4, 135, rgb(110, 76, 48));
    drawGuest(c, o + 96, 64, 2, rgb(70, 64, 70), rgb(84, 104, 150), 12, false);
    c.fillRect(o + 8, 106, 116, 8, rgb(120, 76, 42));
    // asleep on the table
    c.fillRoundRect(o + 10, 88, 46, 18, 8, rgb(130, 90, 130));
    c.fillCircle(o + 40, 88, 17, rgb(150, 146, 140));
    c.fillCircle(o + 43, 91, 14, rgb(246, 200, 160));
    const bool stir = s.gradeAge < 0.35f && (s.grade == 1 || s.grade == 2);
    c.fillRect(o + 36, stir ? 87 : 90, stir ? 4 : 6, stir ? 6 : 2, rgb(40, 24, 20));
    c.fillRect(o + 47, stir ? 87 : 90, stir ? 4 : 6, stir ? 6 : 2, rgb(40, 24, 20));
    const float rise = s.awayAge / 1.7f - floorf(s.awayAge / 1.7f);
    c.textAt(o + 24 - 6 * rise, 66 - 12 * rise, stir ? "！" : "Z", rgb(190, 200, 230), &ja::f16, middle_center);
    // the cook, on tiptoe
    c.fillRoundRect(o + 172, 82, 56, 53, 12, rgb(36, 66, 128));
    c.fillCircle(o + 198, 62, 23, rgb(246, 200, 160));
    c.fillRect(o + 176, 46, 44, 8, rgb(245, 245, 240));
    c.fillRect(o + 186, 46, 4, 8, rgb(210, 50, 45));
    c.fillRect(o + 204, 46, 4, 8, rgb(210, 50, 45));
    c.fillCircle(o + 186, 61, 3, rgb(40, 24, 20));
    c.fillCircle(o + 201, 61, 3, rgb(40, 24, 20));
    c.fillRect(o + 180, 54, 12, 3, rgb(60, 40, 30));
    c.fillRect(o + 195, 54, 12, 3, rgb(60, 40, 30));
    c.fillCircle(o + 193, 67, 4, rgb(222, 150, 110));
    c.fillCircle(o + 193, 76, 2, rgb(120, 30, 30));
    if (s.awayAge < 5) {
        const bool hush = s.awayAge > 1.9f;
        c.fillRoundRect(o + 82, 6, 104, 22, 8, rgb(255, 255, 250));
        c.fillTriangle(o + 164, 26, o + 176, 26, o + 184, 37, rgb(255, 255, 250));
        c.textAt(o + 134, 17, hush ? "しーっ…" : "おくの席は…", hush ? rgb(30, 90, 200) : rgb(200, 40, 35), &ja::f14, middle_center);
    }
}

inline void drawConfetti(ui::Canvas& c, const SceneState& s) {
    for (int i = 0; i < 14; ++i) {
        const float fall = s.beat * 0.4f + i * 0.37f;
        const float y = 135 * (fall - floorf(fall));
        c.fillRect(8 + i * 17 + 4 * sinf(s.beat * 2 + i), y, 4, 4, i % 3 == 0 ? rgb(255, 210, 80) : i % 3 == 1 ? rgb(235, 90, 70) : rgb(110, 190, 230));
    }
}

inline void drawMood(ui::Canvas& c, const SceneState& s) {   // what comes with it, around the cook
    if (s.mood == 2) drawConfetti(c, s);
    if (s.mood > 0 && s.moodAge < 2.4f) {
        c.fillRoundRect(124, 6, 108, 20, 8, rgb(255, 255, 250));
        c.fillTriangle(196, 25, 206, 25, 198, 34, rgb(255, 255, 250));
        c.textAt(178, 16, s.mood == 1 ? "よっぱらった…" : "もりあがれー！", s.mood == 1 ? rgb(30, 90, 200) : rgb(200, 40, 35), &ja::f14, middle_center);
    }
}

inline void drawKanpai(ui::Canvas& c, const SceneState& s) {
    const float frac = s.beat - floorf(s.beat);
    const bool clap = s.listen >= 1 && s.listen <= 3 && frac < 0.3f;
    const float apart = clap ? 3 + 30 * frac : 12;
    const bool cheer = s.listen == 4;
    const bool fresh = s.gradeAge < 0.3f && s.grade > 0 && s.grade < 5;
    drawRoom(c, s, rgb(72, 110, 66), "か", "ん", "ぱ", "い");
    drawProgress(c, s);
    drawGuest(c, 34, 66, 0, rgb(60, 40, 30), rgb(90, 130, 90), apart, cheer);
    drawGuest(c, 88, 66, 1, rgb(120, 70, 40), rgb(170, 110, 60), apart, cheer);
    drawCook(c, s);
    drawMood(c, s);
    // The cook's mug swings in through the third beat and is there on the fourth.
    float reach = 0;
    if (s.listen == 3) reach = frac * frac;
    if (s.listen == 4) reach = frac < 0.4f ? 1 : 1 - (frac - 0.4f) / 0.6f;
    const float wobble = s.mood == 1 ? 4 * sinf(s.beat * 1.5708f) : 0;
    const float kx = 192 - 50 * reach;
    const float ky = 104 - 16 * reach + wobble;
    c.drawWideLine(216, 112, kx + 16, ky + 4, 6, rgb(36, 66, 128));
    drawMug(c, kx, ky, 1);
    c.fillCircle(kx + 21, ky + 4, 6, rgb(246, 200, 160));
    // yours follows the button
    const float up = fresh ? (s.gradeAge < 0.15f ? 1 : 1 - (s.gradeAge - 0.15f) / 0.15f) : 0;
    const float mx = 62 + 48 * up;
    const float my = 112 - 24 * up;
    c.drawWideLine(20, 135, mx - 18, my + 6, 6, rgb(200, 60, 50));
    drawMug(c, mx, my, -1);
    c.fillCircle(mx - 21, my + 4, 6, rgb(246, 200, 160));
    if (fresh && s.grade <= 2 && (s.open == false || cheer)) {   // foam and sparks where they meet
        const float r = 10 + 90 * s.gradeAge;
        for (int i = 0; i < 6; ++i) {
            const float a = 3.4f + i * 0.5f;
            c.fillCircle(126 + r * cosf(a), 72 + r * sinf(a), s.grade == 1 ? 4 : 2, rgb(255, 252, 240));
        }
    }
    if (s.away > 0) drawBackRoom(c, s);
    if (s.open) {
        if (cheer) {
            drawPlate(c, 64);
            c.textAt(64, 49, "カチン！", rgb(255, 214, 80), &ja::f24, middle_center);
        }
    } else {
        drawVerdict(c, s, 64, "あれっ…");
    }
    if (s.lesson > 0 && s.listen > 0) {   // three claps and a clink, along the bottom
        c.fillRect(0, 117, 240, 18, rgb(20, 12, 10));
        c.textAt(48, 126, "4つめで A！", rgb(255, 255, 250), &ja::f14, middle_center);
        for (int i = 1; i < 4; ++i) {
            c.fillCircle(90 + 30 * i, 126, s.listen == i ? 7 : 5, s.listen >= i ? rgb(255, 255, 250) : rgb(96, 84, 80));
        }
        c.fillCircle(214, 126, 8, cheer ? rgb(255, 214, 80) : rgb(200, 40, 35));
        c.textAt(214, 126, "A", cheer ? rgb(40, 24, 20) : rgb(255, 255, 250), &ja::f14, middle_center);
    }
    drawBanner(c, s);
}

// The remix, on top of whichever game is on.
inline void drawFestival(ui::Canvas& c, const SceneState& s) {
    if (s.party) drawConfetti(c, s);
    if (s.shout == 0) return;
    c.fillRect(0, 48, 240, 40, rgb(172, 52, 44));
    c.fillRect(0, 48, 240, 2, rgb(255, 255, 250));
    c.fillRect(0, 86, 240, 2, rgb(255, 255, 250));
    c.textAt(120, 68, s.shout == 1 ? "宴会だー！" : "さいごに かんぱい！", rgb(255, 255, 250), &ja::f24, middle_center);
}

// After the remix: closed for the night, and the cook has a beer of his own.
// Beat 3 up it goes, 4 5 6 a gulp each, 7 "pha!", 8 the empty mug is down.
inline void drawDrink(ui::Canvas& c, const SceneState& s) {
    const float b = s.drink;
    const bool gulp = b >= 4 && b < 7;
    const bool after = b >= 7;
    const float lift = b < 3 ? 0 : b < 4 ? (b - 3) * (b - 3) : b < 7 ? 1 : b < 8 ? 1 - (b - 7) : 0;
    const float throb = gulp ? sinf((b - floorf(b)) * 3.14159f) : 0;
    const float hy = 60 - 3 * lift - 2 * throb + (b >= 9 ? 1.5f * sinf((b - 9) * 1.5708f) : 0);
    c.fillRect(0, 0, 240, 135, rgb(36, 22, 22));
    c.fillRect(0, 0, 240, 4, rgb(110, 74, 46));
    c.fillCircle(36, 34, 24, rgb(66, 36, 26));   // the lantern still glows
    c.fillCircle(36, 34, 14, rgb(214, 74, 48));
    c.fillRect(29, 19, 14, 3, rgb(30, 20, 18));
    c.fillRect(29, 46, 14, 3, rgb(30, 20, 18));
    // the cook
    c.fillRoundRect(84, hy + 24, 72, 60, 14, rgb(36, 66, 128));
    c.fillTriangle(107, hy + 24, 133, hy + 24, 120, hy + 44, rgb(235, 235, 225));
    c.fillCircle(120, hy, 30, rgb(246, 200, 160));
    c.fillRect(91, hy - 20, 58, 9, rgb(245, 245, 240));
    c.fillRect(101, hy - 20, 5, 9, rgb(210, 50, 45));
    c.fillRect(118, hy - 20, 5, 9, rgb(210, 50, 45));
    c.fillRect(135, hy - 20, 5, 9, rgb(210, 50, 45));
    c.fillTriangle(147, hy - 15, 160, hy - 25, 159, hy - 9, rgb(245, 245, 240));
    c.fillRect(101, hy - 10 - 2 * lift, 15, 3, rgb(60, 40, 30));
    c.fillRect(124, hy - 10 - 2 * lift, 15, 3, rgb(60, 40, 30));
    for (int i = 0; i < 2; ++i) {
        const float ex = 109 + 22 * i;
        if (after) {
            c.drawWideLine(ex - 6, hy + 2, ex - 2, hy - 3, 1.5f, rgb(40, 24, 20));
            c.drawWideLine(ex - 2, hy - 3, ex + 2, hy - 3, 1.5f, rgb(40, 24, 20));
            c.drawWideLine(ex + 2, hy - 3, ex + 6, hy + 2, 1.5f, rgb(40, 24, 20));
        } else if (lift > 0.5f) {
            c.drawWideLine(ex - 5, hy - 1, ex + 5, hy - 1, 1.5f, rgb(40, 24, 20));
        } else {
            c.fillCircle(ex, hy - 1, 3, rgb(40, 24, 20));
        }
    }
    if (b > 5) {   // it is going to his head
        c.fillCircle(100, hy + 9, 6, rgb(240, 140, 110));
        c.fillCircle(140, hy + 9, 6, rgb(240, 140, 110));
    }
    c.fillCircle(120, hy + 5, 5, rgb(222, 150, 110));
    if (after) {
        if (b < 8.5f) c.fillCircle(120, hy + 19, 7, rgb(120, 30, 30));
        else c.drawWideLine(112, hy + 18, 128, hy + 18, 1.5f, rgb(120, 60, 45));
        c.fillCircle(111, hy + 12, 4, rgb(255, 252, 240));   // a moustache of foam
        c.fillCircle(117, hy + 11, 4, rgb(255, 252, 240));
        c.fillCircle(123, hy + 11, 4, rgb(255, 252, 240));
        c.fillCircle(129, hy + 12, 4, rgb(255, 252, 240));
    } else {
        c.drawWideLine(113, hy + 16, 127, hy + 16, 1, rgb(120, 60, 45));
    }
    c.fillRect(0, 112, 240, 23, rgb(150, 96, 52));   // the counter
    c.fillRect(0, 112, 240, 3, rgb(196, 136, 80));
    // his mug, lower with every gulp
    const float left = b < 4 ? 1 : b < 7 ? 1 - (b - 4) / 3 : 0;
    const float mx = 172 - 52 * lift;
    const float my = 92 - 6 * lift - 2 * throb;
    c.drawWideLine(152, 104, mx + 18, my + 6, 7, rgb(36, 66, 128));
    c.fillCircle(mx + 17, my, 10, rgb(222, 214, 196));
    c.fillCircle(mx + 17, my, 5, rgb(90, 60, 44));
    c.fillRoundRect(mx - 17, my - 20, 34, 40, 4, rgb(150, 144, 150));
    c.fillRect(mx - 14, my - 18, 28, 35, rgb(84, 66, 62));
    c.fillRect(mx - 14, my + 17 - 33 * left, 28, 33 * left, rgb(240, 172, 32));
    if (left > 0.05f) c.fillRect(mx - 14, my + 12 - 33 * left, 28, 6, rgb(255, 252, 240));
    c.fillCircle(mx + 19, my + 4, 7, rgb(246, 200, 160));
    if (gulp) c.textAt(b < 5 ? 58 : b < 6 ? 190 : 58, b < 6 ? 60 : 80, "ゴクッ", rgb(255, 235, 190), &ja::f16, middle_center);
    if (b >= 7 && b < 9) c.textAt(120, 15, "ぷはーっ！", rgb(255, 214, 80), &ja::f24, middle_center);
    if (b >= 9) c.textAt(120, 15, "おつかれさま！", rgb(255, 255, 250), &ja::f16, middle_center);
}

// Before the games: tap on eight beats, starting anywhere.
inline void drawTune(ui::Canvas& c, const SceneState& s) {
    const bool done = s.taps == 255;
    const float frac = s.beat - floorf(s.beat);
    drawRoom(c, s, rgb(28, 52, 110), "リ", "ズ", "ム", "！");
    drawCook(c, s);
    c.fillCircle(80, 66, 30 - 8 * frac, done ? rgb(50, 140, 70) : rgb(200, 50, 40));
    c.textAt(80, 66, done ? "OK" : "A", rgb(255, 255, 250), &ja::f24, middle_center);
    for (int i = 0; i < 8; ++i) {
        const bool heard = (s.taps >> i) % 2 == 1;
        c.fillCircle(24 + i * 16, 108, heard ? 6 : 4, heard ? rgb(255, 214, 80) : rgb(150, 140, 128));
    }
    c.fillRect(0, 119, 240, 16, rgb(20, 12, 10));
    c.textAt(4, 127, s.taps == 0 ? "好きな所から A を8回！" : "音に合わせて…", rgb(255, 255, 250), &ja::f12, middle_left);
    c.textAt(236, 127, "B:とばす", rgb(150, 140, 135), &ja::f12, middle_right);
}
// ---- menu: one page per item ----
inline void drawNote(ui::Canvas& c, float x, float base, float h, uint16_t col) {   // base: the lowest point
    const float r = h * 0.2f;
    c.fillEllipse(x, base - r, r * 1.35f, r, col);
    c.fillRect(x + r * 1.35f - 2, base - h, 2, h - r, col);
    c.fillTriangle(x + r * 1.35f, base - h, x + r * 1.35f + h * 0.32f, base - h * 0.62f, x + r * 1.35f, base - h * 0.6f, col);
}

inline void drawIcon(ui::Canvas& c, const MenuState& m, float y) {   // around (60, y)
    if (m.page == 0) {   // skewer
        c.drawWideLine(41, y + 21, 81, y - 21, 1.5f, rgb(222, 184, 130));
        for (int i = 0; i < 4; ++i) {
            const float x = 50 + i * 8;
            const float v = y + 11.5f - i * 8.4f;
            const bool leek = i % 2 == 1;
            c.drawWideLine(x - 5, v - 5, x + 5, v + 5, 4, leek ? rgb(168, 196, 84) : rgb(200, 104, 36));
            c.drawWideLine(x - 4, v - 5, x, v - 1, 1, leek ? rgb(225, 238, 170) : rgb(245, 176, 96));
        }
    }
    if (m.page == 1) {   // mug
        c.fillRoundRect(68, y - 8, 15, 20, 6, rgb(236, 236, 228));
        c.fillRoundRect(71, y - 4, 8, 12, 3, rgb(110, 82, 54));
        c.fillRoundRect(43, y - 12, 29, 32, 4, rgb(236, 236, 228));
        c.fillRect(46, y - 10, 23, 27, rgb(240, 172, 32));
        c.fillRect(50, y - 4, 3, 17, rgb(255, 216, 112));
        c.fillRect(58, y - 4, 3, 17, rgb(255, 216, 112));
        c.fillCircle(47, y - 13, 6, rgb(255, 252, 240));
        c.fillCircle(57, y - 16, 7, rgb(255, 252, 240));
        c.fillCircle(67, y - 13, 6, rgb(255, 252, 240));
    }
    if (m.page == 2) {   // drum
        c.fillCircle(60, y + 3, 20, rgb(176, 40, 34));
        c.fillCircle(60, y + 3, 15, rgb(240, 224, 188));
        c.fillCircle(60, y + 3, 5, rgb(58, 32, 24));
        c.fillCircle(60, y + 3, 3, rgb(240, 224, 188));
        c.drawWideLine(39, y - 18, 55, y - 3, 2, rgb(222, 184, 130));
        c.drawWideLine(81, y - 18, 65, y - 3, 2, rgb(222, 184, 130));
    }
    if (m.page == 3) {   // two mugs meeting
        for (int i = 0; i < 2; ++i) {
            const float x = i == 0 ? 47 : 73;
            c.fillCircle(i == 0 ? x - 11 : x + 11, y + 5, 6, rgb(222, 214, 196));
            c.fillCircle(i == 0 ? x - 11 : x + 11, y + 5, 3, rgb(58, 40, 28));
            c.fillRoundRect(x - 11, y - 8, 22, 28, 3, rgb(240, 172, 32));
            c.fillRoundRect(x - 12, y - 13, 24, 8, 4, rgb(255, 252, 240));
        }
        c.drawWideLine(60, y - 18, 60, y - 25, 1.5f, rgb(255, 214, 80));
        c.drawWideLine(52, y - 17, 47, y - 22, 1.5f, rgb(255, 214, 80));
        c.drawWideLine(68, y - 17, 73, y - 22, 1.5f, rgb(255, 214, 80));
    }
    if (m.page == 4) {   // all four in one tune
        c.fillCircle(46, y - 13, 9, rgb(200, 104, 36));
        c.fillCircle(74, y - 13, 9, rgb(240, 172, 32));
        c.fillCircle(46, y + 13, 9, rgb(176, 40, 34));
        c.fillCircle(74, y + 13, 9, rgb(96, 150, 84));
        c.fillCircle(60, y, 13, rgb(58, 40, 28));
        drawNote(c, 57, y + 9, 19, rgb(245, 234, 205));
    }
    if (m.page == 5) {   // metronome
        const float a = 0.5f * sinf(m.beat * 3.14159f);
        const float px = 60 + 31 * sinf(a);
        const float py = y + 13 - 31 * cosf(a);
        c.fillTriangle(54, y - 23, 66, y - 23, 41, y + 20, rgb(164, 96, 48));
        c.fillTriangle(66, y - 23, 41, y + 20, 79, y + 20, rgb(164, 96, 48));
        c.fillTriangle(60, y - 24, 50, y + 12, 70, y + 12, rgb(245, 234, 205));
        c.fillRect(54, y - 24, 12, 5, rgb(200, 132, 72));
        for (int i = 0; i < 3; ++i) c.fillRect(57, y - 11 + i * 6, 6, 1, rgb(150, 120, 90));
        c.fillRect(39, y + 17, 42, 5, rgb(120, 66, 34));
        c.drawWideLine(60, y + 13, px, py, 1, rgb(40, 28, 20));
        c.fillCircle(60 + (px - 60) * 0.68f, y + 13 + (py - y - 13) * 0.68f, 4, rgb(232, 178, 60));
    }
}

inline void drawMenuPage(ui::Canvas& c, const MenuState& m) {
    c.fillRect(0, 0, 240, 135, rgb(74, 52, 38));
    c.fillRect(0, 52, 240, 1, rgb(58, 40, 28));
    c.fillRect(0, 88, 240, 1, rgb(58, 40, 28));
    c.fillRect(0, 122, 240, 1, rgb(58, 40, 28));
    for (int i = 0; i < 3; ++i) {
        const float sway = 1.5f * sinf(m.beat * 0.8f + i * 0.7f);
        c.fillTriangle(2 + i * 82, 0, 79 + i * 82, 0, 2 + i * 82 + sway, 26, rgb(38, 48, 92));
        c.fillTriangle(79 + i * 82, 0, 2 + i * 82 + sway, 26, 79 + i * 82 + sway, 26, rgb(38, 48, 92));
    }
    c.textAt(120, 13, "居酒屋リズム", rgb(245, 234, 205), &ja::f16, middle_center);

    if (m.page < 6) {
        const float hop = m.age < 0.3f ? 5 * sinf(m.age * 10.472f) : 0;
        c.fillCircle(60, 76, 32, rgb(96, 70, 46));
        c.fillCircle(60, 76, 28, rgb(110, 82, 54));
        drawIcon(c, m, 76 - hop);
    }
    if (m.page == 0) c.textAt(104, 58, "やきとり", rgb(245, 234, 205), &ja::f24, middle_left);
    if (m.page == 1) c.textAt(104, 58, "ビール", rgb(245, 234, 205), &ja::f24, middle_left);
    if (m.page == 2) c.textAt(104, 58, "太鼓", rgb(245, 234, 205), &ja::f24, middle_left);
    if (m.page == 3) c.textAt(104, 58, "かんぱい", rgb(245, 234, 205), &ja::f24, middle_left);
    if (m.page == 4) c.textAt(104, 58, "リミックス", rgb(245, 234, 205), &ja::f24, middle_left);
    if (m.page == 5) {   // too wide for one line
        c.textAt(104, 54, "リズム", rgb(245, 234, 205), &ja::f24, middle_left);
        c.textAt(104, 81, "合わせ", rgb(245, 234, 205), &ja::f24, middle_left);
    }
    if (m.page == 6) {
        c.textAt(18, 70, "音量", rgb(245, 234, 205), &ja::f24, middle_left);
        for (int i = 0; i < 5; ++i) drawNote(c, 92 + i * 30, 86, 17 + i * 3, i < m.volume ? rgb(232, 178, 60) : rgb(110, 96, 80));
    }
    c.textAt(104, 86, m.best, rgb(232, 178, 60), &ja::f14, middle_left);
    if (m.noted) c.textAt(104, 108, m.note, rgb(232, 178, 60), &ja::f12, middle_left);
    else c.textAt(104, 108, m.page == 6 ? "A:上げる B:次へ" : "A:決定 B:次へ", rgb(190, 176, 152), &ja::f12, middle_left);
    for (int i = 0; i < 7; ++i) {
        c.fillCircle(81 + i * 13, 124, 3, i == m.page ? rgb(232, 178, 60) : rgb(150, 138, 122));
        if (i != m.page) c.fillCircle(81 + i * 13, 124, 2, rgb(74, 52, 38));
    }
}
// [preview-end]

}  // namespace sd
