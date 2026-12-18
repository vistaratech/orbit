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

const unsigned long UPDATE_INTERVAL_US = 5000UL; // 200 Hz servo interpolation
const unsigned long STREAM_GLIDE_MS = 46UL;    // Bridges 38ms serial packets cleanly

struct AxisState {
  Servo servo;
  float currentUs;
  float startUs;
  float targetUs;
  unsigned long moveStartMs;
  unsigned long moveDurationMs;
  int lastWrittenUs;
};

AxisState panAxis;
AxisState tiltAxis;

bool instantMode = true;
float maxSpeedUsPerMs = (400.0f * US_PER_DEG) / 1000.0f;

unsigned long lastUpdateMicros = 0;
char inputLine[40];
byte inputLength = 0;

float angleToUs(float angle) {
  return MIN_PULSE_US + (angle / 180.0f) * (MAX_PULSE_US - MIN_PULSE_US);
}

void writeAxisUs(AxisState &ax, float us) {
  int outUs = (int)(us + 0.5f);
  if (outUs != ax.lastWrittenUs) {
    ax.servo.writeMicroseconds(outUs);
    ax.lastWrittenUs = outUs;
  }
}

void setAxisTarget(AxisState &ax, float newTargetUs) {
  if (instantMode) {
    ax.currentUs = ax.startUs = ax.targetUs = newTargetUs;
    ax.moveDurationMs = 0;
    writeAxisUs(ax, newTargetUs);
    return;
  }

  if (fabsf(newTargetUs - ax.targetUs) < 0.5f) {
    return;
  }

  float dist = fabsf(newTargetUs - ax.currentUs);
  if (dist < 0.8f) {
    ax.currentUs = ax.startUs = ax.targetUs = newTargetUs;
    ax.moveDurationMs = 0;
    writeAxisUs(ax, newTargetUs);
    return;
  }

  ax.startUs = ax.currentUs;
  ax.targetUs = newTargetUs;
  unsigned long neededMs = (unsigned long)(dist / maxSpeedUsPerMs + 0.5f);
  ax.moveDurationMs = (neededMs > STREAM_GLIDE_MS) ? neededMs : STREAM_GLIDE_MS;
  ax.moveStartMs = millis();
}

void updateAxis(AxisState &ax, unsigned long nowMs) {
  if (instantMode || ax.moveDurationMs == 0) {
    return;
  }
  unsigned long elapsed = (unsigned long)(nowMs - ax.moveStartMs);
  if (elapsed >= ax.moveDurationMs) {
    ax.currentUs = ax.targetUs;
    ax.moveDurationMs = 0;
  } else {
    float t = (float)elapsed / (float)ax.moveDurationMs;
    ax.currentUs = ax.startUs + (ax.targetUs - ax.startUs) * t;
  }
  writeAxisUs(ax, ax.currentUs);
}

void updateServos() {
  unsigned long nowUs = micros();
  if ((unsigned long)(nowUs - lastUpdateMicros) < UPDATE_INTERVAL_US) {
    return;
  }
  lastUpdateMicros = nowUs;

  unsigned long nowMs = millis();
  updateAxis(panAxis, nowMs);
  updateAxis(tiltAxis, nowMs);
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
  if (*end != '\0' || !isfinite(parsed) || parsed < minimum || parsed > maximum) {
    return false;
  }

  angle = (float)parsed;
  return true;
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
    float centerUs = angleToUs(CENTER_ANGLE);
    setAxisTarget(panAxis, centerUs);
    setAxisTarget(tiltAxis, centerUs);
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
    setAxisTarget(panAxis, angleToUs(p));
    setAxisTarget(tiltAxis, angleToUs(t));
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
    setAxisTarget(panAxis, angleToUs(angle));
    Serial.print(F("OK PAN "));
    Serial.println(angle, 1);
    return;
  }

  if (strcmp(command, "TILT") == 0) {
    if (!parseAngle(arg1, TILT_MIN, TILT_MAX, angle)) {
      Serial.println(F("ERR TILT range is 60-120."));
      return;
    }
    setAxisTarget(tiltAxis, angleToUs(angle));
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
      maxSpeedUsPerMs = (spd * US_PER_DEG) / 1000.0f;
    }
    Serial.print(F("OK SPEED "));
    Serial.println(spd, 0);
    return;
  }

  Serial.println(F("ERR Unknown command. Send HELP."));
}

void initAxis(AxisState &ax, byte pin, float startAngle) {
  float us = angleToUs(startAngle);
  ax.currentUs = ax.startUs = ax.targetUs = us;
  ax.moveStartMs = 0;
  ax.moveDurationMs = 0;
  ax.lastWrittenUs = -1;
  ax.servo.attach(pin);
  writeAxisUs(ax, us);
}

void setup() {
  Serial.begin(115200);
  initAxis(panAxis, PAN_PIN, CENTER_ANGLE);
  initAxis(tiltAxis, TILT_PIN, CENTER_ANGLE);

  lastUpdateMicros = micros();
  Serial.println(F("UNO pan/tilt ready v2.4 (115200); PAN=D5, TILT=D2"));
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
