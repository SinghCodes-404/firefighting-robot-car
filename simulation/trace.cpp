// Prints one simulated run as CSV, for draw.py.
#include <cstdio>

#include "world.h"

int main() {
  World w({{0.75, 0.55}, {-0.45, 0.75}}, Setup{}, 11);
  std::puts("time,x,y,heading,pump,servo,state,left,centre,right,fire1,fire2");
  int after = 0;
  for (int i = 0; after < 100 && i < 3000; i++) {
    w.step();
    if (!w.burning()) after++;
    if (i % 4 == 0)
      std::printf("%.2f,%.4f,%.4f,%.4f,%d,%d,%s,%d,%d,%d,%d,%d\n", w.time, w.x, w.y, w.heading,
                  w.last.pump, w.last.servo, stateName(w.brain.state()), w.brain.heatLeft(),
                  w.brain.heatCentre(), w.brain.heatRight(), !w.fires[0].out, !w.fires[1].out);
  }
}
