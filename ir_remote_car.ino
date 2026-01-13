/*
 * ACEBOTT Smart Car - IR Remote Control
 *
 * Control your ACEBOTT QD001 Smart Car using the included IR remote.
 *
 * Button Mapping:
 *   Up/Down/Left/Right = Movement
 *   OK = Stop / Exit modes
 *   0 = Manual, 2 = Follow, 4 = Round Track, 5 = Figure-8, 6 = Avoidance
 *   1/3 = Strafe Left/Right
 *   7/8/9 = Slow/Medium/Fast speed
 *   * = Toggle LEDs, # = Play Music
 *
 * Board: ESP32 Dev Module
 */

#include <IRremote.h>
#include <ESP32Servo.h>

// ============ PIN CONFIGURATION ============
#define IR_PIN          4
#define SERVO_PIN       25
#define ULTRASONIC_TRIG 13
#define ULTRASONIC_ECHO 14
#define LED_PIN_1       2
#define LED_PIN_2       12
#define BUZZER_PIN      33
#define LINE_TRACK_L    39
#define LINE_TRACK_M    36
#define LINE_TRACK_R    35

// Motor control pins (74HC595 shift register)
#define PWM1_PIN        19
#define PWM2_PIN        23
#define SHCP_PIN        18
#define EN_PIN          16
#define DATA_PIN        5
#define STCP_PIN        17

// ============ MOTOR DIRECTION CONSTANTS ============
#define DIR_FORWARD       163
#define DIR_BACKWARD      92
#define DIR_MOVE_LEFT     106
#define DIR_MOVE_RIGHT    149
#define DIR_STOP          0
#define DIR_CONTRAROTATE  83
#define DIR_CLOCKWISE     172

// ============ IR REMOTE CODES ============
// These are the decoded values for the ACEBOTT IR remote
#define IR_UP     0x62    // 98
#define IR_DOWN   0xA8    // 168
#define IR_LEFT   0x22    // 34
#define IR_RIGHT  0xC2    // 194
#define IR_OK     0x02    // 2
#define IR_STAR   0x42    // 66
#define IR_HASH   0x52    // 82
#define IR_0      0x4A    // 74
#define IR_1      0x68    // 104
#define IR_2      0x98    // 152
#define IR_3      0xB0    // 176
#define IR_4      0x30    // 48
#define IR_5      0x18    // 24
#define IR_6      0x7A    // 122
#define IR_7      0x10    // 16
#define IR_8      0x38    // 56
#define IR_9      0x5A    // 90

// ============ GLOBAL VARIABLES ============
Servo servoHead;
int speeds = 220;
int blackLine = 2000;
int offRoad = 4000;
String currentMode = "manual";
bool ledsOn = false;
int musicToggle = 0;
unsigned long lastCmdTime = 0;

// ============ MOTOR CONTROL FUNCTIONS ============

void shiftOut(uint8_t dataPin, uint8_t clockPin, uint8_t bitOrder, uint8_t val) {
  for (int i = 0; i < 8; i++) {
    if (bitOrder == MSBFIRST) {
      digitalWrite(dataPin, !!(val & (1 << (7 - i))));
    } else {
      digitalWrite(dataPin, !!(val & (1 << i)));
    }
    digitalWrite(clockPin, HIGH);
    digitalWrite(clockPin, LOW);
  }
}

void carMove(uint8_t dir, int speed) {
  digitalWrite(EN_PIN, LOW);

  // Set PWM speed (0-255 mapped to 0-1023 for ESP32)
  int pwmValue = speed * 4;
  ledcWrite(0, pwmValue);  // PWM channel 0 for motor 1
  ledcWrite(1, pwmValue);  // PWM channel 1 for motor 2

  // Shift out direction
  digitalWrite(STCP_PIN, LOW);
  shiftOut(DATA_PIN, SHCP_PIN, MSBFIRST, dir);
  digitalWrite(STCP_PIN, HIGH);
}

void carStop() {
  carMove(DIR_STOP, 0);
}

void carForward(int speed) {
  carMove(DIR_FORWARD, speed);
}

void carBackward(int speed) {
  carMove(DIR_BACKWARD, speed);
}

void carLeft(int speed) {
  carMove(DIR_CONTRAROTATE, speed);
}

void carRight(int speed) {
  carMove(DIR_CLOCKWISE, speed);
}

void carStrafeLeft(int speed) {
  carMove(DIR_MOVE_LEFT, speed);
}

void carStrafeRight(int speed) {
  carMove(DIR_MOVE_RIGHT, speed);
}

// ============ SENSOR FUNCTIONS ============

float readUltrasonic() {
  digitalWrite(ULTRASONIC_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(ULTRASONIC_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_TRIG, LOW);

  long duration = pulseIn(ULTRASONIC_ECHO, HIGH, 30000);
  if (duration == 0) return 999.0;

  float distance = duration * 0.034 / 2.0;
  return distance;
}

int readLineSensor(char sensor) {
  switch (sensor) {
    case 'L': return analogRead(LINE_TRACK_L);
    case 'M': return analogRead(LINE_TRACK_M);
    case 'R': return analogRead(LINE_TRACK_R);
    default: return 0;
  }
}

// ============ OUTPUT FUNCTIONS ============

void toggleLEDs() {
  ledsOn = !ledsOn;
  digitalWrite(LED_PIN_1, ledsOn ? HIGH : LOW);
  digitalWrite(LED_PIN_2, ledsOn ? HIGH : LOW);
  Serial.print("LEDs: ");
  Serial.println(ledsOn ? "ON" : "OFF");
}

void playTone(int freq, int duration) {
  if (freq > 0) {
    ledcWriteTone(2, freq);  // PWM channel 2 for buzzer
    delay(duration);
    ledcWriteTone(2, 0);
  }
  delay(10);
}

void beep() {
  playTone(1000, 100);
}

void playMusicA() {
  // Twinkle Twinkle Little Star
  int notes[] = {262, 262, 392, 392, 440, 440, 392, 349, 349, 330, 330, 294, 294, 262};
  int durations[] = {500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500, 500};

  for (int i = 0; i < 14; i++) {
    playTone(notes[i], durations[i]);
  }
}

void playMusicB() {
  // Jingle Bells (partial)
  int notes[] = {330, 330, 330, 330, 330, 330, 330, 392, 262, 294, 330};
  int durations[] = {500, 500, 1000, 500, 500, 1000, 500, 500, 500, 500, 1000};

  for (int i = 0; i < 11; i++) {
    playTone(notes[i], durations[i]);
  }
}

// ============ MODE FUNCTIONS ============

void obstacleAvoidance() {
  servoHead.write(90);
  delay(100);
  float middleDist = readUltrasonic();

  if (middleDist <= 25) {
    carStop();
    delay(300);

    // Look right
    servoHead.write(45);
    delay(400);
    float rightDist = readUltrasonic();

    // Look left
    servoHead.write(135);
    delay(400);
    float leftDist = readUltrasonic();

    // Return to center
    servoHead.write(90);

    if (leftDist < 10 && rightDist < 10) {
      carBackward(180);
      delay(1000);
      carLeft(220);
      delay(500);
    } else if (rightDist < leftDist) {
      carBackward(180);
      delay(500);
      carLeft(220);
      delay(500);
    } else {
      carBackward(180);
      delay(500);
      carRight(220);
      delay(500);
    }
  } else {
    carForward(150);
  }
}

void followMode() {
  servoHead.write(90);
  float dist = readUltrasonic();

  if (dist < 15) {
    carBackward(200);
  } else if (dist >= 15 && dist <= 20) {
    carStop();
  } else if (dist > 20 && dist <= 25) {
    carForward(speeds - 70);
  } else if (dist > 25 && dist <= 50) {
    carForward(220);
  } else {
    carStop();
  }
}

void lineTrackRound() {
  int leftVal = readLineSensor('L');
  int rightVal = readLineSensor('R');

  if (leftVal < blackLine && rightVal < blackLine) {
    carForward(150);
  } else if (leftVal >= blackLine && rightVal < blackLine) {
    carLeft(150);
  } else if (leftVal < blackLine && rightVal >= blackLine) {
    carRight(150);
  } else {
    carStop();
  }
}

void lineTrack8() {
  servoHead.write(90);
  int leftVal = readLineSensor('L');
  int midVal = readLineSensor('M');
  int rightVal = readLineSensor('R');

  if (leftVal < blackLine && midVal >= blackLine && rightVal < blackLine) {
    carForward(200);
  } else if (leftVal < blackLine && midVal >= blackLine && rightVal >= blackLine) {
    carForward(180);
  } else if (leftVal >= blackLine && midVal >= blackLine && rightVal < blackLine) {
    carForward(180);
  } else if (leftVal >= blackLine && midVal < blackLine && rightVal < blackLine) {
    carLeft(220);
  } else if (leftVal < blackLine && midVal < blackLine && rightVal >= blackLine) {
    carRight(220);
  } else if (leftVal >= offRoad && midVal >= offRoad && rightVal >= offRoad) {
    carStop();
  }
}

// ============ IR COMMAND PROCESSING ============

void processIRCommand(uint8_t cmd) {
  Serial.print("IR Command: 0x");
  Serial.println(cmd, HEX);

  // Mode selection
  switch (cmd) {
    case IR_0:
      currentMode = "manual";
      carStop();
      beep();
      Serial.println("Mode: MANUAL");
      return;

    case IR_2:
      currentMode = "follow";
      beep();
      Serial.println("Mode: FOLLOW");
      return;

    case IR_4:
      currentMode = "track_round";
      beep();
      Serial.println("Mode: LINE TRACK (Round)");
      return;

    case IR_5:
      currentMode = "track_8";
      beep();
      Serial.println("Mode: LINE TRACK (Figure-8)");
      return;

    case IR_6:
      currentMode = "avoidance";
      beep();
      Serial.println("Mode: OBSTACLE AVOIDANCE");
      return;

    // Speed control
    case IR_7:
      speeds = 130;
      beep();
      Serial.println("Speed: SLOW (130)");
      return;

    case IR_8:
      speeds = 190;
      beep();
      Serial.println("Speed: MEDIUM (190)");
      return;

    case IR_9:
      speeds = 255;
      beep();
      Serial.println("Speed: FAST (255)");
      return;

    // LED toggle
    case IR_STAR:
      toggleLEDs();
      return;

    // Music
    case IR_HASH:
      carStop();
      if (musicToggle == 0) {
        playMusicA();
      } else {
        playMusicB();
      }
      musicToggle = 1 - musicToggle;
      return;
  }

  // Manual movement controls (only in manual mode)
  if (currentMode == "manual") {
    switch (cmd) {
      case IR_UP:
        carForward(speeds);
        break;
      case IR_DOWN:
        carBackward(speeds);
        break;
      case IR_LEFT:
        carLeft(speeds);
        break;
      case IR_RIGHT:
        carRight(speeds);
        break;
      case IR_1:
        carStrafeLeft(speeds);
        break;
      case IR_3:
        carStrafeRight(speeds);
        break;
      case IR_OK:
        carStop();
        Serial.println("STOPPED");
        break;
    }
  }

  // OK button exits autonomous modes
  if (cmd == IR_OK && currentMode != "manual") {
    currentMode = "manual";
    carStop();
    beep();
    Serial.println("Exited to MANUAL mode");
  }
}

// ============ SETUP ============

void setup() {
  Serial.begin(115200);

  // Initialize motor pins
  pinMode(SHCP_PIN, OUTPUT);
  pinMode(EN_PIN, OUTPUT);
  pinMode(DATA_PIN, OUTPUT);
  pinMode(STCP_PIN, OUTPUT);

  // Setup PWM for motors (channels 0 and 1)
  ledcSetup(0, 500, 10);  // Channel 0, 500Hz, 10-bit
  ledcSetup(1, 500, 10);  // Channel 1, 500Hz, 10-bit
  ledcAttachPin(PWM1_PIN, 0);
  ledcAttachPin(PWM2_PIN, 1);

  // Setup PWM for buzzer (channel 2)
  ledcSetup(2, 2000, 8);  // Channel 2, 2000Hz, 8-bit
  ledcAttachPin(BUZZER_PIN, 2);

  // Initialize ultrasonic pins
  pinMode(ULTRASONIC_TRIG, OUTPUT);
  pinMode(ULTRASONIC_ECHO, INPUT);

  // Initialize LED pins
  pinMode(LED_PIN_1, OUTPUT);
  pinMode(LED_PIN_2, OUTPUT);
  digitalWrite(LED_PIN_1, LOW);
  digitalWrite(LED_PIN_2, LOW);

  // Initialize servo
  servoHead.attach(SERVO_PIN);
  servoHead.write(90);

  // Initialize IR receiver
  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);

  // Stop car initially
  carStop();

  Serial.println("========================================");
  Serial.println("ACEBOTT Smart Car - IR Remote Control");
  Serial.println("========================================");
  Serial.println("Button Mapping:");
  Serial.println("  0=Manual, 2=Follow, 4=Round Track");
  Serial.println("  5=Figure-8, 6=Obstacle Avoidance");
  Serial.println("  7/8/9 = Slow/Medium/Fast speed");
  Serial.println("  * = LEDs, # = Music, OK = Stop");
  Serial.println("========================================");
}

// ============ MAIN LOOP ============

void loop() {
  // Check for IR commands
  if (IrReceiver.decode()) {
    uint8_t cmd = IrReceiver.decodedIRData.command;
    if (cmd != 0) {
      lastCmdTime = millis();
      processIRCommand(cmd);
    }
    IrReceiver.resume();
  }

  // Execute current mode behavior
  if (currentMode == "manual") {
    // Auto-stop after 300ms of no commands
    if (millis() - lastCmdTime > 300) {
      carStop();
    }
  } else if (currentMode == "follow") {
    followMode();
  } else if (currentMode == "track_round") {
    lineTrackRound();
  } else if (currentMode == "track_8") {
    lineTrack8();
  } else if (currentMode == "avoidance") {
    obstacleAvoidance();
  }

  delay(50);
}
