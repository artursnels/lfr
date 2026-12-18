# lfr

Firmware and schematics for a line follower robot, built with my team. I designed the control board and worked on the firmware.

It runs on an ESP32 and is still a work in progress.

## Hardware

- ESP32 dev board
- Two motors through a TB6612FNG driver
- 8 IR reflectance sensors on their own board, read through an ADS7828 I2C ADC
- Start and calibrate buttons, and a buzzer

The schematics are in `schematics/` as PDFs: two revisions of the sensor array and the master board.

## How it works

**Calibration.** Raw sensor readings differ from sensor to sensor and from floor to floor. On a dark cork floor the background read almost as high as the tape on a white one, so a single fixed threshold didn't work. A calibration sweep stores each sensor's floor and line level, and every reading is then scaled to 0-1000 against its own range.

**Steering.** The position of the line is a weighted sum over the 8 sensors, with the outer ones counting more. That error goes into a PD controller (there is an I term too) that sets the two motor speeds. The inner wheel is allowed to reverse, so a sharp corner is just a big error and the robot pivots through it.

**Tuning.** The robot serves a small web page over WiFi where Kp, Ki, Kd and the speeds can be changed live and saved on the robot, so I don't have to reflash for every tweak. There is also a page that shows the last few hundred log lines.

## Building

PlatformIO with the Arduino framework. Open the project, pick the `esp32dev` environment and upload.
