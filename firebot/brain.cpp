#include "brain.h"

#include "config.h"

using namespace config;

namespace {

int limit(int value, int low, int high) {
  return value < low ? low : (value > high ? high : value);
}

const Actions STAND_STILL = {0, 0, false, SERVO_CENTRE};

Actions drive(int left, int right) { return {left, right, false, SERVO_CENTRE}; }

}  // namespace

const char* stateName(State state) {
  switch (state) {
    case State::Calibrate: return "calibrate";
    case State::Search: return "search";
    case State::Watch: return "watch";
    case State::Approach: return "approach";
    case State::Spray: return "spray";
    case State::Check: return "check";
    case State::BackOff: return "back off";
    case State::Stopped: return "stopped";
  }
  return "?";
}

void Brain::begin(uint32_t now) {
  *this = Brain();
  since_ = lastSeen_ = now;
}

void Brain::enter(State next, uint32_t now) {
  state_ = next;
  since_ = now;
}

void Brain::readHeat(const Readings& raw) {
  const int value[3] = {raw.left, raw.centre, raw.right};
  for (int i = 0; i < 3; i++) {
    const int light = 1023 - limit(value[i], 0, 1023);
    // A flame flickers, so follow the reading gradually.
    smooth_[i] += (light - smooth_[i]) / 4;
    heat_[i] = limit(smooth_[i] - room_[i], 0, 1023);
  }
}

int Brain::strongest() const {
  int most = heat_[0];
  if (heat_[1] > most) most = heat_[1];
  if (heat_[2] > most) most = heat_[2];
  return most;
}

int Brain::bearing() const {
  const int32_t total = (int32_t)heat_[0] + heat_[1] + heat_[2];
  if (total == 0) return 0;
  return (int32_t)SENSOR_ANGLE * (heat_[2] - heat_[0]) / total;
}

// Too many failures in a row means something is wrong: an empty bottle, a
// blocked hose, or sunlight that looks like a fire.
void Brain::failedTry(State next, uint32_t now) {
  tries_++;
  enter(tries_ >= MAX_TRIES ? State::BackOff : next, now);
}

Actions Brain::update(const Readings& raw, uint32_t now) {
  if (state_ == State::Calibrate) {
    const int value[3] = {raw.left, raw.centre, raw.right};
    for (int i = 0; i < 3; i++) sum_[i] += 1023 - limit(value[i], 0, 1023);
    samples_++;
    if (now - since_ >= CALIBRATE_MS) {
      for (int i = 0; i < 3; i++) {
        smooth_[i] = sum_[i] / samples_;
        // The limit means a fire that is already burning is not learned as normal.
        room_[i] = limit(smooth_[i], 0, MAX_ROOM_LIGHT);
      }
      enter(State::Search, now);
    }
    return STAND_STILL;
  }

  readHeat(raw);
  if (strongest() >= HEAT_SEEN) lastSeen_ = now;

  switch (state_) {
    case State::Search:
      return search(now);

    case State::Watch:
      if (strongest() >= HEAT_SEEN) {
        enter(State::Approach, now);
      } else if (now - since_ >= WATCH_MS) {
        enter(State::Search, now);
      }
      return STAND_STILL;

    case State::Approach:
      return approach(now);

    case State::Spray:
      return spray(now);

    case State::Check:
      if (now - since_ < CHECK_MS) return STAND_STILL;
      if (strongest() < HEAT_OUT) {
        firesPutOut_++;
        tries_ = 0;
        enter(State::Search, now);  // there may be another one
      } else {
        failedTry(State::Approach, now);
      }
      return STAND_STILL;

    case State::BackOff:
      if (now - since_ >= BACK_OFF_MS) {
        enter(State::Stopped, now);
        return STAND_STILL;
      }
      return drive(-SPEED_DRIVE, -SPEED_DRIVE);

    default:
      return STAND_STILL;
  }
}

// Turning in small steps gives the sensors a still moment to look. The car has
// no distance sensor, so it never drives around blindly: it turns on the spot
// until it sees something.
Actions Brain::search(uint32_t now) {
  if (strongest() >= HEAT_SEEN) {
    enter(State::Approach, now);
    return STAND_STILL;
  }
  const uint32_t step = LOOK_MS + TURN_MS;
  const uint32_t elapsed = now - since_;
  if (elapsed >= step * LOOKS_PER_SEARCH) {
    enter(State::Watch, now);
    return STAND_STILL;
  }
  if (elapsed % step < LOOK_MS) return STAND_STILL;
  return drive(SPEED_TURN * turnTowards_, -SPEED_TURN * turnTowards_);
}

Actions Brain::approach(uint32_t now) {
  if (now - lastSeen_ >= LOST_MS) {
    enter(State::Search, now);
    return STAND_STILL;
  }
  if (now - since_ >= APPROACH_MAX_MS) {
    failedTry(State::Search, now);
    return STAND_STILL;
  }

  const int angle = bearing();
  if (angle != 0) turnTowards_ = angle > 0 ? 1 : -1;

  // Fire well off to one side: turn on the spot to face it first.
  const bool facing = heat_[1] >= heat_[0] && heat_[1] >= heat_[2];
  if (!facing) return drive(SPEED_TURN * turnTowards_, -SPEED_TURN * turnTowards_);

  if (heat_[1] >= HEAT_CLOSE) {
    aim_ = angle;
    enter(State::Spray, now);
    return STAND_STILL;
  }

  const int correction = STEER * angle / SENSOR_ANGLE;
  return drive(limit(SPEED_DRIVE + correction, SPEED_MIN, 255),
               limit(SPEED_DRIVE - correction, SPEED_MIN, 255));
}

Actions Brain::spray(uint32_t now) {
  const uint32_t elapsed = now - since_;
  if (elapsed >= SPRAY_MS) {
    enter(State::Check, now);
    return STAND_STILL;
  }
  // Sweep centre, right, left and back to centre, around the fire.
  const int round = 4 * SWEEP;
  const int step = (int)((elapsed / SWEEP_STEP_MS) % round);
  int offset = step;
  if (step > SWEEP) offset = 2 * SWEEP - step;
  if (step > 3 * SWEEP) offset = step - round;
  const int servo = SERVO_CENTRE + SERVO_DIRECTION * (aim_ + offset);
  return {0, 0, true, limit(servo, 0, 180)};
}
