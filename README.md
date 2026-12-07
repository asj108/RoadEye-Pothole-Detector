<p align="center"><img src="docs/logo.jpg" alt="RoadEye logo" width="160"></p>

# RoadEye: LiDAR Pothole Detector for Two-Wheelers

[![Compile](https://github.com/asj108/RoadEye-Pothole-Detector/actions/workflows/compile.yml/badge.svg)](https://github.com/asj108/RoadEye-Pothole-Detector/actions/workflows/compile.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

RoadEye mounts on a two-wheeler and watches the road just ahead of the front tyre. When the road suddenly drops away (a pothole), it beeps to warn the rider. It also sends an alert over Bluetooth to a phone app, which saves the phone's GPS location so the pothole can be found again on Google Maps.

Unlike a camera, the LiDAR measures distance with its own infrared light, so it works the same at night as in daylight.

> A 6-person team project at NIT Warangal (Department of ECE). I built the ESP32 firmware, the MIT App Inventor app, and the hardware wiring.

## How it works
```
TF Mini Plus LiDAR ──UART──┐
                           ├──> ESP32-S3 ──GPIO 18──> buzzer (+ LED)
MPU6500 accelerometer ─I2C─┘        │
                                    └──BLE notify──> phone app ──> GPS location saved to a list ──> Google Maps
```

1. **Mounting.** The LiDAR sits about 40 cm above the road, tilted 20° down, so on a flat road it reads about 117 cm (40 / sin 20°). It looks at a spot about 1.1 m ahead of the front tyre.
2. **Detection.** The ESP32 reads every 9-byte LiDAR frame (header `0x59 0x59`). If the distance jumps by **15 cm or more** from the previous reading, the road surface has suddenly changed.
3. **Vibration filter.** At start-up the ESP32 averages 100 accelerometer readings to learn the resting Z value (gravity). A jump only counts if the bike itself is steady (Z jolt below **0.8 g**). When the bike bounces, the LiDAR beam swings up and down and its readings jump, which would otherwise cause false alarms.
4. **Alert.** The buzzer sounds for 300 ms. If a phone is connected, the ESP32 sends the byte `1` as a BLE notification. It then clears the LiDAR's buffered readings, so the same pothole isn't counted twice.
5. **Logging.** The app receives the alert and saves the phone's current GPS coordinates.

If the accelerometer isn't found at start-up, the firmware carries on with the LiDAR alone instead of stopping.

## Hardware
| Part | Connection |
|---|---|
| ESP32-S3-DevKitC-1 (N8) | |
| Benewake TF Mini Plus LiDAR | UART1, 115200 baud: LiDAR TX → GPIO 4, LiDAR RX → GPIO 5 |
| MPU6500 accelerometer (FastIMU library) | I2C: SDA → GPIO 8, SCL → GPIO 9, address `0x68` |
| Buzzer and red LED | GPIO 18 |

GPIO 4/5 are used for the LiDAR because, on ESP32-S3 boards with PSRAM, some other pins are taken by the PSRAM.

### PCB
The parts mount on a custom 2-layer carrier board (about 49 × 92 mm), designed in EasyEDA Pro. The ESP32-S3 dev board, LiDAR and accelerometer plug into it, and it also holds the buzzer, the LED and a power input.

- [`hardware/RoadEye_PCB_Gerber.zip`](hardware/RoadEye_PCB_Gerber.zip): manufacturing files (Gerber and drill). Upload the zip as-is to a PCB maker such as JLCPCB or PCBWay to order the board.
- [`hardware/RoadEye_schematic.dxf`](hardware/RoadEye_schematic.dxf): the schematic, viewable in any CAD viewer (for example AutoCAD, LibreCAD or an online DXF viewer).

## Firmware
[`firmware/RoadEye/RoadEye.ino`](firmware/RoadEye/RoadEye.ino) is the final version. The settings are at the top of the file:

| Setting | Value | Meaning |
|---|---|---|
| `DIST_THRESHOLD` | 15 cm | Smallest distance jump that counts as a pothole |
| `vibration_limit` | 0.8 g | Ignore jumps while the bike's Z jolt is above this |
| `IMU_ADDR` | `0x68` | Accelerometer I2C address |
| BLE name | `POTHOLE_DETECTOR` | What the phone sees when scanning |
| BLE service / characteristic | `4fafc201-…-c5c9c331914b` / `beb5483e-…-ea07361b26a8` | Must match the app |

**Build:**
- In the Arduino IDE, select the **ESP32S3 Dev Module** board (esp32 core 3.3.7).
- Install the **FastIMU** library.
- Open `firmware/RoadEye/RoadEye.ino` and upload it.

Open the Serial Plotter at 115200 baud to see the LiDAR distance (`Height_cm`) and the vibration level (`Jolt_Level`) live.

### Development history
[`firmware/history/`](firmware/history) keeps the earlier versions, to show how the design got here:

| Version | What it added |
|---|---|
| [`01_lidar_only`](firmware/history/01_lidar_only/01_lidar_only.ino) | LiDAR only: beep when the distance jumps by 10 cm |
| [`02_lidar_imu`](firmware/history/02_lidar_imu/02_lidar_imu.ino) | Accelerometer, auto-calibration and the vibration filter, to cut false alarms from bumps |
| [`03_ble_test`](firmware/history/03_ble_test/03_ble_test.ino) | Stand-alone Bluetooth test: sends `1` every 5 s, to bring up the phone link |
| [`04_ble_buffer_flush`](firmware/history/04_ble_buffer_flush/04_ble_buffer_flush.ino) | Sensors and Bluetooth together, plus clearing the LiDAR buffer after each alert so one pothole isn't counted twice |
| [`RoadEye`](firmware/RoadEye/RoadEye.ino) (final) | Keeps working on the LiDAR alone if the accelerometer is missing |

GitHub Actions compiles every sketch for the ESP32-S3 on each push.

## Android app
[`app/RoadEye.aia`](app/RoadEye.aia) is the MIT App Inventor project. It uses the MIT BluetoothLE extension (included inside the `.aia`). A ready-to-install APK is on the [Releases](https://github.com/asj108/RoadEye-Pothole-Detector/releases) page.

- **Connect / Disconnect:** asks for Bluetooth and location permissions, then connects to the device.
- **Automatic logging:** each alert from the device adds the phone's latitude and longitude to a list. The list is stored on the phone (App Inventor TinyDB), so it survives restarts.
- **Maps:** pick a pothole from the list and open it in Google Maps.
- **Delete / Clear all:** remove one false alarm, or start a fresh survey.

To open the project, go to [ai2.appinventor.mit.edu](https://ai2.appinventor.mit.edu), choose *Projects → Import project (.aia)*, and select `RoadEye.aia`.

## Known limitations
- **Fixed Bluetooth address.** The app connects to the Bluetooth address of our ESP32 (`B4:3A:45:3F:9F:F9`). To use another board, put its address in the *ConnectBtn.Click* block and rebuild the APK.
- **Short look-ahead.** The LiDAR looks about 1.1 m ahead, so the warning comes only a moment before the wheel reaches the pothole (about 0.26 s at 15 km/h). Earlier warnings need the sensor aimed further ahead.
- **Simple detection.** It compares each reading with the one before it, so one noisy reading can trigger an alert, and a slow, gradual dip may be missed. A moving average or a check over several readings would make it more robust.
- **Hand-tuned thresholds.** 15 cm and 0.8 g were set by testing on our bike and roads; other vehicles and mountings may need different values.
- **Paused while alerting.** For about 1.3 s after each alert, the firmware doesn't take new readings.
- **Approximate location.** The location saved is the phone's GPS when the alert arrives, so its accuracy is the phone's GPS accuracy (typically a few metres).

## Repository layout
```
firmware/RoadEye/   final ESP32-S3 firmware
firmware/history/   earlier versions
app/                MIT App Inventor project (.aia)
hardware/           PCB Gerber files and schematic
docs/               logo
```

## License
[MIT](LICENSE)
