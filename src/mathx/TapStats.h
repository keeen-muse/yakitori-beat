#pragma once
// -----------------------------------------------------------------------------
//  Tap timing maths: no hardware, all constexpr. TapStatsCheck.cpp proves it
//  with static_assert, so a wrong formula fails the build.
//
//  Times are microseconds. A deviation is press time minus the scheduled cue
//  time: positive means late.
// -----------------------------------------------------------------------------
#include <cstdint>

namespace sd {

struct TapStats {
    int    n        = 0;
    double meanMs   = 0;   ///< signed mean
    double sdMs     = 0;   ///< sample standard deviation (n - 1)
    double maxAbsMs = 0;   ///< largest |deviation|
    double within50 = 0;   ///< percent of taps with |deviation| <= 50 ms
};

constexpr double sqrtNewton(double v) {
    if (v <= 0) return 0;
    double x = v > 1 ? v : 1;
    for (int i = 0; i < 80; ++i) x = 0.5 * (x + v / x);
    return x;
}

/// Statistics of `devUs[i] - offsetUs`.
constexpr TapStats tapStats(const int32_t* devUs, int n, int32_t offsetUs) {
    TapStats s;
    s.n = n;
    if (n <= 0) return s;
    double sum = 0, maxAbs = 0;
    int    in = 0;
    for (int i = 0; i < n; ++i) {
        const double d = devUs[i] - static_cast<double>(offsetUs);
        const double m = d < 0 ? -d : d;
        sum += d;
        if (m > maxAbs) maxAbs = m;
        if (m <= 50000.0) ++in;
    }
    const double mean = sum / n;
    double sq = 0;
    for (int i = 0; i < n; ++i) {
        const double e = devUs[i] - static_cast<double>(offsetUs) - mean;
        sq += e * e;
    }
    s.meanMs   = mean / 1000.0;
    s.sdMs     = n > 1 ? sqrtNewton(sq / (n - 1)) / 1000.0 : 0;
    s.maxAbsMs = maxAbs / 1000.0;
    s.within50 = 100.0 * in / n;
    return s;
}

struct BeatHit {
    int     beat  = 0;   ///< nearest scheduled cue, 0-based from the anchor
    int32_t devUs = 0;   ///< press minus that cue's scheduled time (no offset removed)
};

/// Assigns a press to a cue. `offsetUs` only helps choose the cue.
constexpr BeatHit nearestBeat(int64_t pressUs, int64_t anchorUs, int32_t periodUs,
                              int32_t offsetUs) {
    const int64_t rel  = pressUs - anchorUs - offsetUs;
    const int64_t half = periodUs / 2;
    const int64_t b    = rel + half >= 0 ? (rel + half) / periodUs
                                         : -((-(rel + half) + periodUs - 1) / periodUs);
    return {static_cast<int>(b), static_cast<int32_t>(pressUs - anchorUs - b * periodUs)};
}

/// Debounce for one button sampled about every millisecond. It reports the
/// first sample that reads pressed, and re-arms after 20 steady released ones,
/// so debouncing adds no delay to the recorded time.
struct PressEdge {
    static constexpr int kRearm = 20;
    int  up    = 0;
    bool armed = false;
    constexpr bool sample(bool down) {
        if (down) {
            up = 0;
            const bool hit = armed;
            armed = false;
            return hit;
        }
        if (up < kRearm && ++up == kRearm) armed = true;
        return false;
    }
};

/// The end of a press. A bouncing contact also reads "up" for a moment, so it
/// takes 5 steady samples, and the reported time is that of the first of them.
struct ReleaseEdge {
    static constexpr int kSteady = 5;
    bool    held = false;
    int     up = 0;
    int64_t since = 0;
    constexpr bool sample(bool down, bool pressed, int64_t now) {
        if (pressed) { held = true; up = 0; return false; }
        if (!held) return false;
        if (down) { up = 0; return false; }
        if (up++ == 0) since = now;
        if (up < kSteady) return false;
        held = false;
        return true;
    }
};

namespace release_check {
/// Feeds one character a millisecond ('#' down, '.' up); returns the release time, or -1.
constexpr int64_t run(const char* s) {
    ReleaseEdge e;
    for (int i = 0; s[i]; ++i) if (e.sample(s[i] == '#', i == 0, i)) return e.since;
    return -1;
}
static_assert(run("####.....") == 4);
static_assert(run("#.#..####.....") == 9);   // bounces are not a release
static_assert(run("####....") == -1);
}  // namespace release_check

}  // namespace sd
