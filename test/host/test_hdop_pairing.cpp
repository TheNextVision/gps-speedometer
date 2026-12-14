#include "GpsMeasurement.h"
#include <cassert>
#include <cstdio>
#include <string>
std::string nmea(std::string b) { unsigned c=0;for(char x:b)c^=static_cast<unsigned char>(x);char h[5];std::snprintf(h,sizeof(h),"*%02X",c);return "$"+b+h; }
int main() {
 const auto g=nmea("GNGGA,120000.10,4807.038,N,01131.000,E,1,14,0.85,0,M,0,M,,");
 UbxNavPvt::Sample s;s.fix=true;s.satellites=14;s.accuracyMmps=100;s.speedMmps=10000;s.epoch=100;s.utcValid=true;s.utcMs=43200100;
 GpsMeasurement a;a.ingest(g.c_str(),100);a.ingestPvt(s,110);assert(a.maximumQuality().hdop==.85);
 GpsMeasurement b;b.ingestPvt(s,100);assert(b.maximumQuality().hdop==0);b.ingest(g.c_str(),110);assert(b.maximumQuality().hdop==.85 && b.observedMaximumQuality().hdop==.85);
 GpsMeasurement c;s.utcMs+=100;c.ingestPvt(s,100);c.ingest(g.c_str(),110);assert(c.maximumQuality().hdop==0);
 GpsMeasurement d;s.utcMs-=100;d.ingestPvt(s,100);d.ingest(g.c_str(),601);assert(d.maximumQuality().hdop==0);
 b.reset();b.ingest(g.c_str(),120);assert(!b.hasMaximum());
 std::puts("PASS: exact UTC HDOP association, both arrival orders, mismatched/stale samples and reset.");
}
