#include "services/TapSampler.h"

#include "mathx/TapStats.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_timer.h>

#include <atomic>

namespace sd {
namespace {
constexpr gpio_num_t kPinA = GPIO_NUM_11, kPinB = GPIO_NUM_12;   // active low
QueueHandle_t         g_queue = nullptr;
std::atomic<uint32_t> g_maxGap{0};
std::atomic<bool>     g_resetGap{true};

void task(void*) {
    PressEdge   a, b;
    ReleaseEdge ra;
    int64_t    last = esp_timer_get_time();
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&wake, 1);
        const int64_t now = esp_timer_get_time();
        const bool    da  = gpio_get_level(kPinA) == 0;
        const bool    db  = gpio_get_level(kPinB) == 0;
        if (g_resetGap.exchange(false)) g_maxGap = 0;
        else if (now - last > g_maxGap) g_maxGap = static_cast<uint32_t>(now - last);
        last = now;
        const bool pa = a.sample(da);
        if (pa) { const TapPress p{now, 'A', false}; xQueueSend(g_queue, &p, 0); }
        if (ra.sample(da, pa, now)) { const TapPress p{ra.since, 'A', true}; xQueueSend(g_queue, &p, 0); }
        if (b.sample(db)) { const TapPress p{now, 'B', false}; xQueueSend(g_queue, &p, 0); }
    }
}
}  // namespace

static_assert(configTICK_RATE_HZ == 1000, "the 1 ms sampling needs a 1 kHz tick");

bool TapSampler::begin() {
    if (g_queue) return true;
    g_queue = xQueueCreate(32, sizeof(TapPress));
    return g_queue && xTaskCreatePinnedToCore(task, "taps", 3072, nullptr, 20, nullptr, 0) == pdPASS;
}
bool TapSampler::next(TapPress& out) { return g_queue && xQueueReceive(g_queue, &out, 0) == pdTRUE; }
void TapSampler::clear() { if (g_queue) xQueueReset(g_queue); g_resetGap = true; }
uint32_t TapSampler::maxGapUs() { return g_maxGap; }

}  // namespace sd
