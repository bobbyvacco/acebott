# IR Remote Controlled ACEBOTT Smart Car
# Controls all car functions via IR remote instead of WiFi/App
#
# Button Mapping:
#   Up/Down/Left/Right = Movement
#   OK = Stop / Exit modes
#   0 = Manual Mode, 2 = Follow, 4 = Round Track, 5 = Figure-8, 6 = Avoidance
#   1/3 = Strafe Left/Right
#   7/8/9 = Slow/Medium/Fast speed
#   * = Toggle LEDs, # = Play Music

from libs import ir
from libs import vehicle
from libs import servo
from machine import Pin, PWM, ADC
import time

# ============ PIN CONFIGURATION ============
IR_PIN = 4
SERVO_PIN = 25
ULTRASONIC_TRIG = 13
ULTRASONIC_ECHO = 14
LED_PIN_1 = 2
LED_PIN_2 = 12
BUZZER_PIN = 33
LINE_TRACK_L = 39
LINE_TRACK_M = 36
LINE_TRACK_R = 35

# ============ INITIALIZE HARDWARE ============
irm = ir.ACB_IR(IR_PIN)
car = vehicle.ACB_Vehicle()
servo_head = servo.Servo(SERVO_PIN)
led1 = Pin(LED_PIN_1, Pin.OUT)
led2 = Pin(LED_PIN_2, Pin.OUT)
buzzer = PWM(Pin(BUZZER_PIN))

# ============ GLOBAL VARIABLES ============
Speeds = 220
Black_Line = 2000
Off_Road = 4000
current_mode = "manual"  # Modes: manual, follow, track_round, track_8, avoidance
leds_on = False
music_toggle = 0

# ============ HELPER FUNCTIONS ============

def read_ultrasonic():
    """Read distance from ultrasonic sensor in cm"""
    trig = Pin(ULTRASONIC_TRIG, Pin.OUT)
    echo = Pin(ULTRASONIC_ECHO, Pin.IN)

    trig.off()
    time.sleep_us(2)
    trig.on()
    time.sleep_us(10)
    trig.off()

    timeout = 30000
    t0 = time.ticks_us()
    while echo.value() == 0:
        if time.ticks_diff(time.ticks_us(), t0) > timeout:
            return 999
    t1 = time.ticks_us()

    while echo.value() == 1:
        if time.ticks_diff(time.ticks_us(), t1) > timeout:
            return 999
    t2 = time.ticks_us()

    duration = time.ticks_diff(t2, t1)
    distance = duration * 0.034 / 2
    return distance


def read_line_sensor(sensor):
    """Read analog value from line tracking sensor (L, M, or R)"""
    if sensor == "L":
        adc = ADC(Pin(LINE_TRACK_L))
    elif sensor == "M":
        adc = ADC(Pin(LINE_TRACK_M))
    else:
        adc = ADC(Pin(LINE_TRACK_R))
    adc.atten(ADC.ATTN_11DB)
    return adc.read()


def toggle_leds():
    """Toggle LEDs on/off"""
    global leds_on
    leds_on = not leds_on
    led1.value(1 if leds_on else 0)
    led2.value(1 if leds_on else 0)


def play_tone(freq, duration):
    """Play a tone on the buzzer"""
    if freq > 0:
        buzzer.freq(freq)
        buzzer.duty(512)
        time.sleep(duration)
        buzzer.duty(0)
    time.sleep(0.01)


def play_music_a():
    """Play first music piece (Twinkle Twinkle)"""
    notes = [
        (262, 0.5), (262, 0.5), (392, 0.5), (392, 0.5),
        (440, 0.5), (440, 0.5), (392, 0.5),
        (349, 0.5), (349, 0.5), (330, 0.5), (330, 0.5),
        (294, 0.5), (294, 0.5), (262, 0.5)
    ]
    for freq, dur in notes:
        play_tone(freq, dur)


def play_music_b():
    """Play second music piece (Jingle Bells)"""
    notes = [
        (330, 0.5), (330, 0.5), (330, 1),
        (330, 0.5), (330, 0.5), (330, 1),
        (330, 0.5), (392, 0.5), (262, 0.5), (294, 0.5), (330, 1)
    ]
    for freq, dur in notes:
        play_tone(freq, dur)


def beep():
    """Short beep for feedback"""
    play_tone(1000, 0.1)


# ============ MODE FUNCTIONS ============

def obstacle_avoidance():
    """Obstacle avoidance mode - navigates around obstacles"""
    servo_head.write(90)
    time.sleep(0.1)
    middle_dist = read_ultrasonic()

    if middle_dist <= 25:
        car.move(car.Stop, 0)
        time.sleep(0.3)

        # Look right
        servo_head.write(45)
        time.sleep(0.4)
        right_dist = read_ultrasonic()

        # Look left
        servo_head.write(135)
        time.sleep(0.4)
        left_dist = read_ultrasonic()

        # Return to center
        servo_head.write(90)

        if left_dist < 10 and right_dist < 10:
            # Both sides blocked, back up and turn around
            car.move(car.Backward, 180)
            time.sleep(1)
            car.move(car.Contrarotate, 220)
            time.sleep(0.5)
        elif right_dist < left_dist:
            # More room on left, turn left
            car.move(car.Backward, 180)
            time.sleep(0.5)
            car.move(car.Contrarotate, 220)
            time.sleep(0.5)
        else:
            # More room on right, turn right
            car.move(car.Backward, 180)
            time.sleep(0.5)
            car.move(car.Clockwise, 220)
            time.sleep(0.5)
    else:
        car.move(car.Forward, 150)


def follow_mode():
    """Follow mode - follows objects in front of the car"""
    servo_head.write(90)
    dist = read_ultrasonic()

    if dist < 15:
        car.move(car.Backward, 200)
    elif 15 <= dist <= 20:
        car.move(car.Stop, 0)
    elif 20 < dist <= 25:
        car.move(car.Forward, Speeds - 70)
    elif 25 < dist <= 50:
        car.move(car.Forward, 220)
    else:
        car.move(car.Stop, 0)


def line_track_round():
    """Circular line tracking mode using 2 sensors"""
    left_val = read_line_sensor("L")
    right_val = read_line_sensor("R")

    if left_val < Black_Line and right_val < Black_Line:
        car.move(car.Forward, 150)
    elif left_val >= Black_Line and right_val < Black_Line:
        car.move(car.Contrarotate, 150)
    elif left_val < Black_Line and right_val >= Black_Line:
        car.move(car.Clockwise, 150)
    elif left_val >= Black_Line and right_val >= Black_Line:
        if left_val >= Off_Road and right_val >= Off_Road:
            car.move(car.Stop, 0)
        else:
            car.move(car.Stop, 0)


def line_track_8():
    """Figure-8 line tracking mode using 3 sensors"""
    servo_head.write(90)
    left_val = read_line_sensor("L")
    mid_val = read_line_sensor("M")
    right_val = read_line_sensor("R")

    if left_val < Black_Line and mid_val >= Black_Line and right_val < Black_Line:
        car.move(car.Forward, 200)
    elif left_val < Black_Line and mid_val >= Black_Line and right_val >= Black_Line:
        car.move(car.Forward, 180)
    elif left_val >= Black_Line and mid_val >= Black_Line and right_val < Black_Line:
        car.move(car.Forward, 180)
    elif left_val >= Black_Line and mid_val < Black_Line and right_val < Black_Line:
        car.move(car.Contrarotate, 220)
    elif left_val < Black_Line and mid_val < Black_Line and right_val >= Black_Line:
        car.move(car.Clockwise, 220)
    elif left_val >= Off_Road and mid_val >= Off_Road and right_val >= Off_Road:
        car.move(car.Stop, 0)


# ============ IR COMMAND PROCESSOR ============

def process_ir_command(cmd):
    """Process IR remote commands and control the car"""
    global current_mode, Speeds, music_toggle

    if cmd is None:
        return

    print("IR Command:", cmd)

    # MODE SELECTION
    if cmd == "0":
        current_mode = "manual"
        car.move(car.Stop, 0)
        beep()
        print("Mode: MANUAL")

    elif cmd == "2":
        current_mode = "follow"
        beep()
        print("Mode: FOLLOW")

    elif cmd == "4":
        current_mode = "track_round"
        beep()
        print("Mode: LINE TRACK (Round)")

    elif cmd == "5":
        current_mode = "track_8"
        beep()
        print("Mode: LINE TRACK (Figure-8)")

    elif cmd == "6":
        current_mode = "avoidance"
        beep()
        print("Mode: OBSTACLE AVOIDANCE")

    # SPEED CONTROL
    elif cmd == "7":
        Speeds = 130
        beep()
        print("Speed: SLOW (130)")

    elif cmd == "8":
        Speeds = 190
        beep()
        print("Speed: MEDIUM (190)")

    elif cmd == "9":
        Speeds = 255
        beep()
        print("Speed: FAST (255)")

    # LED TOGGLE
    elif cmd == "*":
        toggle_leds()
        print("LEDs:", "ON" if leds_on else "OFF")

    # MUSIC
    elif cmd == "#":
        car.move(car.Stop, 0)
        if music_toggle == 0:
            play_music_a()
        else:
            play_music_b()
        music_toggle = 1 - music_toggle

    # MANUAL MOVEMENT CONTROLS (only active in manual mode)
    elif current_mode == "manual":
        if cmd == "Up":
            car.move(car.Forward, Speeds)
        elif cmd == "Down":
            car.move(car.Backward, Speeds)
        elif cmd == "Left":
            car.move(car.Contrarotate, Speeds)
        elif cmd == "Right":
            car.move(car.Clockwise, Speeds)
        elif cmd == "1":
            car.move(car.Move_Left, Speeds)
        elif cmd == "3":
            car.move(car.Move_Right, Speeds)
        elif cmd == "Ok":
            car.move(car.Stop, 0)
            print("STOPPED")


# ============ MAIN LOOP ============

def main():
    """Main program loop"""
    global current_mode

    print("=" * 40)
    print("ACEBOTT Smart Car - IR Remote Control")
    print("=" * 40)
    print("Button Mapping:")
    print("  0=Manual, 2=Follow, 4=Round Track")
    print("  5=Figure-8, 6=Obstacle Avoidance")
    print("  7/8/9 = Slow/Medium/Fast speed")
    print("  * = LEDs, # = Music, OK = Stop")
    print("=" * 40)

    car.move(car.Stop, 0)
    servo_head.write(90)
    last_cmd_time = time.ticks_ms()

    while True:
        # Read IR command
        ir_cmd = irm.read_IR()

        if ir_cmd is not None:
            last_cmd_time = time.ticks_ms()
            process_ir_command(ir_cmd)

        # Execute current mode behavior
        if current_mode == "manual":
            # In manual mode, stop if no command received for 300ms
            if time.ticks_diff(time.ticks_ms(), last_cmd_time) > 300:
                car.move(car.Stop, 0)

        elif current_mode == "follow":
            follow_mode()
            if ir_cmd == "Ok":
                current_mode = "manual"
                car.move(car.Stop, 0)
                beep()
                print("Exited to MANUAL mode")

        elif current_mode == "track_round":
            line_track_round()
            if ir_cmd == "Ok":
                current_mode = "manual"
                car.move(car.Stop, 0)
                beep()
                print("Exited to MANUAL mode")

        elif current_mode == "track_8":
            line_track_8()
            if ir_cmd == "Ok":
                current_mode = "manual"
                car.move(car.Stop, 0)
                beep()
                print("Exited to MANUAL mode")

        elif current_mode == "avoidance":
            obstacle_avoidance()
            if ir_cmd == "Ok":
                current_mode = "manual"
                car.move(car.Stop, 0)
                beep()
                print("Exited to MANUAL mode")

        time.sleep(0.05)


# Run the main program
if __name__ == "__main__":
    main()
