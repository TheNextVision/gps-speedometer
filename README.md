# RC GPS Speedometer

<img src="assets/photos/speedometer.png" alt="RC GPS speedometer enclosure with OFF and ON switch labels" width="640">

A standalone GPS speedometer for RC vehicles, built with an ESP8266 and PlatformIO. Connect your phone to the device's Wi-Fi to view live speed, capture runs and save named records. No internet connection is required.

- Live speed, qualified maximum and observed peak for each run.
- GPS quality details, receiver diagnostics and estimated battery level.
- Up to 20 persistent records; temporary run history stays in RAM.
- German and English interface with a persistent device language setting.
- Mobile layout, iPhone Home Screen icon and automatic reconnection.
- USB flashing, optional OTA updates and a local browser simulator.

## App preview

Mobile browser screenshots with simulated GPS data and example records. These show the local simulator, not measurements from a real vehicle.

The app has two views: the main page combines live speed, run history and records; diagnostics shows GPS reception and device settings.

| Main page — live speed, runs and records | Diagnostics |
| --- | --- |
| <img src="assets/screenshots/app-main.jpg" alt="Complete main page with live speed, run history and records" width="320"> | <img src="assets/screenshots/app-diagnostics.jpg" alt="Complete diagnostics page with receiver data and device settings" width="320"> |

## Build and connect

Open this folder in VS Code with the PlatformIO IDE extension, or use the PlatformIO CLI:

```sh
pio run -e speedometer
pio run -e speedometer -t upload
pio device monitor
```

The default environment targets a bare ESP-12E. The ESP8266 platform and library versions are pinned in `platformio.ini`. The serial monitor and GPS UART use 115200 baud. See [Hardware](HARDWARE.md) before wiring.

Connect to **GPS-Speedometer** with the access-point password from your local secrets file
(see [Configuration](docs/configuration.md)) and open [the device page](http://192.168.4.1/startseite).
The SSID and password are generated per device and are not stored in this repository.
HTTP uses port 80 and WebSocket updates use port 81. The page and icon are embedded in firmware; no filesystem upload is needed.

In Safari, use **Share → Add to Home Screen** for the app view. The DE / EN switch changes the current page language; diagnostics lets you save the device default.

## Runs and records

Saving a run captures its peaks and immediately starts a new run. Temporary history is lost when the ESP restarts. Qualified runs can be saved as named records with an optional vehicle and date. Records survive normal restarts and firmware updates with the same flash layout.

The qualified maximum must pass the checks in `include/GpsMeasurement.h`. UBX NAV-PVT uses a valid fix, at least six satellites and speed accuracy of at most 0.5 m/s. NMEA fallback requires matching, checksum-valid RMC/GGA epochs, at least six satellites, HDOP at most 2.0 and data no older than 500 ms. Once UBX has been received, its loss does not enable weaker record acceptance. The observed peak can include valid fixes that fail these quality limits and cannot be saved as a record by itself.

The 0–100 quality score is a heuristic, not a confidence percentage or accuracy guarantee. Diagnostics reports received data rates; the configured 10 Hz value is an assumption and does not configure the receiver. Enable NAV-PVT on the receiver separately to obtain speed accuracy data.

Records use EEPROM emulation with format and CRC checks. Unreadable storage is never formatted automatically; explicit initialization in diagnostics erases its record contents. Flash writes are not protected against power loss.

## Browser preview

```sh
python tools/preview.py --port 8001
```

Open [the local preview](http://127.0.0.1:8001/startseite). It reads `include/html_code.h` directly and simulates GPS quality, Wi-Fi loss and device restarts. Preview records use browser local storage, independently of the real device. Stop with Ctrl+C.

## Development

- `src/` — firmware and network handlers.
- `include/` — measurement logic, storage, battery monitoring and embedded web assets.
- `hardware/enclosure/` — printable body and lid STL files.
- `tools/` — browser simulator and icon header generator.
- `test/host/` — hardware-independent C++ and JavaScript regression tests.
- `assets/icons/apple-touch-icon.png` — active app icon. After editing it, run `python tools/generate_icon_header.py` and update the icon URL version in `include/html_code.h`.

Run the JavaScript checks with Node.js:

```sh
node test/host/test_quality_ui.cjs .
node test/host/test_reconnect.cjs .
```

Each `test/host/test_*.cpp` is a standalone host test. For example, with a C++11 compiler:

```sh
g++ -std=c++11 -Wall -Wextra -pedantic -I include -I test/host/arduino_stub test/host/test_battery.cpp -o battery-test
./battery-test
```

See [Hardware](HARDWARE.md) for wiring and battery calibration, and [OTA updates](OTA.md) for wireless flashing. Battery calibration and the percentage curve still need validation against the actual cell under load.

The NMEA stream test additionally uses TinyGPSPlus downloaded by `pio run`:

```sh
g++ -std=c++11 -DARDUINO=10805 -I include -I test/host/arduino_stub -I .pio/libdeps/speedometer/TinyGPSPlus/src test/host/test_nmea_stream.cpp .pio/libdeps/speedometer/TinyGPSPlus/src/TinyGPS++.cpp -o nmea-test
./nmea-test
```




