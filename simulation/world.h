// A small pretend room to try the brain in. All the physics here is estimated,
// not measured on the car.
#pragma once
#include <cmath>
#include <random>
#include <vector>

#include "../firebot/brain.h"

constexpr double PI = 3.14159265358979;
constexpr double STEP = 0.02;          // seconds
constexpr double NOSE = 0.12;          // car centre to front edge, metres
constexpr double WATER_REACH = 0.8;    // metres from the nozzle
constexpr double WATER_TO_PUT_OUT = 0.6;  // seconds of direct hits

struct Fire {
  double x, y;
  double startsAt = 0;
  bool stubborn = false;  // water does nothing
  double wet = 0;
  bool out = false;
};

struct Setup {
  double roomLight = 40;   // on the 0 to 1023 scale
  double noise = 6;
  double flicker = 0.12;
  double leftMotor = 1.0;  // real motors never match exactly
};

class World {
 public:
  World(std::vector<Fire> fires, Setup setup, unsigned seed)
      : fires(std::move(fires)), setup_(setup), random_(seed) {
    brain.begin(0);
  }

  double x = 0, y = 0, heading = PI / 2;
  double time = 0;
  std::vector<Fire> fires;
  Brain brain;
  Actions last{0, 0, false, 90};

  bool burning() const {
    for (const auto& f : fires)
      if (!f.out) return true;
    return false;
  }

  double nearestFire() const {
    double best = 99;
    for (const auto& f : fires)
      if (!f.out && time >= f.startsAt)
        best = std::min(best, std::hypot(f.x - noseX(), f.y - noseY()));
    return best;
  }

  double noseX() const { return x + NOSE * std::cos(heading); }
  double noseY() const { return y + NOSE * std::sin(heading); }
  double jetAngle() const { return heading - (last.servo - 90) * PI / 180; }

  void step() {
    // Sensor angles: positive is anticlockwise, so left is +30.
    Readings r{sense(30), sense(0), sense(-30)};
    last = brain.update(r, static_cast<uint32_t>(std::lround(time * 1000)));

    const double left = wheel(last.leftSpeed) * setup_.leftMotor;
    const double right = wheel(last.rightSpeed);
    const double v = (left + right) / 2;
    x += v * std::cos(heading) * STEP;
    y += v * std::sin(heading) * STEP;
    heading += (right - left) / 0.25 * STEP;  // wide value: skid steering slips

    if (last.pump) water();
    time += STEP;
  }

 private:
  static double angleBetween(double a, double b) { return std::remainder(a - b, 2 * PI); }

  // About 0.35 m/s at full speed, nothing below PWM 80.
  static double wheel(int pwm) {
    const int size = std::abs(pwm);
    if (size < 80) return 0;
    return (pwm > 0 ? 1 : -1) * 0.35 * (size - 80) / 175.0;
  }

  int sense(double offsetDegrees) {
    double light = setup_.roomLight + setup_.noise * normal_(random_);
    for (const auto& f : fires) {
      if (f.out || time < f.startsAt) continue;
      const double dx = f.x - noseX(), dy = f.y - noseY();
      const double distance = std::max(0.05, std::hypot(dx, dy));
      const double off =
          angleBetween(std::atan2(dy, dx), heading + offsetDegrees * PI / 180);
      const double view = std::exp(-std::pow(off / (28 * PI / 180), 2));
      light += 85.0 / (distance * distance) * view * (1 + setup_.flicker * normal_(random_));
    }
    return static_cast<int>(std::min(1023.0, std::max(0.0, 1023 - light)));
  }

  void water() {
    for (auto& f : fires) {
      if (f.out || f.stubborn || time < f.startsAt) continue;
      const double dx = f.x - noseX(), dy = f.y - noseY();
      const double off = angleBetween(std::atan2(dy, dx), jetAngle());
      if (std::hypot(dx, dy) < WATER_REACH && std::fabs(off) < 6 * PI / 180) f.wet += STEP;
      if (f.wet >= WATER_TO_PUT_OUT) f.out = true;
    }
  }

  Setup setup_;
  std::mt19937 random_;
  std::normal_distribution<double> normal_{0, 1};
};
