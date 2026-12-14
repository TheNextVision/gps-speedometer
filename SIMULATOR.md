# Standalone iPhone simulator

The hardware UI (`include/html_code.h`) and stateful model (`tools/preview.js`)
are the build inputs. There is no manually maintained UI copy. Firmware and
the ESP HTTP/WebSocket handlers remain unchanged. The simulator compiles the
socket constructor to a local `SimulatorSocket`; its CSP also blocks all
page-initiated network connections. OTA controls only change simulated state.

## Build and publish

Requires Python with Pillow. Run `python tools/build_simulator.py`, then
`python tools/publish_simulator.py` with the existing Git credential helper.
Only the ten allowlisted files in `simulator-dist/` are published to the
orphan `simulator-pages` branch. No firmware, photos, credentials or project
sources are included. Publication checks repository privacy and refuses to
replace unrelated Pages configuration. It never changes repository visibility.

The content-derived release version covers every offline asset and worker
source. Installation downloads every asset successfully before activation.
Failed updates leave the old worker active. Cached navigation starts directly
in the simulator, including at the repository subpath. “Offline bereit” follows
an explicit completeness check of the controlling worker's cache.

Demo state, records and default language use stable localStorage keys across
releases. Removing Safari website data removes these settings. iOS can evict
website storage; opening online again restores the offline package.

## Install on iPhone

1. Open https://thenextvision.github.io/Speedometer_GPS/ in Safari online.
2. Wait for **Offline bereit · GPS Simulator**.
3. Share → Add to Home Screen → Add.
4. Open the icon once online and verify **Offline bereit** there too.
5. Close the app, enable airplane mode and launch the icon again.

## Validation

`node test/host/test_quality_ui.cjs .` and
`node test/host/test_reconnect.cjs .` exercise UI commands, GPS qualification,
history, named record CRUD, simulated OTA, language, reconnect and restarts.
`pio run -e speedometer` verifies the unchanged firmware builds.

`node test/host/test_simulator_pwa.cjs` uses Playwright and installed Edge
(set `PLAYWRIGHT_MODULE` to a bundled Playwright module path if necessary).
Serve `simulator-dist` at localhost:8007 first. It tests a 390×844 touch viewport,
complete cache, offline reload, persistent settings/history, resumed simulation,
no real WebSockets, failed and successful worker updates, and overflow.
Set `SIMULATOR_URL` to the deployed HTTPS URL to test the published app;
local file update tests are skipped in this mode.

Still requires a real iPhone: Safari Home Screen installation and icon,
standalone cold launch in airplane mode after terminating the app, background
and lock-screen resume, and a deployed version update preserving records and
settings. Desktop mobile emulation does not verify these iOS behaviors.

Verified 2026-10-29: both existing JavaScript suites passed, firmware build
passed (39,292 bytes RAM / 512,987 bytes flash), local offline/update tests
passed, and the published HTTPS app passed the mobile/offline browser tests.
All ten published files matched the local build byte for byte. GitHub Pages
reported `built`; the source repository remained private. The existing account
site and Lightsaber project were not modified.
