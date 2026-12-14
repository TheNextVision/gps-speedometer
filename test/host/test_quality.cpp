#include "GpsMeasurement.h"
#include <cassert>
#include <cstdio>
#include <string>

void feedQuality(GpsMeasurement& gps, unsigned tick, uint32_t now, int sats, double hdop, double knots, uint32_t separation = 20) {
    char epoch[20], rmc[150], gga[150];
    std::snprintf(epoch, sizeof(epoch), "1200%02u.%02u", tick / 10, (tick % 10) * 10);
    std::snprintf(rmc, sizeof(rmc), "GPRMC,%s,A,4807.038,N,01131.000,E,%.2f,0,191026,,,A", epoch, knots);
    std::snprintf(gga, sizeof(gga), "GPGGA,%s,4807.038,N,01131.000,E,1,%02d,%.2f,0,M,0,M,,", epoch, sats, hdop);
    auto send = [&](const char* body, uint32_t at) {
        unsigned char parity = 0;
        for (const char* c = body; *c; ++c) parity ^= *c;
        char checksum[4]; std::snprintf(checksum, sizeof(checksum), "%02X", parity);
        const std::string message = "$" + std::string(body) + "*" + checksum;
        gps.ingest(message.c_str(), at);
    };
    send(rmc, now); send(gga, now + separation);
}
int main() {
    GpsMeasurement stable;
    feedQuality(stable, 0, 100, 12, .7, 10);
    const auto first = stable.maximumQuality();
    assert(first.score == 75); assert(first.stableMs == 0);
    for (unsigned i = 1; i <= 20; ++i) feedQuality(stable, i, 100 + 100 * i, 12, .7, 10 + i);
    const auto strongest = stable.maximumQuality();
    assert(strongest.score == 100); assert(strongest.stableMs == 2000);
    assert(strongest.satellites == 12); assert(strongest.ageMs == 20);
    assert(std::fabs(strongest.hdop - .7) < .001);
    // Later reception changes cannot rewrite quality at the earlier, higher peak.
    feedQuality(stable, 21, 2200, 6, 2, 5);
    assert(stable.maximumQuality().score == strongest.score);
    assert(stable.maximumQuality().satellites == 12);
    assert(stable.maximumQuality().score == strongest.score); // no lookup-time recalc
    assert(!stable.hasCurrent(10000)); assert(stable.maximumQuality().score == 100);

    GpsMeasurement marginal, slow, lowerSats, worseHdop;
    feedQuality(marginal, 0, 100, 6, 1.95, 30, 450);
    assert(marginal.hasMaximum()); assert(marginal.maximumQuality().score <= 3);
    feedQuality(slow, 0, 100, 12, .7, 30, 500);
    assert(slow.maximumQuality().score < first.score);
    feedQuality(lowerSats, 0, 100, 6, .7, 30);
    assert(lowerSats.maximumQuality().score < first.score);
    feedQuality(worseHdop, 0, 100, 12, 2, 30);
    assert(worseHdop.maximumQuality().score < first.score);

    GpsMeasurement interrupted;
    for (unsigned i = 0; i <= 20; ++i) feedQuality(interrupted, i, 100 + 100 * i, 12, .7, 10 + i);
    feedQuality(interrupted, 21, 2200, 3, 3, 100); // rejected sample interrupts stability
    feedQuality(interrupted, 22, 2300, 12, .7, 40);
    assert(interrupted.maximumQuality().stableMs == 0);
    assert(interrupted.maximumQuality().score == first.score);
    feedQuality(interrupted, 23, 3000, 12, .7, 50); // missing data >500 ms
    assert(interrupted.maximumQuality().stableMs == 0);
    interrupted.reset(); assert(!interrupted.hasMaximum());
    assert(interrupted.maximumQuality().score == 0);
    feedQuality(interrupted, 24, 3100, 12, .7, 60);
    assert(interrupted.maximumQuality().stableMs == 0);

    GpsMeasurement duplicate;
    feedQuality(duplicate, 0, 100, 12, .7, 30);
    for (unsigned i = 1; i < 30; ++i) feedQuality(duplicate, 0, 100 + 100 * i, 12, .7, 30);
    assert(duplicate.maximumQuality().stableMs == 0);
    assert(duplicate.maximumQuality().score == first.score);
    std::puts("PASS: quality weights, stable reception, marginal reception, snapshot retention, invalid fixes, gaps, reset, duplicate epochs.");
}
