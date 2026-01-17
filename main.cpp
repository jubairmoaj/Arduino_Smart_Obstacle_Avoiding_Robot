#include <Servo.h>

// --- PIN DEFINITIONS ---
const int trigPin = A0;
const int echoPin = A1;
const int servoPin = A2;
const int buzzerPin = 3; // NEW: Piezo Buzzer connected here

// Motor Driver Enable Pins
const int enAPin = 5;
const int enBPin = 6;

// Direction Pins
const int in1Pin = 8;
const int in2Pin = 9;
const int in3Pin = 10;
const int in4Pin = 11;

// --- SETTINGS ---
const int OBSTACLE_LIMIT = 30;
const int SPEED_CRUISE = 80;
const int SPEED_TURN = 70;
const int TURN_TIME = 140;
const int TURN_180_TIME = 300;
const int REVERSE_TIME = 500;

// --- MEMORY ---
int lastTurnDir = 2; // 1 = Left, 2 = Right

Servo headServo;

void setup() {
  Serial.begin(9600);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(enAPin, OUTPUT);
  pinMode(enBPin, OUTPUT);
  pinMode(in1Pin, OUTPUT);
  pinMode(in2Pin, OUTPUT);
  pinMode(in3Pin, OUTPUT);
  pinMode(in4Pin, OUTPUT);

  // NEW: Setup Buzzer
  pinMode(buzzerPin, OUTPUT);

  headServo.attach(servoPin);
  headServo.write(90);
  delay(500);
}

void loop() {
  int distance = readDistance();

  // If Front is Blocked
  if (distance > 0 && distance < OBSTACLE_LIMIT) {

    // 1. STOP immediately
    stopRobot();

    // --- NEW: LONG BEEP ---
    // Alert that obstacle is detected
    tone(buzzerPin, 1000); // 1kHz frequency
    delay(500);            // Long beep duration
    noTone(buzzerPin);     // Stop sound
    // ----------------------

    // 2. SCAN Surroundings
    int leftDist = lookLeft();
    delay(200);
    int rightDist = lookRight();
    delay(200);
    headServo.write(90); // Look forward
    delay(200);

    // --- 3. DECIDE DIRECTION ---

    // CASE A: TRAPPED! (Front, Left, AND Right are all blocked)
    if (leftDist < OBSTACLE_LIMIT && rightDist < OBSTACLE_LIMIT) {
       // 1. Back up out of the trap WITH MUSIC
       moveBackward();
       reverseWithMusic(REVERSE_TIME); // Replaces standard delay

       stopRobot();
       delay(200);

       // 2. Turn 180 degrees to escape
       turnLeft();
       delay(TURN_180_TIME);
    }

    // CASE B: Right is blocked, Go Left
    else if (rightDist < OBSTACLE_LIMIT) {
       turnLeft();
       delay(TURN_TIME);
       lastTurnDir = 1;
    }

    // CASE C: Left is blocked, Go Right
    else if (leftDist < OBSTACLE_LIMIT) {
       turnRight();
       delay(TURN_TIME);
       lastTurnDir = 2;
    }

    // CASE D: Both sides open (Use Memory/Momentum)
    else {
       if (lastTurnDir == 2) {
         turnRight();
         delay(TURN_TIME);
       } else {
         turnLeft();
         delay(TURN_TIME);
       }
    }

    // --- 4. VERIFY PATH (Safety Check) ---
    stopRobot();
    delay(200);
    int checkDist = readDistance();

    if (checkDist < OBSTACLE_LIMIT) {
      // Force another Reverse + U-Turn if still blocked
      moveBackward();
      reverseWithMusic(REVERSE_TIME); // Replaces standard delay

      turnLeft();
      delay(TURN_180_TIME);
    }

    // Finally, move forward
    moveForward();
    delay(300);

  } else {
    // Path is clear, keep moving
    moveForward();
  }

  delay(50);
}

// --- HELPER FUNCTIONS ---

// NEW: Function to play melody while waiting for reverse logic
void reverseWithMusic(int duration) {
  // We divide the duration into 4 notes to create a "melody"
  // ensuring the total time equals the requested duration
  int noteTime = duration / 4;

  // Play a "backing up" tune (Low-High-Low-High)
  tone(buzzerPin, 523); // C5
  delay(noteTime);
  tone(buzzerPin, 659); // E5
  delay(noteTime);
  tone(buzzerPin, 784); // G5
  delay(noteTime);
  tone(buzzerPin, 1046); // C6
  delay(noteTime);

  noTone(buzzerPin);
}

int readDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return 200;
  return duration * 0.034 / 2;
}

int lookLeft() {
  headServo.write(135);
  delay(500);
  return readDistance();
}

int lookRight() {
  headServo.write(45);
  delay(500);
  return readDistance();
}

void moveForward() {
  digitalWrite(in1Pin, HIGH);
  digitalWrite(in2Pin, LOW);
  digitalWrite(in3Pin, HIGH);
  digitalWrite(in4Pin, LOW);
  analogWrite(enAPin, SPEED_CRUISE);
  analogWrite(enBPin, SPEED_CRUISE);
}

void moveBackward() {
  digitalWrite(in1Pin, LOW);
  digitalWrite(in2Pin, HIGH);
  digitalWrite(in3Pin, LOW);
  digitalWrite(in4Pin, HIGH);
  analogWrite(enAPin, SPEED_CRUISE);
  analogWrite(enBPin, SPEED_CRUISE);
}

void turnLeft() {
  digitalWrite(in1Pin, LOW);
  digitalWrite(in2Pin, HIGH);
  digitalWrite(in3Pin, HIGH);
  digitalWrite(in4Pin, LOW);
  analogWrite(enAPin, SPEED_TURN);
  analogWrite(enBPin, SPEED_TURN);
}

void turnRight() {
  digitalWrite(in1Pin, HIGH);
  digitalWrite(in2Pin, LOW);
  digitalWrite(in3Pin, LOW);
  digitalWrite(in4Pin, HIGH);
  analogWrite(enAPin, SPEED_TURN);
  analogWrite(enBPin, SPEED_TURN);
}

void stopRobot() {
  digitalWrite(in1Pin, LOW);
  digitalWrite(in2Pin, LOW);
  digitalWrite(in3Pin, LOW);
  digitalWrite(in4Pin, LOW);
  analogWrite(enAPin, 0);
  analogWrite(enBPin, 0);
}