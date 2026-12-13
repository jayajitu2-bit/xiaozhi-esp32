#ifndef _EILIK_DISPLAY_H_
#define _EILIK_DISPLAY_H_

#include "display/lcd_display.h"
#include <lvgl.h>
#include <esp_timer.h>
#include <esp_random.h>
#include <esp_sntp.h>
#include <time.h>
#include <sys/time.h>
#include <string>
#include <algorithm>
#include <cctype>
#include <memory>

class EilikDisplay : public SpiLcdDisplay {
private:
    lv_obj_t* face_box_ = nullptr;
    lv_obj_t* left_eye_ = nullptr;
    lv_obj_t* right_eye_ = nullptr;
    lv_obj_t* left_top_lid_ = nullptr;
    lv_obj_t* right_top_lid_ = nullptr;
    lv_obj_t* left_bot_lid_ = nullptr;
    lv_obj_t* right_bot_lid_ = nullptr;
    lv_obj_t* left_brow_ = nullptr;
    lv_obj_t* right_brow_ = nullptr;
    lv_obj_t* mouth_ = nullptr;
    lv_obj_t* zzz_label_ = nullptr;
    lv_obj_t* clock_label_ = nullptr;

    esp_timer_handle_t life_timer_ = nullptr;
    bool is_standby_ = true;
    bool is_speaking_ = false;
    bool is_listening_ = false;
    bool tz_set_ = false;
    int tick_count_ = 0;
    int next_blink_tick_ = 20;

    static void LifeTimerCb(void* arg) {
        static_cast<EilikDisplay*>(arg)->OnLifeTick();
    }

    void EnsureNtpTime() {
        if (!tz_set_) {
            setenv("TZ", "IST-5:30", 1);
            tzset();
            tz_set_ = true;
        }
        if (!esp_sntp_enabled()) {
            esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
            esp_sntp_setservername(0, "pool.ntp.org");
            esp_sntp_init();
        }
    }

    void UpdateClockText() {
        if (!clock_label_) return;
        time_t now;
        struct tm timeinfo;
        time(&now);
        localtime_r(&now, &timeinfo);
        if (timeinfo.tm_year > (2020 - 1900)) {
            char buf[16];
            strftime(buf, sizeof(buf), "%I:%M %p", &timeinfo);
            lv_label_set_text(clock_label_, buf);
        } else {
            lv_label_set_text(clock_label_, "--:--");
        }
    }

    void StyleEyes(lv_color_t fill_col, lv_color_t border_col, int w, int h, int rad) {
        lv_obj_t* eyes[2] = {left_eye_, right_eye_};
        for (int i = 0; i < 2; i++) {
            lv_obj_set_size(eyes[i], w, h);
            lv_obj_set_style_bg_color(eyes[i], fill_col, 0);
            lv_obj_set_style_bg_opa(eyes[i], LV_OPA_COVER, 0);
            lv_obj_set_style_border_color(eyes[i], border_col, 0);
            lv_obj_set_style_border_width(eyes[i], 2, 0);
            lv_obj_set_style_radius(eyes[i], rad, 0);
            lv_obj_set_style_transform_rotation(eyes[i], 0, 0);
        }
        lv_obj_align(left_eye_, LV_ALIGN_CENTER, -24, -4);
        lv_obj_align(right_eye_, LV_ALIGN_CENTER, 24, -4);
    }

    void ResetAccessories() {
        lv_obj_t* lids[4] = {left_top_lid_, right_top_lid_, left_bot_lid_, right_bot_lid_};
        for (int i = 0; i < 4; i++) {
            lv_obj_add_flag(lids[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_transform_rotation(lids[i], 0, 0);
            lv_obj_set_style_radius(lids[i], 0, 0);
        }
        lv_obj_add_flag(left_brow_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(right_brow_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_style_transform_rotation(left_brow_, 0, 0);
        lv_obj_set_style_transform_rotation(right_brow_, 0, 0);

        lv_obj_add_flag(zzz_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(clock_label_, LV_OBJ_FLAG_HIDDEN);

        lv_obj_clear_flag(mouth_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_size(mouth_, 18, 6);
        lv_obj_set_style_bg_color(mouth_, lv_color_hex(0x00F0FF), 0);
        lv_obj_set_style_radius(mouth_, 4, 0);
        lv_obj_align(mouth_, LV_ALIGN_CENTER, 0, 22);
    }

    void ShowSleepyStandby() {
        ResetAccessories();
        lv_obj_add_flag(mouth_, LV_OBJ_FLAG_HIDDEN);

        lv_obj_t* eyes[2] = {left_eye_, right_eye_};
        for (int i = 0; i < 2; i++) {
            lv_obj_set_size(eyes[i], 28, 4);
            lv_obj_set_style_bg_color(eyes[i], lv_color_hex(0x3388AA), 0);
            lv_obj_set_style_border_width(eyes[i], 0, 0);
            lv_obj_set_style_radius(eyes[i], 2, 0);
            lv_obj_set_style_transform_rotation(eyes[i], 0, 0);
        }
        lv_obj_align(left_eye_, LV_ALIGN_CENTER, -24, -18);
        lv_obj_align(right_eye_, LV_ALIGN_CENTER, 24, -18);

        lv_obj_clear_flag(zzz_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(clock_label_, LV_OBJ_FLAG_HIDDEN);
        UpdateClockText();
    }

    void OnLifeTick() {
        if (!face_box_ || !left_eye_) return;
        DisplayLockGuard lock(this);
        tick_count_++;

        if (is_standby_) {
            if (tick_count_ % 10 == 0) {
                UpdateClockText();
                lv_obj_align(zzz_label_, LV_ALIGN_CENTER, 46, (tick_count_ % 20 == 0) ? -28 : -32);
            }
            return;
        }

        if (is_speaking_) {
            int mh = (tick_count_ % 2 == 0) ? (8 + (esp_random() % 8)) : 4;
            lv_obj_set_height(mouth_, mh);
        }

        if (tick_count_ >= next_blink_tick_) {
            int cur_h = lv_obj_get_height(left_eye_);
            if (cur_h > 10) {
                lv_obj_set_height(left_eye_, 4);
                lv_obj_set_height(right_eye_, 4);
                next_blink_tick_ = tick_count_ + 1;
            } else {
                lv_obj_set_height(left_eye_, is_listening_ ? 36 : 34);
                lv_obj_set_height(right_eye_, is_listening_ ? 36 : 34);
                next_blink_tick_ = tick_count_ + 18 + (esp_random() % 28);
            }
        }
    }

public:
    EilikDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                 int width, int height, int offset_x, int offset_y,
                 bool mirror_x, bool mirror_y, bool swap_xy)
        : SpiLcdDisplay(panel_io, panel, width, height, offset_x, offset_y, mirror_x, mirror_y, swap_xy) {
        SetupEilikUI();
    }

    ~EilikDisplay() {
        if (life_timer_) {
            esp_timer_stop(life_timer_);
            esp_timer_delete(life_timer_);
        }
    }

    void SetupEilikUI() {
        DisplayLockGuard lock(this);
        lv_obj_t* scr = lv_screen_active();

        face_box_ = lv_obj_create(scr);
        lv_obj_remove_style_all(face_box_);
        lv_obj_set_size(face_box_, 160, 104);
        lv_obj_align(face_box_, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_set_style_bg_color(face_box_, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(face_box_, LV_OPA_COVER, 0);

        left_eye_ = lv_obj_create(face_box_);
        lv_obj_remove_style_all(left_eye_);
        right_eye_ = lv_obj_create(face_box_);
        lv_obj_remove_style_all(right_eye_);

        auto make_lid = [&](int x_off, int y_off) {
            lv_obj_t* l = lv_obj_create(face_box_);
            lv_obj_remove_style_all(l);
            lv_obj_set_size(l, 44, 20);
            lv_obj_set_style_bg_color(l, lv_color_black(), 0);
            lv_obj_set_style_bg_opa(l, LV_OPA_COVER, 0);
            lv_obj_set_style_transform_pivot_x(l, 22, 0);
            lv_obj_set_style_transform_pivot_y(l, 10, 0);
            lv_obj_align(l, LV_ALIGN_CENTER, x_off, y_off);
            lv_obj_add_flag(l, LV_OBJ_FLAG_HIDDEN);
            return l;
        };

        left_top_lid_  = make_lid(-24, -20);
        right_top_lid_ = make_lid(24, -20);
        left_bot_lid_  = make_lid(-24, 14);
        right_bot_lid_ = make_lid(24, 14);

        auto make_brow = [&](int x_off) {
            lv_obj_t* b = lv_obj_create(face_box_);
            lv_obj_remove_style_all(b);
            lv_obj_set_size(b, 26, 4);
            lv_obj_set_style_bg_color(b, lv_color_hex(0x00F0FF), 0);
            lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
            lv_obj_set_style_radius(b, 2, 0);
            lv_obj_set_style_transform_pivot_x(b, 13, 0);
            lv_obj_set_style_transform_pivot_y(b, 2, 0);
            lv_obj_align(b, LV_ALIGN_CENTER, x_off, -25);
            lv_obj_add_flag(b, LV_OBJ_FLAG_HIDDEN);
            return b;
        };

        left_brow_  = make_brow(-24);
        right_brow_ = make_brow(24);

        mouth_ = lv_obj_create(face_box_);
        lv_obj_remove_style_all(mouth_);
        lv_obj_set_style_bg_opa(mouth_, LV_OPA_COVER, 0);

        zzz_label_ = lv_label_create(face_box_);
        lv_obj_set_style_text_color(zzz_label_, lv_color_hex(0x44AACC), 0);
        lv_label_set_text(zzz_label_, "Zzz");
        lv_obj_align(zzz_label_, LV_ALIGN_CENTER, 46, -28);

        clock_label_ = lv_label_create(face_box_);
        lv_obj_set_style_text_color(clock_label_, lv_color_hex(0x00F0FF), 0);
        lv_label_set_text(clock_label_, "--:--");
        lv_obj_align(clock_label_, LV_ALIGN_CENTER, 0, 18);

        ShowSleepyStandby();

        esp_timer_create_args_t timer_args = {
            .callback = &LifeTimerCb,
            .arg = this,
            .name = "eilik_life"
        };
        if (esp_timer_create(&timer_args, &life_timer_) == ESP_OK) {
            esp_timer_start_periodic(life_timer_, 100000);
        }
    }

    virtual void SetPreviewImage(std::unique_ptr<LvglImage> image) override {}

    virtual void SetStatus(const char* status) override {
        SpiLcdDisplay::SetStatus(status);
        if (!face_box_ || !status) return;

        DisplayLockGuard lock(this);
        std::string st(status);
        std::transform(st.begin(), st.end(), st.begin(), [](unsigned char c) { return std::tolower(c); });

        if (st.find("standby") != std::string::npos || st.find("idle") != std::string::npos) {
            EnsureNtpTime();
            is_standby_ = true;
            is_speaking_ = false;
            is_listening_ = false;
            ShowSleepyStandby();
        } else if (st.find("listen") != std::string::npos) {
            is_standby_ = false;
            is_speaking_ = false;
            is_listening_ = true;
            ResetAccessories();
            StyleEyes(lv_color_hex(0x00FF88), lv_color_hex(0x007744), 34, 36, 14);
            lv_obj_set_style_bg_color(mouth_, lv_color_hex(0x00FF88), 0);
lv_obj_set_size(mouth_, 12, 6);
} else if (st.find("speak") != std::string::npos) {
is_standby_ = false;
is_speaking_ = true;
is_listening_ = false;
if (lv_obj_has_flag(mouth_, LV_OBJ_FLAG_HIDDEN)) {
SetEmotion("neutral");
}
}
}
virtual bool SetEmotion(const char* emotion) override {
bool base_ok = SpiLcdDisplay::SetEmotion(emotion);
if (!face_box_ || !emotion) return base_ok;
DisplayLockGuard lock(this);
is_standby_ = false;
ResetAccessories();
std::string em(emotion);
lv_color_t cyan = lv_color_hex(0x00F0FF);
lv_color_t dark_cyan = lv_color_hex(0x005577);
if (em == "angry") {
StyleEyes(lv_color_hex(0xFF1E1E), lv_color_hex(0x990000), 32, 32, 8);
lv_obj_clear_flag(left_top_lid_, LV_OBJ_FLAG_HIDDEN);
lv_obj_clear_flag(right_top_lid_, LV_OBJ_FLAG_HIDDEN);
lv_obj_set_style_transform_rotation(left_top_lid_, 220, 0);
lv_obj_set_style_transform_rotation(right_top_lid_, -220, 0);
lv_obj_set_style_bg_color(mouth_, lv_color_hex(0xFF1E1E), 0);
lv_obj_set_size(mouth_, 22, 6);
} else if (em == "happy" || em == "laughing" || em == "loving") {
StyleEyes(em == "loving" ? lv_color_hex(0xFF44AA) : cyan, dark_cyan, 34, 34, 15);
lv_obj_clear_flag(left_bot_lid_, LV_OBJ_FLAG_HIDDEN);
lv_obj_clear_flag(right_bot_lid_, LV_OBJ_FLAG_HIDDEN);
lv_obj_set_style_radius(left_bot_lid_, 16, 0);
lv_obj_set_style_radius(right_bot_lid_, 16, 0);
lv_obj_set_size(mouth_, 24, 10);
lv_obj_set_style_radius(mouth_, 8, 0);
} else if (em == "funny" || em == "silly") {
StyleEyes(cyan, dark_cyan, 36, 30, 12);
lv_obj_set_size(right_eye_, 28, 36);
lv_obj_set_size(mouth_, 20, 10);
} else if (em == "sad" || em == "crying") {
StyleEyes(lv_color_hex(0x3399FF), lv_color_hex(0x002266), 32, 32, 12);
lv_obj_clear_flag(left_top_lid_, LV_OBJ_FLAG_HIDDEN);
lv_obj_clear_flag(right_top_lid_, LV_OBJ_FLAG_HIDDEN);
lv_obj_set_style_transform_rotation(left_top_lid_, -200, 0);
lv_obj_set_style_transform_rotation(right_top_lid_, 200, 0);
lv_obj_set_style_bg_color(mouth_, lv_color_hex(0x3399FF), 0);
lv_obj_set_size(mouth_, 16, 4);
} else if (em == "embarrassed") {
StyleEyes(lv_color_hex(0x66CCFF), dark_cyan, 30, 28, 14);
lv_obj_clear_flag(left_brow_, LV_OBJ_FLAG_HIDDEN);
lv_obj_clear_flag(right_brow_, LV_OBJ_FLAG_HIDDEN);
lv_obj_set_style_transform_rotation(left_brow_, -150, 0);
lv_obj_set_style_transform_rotation(right_brow_, 150, 0);
lv_obj_set_size(mouth_, 10, 4);
} else if (em == "surprised" || em == "shocked") {
StyleEyes(cyan, dark_cyan, 36, 38, 18);
lv_obj_set_size(mouth_, 12, 12);
lv_obj_set_style_radius(mouth_, 6, 0);
} else if (em == "thinking" || em == "confused") {
StyleEyes(cyan, dark_cyan, 32, 34, 13);
lv_obj_align(left_eye_, LV_ALIGN_CENTER, -20, -8);
lv_obj_align(right_eye_, LV_ALIGN_CENTER, 28, -8);
lv_obj_clear_flag(left_brow_, LV_OBJ_FLAG_HIDDEN);
lv_obj_clear_flag(right_brow_, LV_OBJ_FLAG_HIDDEN);
lv_obj_set_style_transform_rotation(left_brow_, -140, 0);
lv_obj_set_style_transform_rotation(right_brow_, 180, 0);
lv_obj_set_size(mouth_, 14, 4);
} else if (em == "winking") {
StyleEyes(cyan, dark_cyan, 32, 34, 14);
lv_obj_set_size(right_eye_, 32, 4);
lv_obj_set_size(mouth_, 20, 8);
} else if (em == "cool" || em == "confident") {
StyleEyes(cyan, dark_cyan, 36, 22, 6);
lv_obj_clear_flag(left_brow_, LV_OBJ_FLAG_HIDDEN);
lv_obj_clear_flag(right_brow_, LV_OBJ_FLAG_HIDDEN);
lv_obj_set_size(mouth_, 20, 5);
} else if (em == "relaxed" || em == "sleepy") {
StyleEyes(lv_color_hex(0x44BBDD), dark_cyan, 32, 14, 7);
lv_obj_set_size(mouth_, 14, 4);
} else if (em == "delicious" || em == "kissy") {
StyleEyes(cyan, dark_cyan, 32, 32, 16);
lv_obj_clear_flag(left_bot_lid_, LV_OBJ_FLAG_HIDDEN);
lv_obj_clear_flag(right_bot_lid_, LV_OBJ_FLAG_HIDDEN);
lv_obj_set_size(mouth_, 10, 8);
lv_obj_set_style_radius(mouth_, 5, 0);
} else {
StyleEyes(cyan, dark_cyan, 32, 34, 14);
}
return true;
}
};
#endif
