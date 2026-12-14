#include "RecordBook.h"
#include <cassert>
#include <array>
#include <cstdio>

RecordBook::Record record(unsigned source=1) {
    RecordBook::Record r;
    r.bootHigh=123; r.bootLow=456; r.sourceIndex=source; r.speed=87.4f;
    r.qualityKnown=1; r.score=90; r.satellites=12; r.hdop100=80; r.ageMs=20; r.stableMs=2000;
    std::strcpy(r.name,"High-Speed-Rekord"); std::strcpy(r.vehicle,"RC-Auto"); std::strcpy(r.date,"2026-10-19");
    return r;
}
int main() {
    RecordBook book;
    std::array<uint8_t,sizeof(RecordBook::Image)> flash; flash.fill(0xff);
    assert(book.load(flash.data(),flash.size())==RecordBook::Load::Empty);
    uint32_t id=0;
    auto item=record();
    assert(book.save(item,id)==RecordBook::Result::Ok && id==1);
    assert(book.save(item,id)==RecordBook::Result::Ok && book.image().count==1); // idempotent retry
    auto persisted=book.image();
    RecordBook rebooted;
    assert(rebooted.load(&persisted,sizeof(persisted))==RecordBook::Load::Valid);
    assert(rebooted.find(1)->speed==item.speed && rebooted.find(1)->score==90);
    RecordBook candidate=rebooted;
    auto updated=*candidate.find(1); std::strcpy(updated.name,"Rekord mit Umlaut: \xc3\xa4");
    assert(candidate.save(updated,id)==RecordBook::Result::Ok);
    assert(!rebooted.commitFrom(candidate,[](const RecordBook::Image&){return false;}));
    assert(std::strcmp(rebooted.find(1)->name,"High-Speed-Rekord")==0);
    unsigned writes=0;
    assert(rebooted.commitFrom(candidate,[&](const RecordBook::Image&){++writes;return true;}));
    assert(rebooted.commitFrom(candidate,[&](const RecordBook::Image&){++writes;return true;}));
    assert(writes==1);
    RecordBook noChange=rebooted;
    auto fresh=record(); std::strcpy(fresh.name,rebooted.find(1)->name);
    assert(noChange.save(fresh,id)==RecordBook::Result::Ok);
    assert(rebooted.commitFrom(noChange,[&](const RecordBook::Image&){++writes;return true;}));
    assert(writes==1); // Fresh request objects and padding must not cause writes.

    for(unsigned i=2;i<=RecordBook::CAPACITY;++i) assert(rebooted.save(record(i),id)==RecordBook::Result::Ok);
    assert(rebooted.save(record(21),id)==RecordBook::Result::Full);
    assert(rebooted.remove(1)); assert(!rebooted.remove(1));
    assert(rebooted.save(record(21),id)==RecordBook::Result::Ok);
    persisted=rebooted.image(); reinterpret_cast<uint8_t*>(&persisted)[50]^=1;
    assert(book.load(&persisted,sizeof(persisted))==RecordBook::Load::Corrupt);
    auto invalid=record(); std::strcpy(invalid.date,"2026-02-29");
    assert(book.save(invalid,id)==RecordBook::Result::Invalid);
    std::strcpy(invalid.date,"2028-02-29"); std::strcpy(invalid.name,"   ");
    assert(book.save(invalid,id)==RecordBook::Result::Invalid);
    std::strcpy(invalid.name,"\xc0\xaf"); assert(book.save(invalid,id)==RecordBook::Result::Invalid);
    std::memset(invalid.name,'x',sizeof(invalid.name)); assert(book.save(invalid,id)==RecordBook::Result::Invalid);
    std::puts("PASS: EEPROM image/CRC, reboot load, idempotence, metadata, UTF-8/calendar validation, capacity, rename/delete, failed commit rollback and unchanged-write suppression.");
}
