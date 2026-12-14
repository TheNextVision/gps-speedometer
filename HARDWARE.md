# Hardware

<img src="assets/photos/speedometer-with-battery.png" alt="RC GPS speedometer connected to its LiPo battery" width="640">

The current setup uses a bare ESP-12E powered from a 1S LiPo through an HT7833 3.3 V regulator. The GPS module is powered from the battery. Verify that the specific GPS board accepts the full battery voltage before connecting it.

## Wiring diagram

![Wiring diagram](hardware/wiring/speedometer-wiring.svg)

The diagram shows functional terminals, not the physical pin order of a specific package. Dots mark electrical junctions. ESP boot/enable wiring, the GPIO2 status LED and other module support components are omitted.

The HT7833 output has a **1000 µF electrolytic capacitor** and a parallel ceramic capacitor to ground. Connect the electrolytic positive terminal to the 3.3 V output and its negative terminal to ground. The ceramic is believed to be **100 nF; its value still needs confirmation**. There is no capacitor at the ADC input.

The GPS power input must tolerate the full LiPo voltage, and its TX signal must be compatible with ESP 3.3 V logic. The one-way UART connection does not configure the receiver.

## Connections

| Connection | Destination |
| --- | --- |
| LiPo positive, after the optional power switch | HT7833 input and compatible GPS power input |
| HT7833 3.3 V output | ESP-12E supply, 1000 µF electrolytic and ceramic capacitor to ground |
| GPS TX, 115200 baud | ESP RX / GPIO3 |
| Battery, regulator, ESP and GPS ground | Common ground |
| GPIO2 | Active-low status LED |
| Battery positive through 390 kΩ | ADC measurement node |
| ADC measurement node | ESP A0 / TOUT and 100 kΩ to ground |

Use the regulator and module support circuitry, decoupling and boot connections required by their datasheets. Disconnect GPS TX when necessary to avoid contention with a USB serial adapter during flashing.

The ADC divider applies to a **bare ESP-12E with a 0–1.0 V ADC input**. Development boards may already include a divider and need different values. Never connect battery voltage directly to A0. Check the divider output with a multimeter before connecting the ADC.

## Battery measurement

Use 1% resistors: 390 kΩ from battery positive to A0 and 100 kΩ from A0 to ground. No capacitor is fitted at A0. If a power switch is fitted, connect the measurement branch after it and before the regulator.

```text
V_ADC = V_battery × 100 / (390 + 100)
V_battery = V_ADC × 4.9
```

At 4.2 V, the ADC node is about 0.857 V and the divider draws about 8.6 µA. Firmware samples every 100 ms, smooths the readings and publishes the battery status every second.

The nominal ADC range and voltage-based percentage curve need calibration on the actual hardware. Compare the diagnostics voltage with a multimeter under stable power, then adjust `CALIBRATION_GAIN` in `include/BatteryMonitor.h`:

```text
new gain = previous gain × multimeter voltage / displayed voltage
```

`CALIBRATION_OFFSET_V` supports a later two-point calibration. The provisional curve uses 3.30 V = 0%, 3.85 V = 50% and 4.20 V = 100%. Battery percentage remains an estimate affected by load, temperature and cell type.

## Enclosure

STL files for the 3D-printed enclosure:

- [Body, revision 1 v3](hardware/enclosure/body.stl)
- [Lid, revision 1 v1](hardware/enclosure/lid.stl)
