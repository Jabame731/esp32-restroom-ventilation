# Physical ESP32-S3 setup

Start with the 5 V tabletop prototype. This sketch drives the MOSFET input on GPIO13 and three LEDs. A real fan can start automatically when a valid channel reads high, including before analog calibration. Secure the fan and guard the blades before energizing it.

## 1. Install the software

Download the repository as a ZIP and extract it. Open [firmware.ino](firmware.ino) inside the folder named `firmware`. Keep [Ventilation.h](Ventilation.h) beside it. The Wokwi files are separate.

In Arduino IDE, install **esp32 by Espressif Systems** version **3.3.7** in Boards Manager. Select **ESP32S3 Dev Module** and your board's USB port. Set flash and PSRAM options to match the actual module. Use USB CDC on boot for a native USB serial connection, or use the UART bridge port with the corresponding serial settings.

Install these libraries through Library Manager and accept their dependencies.

| Library | Version |
| --- | --- |
| Sensirion Core | 0.7.3 |
| Sensirion I2C SHT4x | 1.1.2 |
| Sensirion I2C SGP41 | 1.0.0 |
| Sensirion Gas Index Algorithm | 3.2.3 |

## 2. Check the connections with power off

Use GPIO numbers printed on the board. These assignments target an ESP32-S3 DevKitC-1. The Wokwi wire list shows virtual components. Check the labels on the physical boards before connecting them.

| GPIO | Connection |
| --- | --- |
| 4 | MQ-137 module AO through its own divider |
| 5 | TGS2603 carrier analog VOUT through a second divider |
| 8 | SDA shared between SHT45 (0x44) and SGP41 (0x59) |
| 9 | SCL shared between the same two breakouts |
| 10 / 11 / 12 | Green / red / yellow LED anodes through separate 330 ohm resistors. Cathodes to ground. |
| 13 | Active-high 3.3 V compatible MOSFET driver IN, with 10 kilohm pull-down to GND |
| GND | Shared signal ground for board, sensors, driver and external supply |

- Use 3.3 V compatible I2C breakouts with pull-ups to 3.3 V. Check the breakout supply specification. A 5 V-only board may require a level shifter.
- Use an external regulated 5 V supply rated for the fan start current and both heaters. Connect the two-wire fan to the protected driver's load outputs. Keep external 5 V separate from the ESP32 USB supply and share ground. Never drive the motor from a GPIO.
- Each nominal 0–5 V analog output needs its own 10 kilohm resistor to the GPIO junction and another 10 kilohm resistor from that junction to ground. The ideal midpoint for a 5 V signal is 2.5 V. Check the actual junction voltage before connecting the ESP32. A 100 nF capacitor from each junction to ground can reduce noise. Confirm the carrier tolerates this extra load.
- Use an assembled TGS2603 analog carrier or the EM26AQS raw output (CN1 pin 2). A bare four-pin TGS2603 requires a heater and a suitable load circuit. The divider alone does not provide that circuit. Both gas channels assume voltage rises with stronger response. Confirm the direction for your modules before relying on automatic control.

## 3. Upload and test

Click Verify, then Upload. Open Serial Monitor at **115200 baud**. Every second the sketch prints uptime, temperature, humidity, gas indices, ADC millivolts, reference values, error codes, controller state and the requested fan state. A missing index or percentage displays as -1. Missing climate values display as nan.

| Type in Serial Monitor and send | Result |
| --- | --- |
| `t` | When idle, run the fan for five seconds. Check airflow and the red LED. |
| `c` | Start a 60-sample reference capture after the three-minute startup delay. |
| `x` | Cancel a reference capture. |
| `r` | Erase the stored analog reference when idle. Recalibrate after any sensor, divider or carrier change. |

On a fresh board, `BASELINE_NEEDED` is expected after the SGP41 starts reporting valid indices. The sketch uses ten one-second conditioning cycles followed by the gas algorithm's initial learning period. A temporary zero index is unavailable. The yellow LED indicates warm-up, missing calibration, a reference capture, a test or a fault. Green indicates normal operation. Red follows the fan command.

## 4. Establish the two reference voltages

First condition the physical sensors as their manufacturers specify. Allow **over 48 hours** for the initial MQ-137 preheat and **at least two days** for the TGS2603 under specified test conditions. The three-minute software delay after boot only prevents immediate capture. It cannot verify heater conditioning or stable air.

Use clean reference air with stable readings. Watch `MQ_mV` and `TGS_mV` for drift and check that both channels have room to rise. Send `c` when `settled=1` and the fan is idle. Capture stops if there is a fault, warm-up, fan start, RH at or above 80%, VOC above 125 or NOx above 30. Check for the saved baseline message and two nonzero values in `base` after reboot. The settings persist in ESP32 flash. A clean-air reference is not a laboratory calibration.

## 5. Understand the provisional control rules

Each analog channel averages eight conversions and smooths three readings. A rise from 500 mV to 800 mV counts as 60% above reference. The analog pair participates only after both channels have a saved reference, plausible readings and a completed startup delay. During first setup humidity and valid gas indices can still start the fan.

| Input | Elevated | Start alone | Recovered |
| --- | ---: | ---: | ---: |
| MQ or TGS rise | 30% | 60% | 20% or less |
| VOC index | 150 | 220 | 125 or less |
| NOx index | 60 | 120 | 30 or less |
| Relative humidity | 70% | 80% | 65% or less |

Three consecutive high samples start the fan. Two elevated channels together also count as high. Three recovered samples and at least ten seconds of operation are required to stop. Temperature compensates gas readings. It does not switch the fan by itself.

A sensor error or implausible ADC input prevents normal recovery. Valid inputs can still call for ventilation. Check wiring and power if `FAULT` appears. A nonzero `shtErr` or `sgpErr` identifies the digital sensor path. Check both divider outputs if either ADC reading is outside 30–2650 mV. A floating wire may still look plausible. If `NVS=0`, check flash storage. After a continuous **15-minute** run the bench controller stops and latches `RUN_LIMIT`. Inspect the fan and air conditions before resetting. This prototype is unsuitable for unattended or safety-critical ventilation.

All timings and thresholds are starting points in [Ventilation.h](Ventilation.h). Validate them in the intended environment, including the local humidity range. The controller has no spray output or cloud dependency.

## References

- [Sensirion SGP41 and SHT4x example](https://github.com/Sensirion/arduino-gas-index-algorithm/tree/master/examples/exampleUsage)
- [Espressif Arduino ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html)
- [Figaro TGS2603](https://www.figarosensor.com/product/entry/tgs2603.html)
- [Figaro EM26AQS](https://www.figarosensor.com/product/entry/em26aqs.html)
- [Winsen MQ137](https://www.winsen-sensor.com/product/mq137.html)
