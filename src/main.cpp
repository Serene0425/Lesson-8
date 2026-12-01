#define ENABLE_DEBUG
// #define DEBUG_ESP_PORT Serial   // uncomment to print raw SinricPro messages (verbose)

#include <Arduino.h>
#include <WiFi.h>
#include <M5Unified.h>
#include <WiFiManager.h>

#include <SinricPro.h>
#include <SinricProDevice.h>
#include <Capabilities/PowerStateController.h>
#include <Capabilities/ToggleController.h>
#include <Capabilities/RangeController.h>
#include <Capabilities/BrightnessController.h>

// ====================================================================
// Sinric Pro Credentials & Custom Device ID
// ====================================================================
// Real values live in include/secrets.h (git-ignored).
// See include/secrets.example.h for the template.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#define APP_KEY          "YOUR-APP-KEY"
#define APP_SECRET       "YOUR-APP-SECRET"
#define DEVICE_ID        "YOUR-DEVICE-ID"
#endif

// Element Instance IDs from your Sinric Pro Elements configuration
#define TOGGLE_INSTANCE  "toggleInstance1"
#define RANGE_INSTANCE   "rangeInstance1"

// SoftAP Network Name broadcast during Wi-Fi setup
#define AP_SSID          "M5StickS3-Setup"

class M5ScreenDevice : public SinricProDevice,
                       public PowerStateController<M5ScreenDevice>,
                       public ToggleController<M5ScreenDevice>,
                       public RangeController<M5ScreenDevice>,
                       public BrightnessController<M5ScreenDevice> {
    friend class PowerStateController<M5ScreenDevice>;
    friend class ToggleController<M5ScreenDevice>;
    friend class RangeController<M5ScreenDevice>;
    friend class BrightnessController<M5ScreenDevice>;
public:
    M5ScreenDevice(const String &deviceId) : SinricProDevice(deviceId) {}
};

void applyBrightnessPercent(int percent);

M5ScreenDevice *myDevice = nullptr;
bool isScreenOn = true;
bool isSinricConnected = false;
uint8_t screenBrightness = 128; // Range: 0-255

void drawStatusScreen() {
    M5.Display.fillScreen(TFT_BLACK);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(10, 12);
    if (isSinricConnected) {
        M5.Display.setTextColor(TFT_GREEN, TFT_BLACK);
        M5.Display.println("Sinric: ONLINE");
    } else {
        M5.Display.setTextColor(TFT_ORANGE, TFT_BLACK);
        M5.Display.println("Sinric: WAIT..");
    }

    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.setTextSize(1);
    M5.Display.setCursor(10, 45);
    M5.Display.printf("WiFi: %s\n", WiFi.SSID().c_str());
    M5.Display.setCursor(10, 65);
    M5.Display.printf("IP:   %s\n", WiFi.localIP().toString().c_str());
    M5.Display.setCursor(10, 88);
    M5.Display.printf("Brightness: %d%%\n", map(screenBrightness, 0, 255, 0, 100));
    M5.Display.setCursor(10, 112);
    M5.Display.println("[BtnA] Toggle Screen");
}

void setScreenPower(bool turnOn) {
    isScreenOn = turnOn;
    if (isScreenOn) {
        M5.Display.wakeup();
        M5.Display.setBrightness(screenBrightness > 0 ? screenBrightness : 128);
        drawStatusScreen();
    } else {
        M5.Display.setBrightness(0);
        M5.Display.sleep();
    }
}

// 1. Power Element Callback
bool onPowerState(const String &deviceId, bool &state) {
    Serial.printf("[Elements] Power -> %s\r\n", state ? "ON" : "OFF");
    setScreenPower(state);
    return true;
}

// 2. Toggle Element Callback
bool onToggleState(const String &deviceId, const String &instance, bool &state) {
    Serial.printf("[Elements] Toggle (%s) -> %s\r\n", instance.c_str(), state ? "ON" : "OFF");
    if (instance == TOGGLE_INSTANCE) {
        setScreenPower(state);
    }
    return true;
}

// 3. Range / Slider Element Callback (Brightness Control: 0-100)
bool onRangeValue(const String &deviceId, const String &instance, int &rangeValue) {
    Serial.printf("[Elements] Range (%s) -> %d\r\n", instance.c_str(), rangeValue);
    if (instance == RANGE_INSTANCE) {
        applyBrightnessPercent(rangeValue);
    }
    return true;
}

// Apply a 0-100 % brightness value to the LCD backlight
void applyBrightnessPercent(int percent) {
    screenBrightness = map(constrain(percent, 0, 100), 0, 100, 0, 255);
    if (isScreenOn) {
        M5.Display.setBrightness(screenBrightness);
        drawStatusScreen();
    }
}

// 4. Standard Brightness capability (used when the device type has a "Brightness" control)
bool onBrightness(const String &deviceId, int &brightness) {
    Serial.printf("[Elements] Brightness -> %d%%\r\n", brightness);
    applyBrightnessPercent(brightness);
    return true;
}

bool onAdjustBrightness(const String &deviceId, int &brightnessDelta) {
    int current = map(screenBrightness, 0, 255, 0, 100);
    brightnessDelta = constrain(current + brightnessDelta, 0, 100);
    Serial.printf("[Elements] Adjust Brightness -> %d%%\r\n", brightnessDelta);
    applyBrightnessPercent(brightnessDelta);
    return true;
}

// Displayed on LCD when device enters SoftAP Provisioning Mode
void configModeCallback(WiFiManager *myWiFiManager) {
    Serial.println("[WiFiManager] Entered SoftAP mode: " + myWiFiManager->getConfigPortalSSID());
    M5.Display.fillScreen(TFT_NAVY);
    M5.Display.setTextColor(TFT_YELLOW, TFT_NAVY);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(10, 15);
    M5.Display.println("Wi-Fi Setup");

    M5.Display.setTextColor(TFT_WHITE, TFT_NAVY);
    M5.Display.setTextSize(1);
    M5.Display.setCursor(10, 50);
    M5.Display.println("1. Connect phone/PC to AP:");
    M5.Display.setCursor(10, 68);
    M5.Display.printf("   %s\n", myWiFiManager->getConfigPortalSSID().c_str());
    M5.Display.setCursor(10, 92);
    M5.Display.println("2. Open 192.168.4.1");
}

void setupWiFiWithSoftAP() {
    WiFi.mode(WIFI_STA);
    WiFiManager wm;
    wm.setAPCallback(configModeCallback);

    // Hold BtnA during boot to wipe saved Wi-Fi credentials
    M5.update();
    if (M5.BtnA.isPressed()) {
        Serial.println("[WiFiManager] Resetting saved Wi-Fi credentials...");
        M5.Display.fillScreen(TFT_BLACK);
        M5.Display.setCursor(10, 50);
        M5.Display.println("Resetting Wi-Fi settings...");
        wm.resetSettings();
        delay(1000);
    }

    if (!wm.autoConnect(AP_SSID)) {
        Serial.println("[WiFiManager] Failed to connect, restarting...");
        delay(2000);
        ESP.restart();
    }
    Serial.println("[WiFi] Connected! IP: " + WiFi.localIP().toString());
}

void setupSinricPro() {
    M5ScreenDevice &device = SinricPro[DEVICE_ID];
    myDevice = &device;

    myDevice->onPowerState(onPowerState);
    myDevice->onToggleState(TOGGLE_INSTANCE, onToggleState);
    myDevice->onRangeValue(RANGE_INSTANCE, onRangeValue);
    myDevice->onBrightness(onBrightness);
    myDevice->onAdjustBrightness(onAdjustBrightness);

    SinricPro.onConnected([]() {
        isSinricConnected = true;
        Serial.println("[SinricPro] CONNECTED TO CLOUD!");
        if (isScreenOn) drawStatusScreen();
    });
    SinricPro.onDisconnected([]() {
        isSinricConnected = false;
        Serial.println("[SinricPro] DISCONNECTED!");
        if (isScreenOn) drawStatusScreen();
    });

    SinricPro.begin(APP_KEY, APP_SECRET);
}

void setup() {
    Serial.begin(115200);
    delay(1500); // Allow USB-CDC Serial Monitor to attach
    Serial.println("\n[BOOT] Starting M5StickS3 SinricPro...");

    auto cfg = M5.config();
    M5.begin(cfg);

    M5.Display.setRotation(1);
    M5.Display.setBrightness(screenBrightness);
    M5.Display.fillScreen(TFT_BLACK);
    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.setTextSize(1);
    M5.Display.setCursor(10, 55);
    M5.Display.println("Connecting to Wi-Fi...");

    setupWiFiWithSoftAP();
    setupSinricPro();
    setScreenPower(true);
}

void loop() {
    M5.update();
    SinricPro.handle();

    // Sync local physical button press back to Sinric Pro Elements
    if (M5.BtnA.wasPressed()) {
        setScreenPower(!isScreenOn);
        if (myDevice != nullptr) {
            myDevice->sendPowerStateEvent(isScreenOn);
            myDevice->sendToggleStateEvent(TOGGLE_INSTANCE, isScreenOn);
        }
    }
}