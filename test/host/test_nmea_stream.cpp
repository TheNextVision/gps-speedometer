#include <TinyGPS++.h>
#include "GpsMeasurement.h"
#include <cassert>
#include <cstdio>
#include <string>

unsigned long clockMs = 100;
unsigned long millis() { return clockMs; }

int main() {
    TinyGPSPlus parser;
    GpsMeasurement measurement;
    char sentence[128];
    size_t length = 0;
    bool collecting = false;
    auto feed = [&](std::string payload) {
        unsigned char parity = 0;
        for (char c : payload) parity ^= c;
        char checksum[8];
        std::snprintf(checksum, sizeof(checksum), "*%02X\r\n", parity);
        const std::string frame = "$" + payload + checksum;
        for (char c : frame) {
            if (c == '$') { length = 0; collecting = true; }
            if (collecting) {
                if (length + 1 < sizeof(sentence)) sentence[length++] = c;
                else collecting = false;
            }
            if (parser.encode(c) && collecting) {
                if (length && (c == '\r' || c == '\n')) --length;
                sentence[length] = '\0';
                measurement.ingest(sentence, millis());
                collecting = false;
            }
        }
    };
    feed("GPRMC,120000,A,4807.038,N,01131.000,E,30.0,0,191026,,,A");
    feed("GPGGA,120000,4807.038,N,01131.000,E,1,09,1.0,0,M,0,M,,");
    assert(parser.passedChecksum() == 2);
    assert(measurement.hasMaximum());
    assert(std::fabs(measurement.maximumSpeed() - 55.56) < .001);
    clockMs += 1000;
    feed("GPRMC,120001,V,4807.038,N,01131.000,E,999,0,191026,,,N");
    feed("GPGGA,120001,4807.038,N,01131.000,E,0,09,1.0,0,M,0,M,,");
    assert(!measurement.hasCurrent(clockMs));
    assert(std::fabs(measurement.maximumSpeed() - 55.56) < .001);
    std::puts("PASS: real TinyGPSPlus checksum completion, CRLF framing, matched NMEA, lost fix, retained peak.");
}
