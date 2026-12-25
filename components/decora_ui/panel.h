#pragma once
#include "esphome/components/event/event.h"
#include "pulse.h"
#include "esphome/core/hal.h"
#include <lvgl.h>
#include "languages.h"
#include <bootloader_random.h>
#include <esp_random.h>
#include <iterator>
#include <string>

namespace decora {
using std::string;
// Called before ESPHome starts the radio or initializes peripherals.
// The factory binary contains no shared setup or update credential.
inline string boot_password() {
  static constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  uint8_t bytes[24];
  bootloader_random_enable();
  esp_fill_random(bytes, sizeof(bytes));
  bootloader_random_disable();
  string value;
  value.reserve(sizeof(bytes));
  for (uint8_t b : bytes) value += alphabet[b & 63];
  return value;
}

inline const string &setup_password() {
  static const string password = boot_password();
  return password;
}

class Panel {
  static constexpr unsigned NAVY = 0x071324, TILE = 0x142B43, SKY = 0x80FFFF;
  static constexpr unsigned WHITE = 0xFFFFFF, MINT = 0x70F5BE, AMBER = 0xFFBB73;
  Pulse pulse_;
  esphome::event::Event *command_{};
  lv_obj_t *home_{}, *music_{}, *setup_{}, *qr_{}, *room_{}, *state_{}, *hint_{};
  lv_obj_t *mute_{}, *artist_{}, *title_{}, *play_{}, *mode_{}, *info_{}, *vol_{};
  lv_obj_t *sound_{}, *setup_hint_{}, *close_{};
  size_t language_{};
  bool wifi_{}, ap_{}, setup_open_{}, paired_{}, music_mode_{}, active_{};
  uint32_t last_sync_{}, opened_{};
  string satellite_, playback_, microphone_, name_, song_, performer_;
  int speaker_level_{-1}, music_level_{-1};

  static void show(lv_obj_t *o, bool visible) {
    lv_obj_set_hidden(o, !visible);
  }
  static void set(lv_obj_t *o, const string &s) {
    if (s != lv_label_get_text(o)) lv_label_set_text(o, s.c_str());
  }
  static lv_obj_t *box(lv_obj_t *p, int x, int y, int w, int h, unsigned color) {
    auto *o = lv_obj_create(p);
    lv_obj_remove_style_all(o);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_size(o, w, h);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    return o;
  }
  static lv_obj_t *label(lv_obj_t *p, int y, const char *s, const lv_font_t *font, unsigned color) {
    auto *o = lv_label_create(p);
    lv_obj_set_width(o, 154);
    // Give the small, single-bit glyphs breathing room without moving the controls.
    if (font == &lv_font_unscii_8) {
      y += 3;
      lv_obj_set_style_text_letter_space(o, 1, 0);
    }
    lv_label_set_long_mode(o, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_height(o, font->line_height + 2);
    lv_obj_align(o, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_set_style_text_font(o, font, 0);
    lv_obj_set_style_text_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(o, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(o, s);
    return o;
  }
  static lv_obj_t *key(lv_obj_t *p, int x, int y, int w, int h, const char *s,
                       const char *action, unsigned color = TILE) {
    auto *b = box(p, x, y, w, h, color);
    lv_obj_set_style_radius(b, 13, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(0x286984), LV_STATE_PRESSED);
    lv_obj_set_clickable(b, true);
    lv_obj_add_event_cb(b, [](lv_event_t *e) {
      instance_->tap(static_cast<const char *>(lv_event_get_user_data(e)));
    }, LV_EVENT_CLICKED, const_cast<char *>(action));
    auto *l = label(b, 0, s, &lv_font_montserrat_16, WHITE);
    lv_obj_set_width(l, w - 2);
    lv_obj_center(l);
    return l;
  }
  static inline Panel *instance_{};
  void tap(const string &action) {
    if (action == "close") { toggle_setup(); return; }
    if (!paired_ || !wifi_) return;
    if (action == "mode") {
      if (!active_) music_mode_ = !music_mode_;
      draw();
      return;
    }
    if (action == "mute" && microphone_ != "on" && microphone_ != "off") return;
    if (action == "assist" && (active_ || satellite_ != "idle" || microphone_ == "on")) return;
    if (action == "volume_up" || action == "volume_down") {
      if (music_mode_) {
        command_->trigger(action == "volume_up" ? "music_up" : "music_down");
        return;
      }
    }
    command_->trigger(action);
  }

 public:
  void begin(lv_obj_t *stage, esphome::event::Event *command, lv_obj_t *qr) {
    instance_ = this;
    pulse_.begin(stage);
    command_ = command;
    auto *screen = lv_screen_active();
    lv_obj_set_scrollable(screen, false);
    home_ = box(screen, 0, 0, 172, 320, NAVY);
    lv_obj_set_style_bg_opa(home_, LV_OPA_TRANSP, 0);
    room_ = label(home_, 14, "", &lv_font_unscii_8, SKY);
    auto *hit = lv_obj_get_parent(key(home_, 10, 37, 152, 116, "", "assist"));
    lv_obj_set_style_bg_opa(hit, LV_OPA_TRANSP, 0);
    lv_obj_set_style_bg_opa(hit, LV_OPA_30, LV_STATE_PRESSED);
    state_ = label(home_, 154, "", &lv_font_montserrat_20, WHITE);
    hint_ = label(home_, 181, "", &lv_font_unscii_8, WHITE);
    mute_ = key(home_, 8, 205, 74, 43, "MIC", "mute");
    sound_ = key(home_, 87, 205, 77, 43, "", "mode", 0x145151);

    music_ = box(screen, 0, 0, 172, 320, NAVY);
    label(music_, 16, "MUSIC ASSISTANT", &lv_font_unscii_8, MINT);
    title_ = label(music_, 55, "", &lv_font_montserrat_20, WHITE);
    artist_ = label(music_, 88, "", &lv_font_montserrat_16, MINT);
    for (auto *l : {title_, artist_}) lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_SCROLL_CIRCULAR);
    mode_ = label(music_, 119, "", &lv_font_unscii_8, SKY);
    key(music_, 8, 148, 47, 50, LV_SYMBOL_PREV, "previous");
    play_ = key(music_, 59, 148, 54, 50, LV_SYMBOL_PLAY, "play_pause", 0x146754);
    key(music_, 117, 148, 47, 50, LV_SYMBOL_NEXT, "next");
    key(music_, 8, 205, 156, 43, LV_SYMBOL_LEFT "  ASSIST", "mode");

    key(screen, 8, 256, 48, 48, LV_SYMBOL_MINUS, "volume_down");
    key(screen, 116, 256, 48, 48, LV_SYMBOL_PLUS, "volume_up");
    vol_ = label(screen, 272, "VOL", &lv_font_unscii_8, WHITE);
    lv_obj_set_width(vol_, 55);

    setup_ = box(screen, 0, 0, 172, 320, NAVY);
    label(setup_, 18, "WI-FI", &lv_font_montserrat_20, MINT);
    info_ = label(setup_, 50, "", &lv_font_unscii_8, WHITE);
    label(setup_, 142, "Decora-Setup", &lv_font_montserrat_16, SKY);
    setup_hint_ = label(setup_, 168, "", &lv_font_unscii_8, WHITE);
    qr_ = qr;
    lv_obj_set_parent(qr_, setup_);
    lv_obj_move_foreground(qr_);
    lv_obj_center(qr_);
    lv_obj_set_style_border_color(qr_, lv_color_white(), 0);
    lv_obj_set_style_border_width(qr_, 12, 0);
    lv_obj_set_size(qr_, 148, 148);
    const string payload = "WIFI:T:WPA;S:Decora-Setup;P:" + setup_password() + ";;";
    lv_qrcode_update(qr_, payload.c_str(), payload.size());
    close_ = key(setup_, 10, 254, 152, 48, "", "close");
    lv_obj_add_event_cb(setup_, [](lv_event_t *) { instance_->toggle_setup(); },
                        LV_EVENT_GESTURE, nullptr);
    draw();
  }
  // ESPHome can restore the language before LVGL creates the widgets.
  void set_language(size_t index) {
    language_ = index < std::size(languages) ? index : 0;
    if (home_) draw();
  }
  void toggle_setup() {
    if (!home_) return;
    setup_open_ = !setup_open_;
    opened_ = esphome::millis();
    draw();
  }
  void sync(const string &sat, const string &player, const string &title, const string &artist,
            const string &mic, const string &room, int speaker, int music) {
    const bool started = player == "playing" && playback_ != "playing";
    const bool was_active = active_;
    active_ = sat == "listening" || sat == "processing" || sat == "responding";
    if (active_ || (player != "playing" && player != "paused" && playback_ == "playing"))
      music_mode_ = false;
    else if (player == "playing" && (started || was_active || !paired_)) music_mode_ = true;
    else if (playback_ == "paused" && player != "paused" && player != "playing") music_mode_ = false;
    satellite_ = sat;
    playback_ = player;
    microphone_ = mic;
    name_ = room;
    song_ = title;
    performer_ = artist;
    speaker_level_ = speaker;
    music_level_ = music;
    last_sync_ = esphome::millis();
    paired_ = true;
    if (home_) draw();
  }
  void tick(bool wifi, bool ap) {
    const uint32_t now = esphome::millis();
    bool expired = paired_ && (!wifi || now - last_sync_ > 65000);
    bool close = setup_open_ && now - opened_ > 90000;
    if (wifi_ == wifi && ap_ == ap && !expired && !close) return;
    if (expired) paired_ = music_mode_ = active_ = false;
    if (ap && !ap_ && !wifi && !setup_open_) {
      setup_open_ = true;
      opened_ = now;
    }
    if (close || (wifi && !wifi_)) setup_open_ = false;
    wifi_ = wifi;
    ap_ = ap;
    if (home_) draw();
  }

 private:
  void draw() {
    const auto &ui = languages[language_];
    show(setup_, setup_open_);
    show(qr_, ap_);
    set(info_, ap_ ? "Decora-Setup" : wifi_ ? ui.online : ui.waiting);
    set(setup_hint_, ui.when_offline);
    set(close_, ui.close);
    set(sound_, ui.music_button);
    show(home_, !music_mode_);
    show(music_, music_mode_);
    if (setup_open_ || music_mode_) pulse_.pause();
    else pulse_.play();
    set(room_, paired_ ? name_ : ui.computer);
    const bool muted = microphone_ == "on";
    const char *status = !wifi_ ? "Wi-Fi" : !paired_ ? ui.pairing :
        satellite_ == "listening" ? ui.listening : satellite_ == "processing" ? ui.processing :
        satellite_ == "responding" ? ui.responding : satellite_ != "idle" ? ui.offline :
        muted ? ui.muted : ui.ready;
    set(state_, status);
    set(hint_, !wifi_ ? "USR2 / WI-FI" : !paired_ ? "HOME ASSISTANT" :
        active_ ? "ASSIST" : muted ? "MIC OFF" : satellite_ == "idle" ? ui.tap : "ASSIST");
    set(mute_, muted ? "MIC OFF" : microphone_ == "off" ? "MIC ON" : "MIC --");
    lv_obj_set_style_text_color(mute_, lv_color_hex(muted ? AMBER : WHITE), 0);
    set(title_, song_.empty() ? ui.music : song_);
    set(artist_, performer_);
    set(mode_, playback_ == "playing" ? ui.playing : playback_ == "paused" ? ui.paused :
        playback_ == "unavailable" || playback_ == "unknown" ? ui.unavailable : ui.idle);
    set(play_, playback_ == "playing" ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
    const int level = music_mode_ ? music_level_ : speaker_level_;
    set(vol_, !paired_ || level < 0 ? "VOL" : std::to_string(level) + "%");
  }
};
inline Panel panel;
}  // namespace decora
