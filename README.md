# Robot hand

A 3D printed five-finger hand driven by an ESP32 and six 9g servos, grown from a working one-finger prototype.

| Folder | What is in it |
|---|---|
| `robot_hand/` | Arduino sketch for the full hand (not yet tested on hardware) |
| `servo_calibrate/` | Set each servo to its rest position before assembly, one at a time on GPIO 13 |
| `touch_hand/` | Touch a foil pad to curl all five fingers |
| `hand_wifi/` | Move the hand from a phone over Wi-Fi when the USB link keeps dropping |
| `robot_finger/` | Arduino sketch for the single finger |
| `3d/hand/` | Print plates for the hand, with CAD source in `source/` |
| `3d/finger/` | Print file for the single finger |
| `docs/build-guide.md` | Parts, wiring, pins and assembly steps |

Use the esp32 board package 3.3.12 (4.0.0 breaks touch reading) and the ESP32Servo library.

**Safety:** the hand has not been printed or tested. It runs from a LiPo battery, so have a qualified person check the design and wiring before use, and follow the power notes in the build guide.
