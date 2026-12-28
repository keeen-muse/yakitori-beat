#pragma once
// -----------------------------------------------------------------------------
//  Reads buttons A and B every millisecond in its own task on core 0, apart
//  from drawing (loopTask, core 1), and stamps each press with esp_timer time.
// -----------------------------------------------------------------------------
#include <cstdint>

namespace sd {

struct TapPress {
    int64_t us;
    char    btn;   ///< 'A' or 'B'
    bool    up;    ///< true when the button was let go
};

class TapSampler {
public:
    static bool begin();
    /// Pops the oldest press.
    static bool next(TapPress& out);
    /// Drops waiting presses and restarts the gap measurement.
    static void clear();
    /// Longest time between two reads since clear(): the worst timestamp error.
    static uint32_t maxGapUs();
};

}  // namespace sd
