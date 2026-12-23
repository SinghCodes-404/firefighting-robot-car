// Firefighting robot car, version 2.
//
// This file only talks to the hardware. The decisions are in brain.cpp and the
// pins and settings are in config.h.

#include <Servo.h>
#include <avr/wdt.h>

#include "brain.h"
#include "config.h"

using namespace config;

constexpr uint32_t STEP_MS = 20;  // 50 decisions a second
constexpr uint32_t REPORT_MS = 250;

Brain brain;
Servo nozzle;
uint32_t lastStep = 0;
uint32_t lastReport = 0;
State lastState = State::Calibrate;

void driveSide(uint8_t speedPin, uint8_t forwardPin, uint8_t backwardPin, int speed) {
  digitalWrite(forwardPin, speed > 0 ? HIGH : LOW);
  digitalWrite(backwardPin, speed < 0 ? HIGH : LOW);
  analogWrite(speedPin, abs(speed));
}

void apply(const Actions& actions) {
  digitalWrite(PIN_PUMP, actions.pump ? HIGH : LOW);
  driveSide(PIN_LEFT_SPEED, PIN_LEFT_FORWARD, PIN_LEFT_BACKWARD, actions.leftSpeed);
  driveSide(PIN_RIGHT_SPEED, PIN_RIGHT_FORWARD, PIN_RIGHT_BACKWARD, actions.rightSpeed);
  nozzle.write(actions.servo);
}

// One line for the Serial Monitor: use it to tune config.h.
void report(uint32_t now) {
  const bool changed = brain.state() != lastState;
  if (!changed && now - lastReport < REPORT_MS) return;
  lastReport = now;
  lastState = brain.state();
  Serial.print(stateName(brain.state()));
  Serial.print(F("  heat left "));
  Serial.print(brain.heatLeft());
  Serial.print(F("  centre "));
  Serial.print(brain.heatCentre());
  Serial.print(F("  right "));
  Serial.print(brain.heatRight());
  Serial.print(F("  fires out "));
  Serial.println(brain.firesPutOut());
}

void setup() {
  // Pump and motors off before anything else.
  const uint8_t outputs[] = {PIN_PUMP, PIN_LEFT_SPEED, PIN_LEFT_FORWARD, PIN_LEFT_BACKWARD,
                             PIN_RIGHT_SPEED, PIN_RIGHT_FORWARD, PIN_RIGHT_BACKWARD, PIN_LED};
  for (uint8_t pin : outputs) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
  nozzle.attach(PIN_SERVO);
  nozzle.write(SERVO_CENTRE);
  Serial.begin(9600);
  brain.begin(millis());
  // If the program ever hangs, the Uno restarts, which stops motors and pump.
  wdt_enable(WDTO_500MS);
}

void loop() {
  wdt_reset();
  const uint32_t now = millis();
  if (now - lastStep < STEP_MS) return;
  lastStep = now;

  const Readings readings = {analogRead(PIN_FLAME_LEFT), analogRead(PIN_FLAME_CENTRE),
                             analogRead(PIN_FLAME_RIGHT)};
  apply(brain.update(readings, now));

  // Light on while it deals with a fire, blinking when it needs a person.
  const bool blink = brain.state() == State::Stopped && (now / 250) % 2 == 0;
  const bool busy = brain.state() == State::Approach || brain.state() == State::Spray ||
                    brain.state() == State::Check;
  digitalWrite(PIN_LED, blink || busy ? HIGH : LOW);
  report(now);
}
