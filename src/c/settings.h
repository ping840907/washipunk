#pragma once
#include <pebble.h>
#include <stdbool.h>

typedef struct {
    bool hour_uppercase;
    bool hour_use_dian;
    bool hour_pad_zero;
    bool minute_uppercase;
    bool minute_pad_zero;
    bool use_nian_sa;
    bool month_uppercase;
    bool day_uppercase;
    bool animation_enabled;
#ifdef PBL_SPEAKER
    bool sound_enabled;
    uint8_t sound_volume;
    bool sfx_tread_enabled;
    bool sfx_gear_enabled;
    bool sfx_flip_enabled;
    bool follow_quiet_time;
    bool quiet_hours_enabled;
    uint8_t quiet_start_hour;
    uint8_t quiet_end_hour;
    bool quiet_disable_anim;
#endif
    bool min_slope_reverse;
    bool use_arabic;
    bool min_zheng_ban;
    bool min_ke;
    bool jp_daiji;
    uint8_t weekday_style;

#ifdef PBL_COLOR
    GColor color_chassis_bg;
    GColor color_mech;
    GColor color_paper;
    GColor color_hour_text;
    GColor color_minute_text;
    GColor color_date_text;
    GColor color_tread_dim;
    GColor color_accent;
#endif
} WatchSettings;

typedef void (*SettingsChangedCallback)(void);

void settings_init(WatchSettings *settings, SettingsChangedCallback on_changed);
void settings_deinit(void);
