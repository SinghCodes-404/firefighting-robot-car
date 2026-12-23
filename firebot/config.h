// Every pin and every number you may need to tune, in one place.
#pragma once
#include <stdint.h>

namespace config {

// --- Pins (Arduino Uno) -----------------------------------------------------
// The Servo library takes PWM away from pins 9 and 10, so the two motor speed
// pins are on 5 and 6.
constexpr uint8_t PIN_FLAME_LEFT = 14;    // A0
constexpr uint8_t PIN_FLAME_CENTRE = 15;  // A1
constexpr uint8_t PIN_FLAME_RIGHT = 16;   // A2

constexpr uint8_t PIN_LEFT_SPEED = 5;      // L298N ENA
constexpr uint8_t PIN_LEFT_FORWARD = 2;    // L298N IN1
constexpr uint8_t PIN_LEFT_BACKWARD = 4;   // L298N IN2
constexpr uint8_t PIN_RIGHT_FORWARD = 7;   // L298N IN3
constexpr uint8_t PIN_RIGHT_BACKWARD = 8;  // L298N IN4
constexpr uint8_t PIN_RIGHT_SPEED = 6;     // L298N ENB

constexpr uint8_t PIN_SERVO = 9;
constexpr uint8_t PIN_PUMP = 10;  // gate of the pump's transistor
constexpr uint8_t PIN_LED = 13;   // the light on the Uno itself

// --- Flame sensors ----------------------------------------------------------
// The sensors read LOW when they see a flame. The code turns that into "heat":
// 0 is the normal room, larger is a stronger flame.
constexpr int HEAT_SEEN = 60;         // above this, something is burning
constexpr int HEAT_CLOSE = 600;       // above this, the car is near enough to spray
constexpr int HEAT_OUT = 40;          // below this, the fire counts as out
constexpr int MAX_ROOM_LIGHT = 300;   // never treat more than this as normal light
constexpr int SENSOR_ANGLE = 30;      // how far the side sensors point outwards, degrees

// --- Driving (speeds are PWM values, 0 to 255) --------------------------------
constexpr int SPEED_DRIVE = 150;
constexpr int SPEED_TURN = 170;
constexpr int SPEED_MIN = 100;        // below this the motors hum but do not turn
constexpr int STEER = 90;             // how sharply it corrects while driving

// --- Nozzle -----------------------------------------------------------------
constexpr int SERVO_CENTRE = 90;
constexpr int SERVO_DIRECTION = 1;    // set to -1 if the nozzle turns the wrong way
constexpr int SWEEP = 15;             // degrees to each side of the fire
constexpr uint32_t SWEEP_STEP_MS = 20;  // time for each degree

// --- Timing, in milliseconds ----------------------------------------------------
constexpr uint32_t CALIBRATE_MS = 2000;
constexpr uint32_t LOOK_MS = 350;       // stand still and look
constexpr uint32_t TURN_MS = 220;       // then turn a little
constexpr int LOOKS_PER_SEARCH = 24;    // enough small turns for more than a full circle
constexpr uint32_t WATCH_MS = 15000;    // rest between searches, still looking
constexpr uint32_t LOST_MS = 600;       // flame gone this long: search again
constexpr uint32_t APPROACH_MAX_MS = 20000;
constexpr uint32_t SPRAY_MS = 3000;     // the pump never runs longer than this at once
constexpr uint32_t CHECK_MS = 1500;     // wait for the water to settle, then look
constexpr uint32_t BACK_OFF_MS = 700;
constexpr int MAX_TRIES = 4;            // then back away and stop

}  // namespace config
