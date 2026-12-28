// -----------------------------------------------------------------------------
//  YakitoriBeat: a one-button rhythm game for the M5Stack StickS3. Derived from StickDriver (MIT, Copyright (c) 2026 Seyit
//  Zor); the radio, the web console and the other apps are removed.
// -----------------------------------------------------------------------------
#include <M5Unified.h>

#include "core/AppManager.h"
#include "core/AppRegistry.h"
#include "core/Log.h"
#include "core/Version.h"
#include "services/ServiceHub.h"
#include "services/SystemSettings.h"
#include "ui/Theme.h"

namespace {
constexpr const char* kHomeApp = "yakitori";

/// Shortest time the boot screen stays up, so the mark can be read when the
/// services start quickly. Tune it on the device.
constexpr uint32_t kSplashMinMs = 700;

constexpr const char* kSerialMark = "\nYakitoriBeat ";

/// Draws the boot screen.
void drawSplash() {
    using namespace sd::ui::theme;
    auto& d = M5.Display;
    d.setRotation(1);
    d.fillScreen(kBg);
    d.setFont(&fonts::Font0);
    d.setTextDatum(middle_center);
    d.setTextColor(kAccent);
    d.setTextSize(3);
    d.drawString("IZAKAYA", d.width() / 2, d.height() / 2);
    d.setTextSize(1);
    d.setTextDatum(top_left);
}
}  // namespace

void setup() {
    auto cfg = M5.config();
    cfg.serial_baudrate = 115200;
    cfg.clear_display   = true;
    cfg.internal_imu    = true;
    // Keep these true. M5.begin() then sets the I2S pins and the ES8311
    // power-up callback but starts nothing. With false, a later Speaker.begin()
    // has no pins and fails silently. ServiceHub still claims power on demand
    // for Cap::Speaker and Cap::Mic.
    cfg.internal_spk    = true;
    cfg.internal_mic    = true;
    cfg.output_power    = false;  // PowerService refcounts EXT_5V
    // Never wait for a PC that is not reading: the whole log fits the buffer.
    Serial.setTxBufferSize(4096);
    M5.begin(cfg);
    Serial.setTxTimeoutMs(0);
    drawSplash();
    const uint32_t splashAt = millis();
    Serial.print(kSerialMark);
    Serial.printf("v%s\n\n", sd::kVersion);

    SD_LOGI("boot", "YakitoriBeat up: %d apps registered",
            static_cast<int>(sd::AppRegistry::instance().count()));

    sd::services().begin();
    // An older StickDriver install may have left the silence switch on in NVS.
    if (sd::systemSettings().libraryMode()) sd::systemSettings().setLibraryMode(false);

    // Call this after services().begin(), which loads SystemSettings. Until
    // then the panel runs at the brightness M5Unified set.
    M5.Display.setBrightness(sd::systemSettings().brightness());

    while (millis() - splashAt < kSplashMinMs) delay(10);

    if (!sd::apps().begin(kHomeApp)) {
        M5.Display.setRotation(1);
        M5.Display.fillScreen(TFT_BLACK);
        M5.Display.setTextColor(TFT_RED);
        M5.Display.setFont(&fonts::Font2);
        M5.Display.setCursor(4, 20);
        M5.Display.print("boot failed");
        while (true) delay(1000);
    }
}

void loop() { sd::apps().loop(); }
