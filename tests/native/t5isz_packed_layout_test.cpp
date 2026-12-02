#include "imaging/Isz5PackedLayout.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <string>
using namespace rawrcam::imaging::isz5;
int main() {
    static_assert(kRows.size() == 52 && kRows[27] == 6143 && kRows[51] == 215);
    std::vector<uint8_t> bytes(kRows.size() * kRowBytes);
    auto set = [&](size_t i, uint32_t x, uint16_t v) { auto o=i*kRowBytes+2*x; bytes[o]=v&255; bytes[o+1]=v>>8; };
    auto sample = [&] {return inspect([&](size_t i){return bytes.data()+i*kRowBytes;});};
    auto e=sample(); assert(!e.plausible&&!e.rejected);
    for(size_t i=0;i<kRows.size();++i) if(kRows[i]<kLiveRows) for(uint32_t x=0;x<kWidth;++x) set(i,x,x%2?300:100);
    e=sample(); assert(e.plausible&&!e.rejected&&std::string(e.cfa)=="bayer");
    for(size_t i=28;i<kRows.size();++i) for(uint32_t x=0;x<kWidth;++x) set(i,x,(x/2)%2?300:100);
    e=sample(); assert(e.plausible&&std::string(e.cfa)=="quad2");
    set(3,0,64); e=sample(); assert(e.rejected&&!e.plausible);
    set(3,0,0); for(uint32_t x=0;x<kWidth;++x)set(2,x,0); e=sample();assert(!e.rejected&&!e.plausible);
    std::cout<<"PASS: empty, compact Bayer, compact quad2, live tail, incomplete prefix\n";
}
