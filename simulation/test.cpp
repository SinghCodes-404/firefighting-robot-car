// Runs the car's real decision code in the pretend room and checks what it does.
#include <cstdio>
#include <string>

#include "../firebot/config.h"
#include "world.h"

static int failures = 0;

static void check(bool ok, const std::string& what) {
  std::printf("%s  %s\n", ok ? "pass" : "FAIL", what.c_str());
  if (!ok) failures++;
}

struct Result {
  bool allOut;
  bool safe = true;          // pump only while standing still, never too long
  double closest = 99;       // nose to fire
  double seconds = 0;
  double sprayed = 0;
  State end;
};

static Result run(World world, double seconds) {
  Result r;
  double pumpFor = 0;
  while (world.time < seconds) {
    world.step();
    const Actions& a = world.last;
    if (a.pump) {
      pumpFor += STEP;
      r.sprayed += STEP;
      if (a.leftSpeed || a.rightSpeed) r.safe = false;
    } else {
      pumpFor = 0;
    }
    if (pumpFor > config::SPRAY_MS / 1000.0 + 2 * STEP) r.safe = false;
    r.closest = std::min(r.closest, world.nearestFire());
    if (world.burning()) r.seconds = world.time;
  }
  r.allOut = !world.burning();
  r.end = world.brain.state();
  return r;
}

static std::vector<Fire> fireAt(double distance, double degrees) {
  const double a = (90 + degrees) * PI / 180;
  return {{distance * std::cos(a), distance * std::sin(a)}};
}

int main() {
  const Setup room;

  for (int degrees : {0, 60, 180, -90}) {
    const Result r = run(World(fireAt(1.0, degrees), room, 1), 60);
    check(r.allOut && r.safe, "puts out a fire 1 m away at " + std::to_string(degrees) + " degrees");
  }
  {
    World w({{0.0, 1.0}, {-0.7, -0.1}}, room, 2);
    const Result r = run(w, 90);
    check(r.allOut && r.safe, "puts out two fires, one after the other");
  }
  {
    World w({{0.3, 0.9, 40.0}}, room, 3);
    const Result r = run(w, 100);
    check(r.allOut, "notices a fire that starts later, while it is resting");
  }
  {
    const Result r = run(World({}, room, 4), 120);
    check(r.sprayed == 0 && r.end != State::Stopped, "no fire: never sprays");
  }
  {
    Setup bright = room;
    bright.roomLight = 250;
    const Result none = run(World({}, bright, 5), 60);
    const Result fire = run(World(fireAt(0.9, 30), bright, 5), 60);
    check(none.sprayed == 0 && fire.allOut, "bright room: still tells a fire from the light");
  }
  {
    auto fires = fireAt(0.8, 0);
    fires[0].stubborn = true;
    const Result r = run(World(fires, room, 6), 120);
    check(r.end == State::Stopped && r.safe &&
              r.sprayed < config::MAX_TRIES * config::SPRAY_MS / 1000.0 + 1,
          "fire that will not go out: gives up, backs away and stops");
  }
  {
    // The clock on an Uno starts again from zero after about 50 days.
    Brain b;
    uint32_t now = 0xFFFFFFFFu - 1000;
    b.begin(now);
    for (int i = 0; i < 150; i++) b.update({1000, 1000, 1000}, now += 20);
    check(b.state() == State::Search, "keeps working when the clock starts again");
  }
  {
    std::mt19937 random(7);
    std::uniform_real_distribution<double> distance(0.6, 1.1), angle(-180, 180), motor(0.9, 1.1);
    const int runs = 1000;
    int out = 0, unsafe = 0;
    double closest = 99, total = 0;
    for (int i = 0; i < runs; i++) {
      Setup s = room;
      s.leftMotor = motor(random);
      const Result r = run(World(fireAt(distance(random), angle(random)), s, 100 + i), 90);
      out += r.allOut;
      unsafe += !r.safe;
      closest = std::min(closest, r.closest);
      if (r.allOut) total += r.seconds;
    }
    std::printf("      %d of %d random fires put out, %.0f s on average, never nearer than %.0f cm\n",
                out, runs, out ? total / out : 0, closest * 100);
    check(out >= runs * 98 / 100 && unsafe == 0 && closest > 0.15,
          "random fires 0.6 to 1.1 m away, with mismatched motors");
  }
  std::printf(failures ? "\n%d failed\n" : "\nall passed\n", failures);
  return failures ? 1 : 0;
}
