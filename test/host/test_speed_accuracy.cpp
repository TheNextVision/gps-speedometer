#include "GpsMeasurement.h"
#include "RecordBook.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
std::string nmea(std::string body) { unsigned crc=0;for(char c:body)crc^=static_cast<unsigned char>(c);char hex[4];std::snprintf(hex,sizeof(hex),"*%02X",crc);return "$"+body+hex; }
std::vector<uint8_t> frame(uint32_t epoch,int32_t speed,uint32_t accuracy,uint8_t fix=3,uint8_t flags=1) {
    std::vector<uint8_t> packet(100,0);packet[0]=0xb5;packet[1]=0x62;packet[2]=1;packet[3]=7;packet[4]=92;
    auto put=[&](unsigned at,uint32_t v){for(unsigned i=0;i<4;++i)packet[6+at+i]=uint8_t(v>>(8*i));};
    put(0,epoch);put(60,static_cast<uint32_t>(speed));put(68,accuracy);packet[26]=fix;packet[27]=flags;packet[29]=9;
    uint8_t a=0,b=0;for(unsigned i=2;i<98;++i){a+=packet[i];b+=a;}packet[98]=a;packet[99]=b;return packet;
}
bool feed(UbxNavPvt& decoder,GpsMeasurement& m,const std::vector<uint8_t>& packet,uint32_t now) {
    bool accepted=false;for(auto c:packet)if(decoder.feed(c)){m.ingestPvt(decoder.sample(),now);accepted=true;}return accepted;
}
uint32_t crc(const RecordBook::Image& image) {
    uint32_t value=0xffffffffu;auto* bytes=reinterpret_cast<const uint8_t*>(&image);
    for(size_t i=0;i<offsetof(RecordBook::Image,checksum);++i){value^=bytes[i];for(unsigned j=0;j<8;++j)value=(value>>1)^((value&1)?0xedb88320u:0u);}return ~value;
}
int main() {
    GpsMeasurement m;UbxNavPvt decoder;
    assert(m.dataAge(123)==-1);
    m.ingest(nmea("GNRMC,120000.00,A,4807.038,N,01131.000,E,10.0,0,201026,,,A").c_str(),100);
    m.ingest(nmea("GNGGA,120000.00,4807.038,N,01131.000,E,1,09,2.53,0,M,0,M,,").c_str(),100);
    assert(m.hasCurrent(100) && m.liveSpeed(100)>18 && !m.hasMaximum()); // Reproduce real device case.
    assert(feed(decoder,m,frame(100000,30000,100),200));
    assert(m.dataAge(283)==83);
    assert(m.dataAge(1200)==1000);
    auto duplicate=decoder.sample();m.ingestPvt(duplicate,250);
    assert(m.dataAge(283)==83); // Duplicate epochs do not make data fresh.
    assert(m.hasMaximum() && std::fabs(m.maximumSpeed()-108)<1e-6);
    assert(m.maximumQuality().speedAccuracy==0.1 && m.maximumQuality().hdop==0);
    assert(std::string(m.qualificationReason(200))=="ready");
    feed(decoder,m,frame(100100,50000,800),300);
    assert(m.hasCurrent(300) && m.liveSpeed(300)==180 && m.maximumSpeed()==108);
    assert(std::string(m.qualificationReason(300))=="accuracyHigh");
    assert(m.maximumQuality().speedAccuracy==0.1);
    assert(!m.hasCurrent(801) && m.diagnosticSpeedAccuracy(801)==-1);
    assert(std::string(m.qualificationReason(801))=="accuracyStale");
    m.reset();feed(decoder,m,frame(100100,50000,100),802);assert(!m.hasMaximum()); // Duplicate not reused.
    feed(decoder,m,frame(100200,10000,500),900);assert(m.hasMaximum());
    feed(decoder,m,frame(100300,100000,501),1000);assert(m.maximumSpeed()==36);
    feed(decoder,m,frame(100400,100000,100,4),1100);assert(!m.hasCurrent(1100)); // Dead reckoning excluded.
    feed(decoder,m,frame(100500,-1,100),1200);assert(!m.hasCurrent(1200));
    auto corrupt=frame(100600,100000,100);corrupt[98]^=1;assert(!feed(decoder,m,corrupt,1300));
    auto truncated=frame(100700,100000,100);truncated.resize(50);for(auto byte:truncated)decoder.feed(byte);
    UbxNavPvt clean;GpsMeasurement week;
    feed(clean,week,frame(604799900,1000,100),10);feed(clean,week,frame(0,2000,100),110);assert(week.maximumSpeed()==7.2);
    feed(clean,week,frame(604799800,50000,100),120);assert(week.maximumSpeed()==7.2); // Out-of-order rejected.
    RecordBook book;RecordBook::Record r;r.bootHigh=1;r.sourceIndex=1;r.speed=108;r.qualityKnown=1;r.satellites=9;r.speedAccuracyMmps=100;
    std::strcpy(r.name,"Rekord");std::strcpy(r.date,"2026-10-20");uint32_t id;
    assert(book.save(r,id)==RecordBook::Result::Ok);auto saved=book.image();RecordBook restored;
    assert(restored.load(&saved,sizeof(saved))==RecordBook::Load::Valid && restored.find(id)->speedAccuracyMmps==100);
    r.hdop100=80;r.speedAccuracyMmps=65535;assert(book.save(r,id)==RecordBook::Result::Ok);
    auto legacy=book.image();legacy.version=1;legacy.items[0].speedAccuracyMmps=0;legacy.checksum=crc(legacy);
    assert(restored.load(&legacy,sizeof(legacy))==RecordBook::Load::Valid);
    assert(restored.image().version==2 && restored.find(id)->speedAccuracyMmps==65535);
    std::puts("PASS: NAV-PVT framing/checksum, mm/s conversion, high-HDOP live speed, sAcc-qualified records, poor-accuracy live speed, stale/duplicate/out-of-order/reset/week rollover, invalid fix, snapshot preservation and EEPROM v1 migration.");
}
