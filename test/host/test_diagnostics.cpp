#include "GpsMeasurement.h"
#include <cassert>
#include <cstdio>
#include <string>
std::string sentence(const std::string& body) {
    unsigned sum=0;for(char c:body)sum^=static_cast<unsigned char>(c);
    char end[4];std::snprintf(end,sizeof(end),"*%02X",sum);return "$"+body+end;
}
int main() {
    GpsMeasurement m;
    for(unsigned i=0;i<100;++i) {
        char time[20];std::snprintf(time,sizeof(time),"1200%02u.%01u",i/10,i%10);
        auto r=sentence(std::string("GNRMC,")+time+",A,4807.038,N,01131.000,E,10.0,0,191026,,,A");
        auto g=sentence(std::string("GNGGA,")+time+",4807.038,N,01131.000,E,1,12,0.8,0,M,0,M,,");
        m.ingest(r.c_str(),i*100);m.ingest(g.c_str(),i*100);
        m.ingest(r.c_str(),i*100);m.ingest(g.c_str(),i*100); // Duplicate epochs do not double rates.
    }
    for(unsigned stream=0;stream<4;++stream)assert(m.diagnostics.rate(stream,9999)==10.0f);
    m.reset();assert(m.diagnostics.rate(2,9999)==10.0f); // New run retains diagnostic window.
    assert(m.diagnostics.rate(0,20000)==0);
    GpsMeasurement poor;
    auto r=sentence("GNRMC,120000.00,V,,,,,,,191026,,,N");
    auto g=sentence("GNGGA,120000.00,4807.038,N,01131.000,E,0,03,3.5,0,M,0,M,,");
    poor.ingest(r.c_str(),100);poor.ingest(g.c_str(),100);
    assert(poor.diagnostics.rate(2,200)==0.1f);
    assert(poor.diagnostics.rate(3,200)==0);
    auto bad=sentence("GNRMC,120001.00,V,,,,,,,191026,,,N");bad.back()='X';poor.ingest(bad.c_str(),200);
    assert(poor.diagnostics.rate(0,300)==0.1f);
    GpsDiagnostics mismatch;
    mismatch.observe(true,120000,100);mismatch.observe(false,120001,110);
    assert(mismatch.rate(2,200)==0);
    std::puts("PASS: actual NMEA rates, unique epochs, quality separation, checksum rejection, mismatched times, rolling expiry and run-reset independence.");
}
