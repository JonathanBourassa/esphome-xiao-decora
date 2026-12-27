#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <span>

namespace esphome::decora_visuals {
using Bands = std::array<uint8_t, 12>;
constexpr int LOW = 50, HIGH = 12800;

// MilkDrop 2.11 sends successive windows of 1024 unsigned mono samples.
// Timestamps give the sample rate without assuming 44.1 kHz. Use the same
// logarithmic band edges and -60..0 dB range as the Sendspin request.
struct Analyzer {
  static constexpr int N = 1024;
  float re[N], im[N], cosine[N/2], sine[N/2];
  Analyzer() {
    for (int i=0; i<N/2; i++) {
      cosine[i] = cosf(i * (6.283185307f/N));
      sine[i] = -sinf(i * (6.283185307f/N));
    }
  }
  Bands analyze(const uint8_t *bytes, float rate) {
    int sum=0;
    for (int i=0; i<N; ++i) sum+=bytes[i];
    const float mean=float(sum)/N;
    for (int i=0, j=0; i<N; ++i) {
      const float w=0.5f*(1-(i<N/2 ? cosine[i] : -cosine[i-N/2]));
      re[j]=(bytes[i]-mean)*(w/127.f);
      im[j]=0;
      int bit=N/2;
      while (bit && (j & bit)) {j ^= bit; bit >>= 1;}
      j |= bit;
    }
    for (int n=2; n<=N; n*=2) {
      for (int base=0; base<N; base+=n) {
        for (int k=0; k<n/2; ++k) {
          const int a=base+k,b=a+n/2,t=k*(N/n);
          const float r=cosine[t]*re[b]-sine[t]*im[b], i=cosine[t]*im[b]+sine[t]*re[b];
          re[b]=re[a]-r; im[b]=im[a]-i;
          re[a]+=r; im[a]+=i;
        }
      }
    }
    Bands bands{};
    int bin=1;
    for (int b=0; b<int(bands.size()); ++b) {
      const float limit=LOW*exp2f((b+1)*(8.f/12));
      float power=0;
      while (bin<N/2 && bin*(rate/N)<limit) {
        // Include the first resolvable bass bin even for low-rate inputs.
        if (bin*(rate/N)>=LOW || (bin==1 && rate/N>=35))
          power+=re[bin]*re[bin]+im[bin]*im[bin];
        ++bin;
      }
      const float normalized=power*(2.f/(N*N*0.375f));
      if (normalized>1e-6f)
        bands[b]=uint8_t(std::clamp((60.f+10*log10f(normalized))*4.25f,0.f,255.f));
    }
    return bands;
  }
};

// One producer and one consumer, both under the caller's short lock.
// Distant scheduled beats never obstruct the next waveform frame.
template<typename T, size_t Capacity> struct Timeline {
  struct Entry { int64_t time; T value; };
  Entry frames[Capacity];
  size_t first{}, count{};
  void clear() { first=count=0; }
  void push(int64_t time,T value) {
    if (count && time<frames[(first+count-1)%Capacity].time) clear();
    if (count==Capacity) { first=(first+1)%Capacity; --count; }
    frames[(first+count++)%Capacity]={time,value};
  }
  bool take(int64_t now, T &value) {
    bool changed=false;
    while (count && frames[first].time<=now) {
      const auto &f=frames[first];
      if (now-f.time<250000) {value=f.value; changed=true;}
      first=(first+1)%Capacity; --count;
    }
    return changed;
  }
};

inline int64_t timestamp(const uint8_t *p) {
  uint64_t v=0;
  for (int i=0; i<8; i++) v=(v<<8)|p[i];
  return int64_t(v);
}
}  // namespace esphome::decora_visuals
