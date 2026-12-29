// Headless LVGL 9 test. Link with LVGL (canvas, UNSCII 8, libc allocator)
// and add components/decora_visuals to the include path.
#include <lvgl.h>
#include "bands.h"
#include <cassert>
#include <cstdlib>
#include <string>
#define ESP_LOGI(...) ((void)0)
#define MALLOC_CAP_SPIRAM 0
#define MALLOC_CAP_8BIT 0
void *heap_caps_aligned_alloc(int align,size_t size,int){return aligned_alloc(align,size);}
int64_t esp_timer_get_time(){return 42;}
namespace esphome::decora_visuals {
struct Visuals {
 enum Source {DISABLED,MILK,SPIN};
 enum State {WAITING,LIVE,CONFIG,AUTH,PLAYER,NETWORK,MEMORY};
 struct Snapshot {Bands bands{};bool beat{};State state{WAITING};};
 State state=WAITING;
 std::string code;
 bool active{};
 void select(Source,bool watching,const std::string&,bool){ active=watching; }
 bool try_read(Snapshot &s){s.bands.fill(150);s.state=state;return true;}
};
}
#include "music_views.h"
using namespace esphome::decora_visuals;
int main(){
 lv_init();
 auto d=lv_display_create(172,320);
 auto m=lv_obj_create(lv_screen_active());
 lv_obj_remove_style_all(m);
 lv_obj_set_size(m,172,320);
 Visuals feed;
 MusicViews v;
 v.gear=lv_obj_create(m);
 v.volume=lv_label_create(m);
 v.artist=lv_label_create(m);
 v.song=lv_label_create(m);
 for(auto &k:v.keys) k=lv_obj_create(m);
 v.begin(m);
 uint32_t now=0;
 int src=0,start=1,layout=2,style=0;
 bool visible=true,playing=true;
 auto step=[&](int delta=80){
   now+=delta;v.update(feed,src,start,layout,style,visible,playing,false,true,"x",now);
   lv_obj_update_layout(m);
 };
 step();assert(!v.page && v.showing_cover());
 src=1;step();assert(v.page==1 && v.showing_cover() && feed.active);
 feed.state=Visuals::LIVE;step();assert(v.live && v.layer==1 && lv_obj_get_width(v.canvas)==172 && lv_obj_get_height(v.canvas)==320);
 assert(lv_obj_get_index(v.panel)>lv_obj_get_index(v.keys[1]));
 v.start_touch(now);
 assert(v.block_click());
 v.move_touch(2,3);
 v.finish_touch(now);
 step();assert(v.layer==3 && lv_obj_get_index(v.panel)<lv_obj_get_index(v.keys[1]));
 v.start_touch(now);
 assert(!v.block_click());  // Visible controls accept the next tap.
 step(5100);assert(v.layer==3);
 v.finish_touch(now);step();assert(v.layer==1);
 v.start_touch(now);
 v.move_touch(0,11);v.move_touch(0,1);
 assert(v.block_click());
 v.finish_touch(now);step();assert(v.layer==1);
 v.start_touch(now);
 assert(v.move_touch(30,-2) && !v.move_touch(35,0));
 v.finish_touch(now);step();assert(v.page==1 && v.layer==1);
 lv_label_set_text(v.song,"track 2");step();assert(v.layer==2);
 step(3200);assert(v.layer==1);
 playing=false;int t=v.time_ms;step();assert(!feed.active && v.live && v.time_ms==unsigned(t));
 playing=true;step();assert(feed.active && v.time_ms>unsigned(t));
 auto swipe=[&](int dy,int hold_ms=0){
   const int from=v.page;
   v.start_touch(now);
   if(hold_ms){
     step(hold_ms);
     assert(v.page==from && !v.tapped);
   }
   assert(!v.move_touch(3,dy));
   assert(v.block_click() && v.page==1-from);
   step();
   v.move_touch(0,-dy); // Returning across the origin must not switch twice.
   v.finish_touch(now);step();
   assert(v.page==1-from && !v.tapped);
 };
 for(layout=0;layout<3;layout++){
   for(style=0;style<=MusicViews::SPECTRUM_EQ;style++){
     step();assert(v.live && v.page==1);
     assert(lv_obj_get_height(v.canvas)==(layout?320:140));
     assert(v.layer==(layout==0?0:layout==1?3:1));
     for(auto *tick:v.ticks) assert(lv_obj_is_hidden(tick)==(style!=MusicViews::SPECTRUM_EQ));
     for(int dir:{-1,1}){
       // Starting from an edge or holding in the middle must reach the
       // same cover, without revealing a temporary overlay on release.
       swipe(dir*319);
       assert(!v.page && !v.expanded);
       swipe(-dir*16);
       swipe(dir*120,1000);
       step(5500);
       assert(v.showing_cover() && !v.page && !v.expanded && !v.live);
       assert(lv_obj_is_hidden(v.panel) && !lv_obj_is_hidden(v.gear) && feed.active);
       assert(!lv_obj_is_hidden(v.dots[0]) && !lv_obj_is_hidden(v.dots[1]));
       swipe(dir*60);
       assert(v.page==1 && !v.showing_cover());
     }
   }
 }
 layout=2;style=11;
 feed.state=Visuals::NETWORK;step();assert(v.showing_cover() && !v.expanded && v.notice.find("server")!=std::string::npos);
 feed.state=Visuals::LIVE;step();assert(v.live);
 visible=false;step();assert(feed.active && !v.page && !lv_obj_is_hidden(v.volume));
 visible=true;step();assert(v.page==start && v.live);
 src=2;feed.code="1234";step();assert(v.showing_cover() && v.notice.find("1234")!=std::string::npos);
 feed.code.clear();step();assert(v.live);
 start=0;step();assert(!v.page);
 swipe(36);assert(v.live);
 src=0;step();assert(!v.page && !v.expanded && !feed.active);
 v.toggle_view();step();assert(!v.page);
 puts("LVGL transitions OK");
 lv_display_delete(d);free(v.pixels);
}
