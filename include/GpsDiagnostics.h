#pragma once
#include <cstdint>

// Rolling 10 s receive-rate window, 100 ms buckets; independent of run resets.
class GpsDiagnostics {
public:
    void observe(bool rmc,double epoch,uint32_t now) {
        unsigned index=rmc?0:1;
        if (seen[index] && epoch==lastEpoch[index]) return;
        seen[index]=true; lastEpoch[index]=epoch; lastAt[index]=now;
        add(index,now);
        if (seen[0] && seen[1] && lastEpoch[0]==lastEpoch[1] &&
            uint32_t(now-lastAt[0])<=500 && uint32_t(now-lastAt[1])<=500 &&
            (!paired || epoch!=pairEpoch)) {
            paired=true; pairEpoch=epoch; add(2,now);
        }
    }
    void pvt(uint32_t epoch,uint32_t now) {
        if (pvtSeen && epoch==pvtEpoch) return;
        pvtSeen=true;pvtEpoch=epoch;add(4,now);
    }
    void qualified(double epoch,uint32_t now) {
        if (haveQualified && epoch==qualifiedEpoch) return;
        haveQualified=true; qualifiedEpoch=epoch; add(3,now);
    }
    float rate(unsigned stream,uint32_t now) const {
        uint32_t count=0;
        for (const auto& bucket:buckets)
            if (uint32_t(now-bucket.at)<10000) count+=bucket.count[stream];
        return count/10.0f;
    }
private:
    struct Bucket { uint32_t at=0; uint16_t count[5]={}; } buckets[101];
    bool seen[2]={},paired=false,haveQualified=false;
    double qualifiedEpoch=0;
    bool pvtSeen=false; uint32_t pvtEpoch=0;
    double lastEpoch[2]={},pairEpoch=0;
    uint32_t lastAt[2]={};
    void add(unsigned stream,uint32_t now) {
        const uint32_t tick=now/100;
        auto& bucket=buckets[tick%101];
        if (bucket.at!=tick*100) { bucket.at=tick*100; for(auto& count:bucket.count)count=0; }
        ++bucket.count[stream];
    }
};
