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

static Window *s_window;
static Layer *s_canvas_layer;
static WatchSettings s_settings;
static WatchDisplayState s_state;
static AppTimer *s_anim_timer;
static bool s_initialized = false;
static int s_min_anim_dur[4] = { 360, 360, 360, 360 };
static int s_week_anim_dur = 380;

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

#ifdef PBL_SPEAKER
static bool is_in_quiet_hours(int hour, bool enabled, uint8_t start_hour, uint8_t end_hour) {
    if (!enabled) return false;
    if (start_hour == end_hour) return true;
    if (start_hour < end_hour) {
        return (hour >= start_hour && hour < end_hour);
    }
    return (hour >= start_hour || hour < end_hour);
}
#endif

static void refresh_time(struct tm *t, bool animate) {
    if (!t) return;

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

#ifdef PBL_SPEAKER
    bool is_quiet = false;
    bool allow_anim = animate && s_settings.animation_enabled;
    if (allow_anim) {
        bool in_quiet_hours = is_in_quiet_hours(t->tm_hour, s_settings.quiet_hours_enabled,
                                                s_settings.quiet_start_hour, s_settings.quiet_end_hour);
        bool in_system_quiet = s_settings.follow_quiet_time && quiet_time_is_active();
        is_quiet = in_quiet_hours || in_system_quiet;
        if (s_settings.sound_enabled && s_settings.quiet_disable_anim && is_quiet) {
            allow_anim = false;
        }
    }
#else
    bool allow_anim = animate && s_settings.animation_enabled;
#endif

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
            if (s_settings.sound_enabled && !is_quiet && s_settings.sound_volume > 0) {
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
    refresh_time(tick_time, true);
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
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    refresh_time(t, false);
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
    refresh_time(t, false);
}

static void window_unload(Window *window) {
    stop_anim_timer();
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

    s_window = window_create();
    window_set_background_color(s_window, GColorBlack);
    window_set_window_handlers(s_window, (WindowHandlers) {
        .load = window_load,
        .unload = window_unload,
    });
    window_stack_push(s_window, true);

    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
}

static void deinit(void) {
    tick_timer_service_unsubscribe();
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
