# OTA updates

Uploads are performed manually by the device owner. Preparing or building a change does not authorize an upload.

1. Flash the firmware over USB once using the `speedometer` environment.
2. Connect your computer to the speedometer's Wi-Fi.
3. Open diagnostics in the web app. Enter the OTA password from your local
   secrets file, then enable OTA.
4. Set the same password for the upload in the current terminal and run:

```sh
set THENEXTVISION_OTA_PASSWORD=<ota-password>      # Windows CMD
export THENEXTVISION_OTA_PASSWORD=<ota-password>   # bash
pio run -e speedometer_ota -t upload
```

The OTA environment uses `192.168.4.1`. The upload password comes from
`THENEXTVISION_OTA_PASSWORD`; `platformio.ini` contains no credential. Passwords
must contain 8–64 visible ASCII characters without spaces. See
[Configuration](docs/configuration.md).

OTA is available for five minutes after activation and can be disabled early in diagnostics. An update already in progress may finish. OTA is disabled again after reboot.

Measurement pauses during transfer. Restart clears temporary runs; persistent records survive a normal firmware update with the same flash layout. Do not use filesystem uploads.

Use stable power and remain within Wi-Fi range. No internet is needed. Allow PlatformIO/Python through the computer's firewall for the ESP's return connection. OTA password authentication does not encrypt the transfer; use a trusted device network.
