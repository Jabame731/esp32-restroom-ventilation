# ESP32-S3 restroom ventilation

This project switches a two-wire 5 V fan when humidity or odor indicators stay high. It uses an MQ-137, a Figaro TGS2603, an SGP41 and an SHT45. The fan runs locally even without a website or Wi-Fi.

| I want to… | Open |
| --- | --- |
| Try the controller without buying parts | [Wokwi simulation](simulation/README.md) |
| Connect a physical ESP32-S3 | [Hardware setup and calibration](firmware/README.md) |
| Change the hardware thresholds or timing | [Ventilation.h](firmware/Ventilation.h) |
| Check the decision logic on a computer | [Controller tests](tests/controller_test.cpp) |

**Choose one project.** Upload [firmware/firmware.ino](firmware/firmware.ino) to a physical ESP32-S3. Keep [simulation/sketch.ino](simulation/sketch.ino), its diagram and all ten pairs of custom chip files together in Wokwi. The chip files draw and emulate circuit components. None of them belong in the hardware sketch.

## What changes on real hardware?

The SGP41 driver reads real gas signals once per second. Sensirion's algorithm turns them into separate VOC and NOx indices. The SHT45 supplies the temperature and humidity compensation. Two analog inputs report millivolts and, after calibration, the percentage rise above each sensor's own reference voltage. These values cannot identify a specific odor or establish a gas concentration in ppm.

The fan command indicates what the controller requested. A two-wire fan provides no speed feedback. Check actual airflow during the bench test. The firmware uses a low-voltage driver and three status LEDs. It includes no mains switching, chemical dispensing, network credentials or backend integration.

## Test the decision logic

From the repository root on a computer with a C++ compiler, run

```sh
g++ -std=c++17 -Wall -Wextra -pedantic tests/controller_test.cpp -o controller_test
./controller_test
```

The tests cover fan timing, sensor thresholds, baseline gating, faults, the run limit, timer rollover and filtering. They do not exercise the physical sensors. Hardware calibration and field validation are still required.
