#include "GpsMeasurement.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main() {
    GpsMeasurement m;UbxNavPvt::Sample s;s.fix=true;s.satellites=10;s.accuracyMmps=100;s.speedMmps=20833;s.epoch=100;
    m.ingestPvt(s,100);const double checked=m.maximumSpeed();assert(std::fabs(checked-75)<.01);
    s.epoch=200;s.speedMmps=22222;s.accuracyMmps=600;m.ingestPvt(s,200);
    assert(m.maximumSpeed()==checked && std::fabs(m.observedMaximum()-80)<.01);
    assert(m.observedMaximumQuality().speedAccuracy==0.6);
    s.epoch=300;s.speedMmps=30000;s.fix=false;m.ingestPvt(s,300);
    assert(std::fabs(m.observedMaximum()-80)<.01); // Invalid fix never produces even an unfiltered peak.
    m.reset();assert(!m.hasMaximum() && !m.hasObservedMaximum());
    s.epoch=400;s.fix=true;m.ingestPvt(s,400);assert(!m.hasMaximum() && m.hasObservedMaximum());
    assert(m.observedMaximum()==108);
    m.reset();m.ingestPvt(s,410);assert(!m.hasObservedMaximum()); // Cached epoch not reused after reset.
    auto score=[](unsigned sats,unsigned accuracy,unsigned epoch) {
        GpsMeasurement x;UbxNavPvt::Sample p;p.fix=true;p.satellites=sats;p.accuracyMmps=accuracy;p.epoch=epoch;
        x.ingestPvt(p,1);return x.maximumQuality().score;
    };
    assert(score(6,100,100)<score(7,100,100));assert(score(7,100,100)<score(10,100,100));assert(score(10,100,100)<score(12,100,100));
    assert(score(10,100,100)>score(10,200,100));assert(score(10,200,100)>score(10,300,100));
    std::puts("PASS: separate 80 km/h observed/75 km/h qualified peaks, uncertainty snapshots, invalid fix rejection, unqualified-only run/reset, progressive satellite and accuracy scores.");
}
