#include <pebble.h>
#include <string.h>
#include "settings.h"
#include "time_format.h"
#include "render.h"
#ifdef PBL_SPEAKER
#include "audio.h"
#endif
#include "glyph_atlas.h"

#define ANIM_STEP_MS 33
#define ANIM_DURATION_MS 540
#define SHUTTER_ANIM_MS 520
#define SHUTTER_PEEK_MS 8000
#define SHUTTER_PEEK_BL_OFF_MS 3000
#define SHUTTER_TAP_ARM_MS 1500
#define IDLE_ACCEL_DELTA_THRESH 140
#define IDLE_VMC_THRESH 15

static Window *s_window;
static Layer *s_canvas_layer;
static WatchSettings s_settings;
static WatchDisplayState s_state;
static AppTimer *s_anim_timer;
static AppTimer *s_reclose_timer;
static AppTimer *s_tap_arm_timer;
static bool s_initialized = false;
static int s_min_anim_dur[4] = { 360, 360, 360, 360 };
static int s_week_anim_dur = 380;

// Power-saving & shutter state
static bool s_idle_active = false;
static uint8_t s_idle_minutes = 0;
static int s_shutter_target = 0;
static bool s_has_last_accel = false;
static int16_t s_last_ax = 0;
static int16_t s_last_ay = 0;
static int16_t s_last_az = 0;
static bool s_tick_subscribed = false;
static bool s_ignore_next_sync_tick = false;
static bool s_tap_subscribed = false;
static bool s_backlight_subscribed = false;
static bool s_focus_subscribed = false;

static void schedule_tap_arm_timer(void);

static void fill_minute_slots(int minute, bool uppercase, bool use_nian_sa,
                              bool pad_zero, bool use_arabic, bool min_zheng_ban,
                              bool min_ke, bool jp_daiji, uint8_t out_slots[4]) {
    uint8_t tmp[4];
    int len = format_minute_glyphs(minute, uppercase, use_nian_sa, pad_zero,
                                   use_arabic, min_zheng_ban, min_ke, jp_daiji, tmp);
    int offset = 4 - len;
    for (int i = 0; i < 4; i++) {
        out_slots[i] = (i < offset) ? GLYPH_NONE : tmp[i - offset];
    }
}

static void compute_target_state(struct tm *t, WatchDisplayState *dst) {
    bool is_24h = clock_is_24h_style();

    dst->jp_daiji = s_settings.jp_daiji;
    dst->weekday_style = s_settings.weekday_style;
    format_hour_glyphs(t->tm_hour, is_24h, s_settings.hour_uppercase,
                       s_settings.hour_use_dian, s_settings.hour_pad_zero,
                       s_settings.use_arabic, dst->jp_daiji, dst->hour);
    format_weekday_glyphs(t->tm_wday, dst->weekday_style, dst->jp_daiji, dst->week);

    dst->min_uppercase = s_settings.minute_uppercase;
    dst->use_nian_sa = s_settings.use_nian_sa;
    dst->min_pad_zero = s_settings.minute_pad_zero;
    dst->min_slope_reverse = s_settings.min_slope_reverse;
    dst->use_arabic = s_settings.use_arabic;
    dst->min_zheng_ban = s_settings.min_zheng_ban;
    dst->min_ke = s_settings.min_ke;
    fill_minute_slots(t->tm_min, dst->min_uppercase, dst->use_nian_sa,
                      dst->min_pad_zero, dst->use_arabic, dst->min_zheng_ban,
                      dst->min_ke, dst->jp_daiji, dst->min_slots);
    dst->plaque_face = render_plaque_target_face(s_state.plaque_face, dst->min_slots[3],
                                                 dst->min_zheng_ban, dst->min_ke);

    int month = t->tm_mon + 1;
    int day = t->tm_mday;
    format_date_glyphs(month, day, s_settings.month_uppercase, s_settings.day_uppercase,
                       dst->use_arabic, dst->jp_daiji, dst->date);

#ifdef PBL_COLOR
    dst->theme.chassis_bg = s_settings.color_chassis_bg.argb;
    dst->theme.mech = s_settings.color_mech.argb;
    dst->theme.paper = s_settings.color_paper.argb;
    dst->theme.hour_text = s_settings.color_hour_text.argb;
    dst->theme.minute_text = s_settings.color_minute_text.argb;
    dst->theme.date_text = s_settings.color_date_text.argb;
    dst->theme.tread_dim_text = s_settings.color_tread_dim.argb;
    dst->theme.accent = s_settings.color_accent.argb;
#endif
}

static void settle_previous_state(WatchDisplayState *st) {
    memcpy(st->prev_hour, st->hour, sizeof(st->hour));
    memcpy(st->prev_week, st->week, sizeof(st->week));
    memcpy(st->prev_min_slots, st->min_slots, sizeof(st->min_slots));
    memcpy(st->prev_date, st->date, sizeof(st->date));
    st->prev_plaque_face = st->plaque_face;
}

static void settle_all_anims(WatchDisplayState *st) {
    st->hour_anim_p = 1000;
    st->week_anim_p = 1000;
    st->date_anim_p = 1000;
    for (int i = 0; i < 4; i++) {
        st->min_anim_p[i] = 1000;
    }
}

static bool any_anim_active(const WatchDisplayState *st) {
    if (st->shutter_close_p != s_shutter_target) {
        return true;
    }
    if (st->hour_anim_p < 1000 || st->week_anim_p < 1000 || st->date_anim_p < 1000) {
        return true;
    }
    for (int i = 0; i < 4; i++) {
        if (st->min_anim_p[i] < 1000) return true;
    }
    return false;
}

static void anim_timer_cb(void *context) {
    s_anim_timer = NULL;

    int step = (ANIM_STEP_MS * 1000) / ANIM_DURATION_MS;
    if (s_state.hour_anim_p < 1000) s_state.hour_anim_p += step;
    if (s_state.week_anim_p < 1000) {
        int wdur = s_week_anim_dur > 0 ? s_week_anim_dur : 380;
        int wstep = (ANIM_STEP_MS * 1000) / wdur;
        if (wstep < 1) wstep = 1;
        s_state.week_anim_p += wstep;
    }
    if (s_state.date_anim_p < 1000) s_state.date_anim_p += step;

    for (int i = 0; i < 4; i++) {
        if (s_state.min_anim_p[i] < 1000) {
            int dur = s_min_anim_dur[i] > 0 ? s_min_anim_dur[i] : 360;
            int mstep = (ANIM_STEP_MS * 1000) / dur;
            if (mstep < 1) mstep = 1;
            s_state.min_anim_p[i] += mstep;
        }
        if (s_state.min_anim_p[i] >= 1000) {
            s_state.min_anim_p[i] = 1000;
            s_state.prev_min_slots[i] = s_state.min_slots[i];
            if (i == 3) {
                s_state.prev_plaque_face = s_state.plaque_face;
            }
        }
    }

    if (s_state.hour_anim_p >= 1000) {
        s_state.hour_anim_p = 1000;
        memcpy(s_state.prev_hour, s_state.hour, sizeof(s_state.hour));
    }
    if (s_state.week_anim_p >= 1000) {
        s_state.week_anim_p = 1000;
        memcpy(s_state.prev_week, s_state.week, sizeof(s_state.week));
    }
    if (s_state.date_anim_p >= 1000) {
        s_state.date_anim_p = 1000;
        memcpy(s_state.prev_date, s_state.date, sizeof(s_state.date));
    }

    if (s_state.shutter_close_p != s_shutter_target) {
        int sstep = (ANIM_STEP_MS * 1000) / SHUTTER_ANIM_MS;
        if (sstep < 1) sstep = 1;
        if (s_state.shutter_close_p < s_shutter_target) {
            s_state.shutter_close_p += sstep;
            if (s_state.shutter_close_p >= s_shutter_target) {
                s_state.shutter_close_p = s_shutter_target;
                if (s_shutter_target == 1000) {
                    schedule_tap_arm_timer();
                }
            }
        } else {
            s_state.shutter_close_p -= sstep;
            if (s_state.shutter_close_p <= s_shutter_target) {
                s_state.shutter_close_p = s_shutter_target;
            }
        }
    }

    if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }

    if (any_anim_active(&s_state)) {
        s_anim_timer = app_timer_register(ANIM_STEP_MS, anim_timer_cb, NULL);
    }
}

static void stop_anim_timer(void) {
    if (s_anim_timer) {
        app_timer_cancel(s_anim_timer);
        s_anim_timer = NULL;
    }
}

static bool is_in_quiet_hours(int hour, uint8_t start_hour, uint8_t end_hour) {
    if (start_hour == end_hour) return true;
    if (start_hour < end_hour) {
        return (hour >= start_hour && hour < end_hour);
    }
    return (hour >= start_hour || hour < end_hour);
}

static bool is_system_sleeping(void) {
#if defined(PBL_HEALTH)
    HealthActivityMask mask = health_service_peek_current_activities();
    return (mask & (HealthActivitySleep | HealthActivityRestfulSleep)) != 0;
#else
    return false;
#endif
}

static uint8_t get_env_power_level(const struct tm *t) {
    uint8_t lvl = POWER_LEVEL_OFF;
    if (s_settings.rule_quiet_time > lvl && quiet_time_is_active()) {
        lvl = s_settings.rule_quiet_time;
    }
    if (s_settings.rule_schedule > lvl && t &&
        is_in_quiet_hours(t->tm_hour, s_settings.quiet_start_hour, s_settings.quiet_end_hour)) {
        lvl = s_settings.rule_schedule;
    }
    if (s_settings.rule_sleep > lvl && is_system_sleeping()) {
        lvl = s_settings.rule_sleep;
    }
    return lvl;
}

static void refresh_time(struct tm *t, bool animate, bool mute_sound) {
    if (!t) return;
#ifndef PBL_SPEAKER
    (void)mute_sound;
#endif

    if (!s_initialized) {
        compute_target_state(t, &s_state);
        settle_previous_state(&s_state);
        settle_all_anims(&s_state);
        s_initialized = true;
        if (s_canvas_layer) {
            layer_mark_dirty(s_canvas_layer);
        }
        return;
    }

    WatchDisplayState next_st = s_state;
    compute_target_state(t, &next_st);

    bool hour_changed = (memcmp(s_state.hour, next_st.hour, sizeof(s_state.hour)) != 0);
    bool date_changed = (memcmp(s_state.date, next_st.date, sizeof(s_state.date)) != 0);
    bool allow_anim = animate && s_settings.animation_enabled;

    if (allow_anim) {
#ifdef PBL_SPEAKER
        uint16_t tread_ms = 0;
        uint16_t flip_ms = 0;
        uint8_t flip_clicks = 0;
#endif
        if (hour_changed) {
            memcpy(next_st.prev_hour, s_state.hour, sizeof(s_state.hour));
            next_st.hour_anim_p = 0;
#ifdef PBL_SPEAKER
            if (ANIM_DURATION_MS > flip_ms) flip_ms = ANIM_DURATION_MS;
            if (flip_clicks < 1) flip_clicks = 1;
#endif
        }
        int wsteps = render_week_belt_steps(s_state.week[1], next_st.week[1],
                                            next_st.weekday_style, next_st.jp_daiji);
        if (wsteps > 0) {
            int wdur = 380 + (wsteps - 1) * 140;
            if (wdur > 1100) wdur = 1100;
            s_week_anim_dur = wdur;
            memcpy(next_st.prev_week, s_state.week, sizeof(s_state.week));
            next_st.week_anim_p = 0;
#ifdef PBL_SPEAKER
            if ((uint16_t)wdur > tread_ms) tread_ms = (uint16_t)wdur;
#endif
        } else {
            memcpy(next_st.prev_week, next_st.week, sizeof(next_st.week));
            next_st.week_anim_p = 1000;
        }
        if (date_changed) {
            memcpy(next_st.prev_date, s_state.date, sizeof(s_state.date));
            next_st.date_anim_p = 0;
#ifdef PBL_SPEAKER
            if (ANIM_DURATION_MS > flip_ms) flip_ms = ANIM_DURATION_MS;
            if (flip_clicks < 1) flip_clicks = 1;
#endif
        }

        for (int i = 0; i < 3; i++) {
            int steps = render_min_belt_steps(i, s_state.min_slots[i], next_st.min_slots[i],
                                              next_st.min_uppercase, next_st.jp_daiji,
                                              next_st.use_nian_sa, next_st.min_pad_zero,
                                              next_st.use_arabic, next_st.min_zheng_ban);
            if (steps > 0) {
                int dur = 380 + (steps - 1) * 180;
                if (dur > 2000) dur = 2000;
                s_min_anim_dur[i] = dur;
                next_st.prev_min_slots[i] = s_state.min_slots[i];
                next_st.min_anim_p[i] = 0;
#ifdef PBL_SPEAKER
                if ((uint16_t)dur > tread_ms) tread_ms = (uint16_t)dur;
#endif
            } else {
                next_st.prev_min_slots[i] = next_st.min_slots[i];
                next_st.min_anim_p[i] = 1000;
            }
        }
        int psteps = render_plaque_steps(s_state.plaque_face, next_st.plaque_face);
        if (psteps > 0) {
            int pdur = render_plaque_duration_ms(psteps);
            s_min_anim_dur[3] = pdur;
            next_st.prev_plaque_face = s_state.plaque_face;
            next_st.prev_min_slots[3] = s_state.min_slots[3];
            next_st.min_anim_p[3] = 0;
#ifdef PBL_SPEAKER
            if ((uint16_t)pdur > flip_ms) flip_ms = (uint16_t)pdur;
            if ((uint8_t)psteps > flip_clicks) flip_clicks = (uint8_t)psteps;
#endif
        } else {
            next_st.prev_plaque_face = next_st.plaque_face;
            next_st.prev_min_slots[3] = next_st.min_slots[3];
            next_st.min_anim_p[3] = 1000;
        }

        s_state = next_st;
        if (any_anim_active(&s_state)) {
            stop_anim_timer();
            s_anim_timer = app_timer_register(ANIM_STEP_MS, anim_timer_cb, NULL);
#ifdef PBL_SPEAKER
            if (s_settings.sound_enabled && !mute_sound && s_settings.sound_volume > 0) {
                uint16_t raw_gear_ms = (tread_ms > flip_ms) ? tread_ms : flip_ms;
                uint16_t play_tread_ms = s_settings.sfx_tread_enabled ? tread_ms : 0;
                uint16_t play_gear_ms  = s_settings.sfx_gear_enabled  ? raw_gear_ms : 0;
                uint16_t play_flip_ms  = s_settings.sfx_flip_enabled  ? flip_ms : 0;
                if (play_tread_ms > 0 || play_gear_ms > 0 || play_flip_ms > 0) {
                    audio_play_anim(play_tread_ms, play_gear_ms, play_flip_ms,
                                    play_flip_ms > 0 ? flip_clicks : 0,
                                    s_settings.sound_volume);
                }
            }
#endif
        }
    } else {
        s_state = next_st;
        settle_previous_state(&s_state);
        settle_all_anims(&s_state);
        if (!any_anim_active(&s_state)) {
            stop_anim_timer();
        }
#ifdef PBL_SPEAKER
        audio_stop();
#endif
    }

    if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

// ==================== Power-Saving Detection & Wake ====================

static void snapshot_accel_baseline(void) {
    AccelData ad;
    if (accel_service_peek(&ad) == 0) {
        s_last_ax = ad.x;
        s_last_ay = ad.y;
        s_last_az = ad.z;
        s_has_last_accel = true;
    }
}

static bool check_minute_had_movement(void) {
    bool accel_moved = false;
    AccelData ad;
    if (accel_service_peek(&ad) == 0) {
        if (!s_has_last_accel) {
            accel_moved = true;
        } else {
            int dx = ad.x - s_last_ax; if (dx < 0) dx = -dx;
            int dy = ad.y - s_last_ay; if (dy < 0) dy = -dy;
            int dz = ad.z - s_last_az; if (dz < 0) dz = -dz;
            if (dx + dy + dz > IDLE_ACCEL_DELTA_THRESH) {
                accel_moved = true;
            }
        }
        s_last_ax = ad.x;
        s_last_ay = ad.y;
        s_last_az = ad.z;
        s_has_last_accel = true;
        if (accel_moved) {
            return true;
        }
    }

#if defined(PBL_HEALTH)
    time_t end = time(NULL);
    time_t start = end - 120;
    HealthMinuteData rec[2];
    uint32_t count = health_service_get_minute_history(rec, 2, &start, &end);
    if (count > 0) {
        for (int i = (int)count - 1; i >= 0; i--) {
            if (!rec[i].is_invalid) {
                return (rec[i].steps > 0 || rec[i].vmc > IDLE_VMC_THRESH);
            }
        }
    }
#endif

    return false;
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed);
static void enter_shutter(void);
static void wake_from_power_save(void);

static void set_minute_tick_enabled(bool enable) {
    if (enable && !s_tick_subscribed) {
        // Pebble OS invokes tick_handler synchronously on subscribe; ignore that synthetic tick
        s_ignore_next_sync_tick = true;
        tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
        s_ignore_next_sync_tick = false;
        s_tick_subscribed = true;
    } else if (!enable && s_tick_subscribed) {
        tick_timer_service_unsubscribe();
        s_tick_subscribed = false;
    }
}

static void stop_reclose_timer(void) {
    if (s_reclose_timer) {
        app_timer_cancel(s_reclose_timer);
        s_reclose_timer = NULL;
    }
}

static void stop_tap_arm_timer(void) {
    if (s_tap_arm_timer) {
        app_timer_cancel(s_tap_arm_timer);
        s_tap_arm_timer = NULL;
    }
}

static void accel_tap_handler(AccelAxisType axis, int32_t direction) {
    (void)axis;
    (void)direction;
    wake_from_power_save();
}

static void set_tap_wake_enabled(bool enable) {
    if (enable && !s_tap_subscribed) {
        accel_tap_service_subscribe(accel_tap_handler);
        s_tap_subscribed = true;
    } else if (!enable && s_tap_subscribed) {
        accel_tap_service_unsubscribe();
        s_tap_subscribed = false;
    }
}

static void tap_arm_timer_cb(void *context) {
    (void)context;
    s_tap_arm_timer = NULL;
    if (s_shutter_target == 1000) {
        set_tap_wake_enabled(true);
    }
}

static void schedule_tap_arm_timer(void) {
    stop_tap_arm_timer();
    s_tap_arm_timer = app_timer_register(SHUTTER_TAP_ARM_MS, tap_arm_timer_cb, NULL);
}

static void reclose_timer_cb(void *context) {
    (void)context;
    s_reclose_timer = NULL;

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    uint8_t env_lvl = get_env_power_level(t);
    if (env_lvl == POWER_LEVEL_SHUTTER) {
        enter_shutter();
    } else {
        set_minute_tick_enabled(true);
        if (t) {
            refresh_time(t, false, env_lvl >= POWER_LEVEL_MUTE);
        }
    }
}

static void schedule_reclose_timer(uint32_t delay_ms) {
    stop_reclose_timer();
    s_reclose_timer = app_timer_register(delay_ms, reclose_timer_cb, NULL);
}

static void backlight_handler(bool on) {
    if (on) {
        wake_from_power_save();
    } else if (s_reclose_timer) {
        // Backlight turned off during a shutter peek: re-close promptly
        schedule_reclose_timer(SHUTTER_PEEK_BL_OFF_MS);
    }
}

static void app_focus_did_focus(bool in_focus) {
    if (in_focus) {
        wake_from_power_save();
    }
}

static bool needs_wake_services(void) {
    return (s_settings.rule_idle != POWER_LEVEL_OFF) ||
           (s_settings.rule_quiet_time == POWER_LEVEL_SHUTTER) ||
           (s_settings.rule_schedule == POWER_LEVEL_SHUTTER) ||
           (s_settings.rule_sleep == POWER_LEVEL_SHUTTER);
}

static void sync_inactivity_services(void) {
    if (needs_wake_services()) {
        if (!s_backlight_subscribed) {
            backlight_service_subscribe(backlight_handler);
            s_backlight_subscribed = true;
        }
        if (!s_focus_subscribed) {
            app_focus_service_subscribe_handlers((AppFocusHandlers) {
                .did_focus = app_focus_did_focus,
            });
            s_focus_subscribed = true;
        }
        set_tap_wake_enabled(s_idle_active || (s_shutter_target == 1000 && s_state.shutter_close_p == 1000 && !s_tap_arm_timer));
    } else {
        if (s_backlight_subscribed) {
            backlight_service_unsubscribe();
            s_backlight_subscribed = false;
        }
        if (s_focus_subscribed) {
            app_focus_service_unsubscribe();
            s_focus_subscribed = false;
        }
        stop_reclose_timer();
        stop_tap_arm_timer();
        set_tap_wake_enabled(false);
        s_idle_active = false;
        s_idle_minutes = 0;
        s_shutter_target = 0;
        s_state.shutter_close_p = 0;
    }
}

static void enter_shutter(void) {
    stop_reclose_timer();
    stop_tap_arm_timer();
    s_shutter_target = 1000;
    // Disarm tap wake during closing & settle so arm movement cannot abort closing
    set_tap_wake_enabled(false);
    // Guarantee zero per-minute time ticks while shutter is closed
    set_minute_tick_enabled(false);

    if (s_settings.animation_enabled && s_state.shutter_close_p < 1000) {
        stop_anim_timer();
        s_anim_timer = app_timer_register(ANIM_STEP_MS, anim_timer_cb, NULL);
    } else {
        s_state.shutter_close_p = 1000;
        settle_previous_state(&s_state);
        settle_all_anims(&s_state);
        stop_anim_timer();
        schedule_tap_arm_timer();
    }
#ifdef PBL_SPEAKER
    audio_stop();
#endif
    if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

static void wake_from_power_save(void) {
    bool was_shutter_down = (s_state.shutter_close_p > 0 || s_shutter_target > 0);

    stop_tap_arm_timer();
    s_idle_active = false;
    s_idle_minutes = 0;
    set_tap_wake_enabled(false);
    snapshot_accel_baseline();

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    uint8_t env_lvl = get_env_power_level(t);

    if (!was_shutter_down) {
        // If Quiet Time / Schedule / Sleep shutter is active (e.g. just toggled Quiet Time),
        // schedule unconditional auto-close regardless of wrist motion
        if (env_lvl == POWER_LEVEL_SHUTTER) {
            set_minute_tick_enabled(false);
            schedule_reclose_timer(SHUTTER_PEEK_MS);
        } else {
            stop_reclose_timer();
            set_minute_tick_enabled(true);
        }
        return;
    }

    if (t) {
        compute_target_state(t, &s_state);
        settle_previous_state(&s_state);
        settle_all_anims(&s_state);
    }
    s_shutter_target = 0;

    if (env_lvl == POWER_LEVEL_SHUTTER) {
        // Brief peek during Quiet Time / Schedule / Sleep: stay tick-free & re-close unconditionally
        set_minute_tick_enabled(false);
        schedule_reclose_timer(SHUTTER_PEEK_MS);
    } else {
        stop_reclose_timer();
        set_minute_tick_enabled(true);
    }

    if (s_settings.animation_enabled && s_state.shutter_close_p > 0) {
        stop_anim_timer();
        s_anim_timer = app_timer_register(ANIM_STEP_MS, anim_timer_cb, NULL);
#ifdef PBL_SPEAKER
        if (s_settings.sound_enabled && env_lvl == POWER_LEVEL_OFF && s_settings.sound_volume > 0) {
            uint16_t play_tread_ms = s_settings.sfx_tread_enabled ? SHUTTER_ANIM_MS : 0;
            uint16_t play_gear_ms  = s_settings.sfx_gear_enabled  ? SHUTTER_ANIM_MS : 0;
            uint16_t play_flip_ms  = s_settings.sfx_flip_enabled  ? 140 : 0;
            if (play_tread_ms > 0 || play_gear_ms > 0 || play_flip_ms > 0) {
                audio_play_anim(play_tread_ms, play_gear_ms, play_flip_ms,
                                play_flip_ms > 0 ? 1 : 0,
                                s_settings.sound_volume);
            }
        }
#endif
    } else {
        s_state.shutter_close_p = 0;
        stop_anim_timer();
#ifdef PBL_SPEAKER
        audio_stop();
#endif
    }
    if (s_canvas_layer) {
        layer_mark_dirty(s_canvas_layer);
    }
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
    (void)units_changed;
    if (s_ignore_next_sync_tick) {
        return;
    }

    uint8_t env_lvl = get_env_power_level(tick_time);
    if (env_lvl == POWER_LEVEL_SHUTTER) {
        enter_shutter();
        return;
    }

    if (s_settings.rule_idle != POWER_LEVEL_OFF) {
        if (check_minute_had_movement()) {
            s_idle_minutes = 0;
        } else if (s_idle_minutes < 255) {
            s_idle_minutes++;
        }
    } else {
        s_idle_minutes = 0;
    }

    uint8_t thresh = s_settings.inactive_minutes > 0 ? s_settings.inactive_minutes : 10;
    bool idle_active = (s_settings.rule_idle != POWER_LEVEL_OFF) && (s_idle_minutes >= thresh);
    uint8_t idle_lvl = idle_active ? s_settings.rule_idle : POWER_LEVEL_OFF;
    s_idle_active = idle_active;

    uint8_t eff = (env_lvl > idle_lvl) ? env_lvl : idle_lvl;
    if (eff == POWER_LEVEL_SHUTTER) {
        enter_shutter();
        return;
    }

    set_tap_wake_enabled(idle_active);
    refresh_time(tick_time, eff < POWER_LEVEL_NO_ANIM, eff >= POWER_LEVEL_MUTE);
}

#ifdef PBL_SPEAKER
static void sync_audio_with_settings(void) {
    bool active = s_settings.animation_enabled &&
                  s_settings.sound_enabled &&
                  (s_settings.sound_volume > 0);
    audio_sync_resources(active && s_settings.sfx_tread_enabled,
                         active && s_settings.sfx_gear_enabled,
                         active && s_settings.sfx_flip_enabled);
}
#endif

static void on_settings_changed(void) {
#ifdef PBL_SPEAKER
    sync_audio_with_settings();
#endif
    stop_reclose_timer();
    stop_tap_arm_timer();
    s_idle_active = false;
    s_idle_minutes = 0;
    s_shutter_target = 0;
    s_state.shutter_close_p = 0;
    sync_inactivity_services();
    snapshot_accel_baseline();

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    refresh_time(t, false, true);

    if (get_env_power_level(t) == POWER_LEVEL_SHUTTER) {
        set_minute_tick_enabled(false);
        schedule_reclose_timer(SHUTTER_PEEK_MS);
    } else {
        set_minute_tick_enabled(true);
    }
}

static void canvas_update_proc(Layer *layer, GContext *ctx) {
    render_draw(ctx, &s_state);
}

static void window_load(Window *window) {
    Layer *root = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(root);

    s_canvas_layer = layer_create(bounds);
    layer_set_update_proc(s_canvas_layer, canvas_update_proc);
    layer_add_child(root, s_canvas_layer);

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    refresh_time(t, false, true);
}

static void window_unload(Window *window) {
    stop_anim_timer();
    stop_reclose_timer();
    stop_tap_arm_timer();
#ifdef PBL_SPEAKER
    audio_stop();
#endif
    if (s_canvas_layer) {
        layer_destroy(s_canvas_layer);
        s_canvas_layer = NULL;
    }
}

static void init(void) {
    memset(&s_state, 0, sizeof(s_state));
    if (!render_init()) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Render init failed");
    }
    settings_init(&s_settings, on_settings_changed);
#ifdef PBL_SPEAKER
    sync_audio_with_settings();
#endif
    snapshot_accel_baseline();
    sync_inactivity_services();

    s_window = window_create();
    window_set_background_color(s_window, GColorBlack);
    window_set_window_handlers(s_window, (WindowHandlers) {
        .load = window_load,
        .unload = window_unload,
    });
    window_stack_push(s_window, true);

    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    if (get_env_power_level(t) == POWER_LEVEL_SHUTTER) {
        set_minute_tick_enabled(false);
        schedule_reclose_timer(SHUTTER_PEEK_MS);
    } else {
        set_minute_tick_enabled(true);
    }
}

static void deinit(void) {
    set_minute_tick_enabled(false);
    stop_reclose_timer();
    stop_tap_arm_timer();
    if (s_backlight_subscribed) {
        backlight_service_unsubscribe();
        s_backlight_subscribed = false;
    }
    if (s_focus_subscribed) {
        app_focus_service_unsubscribe();
        s_focus_subscribed = false;
    }
    set_tap_wake_enabled(false);
    stop_anim_timer();
    settings_deinit();
#ifdef PBL_SPEAKER
    audio_deinit();
#endif
    render_deinit();
    if (s_window) {
        window_destroy(s_window);
        s_window = NULL;
    }
}

int main(void) {
    init();
    app_event_loop();
    deinit();
}
