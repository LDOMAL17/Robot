# Full robot hand plan (built on your working finger)

## What we already know works
- Inland ESP32 (WROOM-32E), Arduino IDE 2, esp32 board package **3.3.12** (4.0.0 breaks touch).
- Finger: 76 mm, 3 segments, 1 servo + 1 string through all joints, rubber band to spring open, 1.75 mm filament pins.
- Print on A1 mini: needs **8 mm brim, slow first layer, clean plate (glue stick if needed)**. Small parts on their backs lift otherwise.
- The ESP32 reset over USB when the servo pushed to 180, so power is the main risk for 6.
- Pressure touch + relaxed eased motion is what you liked, so the hand code keeps it.

## Servos
5 fingers + **thumb rotation** (swings the thumb across the palm). Wrist twist later with a stronger servo.

## Printed hand
Print files are in `3d/hand/`: `hand-plate-1.3mf`, `hand-plate-2.3mf` and `hand-plate-3.3mf`. Use tree supports and a brim for the sculpted palm (plate 1), and an 8 mm brim on the finger pieces. About 320 g of PLA plus supports. CAD source is in `3d/hand/source/`. On an X1C, `hand-plates-2-3-x1c.3mf` holds plates 2 and 3 together (made with `tools/merge3mf.py`); turn on tree supports and use a 2.5 mm outer brim.

## Power
- Battery 7.4 V 2S LiPo -> switch -> **5 V buck converter, >=5 A** -> servo rail. Set 5.0 V with a multimeter first.
- Never connect LiPo straight to servos (8.4 V full).
- Add a 5 A inline fuse on the battery + lead. Run servo power through screw terminals or Wago connectors, **not the breadboard** (its contacts overheat at several amps).
- Common ground: buck GND, servo browns, ESP32 GND.
- 1000 uF 16 V capacitor across the 5 V rail (buy one, ~$1).
- Run the ESP32 from the same 5 V rail via VIN **or** USB, not both at once.
- Don't discharge the LiPo below ~6.6 V. Use a balance charger, never unattended, and add a low-voltage alarm.
- Start with gentle angles; stalled servos draw the most current.

## ESP32 pins
| Part | GPIO |
|---|---|
| thumb | 12 |
| index | 14 |
| middle | 27 |
| ring | 26 |
| pinky | 25 |
| thumb rotation | 33 |
| grip pad (pressure) | 4 |
| point pad | 32 |

GPIO 12 is a boot pin: if upload or startup fails, unplug the thumb signal wire.

## Code: robot_hand.ino
Per-finger open/closed/lag tables, serial calibration mode, eased motion, pressure grip, point gesture. Untested on hardware.

## Assembly
Nothing here has been printed or tested yet. Have an adult or another qualified person check the design and the power wiring before use.

**Check the LiPo battery first.** Do not use a puffy, dented or damaged battery. Charge it only with a LiPo balance charger, never unattended. Have an adult check the power wiring.

**Print one finger joint first.** Add an 8 mm brim to small parts and print finger pieces on their backs. Slow first layer, clean plate.

### 1. Set all six servos to rest
- Flash servo_calibrate.ino and plug one servo at a time into GPIO 13.
- Type the servo's name. Fingers and thumb go to 15, swivel goes to 90.
- Label each servo: thumb, index, middle, ring, pinky, swivel.
- Keep the shaft there when you fit the horn (steps 2-6 and 15). "Pointing up" means up at rest.

### 2. Fit the index servo
- Use the two pointed screws, outside the wall.
- Line tied to the horn's end hole first.
- After the servo is in, push the horn on pointing up.
- Screw it through the empty window on the other side.

### 3. Fit the middle servo
- Use the two pointed screws, outside the wall.
- Line tied to the horn's end hole first.
- After the servo is in, push the horn on pointing up.
- Screw it through the empty window on the other side.

### 4. Fit the ring servo
- Use the two pointed screws, outside the wall.
- Line tied to the horn's end hole first.
- BEFORE it goes in: fit and screw the horn, then turn it toward the back.
- Slide it in from the side, then turn the horn up.

### 5. Fit the pinky servo
- Use the two pointed screws, outside the wall.
- Line tied to the horn's end hole first.
- BEFORE it goes in: fit and screw the horn, then turn it toward the back.
- Slide it in from the side, then turn the horn up.

### 6. Fit the thumb servo
- It goes in the bottom wall of the box, like the middle servo.
- Line tied to the horn's end hole first.
- After the servo is in, push the horn on pointing up.

### 7. Seat the palm on the box
- Push the two tabs through the slots in the deck.
- Push a short piece of filament through each tab under the deck.

### 8. Pin the middle and ring pieces first
- Band grooves face the back.
- Cut four 21 mm lengths of filament.
- Push one in through the small side hole of the neighbor's fork, then nudge it home with a spare bit.
- Middle goes in from the index side, ring from the pinky side.

### 9. Pin the index and pinky pieces
- Push these two pins straight in from the outer edges.

### 10. Build the index finger
- Pin the middle piece, then the fingertip, with filament.
- Each joint should flop forward and stop when straight.

### 11. Build the middle finger
- Pin the middle piece, then the fingertip, with filament.
- Each joint should flop forward and stop when straight.

### 12. Build the ring finger
- Pin the middle piece, then the fingertip, with filament.
- Each joint should flop forward and stop when straight.

### 13. Build the pinky finger
- Pin the middle piece, then the fingertip, with filament.
- Each joint should flop forward and stop when straight.

### 14. Fit the swivel servo
- Drop it into the thumb pod from the top, shaft toward the outside.
- Run its wire out the back slot and screw the ears down.

### 15. Glue the horn into the wedge
- Glue a one-arm horn into the pocket under the wedge.

### 16. Screw the wedge on
- With the swivel servo at rest, the thumb must lean straight out to the side.
- Push the horn on, then screw it through the hole in the wedge.

### 17. Glue the thumb base on
- Sit the thumb base piece flat on the sloped face, string hole to the front.
- Use superglue and let it set fully.

### 18. Finish the thumb
- Pin on the thumb's two pieces with filament.
- Pin one more short piece through the base piece's back for the rubber band.

### 19. Hook the rubber bands
- One band per finger: loop it on the fingertip pin, lay it in the back groove.
- Stretch it to the ledge on the back of the palm and pin it.
- Each finger should spring straight.
- The band pins go in from the side of the palm, one behind the next.

### 20. String the fingers
- Feed each line from its horn up through the palm and out at the fingertip.
- Horn up, finger straight: pull out the slack and tie it round a 4 mm filament scrap.
- Thumb line: from its servo up into the hole under the thumb muscle, out at the top, into the front of the thumb base.

### 21. Wire the power
- Battery, then 5 A fuse, then switch, then buck converter.
- Set the output to 5.0 V with a multimeter BEFORE connecting any servo.
- Servo red and brown wires go to screw terminals or Wago connectors, not through the breadboard.
- Put the 1000 µF capacitor across 5 V and ground.

### 22. Wire the signals
- Orange wires: thumb 12, index 14, middle 27, ring 26, pinky 25, swivel 33.
- Pads: GPIO 4 grip, GPIO 32 point.
- Join the buck ground to an ESP32 GND pin.
- Power the ESP32 from USB or the buck, never both.

### 23. Close the forearm cover
- Check that no line or wire is pinched and each horn swings freely.
- Slide the cover on from the front.
- Push a short piece of filament through each of its four side holes.

### 24. Calibrate each finger
- Start with closed angles of 80 and go up 10 at a time.
- If a servo buzzes, switch off and back down 10.
- Then set CALIBRATE = false and upload.
- Swivel: rest is 90, closed is 145 (or 35 if it swings the wrong way).
- Do not swing it further, or the thumb can snag the index finger.

