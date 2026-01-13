# ACEBOTT Smart Car - IR Remote Control

Control your ACEBOTT QD001 Smart Car using the included IR remote instead of the WiFi app.

## Features

- **Manual driving** with directional controls
- **Obstacle avoidance** mode
- **Line tracking** (both circular and figure-8 patterns)
- **Follow mode** (follows objects in front)
- **LED control**
- **Music playback**
- **Adjustable speed**

## Hardware Requirements

- ACEBOTT QD001 Smart Car Kit
- IR Remote (included with kit)
- ESP32 microcontroller (included)

## Installation

1. Connect to your ACEBOTT Smart Car via USB
2. Open ACECODE or Thonny IDE
3. Make sure the required libraries are installed in the `libs` folder:
   - `ir.py`
   - `vehicle.py`
   - `servo.py`
4. Upload `ir_remote_car.py` to the ESP32
5. Run the program

## IR Remote Button Mapping

### Movement Controls (Manual Mode)

| Button | Action |
|--------|--------|
| Up | Move Forward |
| Down | Move Backward |
| Left | Rotate Counter-clockwise |
| Right | Rotate Clockwise |
| 1 | Strafe Left |
| 3 | Strafe Right |
| OK | Stop |

### Mode Selection

| Button | Mode |
|--------|------|
| 0 | Manual Mode (default) |
| 2 | Follow Mode |
| 4 | Line Track - Round |
| 5 | Line Track - Figure-8 |
| 6 | Obstacle Avoidance |

### Speed Control

| Button | Speed |
|--------|-------|
| 7 | Slow (130) |
| 8 | Medium (190) |
| 9 | Fast (255) |

### Features

| Button | Function |
|--------|----------|
| * | Toggle LEDs On/Off |
| # | Play Music |

## Mode Descriptions

### Manual Mode (Button 0)
Direct control of the car using directional buttons. The car stops automatically when no button is pressed for 300ms.

### Follow Mode (Button 2)
The car uses the ultrasonic sensor to follow objects in front of it, maintaining a distance of 15-20cm.

### Line Track - Round (Button 4)
Uses 2 line tracking sensors (left and right) to follow a circular track. Best for simple oval or circular paths.

### Line Track - Figure-8 (Button 5)
Uses all 3 line tracking sensors for more complex tracks including figure-8 patterns and intersections.

### Obstacle Avoidance (Button 6)
The car moves forward automatically and uses the ultrasonic sensor to detect and navigate around obstacles.

## Exiting Autonomous Modes

Press the **OK** button to stop any autonomous mode and return to manual control.

## Pin Configuration

| Component | GPIO Pin |
|-----------|----------|
| IR Receiver | 4 |
| Servo | 25 |
| Ultrasonic Trig | 13 |
| Ultrasonic Echo | 14 |
| LED 1 | 2 |
| LED 2 | 12 |
| Buzzer | 33 |
| Line Track Left | 39 |
| Line Track Middle | 36 |
| Line Track Right | 35 |

## Troubleshooting

### IR remote not responding
- Make sure the IR receiver is not blocked
- Point the remote directly at the car's IR receiver
- Check that batteries in the remote are fresh
- Ensure you're within range (typically 3-5 meters)

### Car not moving
- Check that the car is powered on
- Verify motor connections
- Make sure you're in manual mode (press 0)

### Line tracking not working well
- Calibrate the `Black_Line` value in the code (default: 2000)
- Ensure the track has good contrast (black line on white surface)
- Adjust sensor height if needed

## License

This project is provided as-is for educational purposes with the ACEBOTT Smart Car kit.
