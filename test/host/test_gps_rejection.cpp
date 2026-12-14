#include "GpsMeasurement.h"
#include <cassert>
#include <cstdio>
#include <string>
std::string nmea(const std::string& body) {
    unsigned crc=0; for(char c:body) crc^=static_cast<unsigned char>(c);
    char suffix[4]; std::snprintf(suffix,sizeof(suffix),"*%02X",crc);
    return "$"+body+suffix;
}
void sample(GpsMeasurement& m,const char* hdop,uint32_t now,const char* epoch) {
    const auto r=nmea(std::string("GNRMC,")+epoch+",A,4807.038,N,01131.000,E,10.0,0,201026,,,A");
    const auto g=nmea(std::string("GNGGA,")+epoch+",4807.038,N,01131.000,E,1,09,"+hdop+",0,M,0,M,,");
    m.ingest(r.c_str(),now);m.ingest(g.c_str(),now);
}
int main() {
    GpsMeasurement m;
    assert(std::string(m.qualificationReason(0))=="missing");
    sample(m,"2.40",100,"120000.00");
    assert(m.hasFix(100) && m.satellites(100)==9);
    assert(m.hasCurrent(100) && !m.hasMaximum());
    assert(std::string(m.qualificationReason(100))=="hdopHigh");
    assert(m.diagnosticHdop(100)==2.4);
    assert(m.rmcAge(120)==20 && m.ggaAge(120)==20);
    assert(m.diagnostics.rate(2,100)==0.1f && m.diagnostics.rate(3,100)==0);
    sample(m,"",200,"120000.10");
    assert(m.hasFix(200) && std::string(m.qualificationReason(200))=="hdopMissing");
    sample(m,"2.00",300,"120000.20");
    assert(m.hasMaximum() && m.hasCurrent(300));
    assert(std::string(m.qualificationReason(300))=="ready");
    assert(std::string(m.qualificationReason(801))=="stale");
    assert(m.diagnosticHdop(801)==-1);
    assert(m.hasMaximum()); // Later rejection must preserve an already qualified peak.
    std::puts("PASS: nine satellites plus fix with high/missing HDOP rejects records but permits live speed, reports exact reason; HDOP 2 qualifies; stale data and saved peak retention.");
}
