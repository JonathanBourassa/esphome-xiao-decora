#pragma once
#include <lvgl.h>

namespace decora {
// Four concentric shapes centered on the Assist target. Opposing rings
// expand and contract in a two-second loop. The overlay handles all input.
class Pulse {
 public:
  void begin(lv_obj_t *stage) {
    static constexpr unsigned colors[] = {0x29EBFF, 0x29D1FF, 0x29B8FF, 0x299EFF};
    static constexpr int widths[] = {0, 4, 3, 2};
    for (int i = 0; i < 4; ++i) {
      auto *o = rings_[i] = lv_obj_create(stage);
      lv_obj_remove_style_all(o);
      lv_obj_set_clickable(o, false);
      lv_obj_set_scrollable(o, false);
      lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_style_bg_color(o, lv_color_hex(colors[i]), 0);
      lv_obj_set_style_bg_opa(o, i ? LV_OPA_TRANSP : LV_OPA_COVER, 0);
      lv_obj_set_style_border_width(o, widths[i], 0);
      lv_obj_set_style_border_color(o, lv_color_hex(colors[i]), 0);
      lv_obj_set_style_border_opa(o, 255 - i * 36, 0);
      lv_obj_center(o);
    }
    render(0);
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, this);
    lv_anim_set_values(&anim, 0, 180);
    lv_anim_set_duration(&anim, 1000);
    lv_anim_set_reverse_duration(&anim, 1000);
    lv_anim_set_repeat_count(&anim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_in_out);
    lv_anim_set_exec_cb(&anim, [](void *self, int32_t v) { static_cast<Pulse *>(self)->render(v); });
    animation_ = lv_anim_start(&anim);
  }
  void pause() {
    if (animation_ && !lv_anim_is_paused(animation_)) lv_anim_pause(animation_);
  }
  void play() {
    if (animation_ && lv_anim_is_paused(animation_)) lv_anim_resume(animation_);
  }

 private:
  lv_anim_t *animation_{};
  lv_obj_t *rings_[4]{};
  void render(int32_t phase) {
    static constexpr int diameter[] = {16, 42, 64, 86};
    for (int i = 0; i < 4; ++i) {
      int scale = (i % 2) ? 1000 - phase : 820 + phase;
      int size = 2 * ((diameter[i] * scale + 1000) / 2000);
      lv_obj_set_size(rings_[i], size, size);
    }
  }
};
}  // namespace decora
