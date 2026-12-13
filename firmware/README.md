# Firmware

| Folder | What it is |
|---|---|
| [`loaded_on_robot/`](loaded_on_robot/) | **The firmware that was on the robot** for every real run we recorded (28 Nov 2026). This is the one to flash. |
| [`shared_with_simulator/`](shared_with_simulator/) | Not a firmware. Code the simulator and the robot share (wheel PID, emergency stop, steering smoothing, NN-map), plus files the simulator tools generate. |
| [`tom_reference/`](tom_reference/) | Tom's original sketch, which our firmware started from. |

## Flashing the robot

1. Arduino IDE with the **esp32** boards package (3.3.x), board **ESP32 Dev Module**.
2. Libraries (Library Manager): **ESP32Encoder**, **VL53L1X** (Pololu), **Adafruit SH110X** (it brings Adafruit GFX).
3. Open `loaded_on_robot/loaded_on_robot.ino` and upload.

The robot's values (wheel ticks, track width, motor feed-forward, ...) are already the ones we measured on 28 Nov.
Bluetooth is off in this build (`USE_BLE 0` in `ble_link.h`); you talk to the robot over USB serial (115200) or WiFi.

## Using it

- Pick the controller over serial: `MODE NNMAP`, `MODE PID`, `MODE LINEFIT`, `MODE HOUGH`, `MODE RANSAC`, `MODE NN`,
  `MODE NN-LINEFIT`. `START` drives, `STOP` stops. `HELP` lists every command. Read or change any value with
  `GET name` / `SET name value` (`SAVE` keeps it after a power-off).
- Every run is logged on the robot. To download the log, close the Arduino IDE and double-click `get_log.bat` in the
  repo folder (or `python tools/get_log.py`; needs `pip install pyserial`). The CSV lands in `logs/`.
- `view_log.bat` (drag a CSV onto it) draws the run in the browser.
- `LOG CLEAR` empties the log on the robot.
