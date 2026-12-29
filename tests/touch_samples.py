"""Exercise the real panel driver with a fake clock, I2C bus and ESPHome poller.

Run with python3 tests/touch_samples.py on a host with g++.
"""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

DRIVER = Path(__file__).resolve().parents[1] / "components/axs5106l/touchscreen"

TEST = r"""
#include <cstdint>
#include <cassert>
#include <cstddef>
#define ESP_LOGI(...) ((void)0)
static uint32_t now=1000;
static uint32_t millis(){ return now; }
static int x=86, y=-1;
namespace esphome::i2c {
constexpr int ERROR_OK=0;
struct I2CDevice {
  int write(const uint8_t *p,size_t n){ assert(*p==1 && n==1); return 0; }
  int read(uint8_t *d,size_t n){
    assert(n==6 || n==14);
    if (y==-2) return 1;
    if (y>=0){ d[1]=1; d[2]=x>>8; d[3]=x; d[4]=y>>8; d[5]=y; }
    return 0;
  }
};
}
namespace esphome::touchscreen {
struct Touchscreen {
  virtual void setup(){} virtual void update_touches(){}
  int x_raw_max_=172, y_raw_max_=320;
  bool was_touched_{}, skip_update_{};
  struct { bool touched{}; } store_;
  int get_native_width(){return 172;}
  int get_native_height(){return 320;}
  Touchscreen *display_=this;
  bool status_comm_check(bool ok){ return ok; }
  int position=-1;
  void add_raw_touch_position_(int,int,int py){ position=py; }
  int poll(){
    store_.touched=skip_update_=false;
    position=-1;
    update_touches();
    if (!skip_update_) was_touched_=position>=0;
    return position;
  }
};
}
#include "axs5106l.h"
int main(){
  esphome::axs5106l::AXS5106L touch;
  touch.setup();
  assert(touch.poll()==-1);
  auto strip=[&](int py){ now+=12; y=py; touch.sample_between_strips(); };

  // Entire swipe within one redraw. Only the release is live at poll time.
  for (int i=0;i<8;++i){
    int start=i%2?320:0;
    strip(start); strip(155); strip(320-start); strip(-1);
    assert(touch.store_.touched && touch.poll()==start);
    assert(touch.store_.touched && touch.poll()==155);
    assert(touch.store_.touched && touch.poll()==320-start);
    assert(touch.store_.touched && touch.poll()==-1);
    assert(!touch.store_.touched);
  }
  strip(140); strip(140); strip(140); strip(-1);
  assert(touch.poll()==140 && touch.poll()==-1);
  strip(319); strip(-2); strip(1); strip(-1);
  assert(touch.poll()==319 && touch.poll()==1 && touch.poll()==-1);
  for (int i=0;i<10;++i) strip(i*30);
  y=-1;
  for (int i=0;i<6;++i) assert(touch.poll()==i*30);
  assert(touch.store_.touched && touch.poll()==-1);
}
"""

with TemporaryDirectory() as tmp:
    for header in ["core/hal", "core/log", "components/i2c/i2c", "components/touchscreen/touchscreen"]:
        stub = Path(tmp, "esphome", header + ".h")
        stub.parent.mkdir(parents=True, exist_ok=True)
        stub.touch()
    exe = Path(tmp, "check")
    run(["g++", "-std=c++17", "-I", tmp, "-I", DRIVER, "-x", "c++", "-", "-o", exe],
        input=TEST, text=True, check=True)
    run([exe], check=True)
