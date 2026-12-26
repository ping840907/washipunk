#include <pebble.h>
#include <stdlib.h>
#include "settings.h"
#include "time_format.h"

static WatchSettings *s_settings = NULL;
static SettingsChangedCallback s_on_changed = NULL;

static bool read_bool_or_default(uint32_t key, bool fallback) {
    return persist_exists(key) ? persist_read_bool(key) : fallback;
}

static uint8_t read_u8_or_default(uint32_t key, uint8_t fallback, uint8_t min_v, uint8_t max_v) {
    if (!persist_exists(key)) return fallback;
    int32_t v = persist_read_int(key);
    if (v < min_v) v = min_v;
    if (v > max_v) v = max_v;
    return (uint8_t)v;
}

#ifdef PBL_COLOR
static GColor read_color_or_default(uint32_t key, uint32_t default_hex) {
    int32_t hex = persist_exists(key) ? persist_read_int(key) : (int32_t)default_hex;
    return GColorFromHEX(hex);
}
#endif

static void handle_bool_tuple(DictionaryIterator *iter, uint32_t key, bool *dst, bool *changed) {
    Tuple *t = dict_find(iter, key);
    if (t) {
        bool val = (t->value->int32 != 0);
        if (*dst != val || !persist_exists(key)) {
            *dst = val;
            persist_write_bool(key, val);
            *changed = true;
        }
    }
}

static void handle_u8_tuple(DictionaryIterator *iter, uint32_t key, uint8_t *dst,
                            uint8_t min_v, uint8_t max_v, bool *changed) {
    Tuple *t = dict_find(iter, key);
    if (t) {
        int32_t v = (t->type == TUPLE_CSTRING) ? (int32_t)atoi(t->value->cstring) : t->value->int32;
        if (v < min_v) v = min_v;
        if (v > max_v) v = max_v;
        uint8_t u8 = (uint8_t)v;
        if (*dst != u8 || !persist_exists(key)) {
            *dst = u8;
            persist_write_int(key, v);
            *changed = true;
        }
    }
}

#ifdef PBL_COLOR
static void handle_color_tuple(DictionaryIterator *iter, uint32_t key, GColor *dst, bool *changed) {
    Tuple *t = dict_find(iter, key);
    if (t) {
        GColor c = GColorFromHEX(t->value->int32);
        if (dst->argb != c.argb || !persist_exists(key)) {
            *dst = c;
            persist_write_int(key, t->value->int32);
            *changed = true;
        }
    }
}
#endif

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
    if (!iter || !s_settings) return;

    bool changed = false;

    handle_bool_tuple(iter, MESSAGE_KEY_KEY_HOUR_UPPERCASE, &s_settings->hour_uppercase, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_HOUR_USE_DIAN, &s_settings->hour_use_dian, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_HOUR_PAD_ZERO, &s_settings->hour_pad_zero, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_MINUTE_UPPERCASE, &s_settings->minute_uppercase, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_MINUTE_PAD_ZERO, &s_settings->minute_pad_zero, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_USE_NIAN_SA, &s_settings->use_nian_sa, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_MONTH_UPPERCASE, &s_settings->month_uppercase, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_DAY_UPPERCASE, &s_settings->day_uppercase, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_ANIMATION_ENABLED, &s_settings->animation_enabled, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_MIN_SLOPE_REVERSE, &s_settings->min_slope_reverse, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_USE_ARABIC, &s_settings->use_arabic, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_MIN_ZHENG_BAN, &s_settings->min_zheng_ban, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_MIN_KE, &s_settings->min_ke, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_JP_DAIJI, &s_settings->jp_daiji, &changed);
    handle_u8_tuple(iter, MESSAGE_KEY_KEY_WEEKDAY_STYLE, &s_settings->weekday_style,
                    WEEKDAY_STYLE_ZH_LOWER, WEEKDAY_STYLE_JP, &changed);
    handle_u8_tuple(iter, MESSAGE_KEY_KEY_RULE_QUIET_TIME, &s_settings->rule_quiet_time,
                    POWER_LEVEL_OFF, POWER_LEVEL_SHUTTER, &changed);
    handle_u8_tuple(iter, MESSAGE_KEY_KEY_RULE_SCHEDULE, &s_settings->rule_schedule,
                    POWER_LEVEL_OFF, POWER_LEVEL_SHUTTER, &changed);
    handle_u8_tuple(iter, MESSAGE_KEY_KEY_QUIET_START_HOUR, &s_settings->quiet_start_hour, 0, 23, &changed);
    handle_u8_tuple(iter, MESSAGE_KEY_KEY_QUIET_END_HOUR, &s_settings->quiet_end_hour, 0, 23, &changed);
    handle_u8_tuple(iter, MESSAGE_KEY_KEY_RULE_IDLE, &s_settings->rule_idle,
                    POWER_LEVEL_OFF, POWER_LEVEL_SHUTTER, &changed);
    handle_u8_tuple(iter, MESSAGE_KEY_KEY_INACTIVE_MINUTES, &s_settings->inactive_minutes,
                    1, 60, &changed);
    handle_u8_tuple(iter, MESSAGE_KEY_KEY_RULE_SLEEP, &s_settings->rule_sleep,
                    POWER_LEVEL_OFF, POWER_LEVEL_SHUTTER, &changed);
#ifdef PBL_SPEAKER
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_SOUND_ENABLED, &s_settings->sound_enabled, &changed);
    handle_u8_tuple(iter, MESSAGE_KEY_KEY_SOUND_VOLUME, &s_settings->sound_volume, 0, 100, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_SFX_TREAD_ENABLED, &s_settings->sfx_tread_enabled, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_SFX_GEAR_ENABLED, &s_settings->sfx_gear_enabled, &changed);
    handle_bool_tuple(iter, MESSAGE_KEY_KEY_SFX_FLIP_ENABLED, &s_settings->sfx_flip_enabled, &changed);
#endif

#ifdef PBL_COLOR
    handle_color_tuple(iter, MESSAGE_KEY_KEY_COLOR_CHASSIS_BG, &s_settings->color_chassis_bg, &changed);
    handle_color_tuple(iter, MESSAGE_KEY_KEY_COLOR_MECH, &s_settings->color_mech, &changed);
    handle_color_tuple(iter, MESSAGE_KEY_KEY_COLOR_PAPER, &s_settings->color_paper, &changed);
    handle_color_tuple(iter, MESSAGE_KEY_KEY_COLOR_HOUR_TEXT, &s_settings->color_hour_text, &changed);
    handle_color_tuple(iter, MESSAGE_KEY_KEY_COLOR_MINUTE_TEXT, &s_settings->color_minute_text, &changed);
    handle_color_tuple(iter, MESSAGE_KEY_KEY_COLOR_DATE_TEXT, &s_settings->color_date_text, &changed);
    handle_color_tuple(iter, MESSAGE_KEY_KEY_COLOR_TREAD_DIM, &s_settings->color_tread_dim, &changed);
    handle_color_tuple(iter, MESSAGE_KEY_KEY_COLOR_ACCENT, &s_settings->color_accent, &changed);
#endif

    if (changed && s_on_changed) {
        s_on_changed();
    }
}

static void inbox_dropped_handler(AppMessageResult reason, void *context) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "AppMessage dropped: %d", (int)reason);
}

void settings_init(WatchSettings *settings, SettingsChangedCallback on_changed) {
    s_settings = settings;
    s_on_changed = on_changed;

    // Default casing matches zh-TW_Pixel
    s_settings->hour_uppercase = read_bool_or_default(MESSAGE_KEY_KEY_HOUR_UPPERCASE, true);
    s_settings->hour_use_dian = read_bool_or_default(MESSAGE_KEY_KEY_HOUR_USE_DIAN, false);
    s_settings->hour_pad_zero = read_bool_or_default(MESSAGE_KEY_KEY_HOUR_PAD_ZERO, false);
    s_settings->minute_uppercase = read_bool_or_default(MESSAGE_KEY_KEY_MINUTE_UPPERCASE, false);
    s_settings->minute_pad_zero = read_bool_or_default(MESSAGE_KEY_KEY_MINUTE_PAD_ZERO, false);
    s_settings->use_nian_sa = read_bool_or_default(MESSAGE_KEY_KEY_USE_NIAN_SA, false);
    s_settings->month_uppercase = read_bool_or_default(MESSAGE_KEY_KEY_MONTH_UPPERCASE, true);
    s_settings->day_uppercase = read_bool_or_default(MESSAGE_KEY_KEY_DAY_UPPERCASE, false);
    s_settings->animation_enabled = read_bool_or_default(MESSAGE_KEY_KEY_ANIMATION_ENABLED, true);
#ifdef PBL_SPEAKER
    s_settings->sound_enabled = read_bool_or_default(MESSAGE_KEY_KEY_SOUND_ENABLED, true);
    s_settings->sound_volume = read_u8_or_default(MESSAGE_KEY_KEY_SOUND_VOLUME, 20, 0, 100);
    s_settings->sfx_tread_enabled = read_bool_or_default(MESSAGE_KEY_KEY_SFX_TREAD_ENABLED, true);
    s_settings->sfx_gear_enabled = read_bool_or_default(MESSAGE_KEY_KEY_SFX_GEAR_ENABLED, true);
    s_settings->sfx_flip_enabled = read_bool_or_default(MESSAGE_KEY_KEY_SFX_FLIP_ENABLED, true);
    s_settings->rule_quiet_time = read_u8_or_default(MESSAGE_KEY_KEY_RULE_QUIET_TIME,
                                                     POWER_LEVEL_MUTE,
                                                     POWER_LEVEL_OFF, POWER_LEVEL_SHUTTER);
#else
    s_settings->rule_quiet_time = read_u8_or_default(MESSAGE_KEY_KEY_RULE_QUIET_TIME,
                                                     POWER_LEVEL_OFF,
                                                     POWER_LEVEL_OFF, POWER_LEVEL_SHUTTER);
#endif
    s_settings->rule_schedule = read_u8_or_default(MESSAGE_KEY_KEY_RULE_SCHEDULE,
                                                   POWER_LEVEL_OFF,
                                                   POWER_LEVEL_OFF, POWER_LEVEL_SHUTTER);
    s_settings->quiet_start_hour = read_u8_or_default(MESSAGE_KEY_KEY_QUIET_START_HOUR, 23, 0, 23);
    s_settings->quiet_end_hour = read_u8_or_default(MESSAGE_KEY_KEY_QUIET_END_HOUR, 7, 0, 23);
    s_settings->rule_idle = read_u8_or_default(MESSAGE_KEY_KEY_RULE_IDLE,
                                               POWER_LEVEL_OFF,
                                               POWER_LEVEL_OFF, POWER_LEVEL_SHUTTER);
    s_settings->inactive_minutes = read_u8_or_default(MESSAGE_KEY_KEY_INACTIVE_MINUTES, 10, 1, 60);
    s_settings->rule_sleep = read_u8_or_default(MESSAGE_KEY_KEY_RULE_SLEEP,
                                                POWER_LEVEL_OFF,
                                                POWER_LEVEL_OFF, POWER_LEVEL_SHUTTER);
    s_settings->min_slope_reverse = read_bool_or_default(MESSAGE_KEY_KEY_MIN_SLOPE_REVERSE, false);
    s_settings->use_arabic = read_bool_or_default(MESSAGE_KEY_KEY_USE_ARABIC, false);
    s_settings->min_zheng_ban = read_bool_or_default(MESSAGE_KEY_KEY_MIN_ZHENG_BAN, true);
    s_settings->min_ke = read_bool_or_default(MESSAGE_KEY_KEY_MIN_KE, false);
    s_settings->jp_daiji = read_bool_or_default(MESSAGE_KEY_KEY_JP_DAIJI, false);
    s_settings->weekday_style = read_u8_or_default(MESSAGE_KEY_KEY_WEEKDAY_STYLE,
                                                   WEEKDAY_STYLE_ZH_LOWER,
                                                   WEEKDAY_STYLE_ZH_LOWER,
                                                   WEEKDAY_STYLE_JP);

#ifdef PBL_COLOR
    s_settings->color_chassis_bg = read_color_or_default(MESSAGE_KEY_KEY_COLOR_CHASSIS_BG, 0x000000);
    s_settings->color_mech = read_color_or_default(MESSAGE_KEY_KEY_COLOR_MECH, 0x555555);
    s_settings->color_paper = read_color_or_default(MESSAGE_KEY_KEY_COLOR_PAPER, 0xFFFFFF);
    s_settings->color_hour_text = read_color_or_default(MESSAGE_KEY_KEY_COLOR_HOUR_TEXT, 0x000000);
    s_settings->color_minute_text = read_color_or_default(MESSAGE_KEY_KEY_COLOR_MINUTE_TEXT, 0x000000);
    s_settings->color_date_text = read_color_or_default(MESSAGE_KEY_KEY_COLOR_DATE_TEXT, 0x000000);
    s_settings->color_tread_dim = read_color_or_default(MESSAGE_KEY_KEY_COLOR_TREAD_DIM, 0xAAAAAA);
    s_settings->color_accent = read_color_or_default(MESSAGE_KEY_KEY_COLOR_ACCENT, 0xFF0000);
#endif

    app_message_register_inbox_received(inbox_received_handler);
    app_message_register_inbox_dropped(inbox_dropped_handler);
    app_message_open(640, 64);
}

void settings_deinit(void) {
    app_message_deregister_callbacks();
    s_settings = NULL;
    s_on_changed = NULL;
}
