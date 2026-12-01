# Lesson-8
Lesson 8 Homework Serene Ng

## ADE644 Lesson 8: M5StickS3 SoftAP Provisioning + Sinric Pro Cloud Elements

### Demo Video (Student Submission)
* **Student Name:** Serene Ng Shy Hooi
* **Video Link:** https://youtu.be/xp5UbCGaGEo

| Part | Content |
|---|---|
| 1 | Introduction & hardware |
| 2 | SoftAP provisioning demo (BtnA reset → `M5StickS3-Setup` → `192.168.4.1`) |
| 3 | Cloud-to-Edge control (Sinric Pro Power / Toggle / Brightness → device) |
| 4 | Edge-to-Cloud physical sync (BtnA press → dashboard updates) |
| 5 | Executive business pitch |

---

### Overview

An M5StickS3 (ESP32-S3-PICO-1-N8R8) works as a cloud-controlled display:

- **SoftAP provisioning (WiFiManager):** no Wi-Fi credentials are written into the firmware. On first boot, or when BtnA is held during boot, the device opens the `M5StickS3-Setup` access point and a captive portal at `192.168.4.1`. The credentials are stored in NVS.
- **Sinric Pro Cloud Elements:** a custom device with three controls:
  - **Power** (`PowerStateController`) turns the LCD on or off.
  - **Toggle** (`toggleInstance1`) also turns the LCD on or off.
  - **Range** (`rangeInstance1`) sets LCD brightness from 0–100 %. A standard `BrightnessController` handler is also included.
- **Bidirectional state:** pressing BtnA toggles the screen locally and reports the new state to the cloud with `sendPowerStateEvent()` and `sendToggleStateEvent()`, so the dashboard always matches the device.

### Repository layout

```
platformio.ini               Build configuration (pioarduino / Arduino-ESP32 core 3.x+)
src/main.cpp                 Firmware (sanitised: no real keys)
include/secrets.example.h    Template for Sinric Pro credentials
include/mbedtls_hmac_shim.h  mbedTLS HMAC compatibility shim (force-included via platformio.ini)
REFLECTION.md                Strategic reflection (4 questions)
```

### Build & flash

1. Copy `include/secrets.example.h` to `include/secrets.h` and fill in your Sinric Pro `APP_KEY`, `APP_SECRET` and `DEVICE_ID`. `secrets.h` is git-ignored.
2. In **PowerShell** (pioarduino does not support Git Bash/MSYS), run:
   ```powershell
   pio run -e m5stack-s3 -t upload -t monitor
   ```
3. On first boot, connect to `M5StickS3-Setup`, open `http://192.168.4.1`, choose a **2.4 GHz** network and click Save.
4. The LCD shows **"Sinric: ONLINE"** with the SSID, IP address and brightness.

### Troubleshooting notes (lessons learned)

| Symptom | Cause | Fix |
|---|---|---|
| `std::variant` / `mbedtls/build_info.h` compile errors | SinricPro 5.x needs Arduino-ESP32 core 3.x+; the default `espressif32 @ 6.x` platform ships core 2.x | Use the pioarduino platform (see `platformio.ini`) |
| Project not recognised by PlatformIO | Config file misspelled / sources not in `src/` | File must be `platformio.ini`, code must be in `src/` |
| Screen turns off right after "Turn On" | A Sinric Pro **schedule** (`clientId: scheduler`) was sending Power OFF | Delete/disable the schedule in the Sinric Pro portal |
| `E BOD: Brownout detector was triggered` | Not enough USB power during the Wi-Fi peak | Use a better USB-C cable or port directly on the PC |
| `ssl_client ... Certificate verification was skipped` | Logged by the SinricPro library, which connects without verifying the certificate | Not a problem; the connection still succeeds |
