// -----------------------------------------------------------------------------
//  The cartridge: a beat check, a menu, and one-button rhythm games.
//
//  YAKITORI  four even beats. "Chi, chi, chi" and press A on the fourth, or
//            "hai, hai" and press on the third and the fourth.
//  BEER      press to pour, let go when the glass is full.
//  TAIKO     listen to a bar, then play the same rhythm back.
//  KANPAI    three claps, then the mugs meet; the view and the tempo move on the way.
//  REMIX     all four in one tune, no lesson. Each keeps its own cues and rules.
//
//  The judge task reads the button, grades it and starts the sound without
//  waiting for drawing. Everything it shares with the app is under _lock.
//
//  The first time through a lesson the song stops at the first notes until the
//  button is right (Run::stop); "once more" and the main part never stop.
//
//  Song position = esp_timer time - Run::anchor. The constant delay from there to
//  audible sound, and the player's own habit, are measured by the beat check
//  after power-on, then followed as the median of the last 8 events.
// -----------------------------------------------------------------------------
#include "core/App.h"
#include "core/Version.h"
#include "game/Adpcm.h"
#include "game/Judge.h"
#include "game/Scene.h"
#include "mathx/TapStats.h"
#include "services/ServiceHub.h"
#include "services/Settings.h"
#include "services/TapSampler.h"

#include <M5Unified.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#define PCM(name) \
    extern const uint8_t name##Start[] asm("_binary_assets_" #name "_pcm_start"); \
    extern const uint8_t name##End[] asm("_binary_assets_" #name "_pcm_end");
#define ADP(name) extern const uint8_t name##Packed[] asm("_binary_assets_" #name "_adp_start");
PCM(perfect) PCM(good) PCM(near) PCM(whiff) PCM(burn) PCM(tap) PCM(ting) PCM(clink) PCM(spill) PCM(don) PCM(dokan) PCM(kachin) PCM(kochi)
ADP(song) ADP(beer) ADP(taiko) ADP(kanpai) ADP(remix) ADP(tune) ADP(pour)
#undef PCM
#undef ADP
#define CLIP(name) clip(name##Start, name##End)

namespace sd {
namespace {

namespace th = ui::theme;

constexpr uint32_t kRate = 22050;
constexpr int      kSilence = 2205;
constexpr int      kSilenceCh = 0, kSongCh = 1, kHitCh = 2, kMissCh = 3, kPourCh = 4;
constexpr uint8_t  kVolumes[] = {10, 20, 40, 60, 80};   // percent, all battery-safe
constexpr const char* kNs = "yakitori";
constexpr const char* kGradeEn[] = {"none", "perfect", "good", "early", "late", "miss"};

struct GameDef { const Track* track; const uint8_t* packed; const char* bestKey; };
const GameDef kDefs[] = {{&kYakitori, songPacked, "best"}, {&kBeer, beerPacked, "bestBeer"}, {&kTaiko, taikoPacked, "bestTaiko"}, {&kKanpai, kanpaiPacked, "bestKanpai2"}, {&kRemix, remixPacked, "bestRemix"}, {&kTune, tunePacked, nullptr}};
constexpr int kItems = kGames + 2;   // the games, the beat check, the volume
static_assert(kItems == 7, "drawMenuPage draws seven pages");

constexpr uint32_t larger(uint32_t a, uint32_t b) { return a > b ? a : b; }
constexpr uint32_t kSongRoom = larger(kRemix.samples, larger(larger(kYakitori.samples, kTaiko.samples), larger(kBeer.samples, kKanpai.samples)));

struct Clip { const int16_t* pcm; size_t n; };
Clip clip(const uint8_t* a, const uint8_t* b) {
    return {reinterpret_cast<const int16_t*>(a), static_cast<size_t>(b - a) / 2};
}

constexpr AppInfo kInfo{
    .id         = "yakitori",
    .title      = "IZAKAYA",
    .needs      = Cap::Display | Cap::Speaker,
    .rotation   = 1,
    .tickHz     = 100,
    .drawHz     = 30,
    .fullscreen = true,
};

/// Why the song stands still: waiting for a press, for a let-go, or for the button to be held again.
enum Stop : uint8_t { kNoStop, kStopPress, kStopRelease, kStopHold };

/// Everything the judge task changes while a song runs.
struct Run {
    bool    on = false, over = false;
    bool    stage = false;      // false: the lesson, true: prelude and main part
    Follow  follow[2];          // [0] pressing, [1] letting go
    Grade   grade[kMaxNotes]{};
    int32_t at[kMaxNotes]{};    // song time of the event
    int32_t dev[kMaxNotes]{}, used[kMaxNotes]{};   // used: the offset it was judged with
    int     held = -1;          // the let-go note of the press being held
    int     beat = -1;          // beat check: the last beat tapped
    int     whiffs = 0;
    int32_t freeAt = -10000000; // kanpai: a clink before the graded part
    int     last = -1;          // last note graded
    int32_t lastAt = 0;         // song time of that
    int64_t anchor = 0;         // esp_timer time of the song's start; moves on after a stop
    bool    guide = false;      // the first time through the lesson: stop at stopsAt()
    Stop    stop = kNoStop;     // the song stands still at stopUs until the player answers
    int     stopNote = 0;
    int32_t stopUs = 0;
};

class GameApp : public App {
public:
    void onStart() override {
        _silence = static_cast<int16_t*>(heap_caps_calloc(kSilence, 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
        _lock    = xSemaphoreCreateMutex();
        _song    = static_cast<int16_t*>(heap_caps_malloc(kSongRoom * 2, MALLOC_CAP_SPIRAM));
        _pour    = static_cast<int16_t*>(heap_caps_malloc(kPourSamples * 2, MALLOC_CAP_SPIRAM));
        const bool pourOk = _pour && adpcmDecode(pourPacked, _pour, kPourSamples) == kPourHash;
        Settings s(kNs, true);
        _run.follow[0].offset = s.getInt("offset", kPressRule.start);
        _run.follow[1].offset = s.getInt("offRel", kReleaseRule.start);
        for (int g = 0; g < kGames; ++g) _best[g] = s.getInt(kDefs[g].bestKey, -1);
        const int32_t v = s.getInt("volume", 60);
        for (uint8_t k : kVolumes) if (k == v) _volume = k;
        services().audio().setVolumePercent(_volume);
        M5.Speaker.setChannelVolume(kSongCh, 165);   // leave room for the player's own sound
        M5.Speaker.setChannelVolume(kPourCh, 190);
        _ok = pourOk && _song && _silence && _lock && TapSampler::begin() &&
              services().audio().playLoop(_silence, kSilence, kRate, kSilenceCh) &&
              xTaskCreatePinnedToCore(&GameApp::judgeTask, "judge", 4096, this, 19, &_task, 0) == pdPASS;
        if (_ok) for (int g = kGames; g >= 0; --g) _ok = load(g) && _ok;   // proves every song unpacks
        Serial.printf("# izakaya %s: offsets %.1f / %.1f ms, best %ld / %ld / %ld / %ld / %ld, free PSRAM %u, ok %d\n", kVersion, _run.follow[0].offset / 1000.0,
                      _run.follow[1].offset / 1000.0, static_cast<long>(_best[0]), static_cast<long>(_best[1]), static_cast<long>(_best[2]), static_cast<long>(_best[3]), static_cast<long>(_best[4]),
                      static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)), _ok);
    }

    void onStop() override {
        if (_task) {
            xSemaphoreTake(_lock, portMAX_DELAY);   // never delete it mid-step
            vTaskDelete(_task);
            xSemaphoreGive(_lock);
        }
        services().audio().stop();
        heap_caps_free(_silence);
        heap_caps_free(_song);
        heap_caps_free(_pour);
        if (_lock) vSemaphoreDelete(_lock);
    }

    bool onEvent(const InputEvent& ev) override {
        if (!_ok || static_cast<int32_t>(millis() - _ignoreUntil) < 0) return true;
        const bool a = ev.click(Btn::A), b = ev.click(Btn::B), back = ev.type == EvType::Back;   // back: hold B
        switch (_view) {
            case View::Title: if (a) begin(kBeatCheck); break;
            case View::Menu:
                if (b) { _cursor = (_cursor + 1) % kItems; _turnedAt = millis(); }
                else if (a) choose();
                break;
            case View::Play:
                if (a && _seen.stage && _game == kGameRemix && esp_timer_get_time() - _seen.anchor > endUs(track()) - 7 * track().beatUs) finish();   // only once the cook has said good night
                else if (back || (b && _game == kBeatCheck)) { halt(); show(View::Menu); }
                break;
            case View::Ready:
                if (a) play(true);
                else if (b) play(false);
                else if (back) show(View::Menu);
                break;
            case View::Result:
                if (a) { leaveResult(); play(true); }   // again: straight to the prelude
                else if (b || back) { leaveResult(); show(View::Menu); }
                break;
        }
        return true;
    }

    void onTick(uint32_t) override {
        if (_view == View::Play) {
            xSemaphoreTake(_lock, portMAX_DELAY);
            _seen = _run;
            xSemaphoreGive(_lock);
            if (!_seen.over) return;
            if (_game == kBeatCheck) finishCheck();
            else if (_seen.stage) finish();
            else { stopJudge(); show(View::Ready); }
        } else if (_view == View::Result) {
            if (_unsaved && esp_timer_get_time() - _seen.anchor > endUs(track()) + 3500000) save();
            if (millis() - _printedAt > 5000) print();   // repeated, so a PC connected late still gets it
        }
    }

    void onDraw(ui::Canvas& c) override {
        if (!_ok) { c.textAt(120, 67, "起動に失敗しました", th::kErr, &ja::f16); return; }
        switch (_view) {
            case View::Title: drawTitle(c); break;
            case View::Menu: drawMenu(c); break;
            case View::Play: drawPlay(c); break;
            case View::Ready: drawReady(c); break;
            case View::Result: drawResult(c); break;
        }
    }

private:
    enum class View : uint8_t { Title, Menu, Play, Ready, Result };

    static constexpr int32_t playedUs(const Track& k) { return k.notes[k.n - 1].hitUs + 500000; }
    const Track& track() const { return *kDefs[_game].track; }
    void show(View v) { _view = v; _turnedAt = millis(); _ignoreUntil = millis() + 600; }

    // -- menu -------------------------------------------------------------------
    void choose() {
        if (_cursor < kGames) begin(_cursor);
        else if (_cursor == kItems - 2) begin(kBeatCheck);
        else nextVolume();
    }

    int volumeStep() const {
        int i = 0;
        while (kVolumes[i] != _volume) ++i;
        return i;
    }
    void nextVolume() {
        _volume = kVolumes[(volumeStep() + 1) % sizeof kVolumes];
        services().audio().setVolumePercent(_volume);
        Settings(kNs, false).putInt("volume", _volume);
        sound(CLIP(good), kHitCh);
    }

    /// Unpacks a song. Nothing may be playing from the buffer.
    bool load(int g) {
        services().audio().stopChannel(kSongCh);
        delay(30);
        const uint32_t t0 = millis();
        const Track&   k  = *kDefs[g].track;
        const bool     ok = adpcmDecode(kDefs[g].packed, _song, k.samples) == k.hash;
        _game = g;
        if (!ok) Serial.printf("# song %d is damaged\n", g);
        else Serial.printf("# song %d unpacked in %lu ms\n", g, static_cast<unsigned long>(millis() - t0));
        return ok;
    }
    void begin(int g) {
        if (load(g)) play(g == kGameRemix, true);   // the remix has no lesson
        else _ok = false;
    }

    /// Both parts share the song's time line; the main part just starts later in it.
    /// guide: stop at the first notes and show when to press.
    void play(bool stage, bool guide = false) {
        const Track& k = track();
        xSemaphoreTake(_lock, portMAX_DELAY);
        for (int i = stage ? k.practice : 0; i < kMaxNotes; ++i) {
            _run.grade[i] = kNone;
            _run.at[i] = _run.dev[i] = _run.used[i] = 0;
        }
        _run.stage  = stage;
        _run.guide  = guide && !stage;
        _run.stop   = kNoStop;
        _run.over   = false;
        _run.held   = _run.beat = -1;
        _run.whiffs = 0;
        _run.freeAt = -10000000;
        _run.last   = -1;
        if (_game == kBeatCheck) { _before = _run.follow[0]; _run.follow[0].n = 0; }
        TapSampler::clear();
        const size_t from = stage ? static_cast<size_t>(static_cast<int64_t>(k.stageUs) * kRate / 1000000) : 0;
        const size_t to   = stage || _game == kBeatCheck ? k.samples : lessonSamples(k);
        const bool   ok   = M5.Speaker.playRaw(_song + from, to - from, kRate, false, _game == kBeatCheck ? ~0u : 1, kSongCh, true);   // the beat repeats
        _run.anchor = esp_timer_get_time() - (stage ? k.stageUs : 0);
        _run.on = ok;
        _seen   = _run;
        xSemaphoreGive(_lock);
        if (ok) show(View::Play);
    }

    static size_t lessonSamples(const Track& k) { return static_cast<size_t>(static_cast<int64_t>(k.stageUs) * kRate / 1000000); }

    void stopJudge() {
        xSemaphoreTake(_lock, portMAX_DELAY);
        _run.on   = false;
        _run.held = -1;
        if (_game == kBeatCheck && !_run.over) _run.follow[0] = _before;   // skipped: keep the old timing
        xSemaphoreGive(_lock);
        services().audio().stopChannel(kPourCh);
    }
    void halt() {
        stopJudge();
        services().audio().stopChannel(kSongCh);
    }

    /// Flash writes stall the sound, so they wait until the song is over.
    void save() {
        _unsaved = false;
        Settings s(kNs, false);
        if (_newBest) s.putInt(kDefs[_game].bestKey, _best[_game]);
        s.putInt("offset", _seen.follow[0].offset);
        if (_seen.follow[1].n >= Follow::kMin) s.putInt("offRel", _seen.follow[1].offset);
    }
    void leaveResult() {
        services().audio().stopChannel(kSongCh);
        if (_unsaved) save();
    }

    void finishCheck() {
        stopJudge();
        const int32_t spread = spreadOf(_seen.follow[0]);
        _checked = spread <= kTuneSpreadUs;
        xSemaphoreTake(_lock, portMAX_DELAY);
        if (!_checked) _run.follow[0] = _before;
        const int32_t off = _run.follow[0].offset;
        xSemaphoreGive(_lock);
        Serial.printf("CHECK,spread=%.1fms,used=%d,offset=%+.1fms\n", spread / 1000.0, _checked, off / 1000.0);
        for (int i = 0; i < kTuneTaps; ++i) Serial.printf("# tap %d: %+.1f ms\n", i + 1, _seen.dev[i] / 1000.0);
        services().audio().stopChannel(kSongCh);
        if (_checked) Settings(kNs, false).putInt("offset", off);
        _checkUntil = millis() + 3000;
        show(View::Menu);
    }

    void finish() {
        stopJudge();
        const Track& k = track();
        _perfect = _good = _bad = 0;
        for (int i = k.practice; i < k.n; ++i) {
            if (_seen.grade[i] == kPerfect) ++_perfect;
            else if (_seen.grade[i] == kGood) ++_good;
            else ++_bad;
        }
        const int total = k.n - k.practice;
        _score   = (_perfect * 100 + _good * 80 + total / 2) / total;
        _newBest = _score > _best[_game];
        if (_newBest) _best[_game] = _score;
        _unsaved   = true;
        _printedAt = millis() - 4500;   // the picture first, then the serial log
        show(View::Result);
    }

    void print() {
        _printedAt = millis();
        const Track& k = track();
        Serial.printf("\n# note,type,act,grade,raw_ms,corrected_ms   (first %d: lesson)\n", k.practice);
        for (int i = 0; i < k.n; ++i) {
            const Grade g   = _seen.grade[i];
            const char* act = k.notes[i].up ? "release" : "press";
            if (g == kMiss) Serial.printf("%d,%c,%s,miss,,\n", i, k.notes[i].type, act);
            else Serial.printf("%d,%c,%s,%s,%+.1f,%+.1f\n", i, k.notes[i].type, act, kGradeEn[g], _seen.dev[i] / 1000.0, (_seen.dev[i] - _seen.used[i]) / 1000.0);
        }
        Serial.printf("GAME,id=%d,score=%d,perfect=%d,good=%d,bad=%d,whiffs=%d,offset=%+.1fms,release_offset=%+.1fms,volume=%u%%,read_gap_max=%.2fms\n# end of game\n",
                      _game, _score, _perfect, _good, _bad, _seen.whiffs, _seen.follow[0].offset / 1000.0, _seen.follow[1].offset / 1000.0, _volume,
                      TapSampler::maxGapUs() / 1000.0);
    }

    // -- judge task -------------------------------------------------------------
    static void judgeTask(void* self) {
        for (;;) {
            static_cast<GameApp*>(self)->step();
            vTaskDelay(1);
        }
    }

    static void sound(const Clip& c, int ch) { M5.Speaker.playRaw(c.pcm, c.n, kRate, false, 1, ch, true); }

    void grade(int i, Grade g, int32_t now) {
        _run.grade[i] = g;
        _run.at[i]    = now;
        _run.last     = i;
        _run.lastAt   = now;
    }

    void step() {
        xSemaphoreTake(_lock, portMAX_DELAY);
        if (_run.on && !_run.over) {
            const Track& k = track();
            TapPress p;
            while (TapSampler::next(p)) {
                if (p.btn != 'A') continue;
                if (_run.stop != kNoStop) { answer(p.up); continue; }
                const int32_t t = static_cast<int32_t>(p.us - _run.anchor);
                if (_game == kBeatCheck) { if (!p.up) checkTap(t); }
                else if (p.up) release(t);
                else press(t);
            }
            const int32_t now = static_cast<int32_t>(esp_timer_get_time() - _run.anchor);
            if (_game == kBeatCheck) {
                _run.over = _run.last == kTuneTaps - 1 && now - _run.lastAt > 700000;   // let "OK" be seen
            } else if (!stopping(now)) {
                misses(now);
                _run.over = now >= (_run.stage ? endUs(k) : lessonEndUs(k));
            }
        }
        xSemaphoreGive(_lock);
    }

    // -- the stops of the first lesson --
    void halt(Stop why, int i, int32_t at) {
        services().audio().stopChannel(kSongCh);
        services().audio().stopChannel(kPourCh);
        _run.stop     = why;
        _run.stopNote = i;
        _run.stopUs   = at;
    }

    /// Stops the song when the next note to learn is due. True while it stands still.
    bool stopping(int32_t now) {
        if (_run.stop != kNoStop) return true;
        if (!_run.guide) return false;
        const Track& k = track();
        for (int i = 0; i < k.practice; ++i) {
            if (_run.grade[i] != kNone || !stopsAt(k, i)) continue;
            const Note& n = k.notes[i];
            if (now < stopFromUs(n, _run.follow[n.up].offset)) return false;
            halt(n.up ? kStopRelease : kStopPress, i, n.hitUs);
            return true;
        }
        return false;
    }

    /// The button while the song stands still. The right move sets it going again.
    void answer(bool up) {
        if (up != (_run.stop == kStopRelease)) return;
        const Track&  k   = track();
        const Stop    was = _run.stop;
        const int     i   = _run.stopNote;
        const int32_t at  = _run.stopUs;
        const size_t  from = static_cast<size_t>(static_cast<int64_t>(at) * kRate / 1000000);
        M5.Speaker.playRaw(_song + from, lessonSamples(k) - from, kRate, false, 1, kSongCh, true);
        _run.anchor = esp_timer_get_time() - at;
        _run.stop   = kNoStop;
        if (was == kStopHold) {   // back to pouring, from where it was
            _run.held = i;
            pour(i, at);
            return;
        }
        grade(i, kPerfect, at);   // the song stood exactly on the note; it teaches the offset nothing
        if (up) { _run.held = -1; sound(CLIP(ting), kHitCh); }
        else struck(i);
    }

    /// Notes whose window has closed.
    void misses(int32_t now) {
        const Track& k = track();
        for (int i = 0; i < k.n; ++i) {
            if (_run.grade[i] != kNone) continue;
            if (now <= k.notes[i].hitUs + _run.follow[k.notes[i].up].offset + kWindowUs + 10000) break;   // they are in time order
            grade(i, kMiss, now);
            if (k.notes[i].up) {   // still pouring: over the brim
                _run.held = -1;
                services().audio().stopChannel(kPourCh);
                sound(CLIP(spill), kMissCh);
            } else if (gameOf(k.notes[i]) == kGameBeer) {   // never started, so there is nothing to let go of
                _run.grade[i + 1] = kMiss;
                sound(CLIP(near), kMissCh);
            } else if (gameOf(k.notes[i]) == kGameYakitori) {   // a missed drum beat is simply silent
                sound(CLIP(burn), kMissCh);
            }
        }
    }

    void judge(int i, int32_t t) {
        const bool up = track().notes[i].up;
        Follow&    f  = _run.follow[up];
        _run.dev[i]  = t - track().notes[i].hitUs;
        _run.used[i] = f.offset;
        const int32_t dev = _run.dev[i] - f.offset;
        const bool alone = unaided(track().notes[i]);
        grade(i, gradeOf(dev, up), t);
        if (!alone && absUs(dev) <= kWindowUs) f.add(_run.dev[i]);   // after judging, so an event never shifts its own verdict
    }

    /// Before the first graded clink a press costs nothing.
    bool joining(int32_t t) const {
        return t < track().notes[_run.stage ? track().practice : 0].hitUs - track().beatUs;
    }

    void press(int32_t t) {
        int i = findNote(track(), t, _run.follow[0].offset, _run.grade, kWindowUs);
        if (i >= 0 && _run.guide && stopsAt(track(), i)) i = -1;   // too soon: the song has yet to stop for it
        if (i < 0 && _game == kGameKanpai && joining(t)) {
            _run.freeAt = t;
            sound(CLIP(kochi), kHitCh);
            return;
        }
        if (i < 0 && t > playedUs(track())) return;   // the cook is having his beer
        if (i < 0) {
            ++_run.whiffs;
            sound(CLIP(whiff), kHitCh);
            return;
        }
        judge(i, t);
        struck(i);
    }

    /// The sound of a press that belongs to a note.
    void struck(int i) {
        const Grade  g    = _run.grade[i];
        const GameId game = gameOf(track().notes[i]);
        if (game == kGameKanpai) {
            sound(g == kPerfect ? CLIP(kachin) : g == kGood ? CLIP(kochi) : CLIP(near), kHitCh);
        } else if (game == kGameBeer) {
            _run.held = i + 1;
            pour(i + 1, _run.at[i]);
            sound(g <= kGood ? CLIP(tap) : CLIP(near), kHitCh);
        } else if (game == kGameTaiko) {
            sound(g == kPerfect ? CLIP(dokan) : g == kGood ? CLIP(don) : CLIP(near), kHitCh);
        } else {
            sound(g == kPerfect ? CLIP(perfect) : g == kGood ? CLIP(good) : CLIP(near), kHitCh);
        }
    }

    /// The pour rises in pitch and tops out on the beat to let go; a small glass uses its end.
    /// up: the let-go note. t: now, later than the press when the pour goes on after a stop.
    void pour(int up, int32_t t) {
        const uint32_t len  = static_cast<uint32_t>(static_cast<int64_t>(track().notes[up].hitUs - track().notes[up - 1].hitUs) * kRate / 1000000);
        const uint32_t done = static_cast<uint32_t>(static_cast<int64_t>(t - _run.at[up - 1]) * kRate / 1000000);
        const uint32_t skip = (len < kPourFull ? kPourFull - len : 0) + done;
        if (skip < kPourSamples) sound({_pour + skip, kPourSamples - skip}, kPourCh);
    }

    void release(int32_t t) {
        const int i = _run.held;
        if (i < 0) return;
        _run.held = -1;
        if (_run.guide && stopsAt(track(), i)) {   // let go too soon: wait there until it is held again
            halt(kStopHold, i, t > _run.at[i - 1] ? t : _run.at[i - 1]);
            return;
        }
        services().audio().stopChannel(kPourCh);
        judge(i, t);
        const Grade g = _run.grade[i];
        sound(g == kPerfect ? CLIP(ting) : g == kGood ? CLIP(clink) : CLIP(near), kHitCh);
    }

    void checkTap(int32_t t) {
        const int i = _run.last + 1;
        const BeatHit h = nearestBeat(t, 0, kTune.beatUs, 0);
        if (i >= kTuneTaps || h.beat <= _run.beat) return;   // one tap a beat
        _run.beat   = h.beat;
        _run.dev[i] = h.devUs;
        grade(i, kGood, t);
        _run.follow[0].add(_run.dev[i]);
    }

    // -- drawing ----------------------------------------------------------------
    void drawGame(ui::Canvas& c, const SceneState& s, int game) const {
        if (game == kGameBeer) drawBeer(c, s);
        else if (game == kGameTaiko) drawTaiko(c, s);
        else if (game == kGameKanpai) drawKanpai(c, s);
        else drawYakitori(c, s);
    }

    void drawTitle(ui::Canvas& c) {
        SceneState s;
        s.beat = millis() / 500.0f;
        s.cook = 1;
        drawYakitori(c, s);
        c.fillRect(0, 34, 160, 46, th::kBg);
        c.textAt(80, 49, "居酒屋リズム", th::kAccent, &ja::f24);
        c.textAt(80, 70, "まずは手拍子あわせ", th::kText, &ja::f12);
        c.fillRect(0, 119, 240, 16, th::kBg);
        c.textAt(120, 127, "A:はじめる", th::kText, &ja::f14, middle_center);
    }

    void drawMenu(ui::Canvas& c) {
        const bool fresh = static_cast<int32_t>(millis() - _checkUntil) < 0;
        char best[24] = "";
        if (_cursor < kGames && _best[_cursor] >= 0) snprintf(best, sizeof best, "ベスト %ld点", static_cast<long>(_best[_cursor]));
        MenuState m;
        m.page   = _cursor;
        m.beat   = (millis() % 3600000) / 500.0f;
        m.age    = (millis() - _turnedAt) / 1000.0f;
        m.volume = volumeStep() + 1;
        m.best   = best;
        m.noted  = fresh;
        m.note   = _checked ? "リズム合わせ OK！" : "測れず前回の値のまま";
        drawMenuPage(c, m);
    }

    void drawReady(ui::Canvas& c) {
        SceneState s;
        s.beat  = millis() * 1000.0f / track().beatUs;
        s.cook  = 1;
        s.level = 1;
        drawGame(c, s, _game);
        c.fillRect(0, 34, 160, 36, th::kBg);
        c.textAt(80, 52, "準備はいい？", th::kAccent, &ja::f24);
        c.fillRect(0, 119, 240, 16, th::kBg);
        c.textAt(6, 127, "A:本番へ", th::kText, &ja::f14, middle_left);
        c.textAt(234, 127, "B:もう一度練習", th::kDim, &ja::f14, middle_right);
    }

    void drawPlay(ui::Canvas& c) {
        const Track&  k = track();
        const int32_t t = _seen.stop != kNoStop ? _seen.stopUs : static_cast<int32_t>(esp_timer_get_time() - _seen.anchor);
        SceneState s;
        s.beat = static_cast<float>(t) / k.beatUs;
        if (_seen.last >= 0) {
            s.grade    = _seen.grade[_seen.last];
            s.gradeAge = _seen.stop != kNoStop ? 9 : (t > _seen.lastAt ? t - _seen.lastAt : 0) / 1e6f;   // an old verdict must not stand there too
        }
        if (_game == kBeatCheck) {
            for (int i = 0; i <= _seen.last; ++i) s.taps |= 1 << i;
            drawTune(c, s);
            return;
        }
        const int32_t from = _seen.stage ? k.stageUs : 0, to = _seen.stage ? playedUs(k) : lessonEndUs(k);
        s.progress = t < to ? static_cast<float>(t - from) / (to - from) : 1.0f;
        s.itemX    = -100;
        if (_seen.stage && t < k.mainUs - 200000) {   // prelude: nothing served yet
            s.banner = t < k.stageUs + k.beatUs + 1800000;
            drawGame(c, s, _game);
            return;
        }
        if (_game == kGameKanpai) { kanpaiState(s, k, t); drawKanpai(c, s); drawWait(c); return; }
        int cur = -1, demo = -1;   // the latest one of each whose item has come in
        for (int i = 0; i < k.n && k.notes[i].cueUs - 200000 <= t; ++i) cur = i;
        for (int i = 0; i < k.nDemos && k.demos[i].cueUs - 200000 <= t; ++i) demo = i;
        if (cur < 0 && demo < 0) { drawGame(c, s, _game); return; }
        const bool remix = _game == kGameRemix;
        const int  game  = remix ? gameOf(k.notes[cur]) : _game;
        if (remix) {
            bandState(s, k, t);
            if (s.drink >= 0) { drawDrink(c, s); return; }
            s.party = s.mood == 2;   // confetti over every game
            s.mood  = 0;
        }
        const bool  showing = demo >= 0 && (cur < 0 || k.demos[demo].cueUs > k.notes[cur].cueUs);
        const Note* list    = showing ? k.demos : k.notes;
        const int   lastI   = showing ? demo : cur;
        int firstI = lastI;
        while (firstI > 0 && list[firstI - 1].cueUs == list[lastI].cueUs) --firstI;
        const Note& n = list[lastI];

        s.kind   = n.type == 'W' || n.type == 'S' ? 2 : 1;
        s.lesson = _seen.stage ? 0 : showing ? 1 : 2;
        s.phrase = static_cast<float>(t - n.cueUs) / k.beatUs;
        const int32_t in = t - (n.cueUs - 200000);
        s.itemX = in < 200000 ? 88 - 168 * (1 - in / 200000.0f) : 88;
        for (int i = 0; i < k.nCalls && k.calls[i].us <= t; ++i) {
            if (k.calls[i].word >= 10) continue;   // not something the cook says
            s.word    = k.calls[i].word;
            s.wordAge = (t - k.calls[i].us) / 1e6f;
        }
        if (showing) {   // the cook does it himself, exactly on the beat
            s.gradeAge = 9;
            for (int i = firstI; i <= lastI; ++i) if (t >= list[i].hitUs) { s.grade = kGood; s.gradeAge = (t - list[i].hitUs) / 1e6f; }
        }
        if (game == kGameBeer) beerState(s, list, firstI, showing, t);
        else if (game == kGameTaiko) taikoState(s, list, firstI, lastI, showing, t);
        else if (game == kGameYakitori && (showing || (_seen.last >= firstI && _seen.last <= lastI))) {
            const int32_t age = static_cast<int32_t>(s.gradeAge * 1e6f);
            const bool    any = !showing || t >= list[firstI].hitUs;
            if (any) {
                s.cook = s.grade == kMiss ? 3 : s.grade >= kEarly ? 2 : 1;
                if (s.grade != kMiss && age < 240000) s.flip = age / 240000.0f;
            }
        }
        drawGame(c, s, game);
        if (remix) drawFestival(c, s);
        drawWait(c);
    }

    /// The song stands still: say what the button should do.
    void drawWait(ui::Canvas& c) const {
        if (_seen.stop == kNoStop) return;
        drawStop(c, _seen.stop == kStopPress && _game == kGameBeer ? 2 : _seen.stop == kStopPress ? 1 : _seen.stop == kStopRelease ? 3 : 4,
                 _game == kGameBeer ? 116 : 64, (millis() % 1000) / 1000.0f);
    }

    void kanpaiState(SceneState& s, const Track& k, int32_t t) const {
        const int first = _seen.stage ? k.practice : 0;
        s.lesson = _seen.stage ? 0 : 2;
        s.open   = t < k.notes[first].hitUs - k.beatUs * 3 - k.beatUs / 2;
        if (s.open) { s.grade = kGood; s.gradeAge = (t - _seen.freeAt) / 1e6f; }
        bandState(s, k, t);
    }

    /// What the song itself tells: the beat, the claps, the view, the mood, the ending.
    void bandState(SceneState& s, const Track& k, int32_t t) const {
        int32_t beatAt = -1;
        for (int i = 0, b = 0; i < k.nCalls; ++i) {
            const Call& call = k.calls[i];
            if (call.us > t) {   // the tempo moves, so the beats come from the song
                if (call.word < 15 || call.word >= 40) continue;
                if (beatAt >= 0) s.beat = b - 1 + static_cast<float>(t - beatAt) / (call.us - beatAt);
                break;
            }
            const float age = (t - call.us) / 1e6f;
            if (call.word == 42) {
                s.drink = static_cast<float>(t - call.us) / k.beatUs;
            } else if (call.word >= 40) {
                s.shout = age < 1.7f ? call.word - 39 : 0;
            } else if (call.word >= 15) {
                beatAt   = call.us;
                s.listen = call.word == 15 ? 0 : call.word - 16;
                ++b;
            } else if (call.word == 10) {
                s.away    = age < 1.2f ? age / 1.2f : 1.0f;
                s.awayAge = age;
            } else if (call.word == 11) {
                s.away = age < 0.6f ? 1.0f - age / 0.6f : 0.0f;
                s.awayAge += 9;
            } else {
                s.mood    = call.word == 12 ? 1 : call.word == 13 ? 2 : 0;
                s.moodAge = age;
            }
        }
    }

    void taikoState(SceneState& s, const Note* list, int first, int last, bool showing, int32_t t) const {
        const int32_t in    = t - list[first].cueUs;
        const int32_t reply = list[first].hitUs - list[first].cueUs;   // four beats: every rhythm starts on the first
        const int32_t half  = reply / 8, bar = half * 8;
        s.mine = in >= reply - half / 2;
        s.sweep = static_cast<float>(in - reply) / half;
        s.slot = in < 0 ? -1 : in < bar ? in / half : in < reply + bar ? (in - reply) / half : -1;
        for (int i = first; i <= last; ++i) {
            const int bit = 1 << ((list[i].hitUs - list[i].cueUs - reply + half / 2) / half);
            if (t >= list[i].hitUs - reply) s.heard |= bit;
            const Grade g = showing ? (t >= list[i].hitUs ? kPerfect : kNone) : _seen.grade[i];
            if (g == kPerfect || g == kGood) s.hitOk |= bit;
            else if (g != kNone) s.hitBad |= bit;
        }
    }

    void beerState(SceneState& s, const Note* list, int i, bool showing, int32_t t) const {
        const int32_t full = list[i + 1].hitUs - list[i].hitUs;
        if (showing) {
            if (t < list[i].hitUs) return;
            s.pouring = t < list[i + 1].hitUs;
            s.level   = s.pouring ? static_cast<float>(t - list[i].hitUs) / full : 1.0f;
            return;
        }
        const Grade on = _seen.grade[i], off = _seen.grade[i + 1];
        if (on == kNone || on == kMiss) return;
        s.pouring = off == kNone;
        s.level   = static_cast<float>((s.pouring ? t : _seen.at[i + 1]) - _seen.at[i]) / full;
        if (s.pouring && s.level > 1) s.level = 1;
        if (off == kPerfect || off == kGood) s.level = 1;
        if (off == kEarly && s.level > 0.85f) s.level = 0.85f;
        if (off == kLate || off == kMiss) s.level = 1.15f;
    }

    void drawResult(ui::Canvas& c) {
        const char* say = _score >= 80 && _bad <= 2 ? "へい、おみごと！" : _score >= 55 ? "へい、おまち！" : "修行が足りん！";
        c.textAt(120, 16, say, th::kAccent, &ja::f24);
        c.textf(66, 60, th::kText, &fonts::Font6, middle_center, "%d", _score);
        c.textAt(66, 93, _bad == 0 ? "ノーミス！" : _newBest ? "ベスト更新！" : "点", _bad == 0 || _newBest ? th::kOk : th::kDim, &ja::f14);
        row(c, 46, "うまい", _perfect, th::kAccent);
        row(c, 66, "よし", _good, th::kOk);
        row(c, 86, "ミス", _bad, th::kErr);
        c.textf(6, 111, th::kDim, &ja::f12, middle_left, "%s  ベスト %ld点", track().title, static_cast<long>(_best[_game]));
        c.textAt(6, 127, "A:もう一回  B:ゲームを選ぶ", th::kText, &ja::f12, middle_left);
    }
    static void row(ui::Canvas& c, int y, const char* name, int v, uint16_t col) {
        c.textAt(134, y, name, col, &ja::f16, middle_left);
        c.textf(228, y, th::kText, &ja::f16, middle_right, "%d", v);
    }

    int16_t*          _silence = nullptr;
    int16_t*          _song = nullptr;   // the current song, unpacked into PSRAM
    int16_t*          _pour = nullptr;
    SemaphoreHandle_t _lock = nullptr;
    TaskHandle_t      _task = nullptr;
    Run      _run, _seen;
    Follow   _before;           // timing before the beat check
    int32_t  _best[kGames] = {-1, -1, -1, -1, -1};
    int      _game = kBeatCheck, _cursor = 0;
    int      _perfect = 0, _good = 0, _bad = 0, _score = 0;
    uint32_t _ignoreUntil = 0, _printedAt = 0, _checkUntil = 0;
    uint8_t  _volume = 60;
    uint32_t _turnedAt = 0;
    View     _view = View::Title;
    bool     _ok = false, _newBest = false, _unsaved = false, _checked = false;
};

SD_REGISTER_APP(GameApp, kInfo)

}  // namespace
}  // namespace sd
