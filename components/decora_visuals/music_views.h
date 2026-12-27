#pragma once
#include <lvgl.h>
#include <algorithm>
#include <cmath>
#include <string>
#include "bands.h"

namespace esphome::decora_visuals {
struct MusicViews {
  int page{}, source{}, last_page{-1};
  lv_obj_t *panel{}, *canvas{}, *message{}, *dots[3]{}, *ticks[4]{};
  uint16_t *pixels{};
  uint32_t drawn{};
  int levels[12]{}, peaks[12]{}, flash{};
  float phase{};
  bool live{}, waiting{}, pending{};
  uint32_t wait_since{};
  bool showing_cover() const { return !page || pending; }
  std::string notice;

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
    message=lv_label_create(panel);
    lv_obj_set_style_text_font(message,&lv_font_unscii_8,0);
    lv_obj_set_style_text_align(message,LV_TEXT_ALIGN_CENTER,0);
    lv_obj_set_style_text_line_space(message,6,0);
    lv_obj_set_style_text_color(message,lv_color_hex(0x9DEAFF),0);
    lv_obj_center(message);
    lv_obj_set_hidden(message,true);
    for (int i=0;i<3;++i) {
      auto *d=dots[i]=lv_obj_create(music);
      lv_obj_remove_style_all(d);
      lv_obj_set_size(d,4,4);
      lv_obj_align(d,LV_ALIGN_TOP_RIGHT,-6,89+9*i);
      lv_obj_set_style_radius(d,LV_RADIUS_CIRCLE,0);
      lv_obj_set_style_bg_opa(d,LV_OPA_COVER,0);
      lv_obj_set_clickable(d,false);
      lv_obj_set_scrollable(d,false);
      lv_obj_set_hidden(d,true);
    }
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
  void cycle(int step) { if (source) page=(page+3+step)%3; }

  static uint16_t rgb(unsigned r,unsigned g,unsigned b) {
    return ((r&248)<<8)|((g&252)<<3)|(b>>3);
  }
  void equalizer() {
    for (int i=0;i<12;++i) {
      const int x=6+i*11;
      for (int j=0;j<19;++j) {
        const int y=115-j*6;
        // Sea green through sky blue, violet and hot pink, with a floating peak.
        const int t=std::max(0,j-9);
        uint16_t c=rgb(17,37,58);
        if (j*255<levels[i]*19)
          c=rgb(25+24*t,235-std::min(j*11,170),165+std::min(10*j,90)-t*t);
        if (peaks[i]>0 && j==(peaks[i]*18+127)/255) c=rgb(220,255,250);
        for (int row=0;row<4;row++) {
          int inset=row==0 || row==3;
          std::fill_n(pixels+(y+row)*140+x+inset,8-2*inset,c);
        }
      }
    }
  }
  void orbit() {
    // Three ribbons react independently to bass, mids and treble.
    const float low=(levels[0]+levels[1]+levels[2])/765.f;
    const float mid=(levels[4]+levels[5]+levels[6])/765.f;
    const float high=(levels[8]+levels[9]+levels[10])/765.f;
    const float energy=low+mid+high;
    if (energy==0 && !flash) return;
    phase=fmodf(phase+0.025f+0.065f*low,6.2831853f);
    for (int i=0;i<400;++i) {
      const float a=i*(6.2831853f/400);
      const float x=cosf(a),y=sinf(a);
      const float swell=low*10*sinf(3*a+phase)+mid*6*cosf(5*a-2*phase);
      const float ripple=high*4*sinf(9*a+3*phase);
      const float r=34+8*low+flash*.025f;
      const float pos[]={r+swell+ripple, r+5-swell*.55f+ripple, r-7+swell*.65f-ripple};
      for (int band=0;band<3;band++) {
        const float radius=std::clamp(pos[band],8.f,62.f);
        for (int j=-5;j<=5;j++) {
          const int px=int(70+x*(radius+j)),py=int(70+y*(radius+j));
          auto &p=pixels[py*140+px];
          const int strength=230/(1+j*j);
          const int red=band==1 ? strength : (band==0 ? strength/7 : strength/5);
          const int green=band==1 ? strength/3 : (band==0 ? strength : strength*3/5);
          const int blue=band==2 ? strength : strength*4/5;
          p=rgb(std::max<int>((p>>8)&248,red),std::max<int>((p>>3)&252,green),std::max<int>((p<<3)&248,blue));
        }
      }
      if (i%10==0) {
        const float dist=52+high*14*fabsf(sinf(i*1.7f+phase*2));
        pixels[int(70+y*dist)*140+int(70+x*dist)]=rgb(90,135+flash/3,217);
      }
    }
    for (int y=-10;y<=10;++y) for (int x=-10;x<=10;++x) {
      if (x*x+y*y<6+flash/4+12*low) pixels[(70+y)*140+70+x]=rgb(128+flash/2,243,255);
    }
  }
  void update(Visuals &feed, int selected, bool visible, bool playing, bool buffering, bool en,
              const std::string &player, uint32_t now) {
    if (source!=selected || (!visible && page)) {
      source=selected;
      page=0;
      last_page=-1;
      live=waiting=pending=false;
    }
    // Subscribe as soon as the player buffers. Navigation and transient
    // buffering must not cancel a handshake or a live subscription.
    const bool milk=source==Visuals::MILK && (playing || buffering);
    feed.select(Visuals::Source(source),milk || (visible && playing && page),player,showing_cover());
    if (!panel) return;
    // A swipe selects the destination immediately. Keep the actual cover
    // visible during startup, and show genuine errors without a grace period.
    Visuals::Snapshot data{};
    if (page && ((last_page==page && now-drawn<46) || !feed.try_read(data))) return;
    const bool warming=page && milk && data.state==Visuals::WAITING;
    if (warming && !waiting) wait_since=now;
    waiting=warming;
    const bool hold=waiting && now-wait_since<12000;
    const bool changed=last_page!=page || hold!=pending;
    if (changed) {
      last_page=page;
      pending=hold;
      lv_obj_set_hidden(panel,showing_cover());
      for (int i=0;i<3;i++) {
        lv_obj_set_hidden(dots[i],!source);
        lv_obj_set_style_bg_color(dots[i],lv_color_hex(i!=page ? 0x345570 : pending ? 0xFFC766 : 0x68F3C0),0);
      }
      if (showing_cover()) live=false;
    }
    if (!page) return;
    drawn=now;
    if (pending) return;
    std::string msg;
    if (source==Visuals::SPIN && !feed.code.empty()) msg="SENDSPIN\n"+feed.code;
    else if (!playing && !milk) {
      if (!changed && live && notice.empty()) return;
      msg=en ? "Play music" : "Lancer musique";
    } else if (data.state!=Visuals::LIVE) {
      switch (data.state) {
        case Visuals::CONFIG: msg=en?"MilkDrop\nSet URL + token":"MilkDrop\nURL + jeton"; break;
        case Visuals::AUTH: msg=en?"MilkDrop\nCheck token":"MilkDrop\nVerifier jeton"; break;
        case Visuals::NETWORK: msg=en?"MilkDrop\nCheck server":"MilkDrop\nVerifier serveur"; break;
        case Visuals::PLAYER: msg=en?"MilkDrop\nCheck player":"MilkDrop\nVerifier lecteur"; break;
        case Visuals::MEMORY: msg=en?"Low memory":"Memoire faible"; break;
        default: msg=source==Visuals::SPIN ? (en?"Sendspin\nJoin group":"Sendspin\nLier au groupe") :
                                           (en?"MilkDrop\nWaiting for data":"MilkDrop\nEn attente");
      }
    }
    if (msg.empty() && !pixels) {
      pixels=static_cast<uint16_t *>(heap_caps_aligned_alloc(64,140*140*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
      if (pixels) lv_canvas_set_buffer(canvas,pixels,140,140,LV_COLOR_FORMAT_RGB565);
      else msg=en?"Low memory":"Memoire faible";
    }
    if (changed || msg!=notice) {
      notice=msg;
      lv_label_set_text(message,msg.c_str());
      lv_obj_set_hidden(message,msg.empty());
      lv_obj_set_hidden(canvas,!msg.empty());
      for (auto *l:ticks) lv_obj_set_hidden(l,page!=2 || !msg.empty());
    }
    if (!msg.empty()) {live=false;return;}
    flash=data.beat ? 255 : std::max(0,flash-38);
    for (int i=0;i<12;++i) {
      int v=data.bands[i];
      if (i<3 && live && v>levels[i]+45) flash=255;
      levels[i]=live ? std::max(v,levels[i]-19) : v;
      peaks[i]=live ? std::max(levels[i],peaks[i]-7) : v;
    }
    live=true;
    std::fill_n(pixels,140*140,rgb(6,15,32));
    if (page==1) orbit(); else equalizer();
    lv_obj_invalidate(canvas);
  }
};
}  // namespace esphome::decora_visuals
