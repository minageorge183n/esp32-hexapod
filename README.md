# esp32-hexapod

An 18-servo hexapod built on the open-source Phoenix firmware, ported from an
Arduino Nano with a PS2 controller to an ESP32-S3 with a browser control page
over Wi-Fi.

![The hexapod](docs/images/hero.jpg)
<!-- Drop your best front photo at docs/images/hero.jpg -->

## Overview

The robot walks on six legs with three joints each: coxa, femur and tibia. That
is 18 MG90S servos in total. An ESP32-S3 runs the Phoenix gait engine with
per-leg inverse kinematics and drives the servos through two PCA9685 PWM boards.

There is no remote control and no app. The ESP32-S3 starts its own Wi-Fi access
point called **Hexapod**, you open `http://192.168.4.1` in a phone browser, and
the page talks to the robot over a WebSocket link.

## Where this started, and what we changed

The starting point was the Phoenix hexapod firmware on an Arduino Nano with a
PS2 receiver. The gait engine is still Phoenix's. The ESP32-S3 port, the control
layer and the additions below are our own work.

| Original build | This repo |
| --- | --- |
| Arduino Nano | ESP32-S3, PlatformIO project |
| PS2 controller and receiver | Browser page on the robot's own Wi-Fi, joystick or keyboard |
| Cable flash | OTA firmware upload over Wi-Fi |
| Joint flips per side | Per-leg flips for the middle legs |

- **ESP32-S3 port.** The firmware builds as a PlatformIO project for an ESP32-S3
  instead of an Arduino Nano.
- **Wi-Fi web control.** The robot serves its own control page: joystick, body
  height, gait switching and a live 3D view. A small `WebPad` object mimics the
  PS2X API, so the original input layer still runs unchanged underneath.
- **Live 3D view.** The page receives all 18 joint angles and draws the robot as
  it moves.
- **Browser calibration.** Each servo's trim is set from a web page and saved to
  ESP flash (NVS), so trims survive a power cycle.
- **OTA updates.** Firmware is flashed from VS Code over Wi-Fi, with no cable to
  the robot.
- **Failsafe.** Walking stops 0.5 s after the last message from the browser, and
  the firmware shuts the robot down at 2.5 s.
- **Per-leg joint flips.** Phoenix flips joints per side. The middle legs on this
  build are assembled differently, so they get their own femur and tibia flip
  switches.
- **Debug log.** A RAM log at `http://192.168.4.1/log` prints the ESP32 reset
  reason, so brownouts and watchdog resets show up without a serial cable.

## Hardware

| Part | Detail |
| --- | --- |
| Controller | ESP32-S3 |
| Servo drivers | 2 x PCA9685, 16 channels each |
| Servos | 18 x MG90S, 3 per leg |
| Power | 3S2P 12 V lithium pack with a 20 A BMS |
| Regulators | 2 x XL4016, one per servo rail; 1 x LM2596 for the ESP32-S3 |
| Body | Flat plate carrying the boards and wiring, battery strapped on top |
| Legs | 3D printed, red, on black servo brackets |
| Feet | Eraser pads glued on for grip |

## Power and signal

```
3S2P 12 V pack with 20 A BMS
  |-- XL4016 --> PCA9685 #1 (0x40) --> 9 MG90S, right legs
  |-- XL4016 --> PCA9685 #2 (0x41) --> 9 MG90S, left legs
  |-- LM2596 --> ESP32-S3
```

The ESP32-S3 talks to both PCA9685 boards over I2C on GPIO8 (SDA) and GPIO9
(SCL) at 400 kHz.

## Using it

1. Power the robot on.
2. Join the Wi-Fi network **Hexapod** from your phone.
3. Open `http://192.168.4.1`.
4. Press **Power on**, pick a gait, and drive with the sticks.

On a laptop, WASD drives the left stick, the arrow keys the right stick, and
Enter is power.

## Gaits

The Phoenix gait engine is kept, and its gaits are still there.

Power Wave is our own addition: one leg in swing at a time, alternating sides,
so no side has more than one leg off the ground. It was written to cut peak
current on the servo rail, and a leg supervisor halts the walk on a sudden joint
jump or near a joint limit. It is experimental and has not had the same testing
on the robot as the standard gaits.

## Media

### Photos

| | |
| --- | --- |
| ![Front](docs/images/front.jpg) | ![Side](docs/images/side.jpg) |

![Top view](docs/images/top.jpg)
<!-- Add docs/images/front.jpg, side.jpg and top.jpg -->

### Walking

![Walking](docs/videos/walk.gif)

[Full clip: walking](docs/videos/walk.mp4)
<!-- Add docs/videos/walk.gif (short loop) and docs/videos/walk.mp4.
     This clip shows walking with the standard gaits. -->

### Wave hi

![Wave hi](docs/videos/wave-hi.gif)

[Full clip: wave hi](docs/videos/wave-hi.mp4)
<!-- Add docs/videos/wave-hi.gif and docs/videos/wave-hi.mp4 -->

## Building and flashing

PlatformIO, two environments: `esp32s3` over USB and `esp32s3_ota` over Wi-Fi.

- First flash, over USB: `pio run -e esp32s3 -t upload`. A flash that changes
  the partition table wipes the saved trims, so note them down first.
- Over Wi-Fi: join the **Hexapod** network, then
  `pio run -e esp32s3_ota -t upload`.
- If an upload finishes in a couple of seconds with no "Compiling" lines,
  nothing was rebuilt. Run `pio run -e esp32s3_ota -t clean`, then upload again.

## Team

A student team project. Teammate names are left out for now, pending the team's
agreement on being credited.

## Credits

- The gait engine and the original firmware come from the Phoenix hexapod
  project. Credit to its authors.
- Build reference: the Instructables project "Affordable PS2 Controlled Arduino
  Nano 18 DOF Hexapod".
- We have not identified the exact license the original code carries. Check the
  original source and its license before redistributing or reusing any of it.
- Everything added here is our team's work: the ESP32-S3 port, the web control
  layer, browser calibration, OTA updates, Power Wave and the hardware changes.
  No license has been chosen for it yet.
