#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <limits>

// Fixed, versioned EEPROM image. No automatic writes on boot or measurement.
class RecordBook {
public:
    enum { CAPACITY = 20, NAME_BYTES = 80, VEHICLE_BYTES = 48 };
    struct Record {
        uint32_t id = 0, bootHigh = 0, bootLow = 0, sourceIndex = 0;
        float speed = 0;
        uint16_t hdop100 = 0, ageMs = 0, stableMs = 0;
        uint8_t score = 0, satellites = 0, qualityKnown = 0;
        char name[NAME_BYTES + 1] = {}, vehicle[VEHICLE_BYTES + 1] = {}, date[11] = {};
        uint16_t speedAccuracyMmps = 65535; // Occupies former trailing padding; 65535 = legacy/unknown.
    };
    struct Image {
        uint32_t magic = 0;
        uint16_t version = 0, count = 0;
        uint32_t nextId = 1;
        Record items[CAPACITY];
        uint32_t checksum = 0;
    };
    enum class Load { Empty, Valid, Corrupt };
    enum class Result { Ok, Invalid, Full, NotFound };

    RecordBook() { clear(); }
    const Image& image() const { return data; }
    const Record* find(uint32_t id) const {
        for (unsigned i = 0; i < data.count; ++i) if (data.items[i].id == id) return &data.items[i];
        return nullptr;
    }
    Load load(const void* bytes, size_t size) {
        if (!bytes || size != sizeof(Image)) return Load::Corrupt;
        const auto* raw = static_cast<const uint8_t*>(bytes);
        bool erased = true, zero = true;
        for (size_t i = 0; i < size; ++i) { erased &= raw[i] == 0xff; zero &= raw[i] == 0; }
        if (erased || zero) { clear(); return Load::Empty; }
        std::memcpy(&data, bytes, sizeof(data));
        if (data.magic != MAGIC || (data.version != VERSION && data.version != 1) || data.count > CAPACITY ||
            data.nextId == 0 || crc(data) != data.checksum) { clear(); return Load::Corrupt; }
        const bool legacy=data.version==1;
        if (legacy) { for (auto& record:data.items) record.speedAccuracyMmps=65535; data.version=VERSION; seal(); }
        for (unsigned i = 0; i < data.count; ++i) {
            if (!valid(data.items[i]) || !data.items[i].id || data.items[i].id >= data.nextId) { clear(); return Load::Corrupt; }
            for (unsigned j = 0; j < i; ++j) if (data.items[j].id == data.items[i].id || sameSource(data.items[j],data.items[i])) { clear(); return Load::Corrupt; }
        }
        return Load::Valid;
    }
    Result save(Record record, uint32_t& id) {
        if (!valid(record)) return Result::Invalid;
        unsigned slot = data.count;
        for (unsigned i = 0; i < data.count; ++i) {
            if ((record.id && data.items[i].id == record.id) || (!record.id && sameSource(data.items[i],record))) { slot = i; break; }
        }
        if (record.id && slot == data.count) return Result::NotFound;
        if (slot == data.count) {
            if (data.count == CAPACITY || data.nextId == std::numeric_limits<uint32_t>::max()) return Result::Full;
            record.id = data.nextId++;
            ++data.count;
        } else {
            record.id = data.items[slot].id;
            if (equal(record,data.items[slot])) { id=record.id; return Result::Ok; }
        }
        data.items[slot] = record;
        id = record.id;
        seal();
        return Result::Ok;
    }
    bool remove(uint32_t id) {
        for (unsigned i = 0; i < data.count; ++i) if (data.items[i].id == id) {
            for (unsigned j = i + 1; j < data.count; ++j) data.items[j - 1] = data.items[j];
            data.items[--data.count] = Record{};
            seal();
            return true;
        }
        return false;
    }
    template<class Writer> bool commitFrom(const RecordBook& candidate, Writer write) {
        if (!std::memcmp(&data,&candidate.data,sizeof(data))) return true;
        if (!write(candidate.data)) return false;
        data = candidate.data;
        return true;
    }
    static bool text(const char* input, size_t capacity, bool required) {
        const char* end = static_cast<const char*>(std::memchr(input,0,capacity));
        if (!end || (required && end == input)) return false;
        bool nonSpace = false;
        for (const auto* p = reinterpret_cast<const unsigned char*>(input); *p;) {
            if (*p < 0x20 || *p == 0x7f) return false;
            nonSpace |= *p != ' ';
            if (*p < 0x80) { ++p; continue; }
            const unsigned char lead=*p++;
            unsigned n; uint32_t point;
            if (lead >= 0xc2 && lead <= 0xdf) { n=1; point=lead&31; }
            else if (lead >= 0xe0 && lead <= 0xef) { n=2; point=lead&15; }
            else if (lead >= 0xf0 && lead <= 0xf4) { n=3; point=lead&7; }
            else return false;
            const unsigned count=n;
            while (n--) { if (p >= reinterpret_cast<const unsigned char*>(end) || (*p&0xc0)!=0x80) return false; point=(point<<6)|(*p++&63); }
            if ((count==2 && point<0x800) || (count==3 && point<0x10000) || point>0x10ffff || (point>=0xd800 && point<=0xdfff)) return false;
        }
        return !required || nonSpace;
    }
    static bool calendarDate(const char* date) {
        if (std::strlen(date) != 10 || date[4]!='-' || date[7]!='-') return false;
        for (unsigned i=0;i<10;++i) if (i!=4 && i!=7 && (date[i]<'0'||date[i]>'9')) return false;
        const int y=(date[0]-'0')*1000+(date[1]-'0')*100+(date[2]-'0')*10+date[3]-'0';
        const int m=(date[5]-'0')*10+date[6]-'0', d=(date[8]-'0')*10+date[9]-'0';
        if (y<2000 || y>9999 || m<1 || m>12) return false;
        const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
        return d>=1 && d<=days[m-1]+(m==2 && y%4==0 && (y%100!=0 || y%400==0));
    }
private:
    static constexpr uint32_t MAGIC = 0x52535044;
    static constexpr uint16_t VERSION = 2;
    Image data;
    static bool sameSource(const Record& a,const Record& b) { return a.bootHigh==b.bootHigh && a.bootLow==b.bootLow && a.sourceIndex==b.sourceIndex; }
    static bool equal(const Record& a,const Record& b) {
        return sameSource(a,b) && a.speed==b.speed && a.hdop100==b.hdop100 && a.ageMs==b.ageMs &&
            a.stableMs==b.stableMs && a.score==b.score && a.satellites==b.satellites &&
            a.qualityKnown==b.qualityKnown && a.speedAccuracyMmps==b.speedAccuracyMmps && !std::strcmp(a.name,b.name) &&
            !std::strcmp(a.vehicle,b.vehicle) && !std::strcmp(a.date,b.date);
    }
    static bool valid(const Record& r) {
        return r.sourceIndex && (r.bootHigh || r.bootLow) && std::isfinite(r.speed) && r.speed>=0 &&
            text(r.name,sizeof(r.name),true) && text(r.vehicle,sizeof(r.vehicle),false) &&
            std::memchr(r.date,0,sizeof(r.date)) && calendarDate(r.date) && r.qualityKnown<=1 &&
            (!r.qualityKnown || (r.score<=100 && r.satellites>=6 && (r.speedAccuracyMmps==65535 ? (r.hdop100>0 && r.hdop100<=200) : r.speedAccuracyMmps<=500) && r.ageMs<=500 && r.stableMs<=2000));
    }
    static uint32_t crc(const Image& image) {
        uint32_t value=0xffffffffu;
        const auto* bytes=reinterpret_cast<const uint8_t*>(&image);
        for (size_t i=0;i<offsetof(Image,checksum);++i) {
            value^=bytes[i];
            for (unsigned bit=0;bit<8;++bit) value=(value>>1)^((value&1)?0xedb88320u:0u);
        }
        return ~value;
    }
    void seal() { data.checksum=crc(data); }
    void clear() { std::memset(static_cast<void*>(&data),0,sizeof(data)); data.nextId=1; data.magic=MAGIC; data.version=VERSION; seal(); }
};
static_assert(sizeof(RecordBook::Image)<=4096,"Record EEPROM image exceeds one flash sector");

static_assert(sizeof(RecordBook::Record)==172 && offsetof(RecordBook::Record,speedAccuracyMmps)==170,"EEPROM v1 migration requires unchanged layout");
