# Third-party notices

This repository contains the author's own firmware, web interface, tests and
hardware design, plus the third-party components listed below. Each component
remains under its own license. The repository license does not replace those
licenses.

## Runtime libraries

Resolved automatically by PlatformIO from `platformio.ini`; they are not stored
in this repository.

| Component | Version | License | Source |
| --- | --- | --- | --- |
| TinyGPSPlus | 1.1.0 | LGPL-2.1 | <https://github.com/mikalhart/TinyGPSPlus> |
| arduinoWebSockets | 2.7.2 | LGPL-2.1 | <https://github.com/Links2004/arduinoWebSockets> |
| ESP8266 Arduino core (`platform-espressif8266` 4.2.1) | 3.1.x | LGPL-2.1 | <https://github.com/esp8266/Arduino> |

TinyGPSPlus is used for NMEA parsing and is linked into the firmware. The
LGPL permits rebuilding the firmware with a modified version of the library;
the PlatformIO project files needed for that are part of this repository.

## Front end

The web interface uses no third-party JavaScript runtime, CSS framework,
web font or CDN. Icons and the app icon are the author's own graphics or are
generated from them.

## Hardware design

The enclosure STL files and the wiring diagram in `hardware/` are the author's
own work. The ESP-12E, HT7833 regulator, GPS receiver and passive components
are standard commercial parts; their names and pin functions are used only for
identification.

## Test and build tooling

PlatformIO, Node.js and Python are used as development tools and are not
redistributed here.

## License texts

The complete LGPL-2.1 text is in [licenses/LGPL-2.1.txt](licenses/LGPL-2.1.txt). The license
notices in the respective upstream repositories are authoritative.
