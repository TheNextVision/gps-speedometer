#pragma once
#include <cstdint>
#include <cmath>

// Bounded mixed-UART UBX parser. Never interprets a binary payload as NMEA.
class UbxNavPvt {
public:
    struct Sample {
        uint32_t epoch=0, accuracyMmps=0;
        int32_t speedMmps=0;
        uint8_t satellites=0;
        bool fix=false;
        bool utcValid=false;
        uint32_t utcMs=0;
    };
    bool busy() const { return state!=0; }
    const Sample& sample() const { return value; }
    bool feed(uint8_t byte) {
        if(state==0) { if(byte==0xb5)state=1; return false; }
        if(state==1) { state=byte==0x62?2:(byte==0xb5?1:0); a=b=0; return false; }
        if(state==2) { cls=byte; checksum(byte);state=3;return false; }
        if(state==3) { id=byte;checksum(byte);state=4;return false; }
        if(state==4) { length=byte;checksum(byte);state=5;return false; }
        if(state==5) {
            length|=uint16_t(byte)<<8;checksum(byte);position=0;
            if(length>4096) { state=0;return false; }
            state=length?6:7;return false;
        }
        if(state==6) {
            if(cls==1 && id==7 && length==92)payload[position]=byte;
            checksum(byte); if(++position==length)state=7; return false;
        }
        if(state==7) { checkA=byte;state=8;return false; }
        state=0;
        if(checkA!=a || byte!=b || cls!=1 || id!=7 || length!=92)return false;
        value.epoch=u32(0); value.speedMmps=static_cast<int32_t>(u32(60)); value.accuracyMmps=u32(68);
        value.satellites=payload[23];
        value.utcValid=(payload[11]&2) && payload[8]<24 && payload[9]<60 && payload[10]<60;
        const int64_t utc=int64_t(payload[8]*3600+payload[9]*60+payload[10])*1000+
            static_cast<int64_t>(std::llround(static_cast<int32_t>(u32(16))/1000000.0));
        value.utcMs=static_cast<uint32_t>((utc%86400000+86400000)%86400000);
        const int32_t lon=static_cast<int32_t>(u32(24)),lat=static_cast<int32_t>(u32(28));
        value.fix=payload[20]==3 && (payload[21]&1) && !(payload[78]&1) &&
            lon>=-1800000000 && lon<=1800000000 && lat>=-900000000 && lat<=900000000;
        return value.epoch<604800000;
    }
private:
    uint8_t state=0,cls=0,id=0,a=0,b=0,checkA=0,payload[92]={};
    uint16_t length=0,position=0;
    Sample value;
    void checksum(uint8_t byte) { a+=byte;b+=a; }
    uint32_t u32(unsigned at) const { return uint32_t(payload[at])|(uint32_t(payload[at+1])<<8)|(uint32_t(payload[at+2])<<16)|(uint32_t(payload[at+3])<<24); }
};
