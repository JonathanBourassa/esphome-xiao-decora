#pragma once
#include <lvgl.h>
#include <algorithm>
#include <cmath>
#include <string>
#include "bands.h"
#include "effects.h"

namespace esphome::decora_visuals {
struct MusicViews : Effects {
  static constexpr int SPECTRUM_EQ=14;
  int page{}, source{}, last_page{-1};
  lv_obj_t *panel{}, *canvas{}, *message{}, *dots[2]{}, *ticks[4]{};
  lv_obj_t *artist{}, *song{}, *gear{}, *volume{}, *keys[3]{}, *shade{};
  int count{}, layout{}, style{}, preferred{}, layer{-1};
  bool live{}, pending{}, expanded{}, entered{}, manual{}, tapped{}, have_track{};
  uint32_t drawn{}, tapped_at{}, track_at{}, sampled{}, frames{}, total_us{}, worst_us{}, gap{};
  std::string notice, last_track, last_artist;
  bool showing_cover() const { return !page || pending; }

  void begin(lv_obj_t *music) {
    panel=lv_obj_create(music);
    lv_obj_remove_style_all(panel);
    lv_obj_set_size(panel,140,140);
    lv_obj_align(panel,LV_ALIGN_TOP_MID,0,30);
    lv_obj_set_style_radius(panel,9,0);
    lv_obj_set_style_clip_corner(panel,true,0);
    lv_obj_set_style_bg_color(panel,lv_color_hex(0x061327),0);
    lv_obj_set_style_bg_opa(panel,LV_OPA_COVER,0);
    lv_obj_set_scrollable(panel,false);
    lv_obj_set_clickable(panel,false);
    lv_obj_set_hidden(panel,true);
    canvas=lv_canvas_create(panel);
    lv_obj_set_clickable(canvas,false);
    lv_obj_set_hidden(canvas,true);
    // Keep status and pairing prompts readable over the fallback sleeve.
    message=lv_label_create(music);
    lv_obj_set_style_bg_color(message,lv_color_hex(0x041024),0);
    lv_obj_set_style_bg_opa(message,LV_OPA_90,0);
    lv_obj_set_style_pad_all(message,5,0);
    lv_obj_set_style_radius(message,5,0);
    lv_obj_set_style_text_font(message,&lv_font_unscii_8,0);
    lv_obj_set_style_text_align(message,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_set_style_text_line_space(message,6,0);
    lv_obj_set_style_text_color(message,lv_color_hex(0x9DEAFF),0);
    lv_obj_align(message,LV_ALIGN_TOP_MID,0,120);
    lv_obj_set_hidden(message,true);
    for (int i=0;i<2;++i) {
      auto *d=dots[i]=lv_obj_create(music);
      lv_obj_remove_style_all(d);
      lv_obj_set_size(d,4,4);
      lv_obj_align(d,LV_ALIGN_TOP_RIGHT,-6,94+9*i);
      lv_obj_set_style_radius(d,LV_RADIUS_CIRCLE,0);
      lv_obj_set_style_bg_opa(d,LV_OPA_COVER,0);
      lv_obj_set_clickable(d,false);
      lv_obj_set_scrollable(d,false);
      lv_obj_set_hidden(d,true);
    }
    shade=lv_obj_create(music);
    lv_obj_remove_style_all(shade);
    lv_obj_set_size(shade,172,151);
    lv_obj_align(shade,LV_ALIGN_BOTTOM_MID,0,0);
    lv_obj_set_style_bg_color(shade,lv_color_hex(0x020917),0);
    lv_obj_set_style_bg_opa(shade,LV_OPA_60,0);
    lv_obj_set_clickable(shade,false);
    lv_obj_set_scrollable(shade,false);
    lv_obj_set_hidden(shade,true);
    const char *labels[]={"63","250","1K","4K"};
    for (int i=0;i<4;++i) {
      auto *l=ticks[i]=lv_label_create(panel);
      lv_label_set_text(l,labels[i]);
      lv_obj_set_style_text_font(l,&lv_font_unscii_8,0);
      lv_obj_set_style_text_color(l,lv_color_hex(0x94B3CE),0);
      lv_obj_align(l,LV_ALIGN_TOP_MID,-55+33*i,125);
      lv_obj_set_hidden(l,true);
    }
  }
  void toggle_view() {
    if (!source) return;
    page=page ? 0 : 1;
    manual=true;
    tapped=false;
    have_track=false;
  }
  // In full screen the canvas changes stacking order as controls appear.
  // Own the whole contact, even when its first target is hidden mid-drag.
  struct Contact {
    bool active{}, reveal{}, moved{}, handled{};
    uint32_t began{};
  } finger;
  void start_touch(uint32_t now) {
    finger={true,expanded && layout==2 && layer!=3,false,false,now};
  }
  // Return true once for a horizontal swipe back to Assist. Coordinates
  // are relative to the touchscreen's original press, before LVGL dispatch.
  bool move_touch(int dx,int dy) {
    if (!finger.active || finger.handled) return false;
    if (dx*dx+dy*dy>=100) finger.moved=true;
    if (std::abs(dy)>=14 && std::abs(dy)>std::abs(dx)) {
      finger.handled=true;
      toggle_view();
    } else if (std::abs(dx)>=24 && std::abs(dx)>std::abs(dy)) {
      finger.handled=true;
      return dx>0;
    }
    return false;
  }
  bool block_click() const {
    return finger.active && (finger.reveal || finger.moved);
  }
  void finish_touch(uint32_t now) {
    if (finger.active && finger.reveal && !finger.moved && expanded && layout==2) {
      tapped=true;
      tapped_at=now;
    }
    finger={};
  }
  void present(bool full,uint32_t now) {
    if (full && layout==2 && song && artist) {
      const char *title=lv_label_get_text(song), *by=lv_label_get_text(artist);
      if (last_track!=title || last_artist!=by) {
        if (have_track) track_at=now;
        last_track=title;
        last_artist=by;
      }
      if (!have_track) {have_track=true; track_at=now-3000;}
    }
    // Keep the existing callbacks, hit areas, translations and scrolling labels.
    // Only change stacking when a layer actually appears or disappears.
    if (now-tapped_at>=5000 && !finger.active) tapped=false;
    const int target=!full ? 0 : layout==1 || tapped ? 3 :
                     have_track && now-track_at<3000 ? 2 : 1;
    if (target==layer) return;
    layer=target;
    expanded=full;
    lv_obj_set_clickable(panel,full);
    lv_obj_move_foreground(panel);
    if (gear) lv_obj_set_hidden(gear,full && target!=3);
    if (volume) lv_obj_set_hidden(volume,full && target!=3);
    lv_obj_set_hidden(shade,target<2);
    if (target>=2) {
      lv_obj_set_height(shade,target==2?57:151);
      lv_obj_set_y(shade,target==2?-94:0);
      lv_obj_move_foreground(shade);
      if (artist) lv_obj_move_foreground(artist);
      if (song) lv_obj_move_foreground(song);
    }
    for (auto *key:keys) if (key) {
      lv_obj_set_style_bg_opa(key,full?LV_OPA_70:LV_OPA_COVER,0);
      if (target==3) lv_obj_move_foreground(key);
    }
  }
  void configure_canvas(bool full) {
    int width=full?172:140;
    if (w==width && attached) return;
    w=width;
    h=full?320:140;
    lv_obj_set_size(panel,w,h);
    lv_obj_align(panel,LV_ALIGN_TOP_MID,0,full?0:30);
    lv_obj_set_style_radius(panel,full?0:9,0);
    lv_obj_set_style_clip_corner(panel,!full,0);
    lv_canvas_set_buffer(canvas,pixels,w,h,LV_COLOR_FORMAT_RGB565);
    lv_obj_set_hidden(canvas,false);
    for (int i=0;i<4;++i)
      lv_obj_align(ticks[i],LV_ALIGN_TOP_MID,(w-8)/12*(3*i-5),h-15);
    attached=true;
  }
  bool attached{};
  void update(Visuals &feed, int selected, int start, int size, int effect,
              bool visible, bool playing, bool buffering, bool en,
              const std::string &player, uint32_t now) {
    if (source!=selected || visible!=entered || preferred!=start) {
      if (finger.active) finger.moved=finger.handled=true;
      entered=visible;
      preferred=start;
      source=selected;
      page=source && visible && start==1 ? 1 : 0;
      manual=tapped=have_track=pending=live=false;
      last_page=-1;
    }
    if (style!=effect || layout!=size) {
      style=effect;
      layout=size;
      tapped=have_track=false;
      last_page=-1;
    }
    const bool milk=source==Visuals::MILK && (playing || buffering);
    feed.select(Visuals::Source(source),milk || (visible && playing && page),player,showing_cover());
    if (!panel) return;
    if (last_page!=page) {
      frames=0;
      live=false;
    }
    // A 172 x 320 RGB565 transfer takes at least 44 ms at 20 MHz.
    // Leave the bus idle briefly for the next touch samples. Page changes
    // always bypass this guard, and a held finger cannot stall the feed.
    if (expanded && finger.active && !finger.handled && last_page==page && now-finger.began<160) return;
    if (expanded && page && visible) present(true,now);
    Visuals::Snapshot data{};
    if (page && last_page==page && now-drawn<(layout?60u:46u)) return;
    if (page && !feed.try_read(data)) return;
    if (page && !playing && live && feed.code.empty()) {
      drawn=now;
      frames=0;
      return;
    }
    std::string msg;
    bool ready=page && playing && data.state==Visuals::LIVE;
    if (page && source==Visuals::SPIN && !feed.code.empty()) {
      msg="SENDSPIN\n"+feed.code;
      ready=false;
    } else if (page && !ready && manual) {
      if (!playing && !buffering) msg=en?"Play music":"Lancer musique";
      else switch (data.state) {
        case Visuals::CONFIG: msg=en?"MilkDrop\nSet URL + token":"MilkDrop\nURL + jeton"; break;
        case Visuals::AUTH: msg=en?"MilkDrop\nCheck token":"MilkDrop\nVerifier jeton"; break;
        case Visuals::NETWORK: msg=en?"MilkDrop\nCheck server":"MilkDrop\nVerifier serveur"; break;
        case Visuals::PLAYER: msg=en?"MilkDrop\nCheck player":"MilkDrop\nVerifier lecteur"; break;
        case Visuals::MEMORY: msg=en?"Low memory":"Memoire faible"; break;
        default: msg=source==Visuals::SPIN ? (en?"Sendspin\nJoin group":"Sendspin\nLier au groupe") :
                                           (en?"MilkDrop\nWaiting for data":"MilkDrop\nEn attente");
      }
    }
    if (ready && !pixels) {
      pixels=static_cast<uint16_t *>(heap_caps_aligned_alloc(64,172*320*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
      if (!pixels) {ready=false; msg=en?"Low memory":"Memoire faible";}
    }
    if (last_page!=page || ready!=live || msg!=notice) {
      last_page=page;
      pending=page && !ready;
      notice=msg;
      lv_obj_set_hidden(panel,!ready);
      lv_label_set_text(message,msg.c_str());
      lv_obj_set_hidden(message,msg.empty());
      for (int i=0;i<2;++i) {
        lv_obj_set_hidden(dots[i],!source || (ready && layout));
        lv_obj_set_style_bg_color(dots[i],lv_color_hex(i!=page?0x345570:pending?0xFFC766:0x68F3C0),0);
      }
      for (auto *l:ticks) lv_obj_set_hidden(l,style!=SPECTRUM_EQ);
      if (ready) configure_canvas(layout!=0);
      present(ready && layout,now);
    }
    const uint32_t elapsed=now-drawn;
    drawn=now;
    if (!ready) {live=false; frames=0; return;}
    const int64_t before=esp_timer_get_time();
    flash=data.beat ? 255 : std::max(0,flash-38);
    for (int i=0;i<12;++i) {
      int v=data.bands[i];
      if (i<3 && live && v>levels[i]+45) flash=255;
      levels[i]=live ? std::max(v,levels[i]-19) : v;
      peaks[i]=live ? std::max(levels[i],peaks[i]-7) : v;
    }
    render(style==SPECTRUM_EQ ? -1 : style, live?std::min<uint32_t>(100,elapsed):50u);
    live=true;
    lv_obj_invalidate(canvas);
    const uint32_t cost=esp_timer_get_time()-before;
    if (!frames) {sampled=now; total_us=worst_us=gap=0;}
    else gap=std::max(gap,elapsed);
    ++frames;
    total_us+=cost;
    worst_us=std::max(worst_us,cost);
    if (now-sampled>=10000) {
      ESP_LOGI("decora.viz","Style %d %dx%d, %.1f fps, draw avg/max %u/%u us, longest interval %u ms",
               style,w,h,(frames-1)*1000.f/(now-sampled),
               unsigned(total_us/frames),unsigned(worst_us),unsigned(gap));
      frames=0;
    }
  }
};
}  // namespace esphome::decora_visuals
