#include "BatteryMonitor.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
  BatteryMonitor battery;
  assert(!battery.ready() && !battery.valid());
  for (unsigned i=0;i<10;++i) battery.sample(877);
  assert(battery.valid());
  assert(std::fabs(battery.voltage()-4.2007f)<0.002f);
  assert(BatteryMonitor::percent(battery.voltage())==100);
  battery.sample(800);
  assert(battery.filteredRaw()>800 && battery.filteredRaw()<877);
  battery.sample(1023); assert(!battery.valid());
  battery.sample(0); assert(!battery.valid());
  for (unsigned i=0;i<200;++i) battery.sample(0);
  assert(!battery.valid());
  int previous=-1;
  for (int mv=2500;mv<=4900;++mv) {
    int level=BatteryMonitor::percent(mv/1000.0f);
    assert(level>=previous && level>=0 && level<=100);
    previous=level;
  }
  assert(BatteryMonitor::percent(3.3f)==0);
  assert(BatteryMonitor::percent(3.85f)==50);
  std::cout << "PASS: battery conversion, warmup, smoothing, invalid input and bounded monotonic charge estimate.\n";
}
