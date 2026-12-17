#include <Servo.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

const byte PAN_PIN = 5;
const byte TILT_PIN = 2;

const int PAN_MIN = 0;
const int PAN_MAX = 180;
const int TILT_MIN = 60;
const int TILT_MAX = 120;
const int CENTER_ANGLE = 90;

Servo panServo;
Servo tiltServo;
char inputLine[32];
byte inputLength = 0;

void printHelp() {
  Serial.println(F("Commands: PAN <0-180>, TILT <60-120>, CENTER, HELP"));
}

bool parseAngle(char *value, int minimum, int maximum, int &angle) {
  if (value == NULL || *value == '\0') {
    return false;
  }

  char *end;
  long parsed = strtol(value, &end, 10);
  if (*end != '\0' || parsed < minimum || parsed > maximum) {
    return false;
  }

  angle = (int)parsed;
  return true;
}

void handleCommand(char *line) {
  char *command = strtok(line, " \t");
  char *argument = strtok(NULL, " \t");
  char *extra = strtok(NULL, " \t");

  if (command == NULL) {
    return;
  }

  for (char *p = command; *p; ++p) {
    *p = (char)toupper((unsigned char)*p);
  }

  if (strcmp(command, "CENTER") == 0 && argument == NULL) {
    panServo.write(CENTER_ANGLE);
    tiltServo.write(CENTER_ANGLE);
    Serial.println(F("OK CENTER"));
    return;
  }

  if (strcmp(command, "HELP") == 0 && argument == NULL) {
    printHelp();
    return;
  }

  if (extra != NULL || argument == NULL) {
    Serial.println(F("ERR Invalid command. Send HELP."));
    return;
  }

  int angle;
  if (strcmp(command, "PAN") == 0) {
    if (!parseAngle(argument, PAN_MIN, PAN_MAX, angle)) {
      Serial.println(F("ERR PAN range is 0-180."));
      return;
    }
    panServo.write(angle);
    Serial.print(F("OK PAN "));
    Serial.println(angle);
    return;
  }

  if (strcmp(command, "TILT") == 0) {
    if (!parseAngle(argument, TILT_MIN, TILT_MAX, angle)) {
      Serial.println(F("ERR TILT range is 60-120."));
      return;
    }
    tiltServo.write(angle);
    Serial.print(F("OK TILT "));
    Serial.println(angle);
    return;
  }

  Serial.println(F("ERR Unknown command. Send HELP."));
}

void setup() {
  Serial.begin(9600);
  panServo.attach(PAN_PIN);
  tiltServo.attach(TILT_PIN);
  panServo.write(CENTER_ANGLE);
  tiltServo.write(CENTER_ANGLE);

  Serial.println(F("UNO pan/tilt ready; PAN=D5, TILT=D2"));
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
}
