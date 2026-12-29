# ESP32-S3 restroom ventilation

An interactive **Wokwi simulation** of a four-sensor ventilation controller. Move the sensor sliders to test when the fan starts, when it stops, and how the controller handles a failed reading.

> **Simulation only.** This project uses synthetic gas readings and a custom SGP41 protocol. Do not flash this sketch to physical hardware. The sample thresholds are for testing the controller. They do not establish safe air quality or a calibrated gas concentration.

## Start in Wokwi

1. [Create an ESP32-S3 Arduino project](https://wokwi.com/projects/new/esp32-s3).
2. Replace the contents of [sketch.ino](sketch.ino) and [diagram.json](diagram.json) with the matching files here.
3. Add all ten custom chips listed below. For each name, create the matching custom chip in the Wokwi editor and replace both generated files with the corresponding `name.chip.c` and `name.chip.json` contents. Keep the names exactly as shown.
4. Press Play. Open the serial monitor at 115200 baud. After three valid warm-up samples the default settings should show `NORMAL` and `Fan=OFF`.

### What goes where?

| File or chip name | Job |
| --- | --- |
| [sketch.ino](sketch.ino) | Code running on the simulated ESP32-S3. Reads sensors, checks the data and controls outputs. |
| [diagram.json](diagram.json) | Component layout, wiring and default slider positions. |
| [Wires.csv](Wires.csv) | Human-readable list of 67 connections. The diagram also includes two virtual serial connections. |
| `mq137`, `tgs2603` | Independent analog sliders for ammonia and odor trends. |
| `sht45`, `sgp41` | I2C temperature, humidity and mock VOC/NOx readings. |
| `divider`, `divt` | Separate models for the two equal-resistor voltage dividers. Each produces half its input voltage. |
| `cap104` | Visual model of a 100 nF capacitor. Does not simulate transient filtering. |
| `usb5v`, `mosfet`, `fan` | Simulated supply, switched fan driver and spinning fan. No motor current or flyback spike calculations. |

Keep all ten pairs of chip files for this diagram. **None of the chip files run on the ESP32.** In hardware, passive components work through their electrical connections. The ESP32 only changes the driver input to switch the fan.

## Try it

Start with MQ 20, TGS 15, VOC 100, NOx 1, temperature 27 °C and humidity 48%. Change one reading at a time, then restore the defaults before the next test.

| Test | Expected observation |
| --- | --- |
| Raise SHT45 humidity to 81% | After three high readings, the red LED lights and the fan spins. Yellow lights for the first two seconds. |
| Restore humidity to 48% | Green returns once three readings are clear and the fan has run for at least ten seconds. |
| Set VOC to 170 alone | ELEVATED. If the fan was off it stays off. Add 72% humidity to trigger two elevated readings together. |
| Raise VOC to 394 or NOx to 253 separately | Either input can start the fan independently. |
| Raise MQ or TGS to 95 separately | The filtered relative score rises and the fan starts. Allow a few extra samples for smoothing. |

The loop samples roughly once a second. For each analog channel the sketch averages eight ADC readings, then smooths three samples. On a bad input it prints `SIM FAULT`, lights yellow and holds the last fan state. Temperature is logged but does not independently switch the fan.

## Pin map

| ESP32-S3 GPIO | Signal |
| --- | --- |
| 4 / 5 | MQ-137 / TGS2603 analog inputs after separate dividers |
| 8 / 9 | Shared SDA / SCL for SHT45 (0x44) and SGP41 (0x59) |
| 10 / 11 / 12 | Green status LED / red fan LED / yellow pulse and fault LED |
| 13 | MOSFET driver control for the two-wire 5 V fan |

## Moving to a physical prototype

Use a separate hardware sketch. Replace the simulator-only SGP41 command `0xF1` with a real sensor driver, conditioning, humidity compensation and gas-index processing. Check the actual SHT45 driver, analog voltage ranges, heater warm-up, clean-air baselines and decision thresholds on the selected hardware. The demo's three-second warm-up is only for the simulation.

The fan runs from a separate low-voltage supply through a driver, never from a GPIO pin. This repository does not include mains switching, a spray system, a web backend or field measurements.
