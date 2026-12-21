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
    bool min_slope_reverse;
    bool use_arabic;
    bool min_zheng_ban;

    GColor color_chassis_bg;
    GColor color_mech;
    GColor color_paper;
    GColor color_hour_text;
    GColor color_minute_text;
    GColor color_date_text;
    GColor color_accent;
} WatchSettings;

typedef void (*SettingsChangedCallback)(void);

void settings_init(WatchSettings *settings, SettingsChangedCallback on_changed);
void settings_deinit(void);
