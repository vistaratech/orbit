#include <Servo.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

const byte PAN_PIN = 5;
const byte TILT_PIN = 2;

const float PAN_MIN = 0.0f;
const float PAN_MAX = 180.0f;
const float TILT_MIN = 60.0f;
const float TILT_MAX = 120.0f;
const float CENTER_ANGLE = 90.0f;

// Standard Arduino Servo.h pulse range (544..2400 us for 0..180 deg)
const float MIN_PULSE_US = 544.0f;
const float MAX_PULSE_US = 2400.0f;
const float US_PER_DEG = (MAX_PULSE_US - MIN_PULSE_US) / 180.0f;

const unsigned long UPDATE_INTERVAL_US = 5000UL; // 200 Hz microsecond interpolation

Servo panServo;
Servo tiltServo;

float currentPanUs;
float currentTiltUs;
float targetPanUs;
float targetTiltUs;
int lastWrittenPanUs = -1;
int lastWrittenTiltUs = -1;

// Continuous exponential microsecond smoothing (avoids stop-start stick-slip)
bool instantMode = false;
float maxSpeedUsPerSec = 300.0f * US_PER_DEG;

unsigned long lastUpdateMicros = 0;
char inputLine[40];
byte inputLength = 0;

float angleToUs(float angle) {
  return MIN_PULSE_US + (angle / 180.0f) * (MAX_PULSE_US - MIN_PULSE_US);
}

void printHelp() {
  Serial.println(F("Commands: PAN <0-180>, TILT <60-120>, M <pan> <tilt>, SPEED <0|20-400>, PING, CENTER, HELP"));
}

bool parseAngle(char *value, float minimum, float maximum, float &angle) {
  if (value == NULL || *value == '\0') {
    return false;
  }

  char *end;
  double parsed = strtod(value, &end);
  if (*end != '\0' || parsed < minimum || parsed > maximum) {
    return false;
  }

  angle = (float)parsed;
  return true;
}

float stepServo(float current, float target, float maxVel, float dt) {
  if (instantMode) {
    return target;
  }
  float diff = target - current;
  if (fabsf(diff) <= 0.8f) {
    return target;
  }

  float alpha = 0.18f * (dt / 0.005f);
  if (alpha > 0.6f) alpha = 0.6f;
  float step = diff * alpha;

  float minStep = 240.0f * dt;
  if (fabsf(step) < minStep && fabsf(diff) >= minStep) {
    step = (diff > 0.0f) ? minStep : -minStep;
  }

  float maxStep = maxVel * dt;
  if (step > maxStep) step = maxStep;
  if (step < -maxStep) step = -maxStep;

  float next = current + step;
  if ((diff > 0.0f && next > target) || (diff < 0.0f && next < target)) {
    return target;
  }
  return next;
}

void updateServos() {
  unsigned long now = micros();
  if ((unsigned long)(now - lastUpdateMicros) < UPDATE_INTERVAL_US) {
    return;
  }
  float dt = (float)(unsigned long)(now - lastUpdateMicros) * 1e-6f;
  if (dt > 0.05f) dt = 0.005f;
  lastUpdateMicros = now;

  currentPanUs = stepServo(currentPanUs, targetPanUs, maxSpeedUsPerSec, dt);
  currentTiltUs = stepServo(currentTiltUs, targetTiltUs, maxSpeedUsPerSec, dt);

  int panOut = (int)(currentPanUs + 0.5f);
  int tiltOut = (int)(currentTiltUs + 0.5f);

  if (panOut != lastWrittenPanUs) {
    panServo.writeMicroseconds(panOut);
    lastWrittenPanUs = panOut;
  }
  if (tiltOut != lastWrittenTiltUs) {
    tiltServo.writeMicroseconds(tiltOut);
    lastWrittenTiltUs = tiltOut;
  }
}

void handleCommand(char *line) {
  char *command = strtok(line, " \t");
  char *arg1 = strtok(NULL, " \t");
  char *arg2 = strtok(NULL, " \t");
  char *extra = strtok(NULL, " \t");

  if (command == NULL) {
    return;
  }

  for (char *p = command; *p; ++p) {
    *p = (char)toupper((unsigned char)*p);
  }

  if (strcmp(command, "PING") == 0 && arg1 == NULL) {
    Serial.println(F("OK PONG"));
    return;
  }

  if (strcmp(command, "CENTER") == 0 && arg1 == NULL) {
    targetPanUs = angleToUs(CENTER_ANGLE);
    targetTiltUs = angleToUs(CENTER_ANGLE);
    Serial.println(F("OK CENTER"));
    return;
  }

  if (strcmp(command, "HELP") == 0 && arg1 == NULL) {
    printHelp();
    return;
  }

  if (strcmp(command, "M") == 0 || strcmp(command, "MOVE") == 0) {
    if (extra != NULL || arg1 == NULL || arg2 == NULL) {
      Serial.println(F("ERR Usage: M <0-180> <60-120>"));
      return;
    }
    float p, t;
    if (!parseAngle(arg1, PAN_MIN, PAN_MAX, p) || !parseAngle(arg2, TILT_MIN, TILT_MAX, t)) {
      Serial.println(F("ERR Range: PAN 0-180, TILT 60-120."));
      return;
    }
    targetPanUs = angleToUs(p);
    targetTiltUs = angleToUs(t);
    Serial.println(F("OK"));
    return;
  }

  if (arg2 != NULL || arg1 == NULL) {
    Serial.println(F("ERR Invalid command. Send HELP."));
    return;
  }

  float angle;
  if (strcmp(command, "PAN") == 0) {
    if (!parseAngle(arg1, PAN_MIN, PAN_MAX, angle)) {
      Serial.println(F("ERR PAN range is 0-180."));
      return;
    }
    targetPanUs = angleToUs(angle);
    Serial.print(F("OK PAN "));
    Serial.println(angle, 1);
    return;
  }

  if (strcmp(command, "TILT") == 0) {
    if (!parseAngle(arg1, TILT_MIN, TILT_MAX, angle)) {
      Serial.println(F("ERR TILT range is 60-120."));
      return;
    }
    targetTiltUs = angleToUs(angle);
    Serial.print(F("OK TILT "));
    Serial.println(angle, 1);
    return;
  }

  if (strcmp(command, "SPEED") == 0) {
    float spd;
    if (!parseAngle(arg1, 0.0f, 400.0f, spd) || (spd > 0.0f && spd < 20.0f)) {
      Serial.println(F("ERR SPEED is 0 (instant) or 20-400 deg/s."));
      return;
    }
    if (spd <= 0.0f) {
      instantMode = true;
    } else {
      instantMode = false;
      maxSpeedUsPerSec = spd * US_PER_DEG;
    }
    Serial.print(F("OK SPEED "));
    Serial.println(spd, 0);
    return;
  }

  Serial.println(F("ERR Unknown command. Send HELP."));
}

void setup() {
  Serial.begin(9600);
  currentPanUs = targetPanUs = angleToUs(CENTER_ANGLE);
  currentTiltUs = targetTiltUs = angleToUs(CENTER_ANGLE);

  lastWrittenPanUs = (int)(currentPanUs + 0.5f);
  lastWrittenTiltUs = (int)(currentTiltUs + 0.5f);

  panServo.attach(PAN_PIN);
  tiltServo.attach(TILT_PIN);
  panServo.writeMicroseconds(lastWrittenPanUs);
  tiltServo.writeMicroseconds(lastWrittenTiltUs);

  lastUpdateMicros = micros();
  Serial.println(F("UNO pan/tilt ready v2; PAN=D5, TILT=D2"));
  printHelp();
}

void loop() {
  while (Serial.available() > 0) {
    char incoming = (char)Serial.read();

    if (incoming == '\r') {
      continue;
    }

    if (incoming == '\n') {
      inputLine[inputLength] = '\0';
      handleCommand(inputLine);
      inputLength = 0;
      continue;
    }

    if (inputLength < sizeof(inputLine) - 1) {
      inputLine[inputLength++] = incoming;
    } else {
      inputLength = 0;
      Serial.println(F("ERR Command too long."));
    }
  }

  updateServos();
}
