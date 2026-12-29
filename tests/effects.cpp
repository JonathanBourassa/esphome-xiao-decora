// Run from project root with g++ -O2 -std=c++17 tests/effects.cpp -o /tmp/check
#include "../components/decora_visuals/effects.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <set>
using esphome::decora_visuals::Effects;
int main(int argc,char**) {
  for (int width:{140,172}) {
    int height=width==140 ? 140 : 320;
    std::set<uint32_t> unique;
    for (int mode=-1;mode<=13;mode++) {
      Effects fx;
      fx.w=width; fx.h=height;
      std::vector<uint16_t> frame(width*height+2,0x5aa5);
      fx.pixels=frame.data()+1;
      uint32_t previous=0;
      for (int f=0;f<100;f++) {
        for (int k=0;k<12;k++)
          fx.levels[k]=fx.peaks[k]=f==0?0:f==1?255:(k*83+f*13)%256;
        fx.flash=f%3?255:0;
        fx.render(mode,55);
        assert(frame.front()==0x5aa5 && frame.back()==0x5aa5);
        uint32_t hash=0;
        for (auto pixel:frame) hash=hash*31+pixel;
        assert(hash!=previous);
        previous=hash;
        if (f==8) {
          assert(unique.insert(hash).second);
          if (argc>1) std::fwrite(fx.pixels,2,width*height,stdout);
        }
      }
    }
  }
}