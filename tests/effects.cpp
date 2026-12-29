// Run from project root with g++ -O2 -std=c++17 tests/effects.cpp -o /tmp/check
#include "../components/decora_visuals/effects.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <set>
using esphome::decora_visuals::Effects;
// Hold time constant to distinguish sound response from free-running motion.
static void check_dynamics(int width,int height) {
  std::vector<uint16_t> pixels(width*height);
  auto silk_rows=[&](int level,int beat) {
    Effects fx;
    fx.w=width; fx.h=height; fx.pixels=pixels.data();
    for (auto &v:fx.levels) v=level;
    fx.flash=beat;
    fx.render(7,60);
    int occupied=0;
    for (int y=0;y<height;++y)
      if (std::any_of(fx.pixels+y*width,fx.pixels+(y+1)*width,
                      [](auto color){return color!=Effects::rgb(20,20,20);})) ++occupied;
    return occupied;
  };
  assert(silk_rows(150,0)>2*silk_rows(0,0));
  assert(silk_rows(150,255)>silk_rows(150,0)+height/10);

  // Swap energy between bass and mids without changing the overall level.
  // Identical motion and geometry should still produce distinct colors.
  auto fall_colors=[&](int low,int mid) {
    Effects fx;
    fx.w=width; fx.h=height; fx.pixels=pixels.data();
    for (int k=0;k<12;++k) fx.levels[k]=k<4 ? low : k<7 ? mid : 45;
    fx.render(11,60);
    return pixels;
  };
  auto bass_frame=fall_colors(175,55);
  auto mid_frame=fall_colors(55,175);
  int changed=0;
  for (size_t i=0;i<pixels.size();++i) {
    assert(bool(bass_frame[i])==bool(mid_frame[i]));
    if (bass_frame[i]!=mid_frame[i]) ++changed;
  }
  assert(changed>width*height/20);

  Effects fx;
  fx.w=width; fx.h=height; fx.pixels=pixels.data();
  for (auto &v:fx.levels) v=40;
  fx.render(11,60);
  assert(fx.fall_surge==0);
  for (auto &v:fx.levels) v=150;
  fx.render(11,60);
  assert(fx.fall_surge>0);
  for (int f=0;f<8;++f) fx.render(11,60);
  assert(fx.fall_surge==0);

  for (int frame=0;frame<32;++frame) {
    for (int k=0;k<12;k++) fx.levels[k]=(frame*19+k*31)%256;
    fx.flash=frame%8?0:255;
    fx.render(11,60);
    // Trace connected paths down the frame even when highlights wrap.
    std::vector<bool> paths(width,true), next(width);
    for (int y=0;y<height;++y) {
      for (int x=0;x<width;++x)
        next[x]=pixels[y*width+x] && (paths[x] || (x && paths[x-1]) || (x+1<width && paths[x+1]));
      paths.swap(next);
    }
    assert(std::count(paths.begin(),paths.end(),true)>=12);
  }
}

int main(int argc,char**) {
  for (int width:{140,172}) {
    int height=width==140 ? 140 : 320;
    check_dynamics(width,height);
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