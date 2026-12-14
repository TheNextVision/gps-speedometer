#pragma once

#include <cmath>
#include "GpsDiagnostics.h"
#include "UbxNavPvt.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>

// Only matched RMC/GGA epochs may contribute to a measurement. No Arduino
// dependencies: the exact firmware policy can also be tested on a host PC.
class GpsMeasurement {
public:
    GpsDiagnostics diagnostics;
    enum { MIN_SATELLITES = 6, MAX_AGE_MS = 500 };
    static constexpr double MAX_HDOP = 2.0;
    static constexpr double MAX_SPEED_ACCURACY_MPS = 0.5; // Initial project limit, not a manufacturer guarantee.

    struct Quality {
        uint8_t score = 0;
        uint8_t satellites = 0;
        double hdop = 0;
        double speedAccuracy = -1; // m/s; -1 means unavailable (legacy NMEA).
        uint16_t ageMs = 0;
        uint16_t stableMs = 0;
    };

    void ingestPvt(const UbxNavPvt::Sample& sample,uint32_t now) {
        if (sample.epoch>=604800000 || (pvtReceived && uint32_t((sample.epoch+604800000-lastPvtEpoch)%604800000)>302400000)) return;
        if (pvtReceived && sample.epoch==lastPvtEpoch) return;
        pvtReceived=true;lastPvtEpoch=sample.epoch;pvtAt=now;pvtSample=sample;
        diagnostics.pvt(sample.epoch,now);
        if (pvtLiveValid()) {
            Quality observed;observed.hdop=matchingHdop(now);observed.satellites=sample.satellites;observed.speedAccuracy=sample.accuracyMmps/1000.0;
            observed.score=static_cast<uint8_t>(std::floor(40*clamp01(1-observed.speedAccuracy/MAX_SPEED_ACCURACY_MPS)+25*clamp01((observed.satellites-MIN_SATELLITES)/6.0)+10+0.5));
            observePeak(sample.speedMmps*0.0036,observed);
        }
        if (!pvtGood()) { pvtStable=false;return; }
        if (!pvtStable || uint32_t(now-lastPvtGoodAt)>MAX_AGE_MS) pvtStableSince=now;
        pvtStable=true;lastPvtGoodAt=now;
        Quality q; q.hdop=matchingHdop(now);q.satellites=sample.satellites;q.speedAccuracy=sample.accuracyMmps/1000.0;
        const uint32_t duration=uint32_t(now-pvtStableSince);
        q.stableMs=duration>2000?2000:duration;
        q.score=static_cast<uint8_t>(std::floor(40*clamp01(1-q.speedAccuracy/MAX_SPEED_ACCURACY_MPS)+25*clamp01((q.satellites-MIN_SATELLITES)/6.0)+10+25*q.stableMs/2000.0+0.5));
        const double speed=sample.speedMmps*0.0036;
        observePeak(speed,q);
        if (!maximumValid || speed>maximum || (speed==maximum && q.score>peakQuality.score)) { maximum=speed;peakQuality=q;peakUtcValid=sample.utcValid;peakUtc=sample.utcMs;peakAt=now; }
        maximumValid=true;diagnostics.qualified(sample.epoch,now);
    }
    void ingest(const char* sentence, uint32_t now) {
        if (!sentence || sentence[0] != '$') return;
        const char* checksum = std::strchr(sentence, '*');
        if (!checksum || std::strlen(checksum + 1) != 2) return;
        unsigned char parity = 0;
        for (const char* c = sentence + 1; c < checksum; ++c) parity ^= *c;
        char* end = nullptr;
        const unsigned long expected = std::strtoul(checksum + 1, &end, 16);
        if (*end || end != checksum + 3 || parity != expected) return;

        char buffer[128];
        const size_t length = static_cast<size_t>(checksum - sentence - 1);
        if (length >= sizeof(buffer)) return;
        std::memcpy(buffer, sentence + 1, length);
        buffer[length] = '\0';
        char* fields[20] = {buffer};
        size_t count = 1;
        for (char* c = buffer; *c && count < 20; ++c) {
            if (*c == ',') { *c = '\0'; fields[count++] = c + 1; }
        }
        if (std::strlen(fields[0]) != 5 || fields[0][0] != 'G' ||
            !std::strchr("PNABL", fields[0][1])) return;
        const char* type = fields[0] + 2;
        double diagnosticEpoch=0;
        if (count>1 && (!std::strcmp(type,"RMC") || !std::strcmp(type,"GGA")) && utc(fields[1],diagnosticEpoch))
            diagnostics.observe(!std::strcmp(type,"RMC"),diagnosticEpoch,now);
        if (!std::strcmp(type, "RMC")) {
            rmcReceived=true;
            rmcAt = now;
            pendingRmc = true;
            double knots = 0;
            rmcValid = count >= 10 && utc(fields[1], rmcEpoch) &&
                !std::strcmp(fields[2], "A") &&
                coordinate(fields[3], 90) && hemisphere(fields[4], "NS") &&
                coordinate(fields[5], 180) && hemisphere(fields[6], "EW") &&
                numeric(fields[7], knots) && knots >= 0;
            if (count > 12 && fields[12][0]) {
                rmcValid = rmcValid && std::strlen(fields[12]) == 1 &&
                    std::strchr("ADFRP", fields[12][0]);
            }
            speedKmh = knots * 1.852;
            rmcValid = rmcValid && std::isfinite(speedKmh);
            if (!pvtReceived && rmcValid && (!rawEpochSeen || rawNmeaEpoch!=rmcEpoch)) {
                rawEpochSeen=true;rawNmeaEpoch=rmcEpoch;
                Quality observed; // RMC alone has no same-epoch satellite/HDOP data.
                observePeak(speedKmh,observed);
            }
        } else if (!std::strcmp(type, "GGA")) {
            ggaReceived=true;
            ggaAt = now;
            pendingGga = true;
            double quality = 0, satellitesValue = 0;
            ggaValid = count >= 9 && utc(fields[1], ggaEpoch) &&
                coordinate(fields[2], 90) && hemisphere(fields[3], "NS") &&
                coordinate(fields[4], 180) && hemisphere(fields[5], "EW") &&
                numeric(fields[6], quality) && quality >= 1 && quality <= 5 &&
                std::floor(quality) == quality;
            satellitesValid = count >= 9 && numeric(fields[7], satellitesValue) &&
                satellitesValue >= 0 && satellitesValue <= 99 && std::floor(satellitesValue) == satellitesValue;
            satellitesCount = satellitesValid ? static_cast<int>(satellitesValue) : 0;
            hdopValid = count >= 9 && numeric(fields[8], hdop) && hdop > 0;
            // HDOP is descriptive only in UBX mode. Associate the exact UTC epoch;
            // never substitute a neighbouring sample or UBX pDOP.
            if (pvtReceived && ggaValid && hdopValid) {
                const uint32_t epoch=ggaUtcMs();
                if(maximumValid && peakUtcValid && epoch==peakUtc && fresh(now,peakAt)) peakQuality.hdop=hdop;
                if(observedValid && observedUtcValid && epoch==observedUtc && fresh(now,observedAt)) observedQuality.hdop=hdop;
            }
        } else {
            return;
        }
        // A rejected fix immediately interrupts the preceding stability window.
        if (!goodConnection(now)) stableRun = false;
        if (pendingRmc && pendingGga && rmcEpoch == ggaEpoch) {
            // Consume both messages even if rejected: never reuse a bad sample.
            pendingRmc = pendingGga = false;
            if(!pvtReceived && rmcValid && ggaValid && fresh(now,rmcAt) && fresh(now,ggaAt)) {
                Quality observed;observed.satellites=satellitesValid?satellitesCount:0;observed.hdop=hdopValid?hdop:0;
                const uint32_t age=uint32_t(now-rmcAt)>uint32_t(now-ggaAt)?uint32_t(now-rmcAt):uint32_t(now-ggaAt);
                observed.ageMs=age;
                observed.score=static_cast<uint8_t>(std::floor((hdopValid?40*clamp01((MAX_HDOP-hdop)/1.3):0)+25*clamp01((observed.satellites-MIN_SATELLITES)/6.0)+10*clamp01(1-age/double(MAX_AGE_MS))+0.5));
                observePeak(speedKmh,observed);
            }
            if (!pvtReceived && goodConnection(now)) {
                // Repeated copies of the same epoch cannot manufacture stability.
                if (haveEpoch && rmcEpoch == lastEpoch) return;
                haveEpoch = true;
                lastEpoch = rmcEpoch;
                if (!stableRun || uint32_t(now - lastGoodAt) > MAX_AGE_MS) stableSince = now;
                stableRun = true;
                lastGoodAt = now;
                diagnostics.qualified(rmcEpoch,now);
                current = speedKmh;
                currentAt = now;
                currentValid = true;
                const Quality quality = captureQuality(now);
                observePeak(current,quality);
                if (!maximumValid || current > maximum ||
                    (current == maximum && quality.score > peakQuality.score)) {
                    maximum = current;
                    peakQuality = quality;
                }
                maximumValid = true; // A valid 0 km/h is a measurement, too.
            }
        }
    }

    bool hasFix(uint32_t now) const {
        if (pvtReceived && fresh(now,pvtAt)) return pvtLiveValid();
        return rmcValid && fresh(now, rmcAt);
    }
    bool goodConnection(uint32_t now) const {
        return rmcValid && ggaValid && fresh(now,rmcAt) && fresh(now,ggaAt) && satellitesValid && satellitesCount >= MIN_SATELLITES &&
            hdopValid && hdop <= MAX_HDOP;
    }
    bool hasCurrent(uint32_t now) const {
        if (pvtReceived && fresh(now,pvtAt)) return pvtLiveValid();
        return rmcValid && fresh(now,rmcAt);
    }
    double liveSpeed(uint32_t now) const {
        return pvtReceived && fresh(now,pvtAt) && pvtLiveValid() ? pvtSample.speedMmps*0.0036 : speedKmh;
    }
    double diagnosticSpeedAccuracy(uint32_t now) const { return pvtReceived && fresh(now,pvtAt) && pvtLiveValid() ? pvtSample.accuracyMmps/1000.0 : -1; }
    bool usesSpeedAccuracy() const { return pvtReceived; }
    int satellites(uint32_t now) const {
        if (pvtReceived && fresh(now,pvtAt)) return pvtSample.satellites;
        return satellitesValid && fresh(now, ggaAt) ? satellitesCount : -1;
    }
    int32_t dataAge(uint32_t now) const {
        if (pvtReceived) { const uint32_t age=now-pvtAt; return age>0x7fffffffu?0x7fffffff:static_cast<int32_t>(age); }
        if (!rmcReceived) return -1;
        const uint32_t age=now-rmcAt; return age>0x7fffffffu?0x7fffffff:static_cast<int32_t>(age);
    }
    int32_t rmcAge(uint32_t now) const { return rmcReceived ? static_cast<int32_t>(uint32_t(now-rmcAt)) : -1; }
    int32_t ggaAge(uint32_t now) const { return ggaReceived ? static_cast<int32_t>(uint32_t(now-ggaAt)) : -1; }
    double diagnosticHdop(uint32_t now) const { return ggaReceived && fresh(now,ggaAt) && hdopValid ? hdop : -1; }
    const char* qualificationReason(uint32_t now) const {
        if (pvtReceived) {
            if (!fresh(now,pvtAt)) return "accuracyStale";
            if (!pvtLiveValid()) return "fix";
            if(pvtSample.satellites<MIN_SATELLITES || pvtSample.satellites>99) return "satellites";
            if(pvtSample.accuracyMmps>MAX_SPEED_ACCURACY_MPS*1000) return "accuracyHigh";
            return "ready";
        }
        if (!rmcReceived || !ggaReceived) return "missing";
        if (!fresh(now,rmcAt) || !fresh(now,ggaAt)) return "stale";
        if (!rmcValid || !ggaValid) return "fix";
        if (!satellitesValid || satellitesCount<MIN_SATELLITES) return "satellites";
        if (!hdopValid) return "hdopMissing";
        if (hdop>MAX_HDOP) return "hdopHigh";
        if (!currentValid || !fresh(now,currentAt)) return "pair";
        return "ready";
    }
    double currentSpeed() const { return pvtReceived ? pvtSample.speedMmps*0.0036 : speedKmh; }
    bool hasObservedMaximum() const { return observedValid; }
    double observedMaximum() const { return observedMaximumSpeed; }
    const Quality& observedMaximumQuality() const { return observedQuality; }
    bool hasMaximum() const { return maximumValid; }
    double maximumSpeed() const { return maximum; }
    const Quality& maximumQuality() const { return peakQuality; }
    void reset() {
        observedValid=false;observedMaximumSpeed=0;observedQuality=Quality{};
        maximum = 0;
        maximumValid = false;
        peakQuality = Quality{};
        stableRun = false;
        pvtStable=false;
        haveEpoch = false;
        // Both messages must arrive after reset; cached data cannot start a run.
        pendingRmc = pendingGga = false;
    }

private:
    bool peakUtcValid=false,observedUtcValid=false;
    uint32_t peakUtc=0,observedUtc=0,peakAt=0,observedAt=0;
    uint32_t ggaUtcMs() const {
        const int hour=static_cast<int>(ggaEpoch/10000), minute=static_cast<int>(ggaEpoch/100)%100;
        return static_cast<uint32_t>(std::llround((hour*3600+minute*60+std::fmod(ggaEpoch,100))*1000))%86400000;
    }
    double matchingHdop(uint32_t now) const {
        return pvtSample.utcValid && ggaReceived && ggaValid && hdopValid && fresh(now,ggaAt) && ggaUtcMs()==pvtSample.utcMs ? hdop : 0;
    }
    bool observedValid=false,rawEpochSeen=false;
    double observedMaximumSpeed=0,rawNmeaEpoch=-1;
    Quality observedQuality;
    void observePeak(double speed,const Quality& quality) {
        if (!observedValid || speed>observedMaximumSpeed || (speed==observedMaximumSpeed && quality.score>observedQuality.score)) {
            observedValid=true;observedMaximumSpeed=speed;observedQuality=quality;
            observedUtcValid=pvtReceived && pvtSample.utcValid;observedUtc=pvtSample.utcMs;observedAt=pvtAt;
        }
    }
    bool pvtReceived=false,pvtStable=false;
    uint32_t pvtAt=0,lastPvtEpoch=0,lastPvtGoodAt=0,pvtStableSince=0;
    UbxNavPvt::Sample pvtSample;
    bool pvtLiveValid() const { return pvtSample.fix && pvtSample.speedMmps>=0; }
    bool pvtGood() const { return pvtLiveValid() && pvtSample.satellites>=MIN_SATELLITES && pvtSample.satellites<=99 && pvtSample.accuracyMmps<=MAX_SPEED_ACCURACY_MPS*1000; }
    static double clamp01(double value) {
        return value < 0 ? 0 : value > 1 ? 1 : value;
    }
    Quality captureQuality(uint32_t now) const {
        Quality q;
        q.satellites = static_cast<uint8_t>(satellitesCount);
        q.hdop = hdop;
        const uint32_t rmcAge = uint32_t(now - rmcAt), ggaAge = uint32_t(now - ggaAt);
        q.ageMs = static_cast<uint16_t>(rmcAge > ggaAge ? rmcAge : ggaAge);
        const uint32_t duration = uint32_t(now - stableSince);
        q.stableMs = static_cast<uint16_t>(duration > 2000 ? 2000 : duration);
        // Heuristic quality index, not a probability of speed accuracy.
        const double score = 40 * clamp01((MAX_HDOP - hdop) / 1.3) +
            25 * clamp01((satellitesCount - MIN_SATELLITES) / 6.0) +
            10 * clamp01(1 - q.ageMs / double(MAX_AGE_MS)) +
            25 * (q.stableMs / 2000.0);
        q.score = static_cast<uint8_t>(std::floor(score + 0.5));
        return q;
    }
    static bool fresh(uint32_t now, uint32_t then) { return uint32_t(now - then) <= MAX_AGE_MS; }
    static bool numeric(const char* text, double& value) {
        if (!text || !*text) return false;
        // NMEA fields contain unsigned decimal notation, never NaN or exponents.
        unsigned dots = 0, digits = 0;
        for (const char* c = text; *c; ++c) {
            if (*c == '.') { if (++dots > 1) return false; }
            else if (*c >= '0' && *c <= '9') ++digits;
            else return false;
        }
        if (!digits) return false;
        value = std::strtod(text, nullptr);
        return std::isfinite(value);
    }
    static bool utc(const char* text, double& value) {
        if (!numeric(text, value) || value >= 240000) return false;
        const int hours = static_cast<int>(value / 10000);
        const int minutes = static_cast<int>(value / 100) % 100;
        return hours < 24 && minutes < 60 && std::fmod(value, 100) < 61;
    }
    static bool coordinate(const char* text, int limit) {
        double value = 0;
        if (!numeric(text, value) || value > limit * 100.0) return false;
        return std::fmod(value, 100) < 60;
    }
    static bool hemisphere(const char* text, const char* allowed) {
        return text && std::strlen(text) == 1 && std::strchr(allowed, *text);
    }
    bool rmcReceived=false,ggaReceived=false;
    bool rmcValid = false, ggaValid = false, satellitesValid = false, hdopValid = false;
    bool pendingRmc = false, pendingGga = false, currentValid = false, maximumValid = false;
    uint32_t rmcAt = 0, ggaAt = 0, currentAt = 0;
    double rmcEpoch = -1, ggaEpoch = -2, speedKmh = 0, hdop = 0;
    double current = 0, maximum = 0;
    int satellitesCount = 0;
    Quality peakQuality;
    bool stableRun = false, haveEpoch = false;
    uint32_t stableSince = 0, lastGoodAt = 0;
    double lastEpoch = -1;
};
