#pragma once
// Timing rules. No hardware and all constexpr; the checks at the end run in the build.
// `dev` is event time minus the note's time in the song: negative means early.
#include "game/Chart.h"

namespace sd {

enum Grade : uint8_t { kNone, kPerfect, kGood, kEarly, kLate, kMiss };

constexpr int     kMaxNotes = 96;
constexpr int32_t kWindowUs = 120000;   // beyond this an event belongs to no note
constexpr int     kTuneTaps = 8;        // the beat check: this many, starting on any beat
constexpr int32_t kTuneSpreadUs = 60000;   // wilder than this and it measured nothing

/// Letting go has no click to feel, so it gets more room than pressing.
struct Rule { int32_t perfect, good, start; };   // start: the first offset ever used
constexpr Rule kPressRule{25000, 50000, -40000};
constexpr Rule kReleaseRule{35000, 70000, -20000};
constexpr const Rule& ruleOf(bool up) { return up ? kReleaseRule : kPressRule; }

constexpr int32_t absUs(int32_t v) { return v < 0 ? -v : v; }

/// The view or the tempo is moving: graded alike, but no lesson for the offset.
constexpr bool unaided(const Note& n) { return n.type == 'Q'; }

/// Every game has its own note types, so a note in the remix says which game it is from.
enum GameId : uint8_t { kGameYakitori, kGameBeer, kGameTaiko, kGameKanpai, kGameRemix, kGames, kBeatCheck = kGames };
constexpr GameId gameOf(const Note& n) {
    return n.type == 'N' || n.type == 'W' ? kGameYakitori : n.type == 'L' || n.type == 'S' ? kGameBeer : n.type >= 'a' ? kGameTaiko : kGameKanpai;
}

/// The lesson and the main part are graded alike.
constexpr Grade gradeOf(int32_t dev, bool up) {
    if (absUs(dev) <= ruleOf(up).perfect) return kPerfect;
    if (absUs(dev) <= ruleOf(up).good) return kGood;
    return dev < 0 ? kEarly : kLate;
}

/// The open press note nearest to a press, or -1.
constexpr int findNote(const Track& k, int32_t t, int32_t offset, const Grade* done, int32_t window) {
    int     best    = -1;
    int32_t bestAbs = 0;
    for (int i = 0; i < k.n; ++i) {
        if (done[i] != kNone || k.notes[i].up) continue;
        const int32_t d = absUs(t - k.notes[i].hitUs - offset);
        if (d <= window && (best < 0 || d < bestAbs)) { best = i; bestAbs = d; }
    }
    return best;
}

/// Follows the constant part of the player's timing: the median of the last 8.
/// The beat check fills it; the games keep it going.
struct Follow {
    static constexpr int kKeep = 8, kMin = 3;   // below 3 events the offset stays as it was
    int32_t last[kKeep]{};
    int     n = 0;
    int32_t offset = 0;

    constexpr void add(int32_t dev) {
        last[n++ % kKeep] = dev;
        const int m = n < kKeep ? n : kKeep;
        if (m < kMin) return;
        int32_t a[kKeep]{};
        for (int i = 0; i < m; ++i) {
            int k = i;
            for (; k > 0 && a[k - 1] > last[i]; --k) a[k] = a[k - 1];
            a[k] = last[i];
        }
        offset = m % 2 ? a[m / 2] : (a[m / 2 - 1] + a[m / 2]) / 2;
    }
};

/// Median distance of the kept events from the offset.
constexpr int32_t spreadOf(const Follow& f) {
    Follow d;
    for (int i = 0; i < f.n && i < Follow::kKeep; ++i) d.add(absUs(f.last[i] - f.offset));
    return d.offset;
}

constexpr int32_t endUs(const Track& k) { return k.notes[k.n - 1].hitUs + k.outroUs; }   // the closing bar plays under the result
constexpr int32_t lessonEndUs(const Track& k) { return k.notes[k.practice - 1].hitUs + 1100000; }

namespace judge_check {
constexpr bool trackOk(const Track& k) {
    if (k.n > kMaxNotes) return false;
    for (int i = 0; i < k.n; ++i) {
        if (k.notes[i].hitUs <= k.notes[i].cueUs) return false;
        // Windows of neighbours must not overlap, or one press could fit two notes.
        if (i && k.notes[i].hitUs - k.notes[i - 1].hitUs <= 2 * kWindowUs) return false;
        // Every let-go follows its own press.
        if (k.notes[i].up && (i == 0 || k.notes[i - 1].up || k.notes[i - 1].cueUs != k.notes[i].cueUs)) return false;
    }
    return !k.notes[k.practice].up && k.notes[k.practice].cueUs == k.mainUs && (k.practice == 0 || lessonEndUs(k) < k.stageUs) &&
           k.stageUs < k.mainUs && endUs(k) + 3500000 < k.songUs &&
           static_cast<int64_t>(k.stageUs) * 22050 % 1000000 == 0;
}
constexpr int find(int32_t t, int32_t off, int doneUpTo) {
    Grade g[kMaxNotes]{};
    for (int i = 0; i < doneUpTo; ++i) g[i] = kGood;
    return findNote(kYakitori, t, off, g, kWindowUs);
}
constexpr int32_t med(int32_t a, int32_t b, int32_t c, int32_t d, int n) {
    const int32_t v[4] = {a, b, c, d};
    Follow f;
    f.offset = 777;
    for (int i = 0; i < n; ++i) f.add(v[i]);
    return f.offset;
}
constexpr int     kP = kYakitori.practice;
constexpr int32_t kH = kYakitori.notes[kP].hitUs;
static_assert(trackOk(kYakitori) && trackOk(kBeer) && trackOk(kTaiko) && trackOk(kKanpai) && trackOk(kRemix));
static_assert(kTuneTaps == Follow::kKeep && kTune.songUs == 4 * kTune.beatUs && static_cast<int64_t>(kTune.samples) * 1000000 == static_cast<int64_t>(kTune.songUs) * 22050);
constexpr int32_t spread(int32_t a, int32_t b, int32_t c) {
    Follow f;
    f.add(a); f.add(b); f.add(c);
    return spreadOf(f);
}
static_assert(spread(-30, -10, -20) == 10 && spread(200, -200, 0) == 200);
static_assert(gradeOf(0, false) == kPerfect && gradeOf(25000, false) == kPerfect && gradeOf(-25001, false) == kGood);
static_assert(gradeOf(50000, false) == kGood && gradeOf(50001, false) == kLate && gradeOf(-50001, false) == kEarly);
static_assert(gradeOf(-35000, true) == kPerfect && gradeOf(70000, true) == kGood && gradeOf(-70001, true) == kEarly);
static_assert(find(kH, 0, kP) == kP);
static_assert(find(kH + 130000, 0, kP) == -1);         // too late for any note
static_assert(find(kH + 130000, 30000, kP) == kP);     // the offset moves the window
static_assert(find(kH, 0, kP + 1) == -1);              // a note counts once
static_assert(med(5, -20, 90, 0, 3) == 5 && med(4, 1, 3, 100, 4) == 3 && med(-30, -10, -20, -40, 4) == -25 && med(1, 2, 0, 0, 2) == 777);
}  // namespace judge_check

}  // namespace sd
