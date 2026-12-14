#include "GpsMeasurement.h"
#include <cassert>
#include <cstdio>
#include <string>

std::string nmea(const std::string& payload) {
    unsigned char parity = 0;
    for (char c : payload) parity ^= c;
    char checksum[4];
    std::snprintf(checksum, sizeof(checksum), "%02X", parity);
    return "$" + payload + "*" + checksum;
}
void feed(GpsMeasurement& gps, const std::string& payload, uint32_t now) {
    gps.ingest(nmea(payload).c_str(), now);
}
std::string rmc(std::string epoch="120000.00", std::string knots="30.0", std::string status="A", std::string mode="A") {
    return "GPRMC,"+epoch+","+status+",4807.038,N,01131.000,E,"+knots+",0,191026,,,"+mode;
}
std::string gga(std::string epoch="120000.00", std::string sats="09", std::string hdop="1.0", std::string quality="1") {
    return "GPGGA,"+epoch+",4807.038,N,01131.000,E,"+quality+","+sats+","+hdop+",0,M,0,M,,";
}
int main() {
    GpsMeasurement resetPending;
    feed(resetPending, rmc(), 10);
    resetPending.reset();
    feed(resetPending, gga(), 20);
    assert(!resetPending.hasMaximum());
    feed(resetPending, rmc(), 30);
    assert(resetPending.hasMaximum());
    GpsMeasurement gps;
    assert(!gps.hasMaximum());
    feed(gps, rmc(), 10); assert(!gps.hasMaximum());
    feed(gps, gga(), 20); assert(gps.hasMaximum());
    assert(std::fabs(gps.maximumSpeed() - 55.56) < .001);
    assert(gps.hasCurrent(510)); assert(!gps.hasCurrent(511));
    assert(gps.hasMaximum()); // Loss of reception never clears an existing peak.
    const double peak = gps.maximumSpeed();
    feed(gps, rmc("120001", "200"), 2000);
    feed(gps, gga("120001", "05"), 2010);
    assert(gps.maximumSpeed() == peak); assert(gps.hasCurrent(2010)); // Live speed does not require the record satellite threshold.
    feed(gps, rmc("120002", "200"), 3000);
    feed(gps, gga("120002", "09", "2.01"), 3010); assert(gps.maximumSpeed() == peak);
    feed(gps, rmc("120003", "200", "V"), 4000);
    feed(gps, gga("120003"), 4010); assert(gps.maximumSpeed() == peak);
    for (const auto& quality : {"0", "6", "7", "8", ""}) {
        feed(gps, rmc("120004", "200"), 5000);
        feed(gps, gga("120004", "09", "1", quality), 5010);
        assert(gps.maximumSpeed() == peak);
    }
    gps.reset(); assert(!gps.hasMaximum());
    feed(gps, gga("120005"), 6000); assert(!gps.hasMaximum());
    feed(gps, rmc("120005", "0"), 6010); assert(gps.hasMaximum()); assert(gps.maximumSpeed() == 0);
    gps.reset();
    feed(gps, rmc("120006", "100"), 7000);
    feed(gps, gga("120007"), 7010); assert(!gps.hasMaximum());
    feed(gps, gga("120006"), 7501); assert(!gps.hasMaximum()); // stale RMC
    gps.reset();
    for (const auto& hdop : {"", "0", "NaN", "3.0"}) {
        feed(gps, rmc("120008", "200"), 9000);
        feed(gps, gga("120008", "09", hdop), 9010); assert(!gps.hasMaximum());
    }
    for (const auto& speed : {"", "NaN", "-10", "1e9"}) {
        feed(gps, rmc("120009", speed), 10000);
        feed(gps, gga("120009"), 10010); assert(!gps.hasMaximum());
    }
    feed(gps, rmc("120010", "200", "A", "E"), 11000);
    feed(gps, gga("120010"), 11010); assert(!gps.hasMaximum());
    auto corrupt = nmea(rmc("120011", "200")); corrupt[10] ^= 1;
    gps.ingest(corrupt.c_str(), 12000);
    feed(gps, gga("120011"), 12010); assert(!gps.hasMaximum());
    for (const auto& talker : {"GP", "GN", "GA", "GB", "GL"}) {
        gps.reset();
        auto r=rmc("120012", "50"), g=gga("120012", "06", "2.0");
        r.replace(0,2,talker); g.replace(0,2,talker);
        feed(gps,g,0xfffffff0u); feed(gps,r,0xfffffff5u);
        assert(gps.hasMaximum()); assert(gps.hasCurrent(15)); // millis wraparound
    }
    std::puts("PASS: good GPS, signal loss, quality thresholds, freshness, reset, zero speed, invalid/missing data, epoch matching, checksums, GP/GN/GA/GB/GL and millis rollover.");
}
