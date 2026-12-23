// Decides what the car does. Knows nothing about pins, so the same code runs
// on the Uno and in the simulation on a computer.
#pragma once
#include <stdint.h>

enum class State : uint8_t {
  Calibrate,  // learn what the room looks like without a fire
  Search,     // turn a little, look, repeat
  Watch,      // nothing found: stand still and keep looking
  Approach,   // drive towards the flame
  Spray,      // stopped, pump on, nozzle sweeping
  Check,      // pump off: is it out?
  BackOff,    // could not put it out: move away
  Stopped     // needs a person; press reset to start again
};

const char* stateName(State state);

struct Readings {
  int left, centre, right;  // raw sensor values, 0 to 1023, low means flame
};

struct Actions {
  int leftSpeed;   // -255 (backwards) to 255 (forwards)
  int rightSpeed;
  bool pump;
  int servo;       // degrees
};

class Brain {
 public:
  void begin(uint32_t now);
  Actions update(const Readings& raw, uint32_t now);

  State state() const { return state_; }
  int heatLeft() const { return heat_[0]; }
  int heatCentre() const { return heat_[1]; }
  int heatRight() const { return heat_[2]; }
  int firesPutOut() const { return firesPutOut_; }

 private:
  void enter(State next, uint32_t now);
  void readHeat(const Readings& raw);
  int strongest() const;
  int bearing() const;  // rough direction of the flame in degrees, right is positive
  void failedTry(State next, uint32_t now);
  Actions search(uint32_t now);
  Actions approach(uint32_t now);
  Actions spray(uint32_t now);

  State state_ = State::Calibrate;
  uint32_t since_ = 0;      // when this state began
  uint32_t lastSeen_ = 0;   // when a flame was last seen
  int32_t sum_[3] = {0, 0, 0};
  int samples_ = 0;
  int room_[3] = {0, 0, 0};  // normal light level
  int smooth_[3] = {0, 0, 0};
  int heat_[3] = {0, 0, 0};
  int turnTowards_ = 1;      // which way to search, 1 is right
  int aim_ = 0;
  int tries_ = 0;
  int firesPutOut_ = 0;
};
