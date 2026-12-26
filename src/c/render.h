#pragma once
#include <pebble.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef PBL_COLOR
typedef struct {
    uint8_t chassis_bg;
    uint8_t mech;
    uint8_t paper;
    uint8_t hour_text;
    uint8_t minute_text;
    uint8_t date_text;
    uint8_t tread_dim_text;
    uint8_t accent;
} WatchTheme;
#endif

typedef struct {
    // Current settled or target state
    uint8_t hour[3];
    uint8_t week[2];
    uint8_t min_slots[4];   // Right-aligned; unused left slots = GLYPH_NONE
    uint8_t date[7];

    // Previous state for transitions
    uint8_t prev_hour[3];
    uint8_t prev_week[2];
    uint8_t prev_min_slots[4];
    uint8_t prev_date[7];

    // Minute formatting context for per-belt circular neighbor lookup
    bool min_uppercase;
    bool jp_daiji;
    uint8_t weekday_style;
    bool use_nian_sa;
    bool min_pad_zero;
    bool min_slope_reverse;
    bool use_arabic;
    bool min_zheng_ban;
    bool min_ke;

    // 4-sided square-prism unit plaque face indices (0..3) for unidirectional rolling
    uint8_t prev_plaque_face;
    uint8_t plaque_face;

#ifdef PBL_COLOR
    // Color theme (ARGB8 values)
    WatchTheme theme;
#endif

    // Animation progress 0..1000 (1000 = settled)
    int hour_anim_p;
    int week_anim_p;
    int min_anim_p[4];
    int date_anim_p;

    // Sleep shutter closure 0..1000 (0 = fully open, 1000 = closed & interlocked)
    int shutter_close_p;
} WatchDisplayState;

bool render_init(void);
void render_deinit(void);
int render_week_belt_steps(uint8_t prev_day_glyph, uint8_t curr_day_glyph,
                           uint8_t weekday_style, bool jp_daiji);
int render_min_belt_steps(int belt_idx, uint8_t prev_g, uint8_t curr_g,
                          bool uppercase, bool jp_daiji, bool use_nian_sa,
                          bool pad_zero, bool use_arabic, bool min_zheng_ban);
#define PLAQUE_RETRACT_MS 110
#define PLAQUE_STEP_MS    340

uint8_t render_plaque_target_face(uint8_t prev_face, uint8_t target_g,
                                  bool min_zheng_ban, bool min_ke);
int render_plaque_steps(uint8_t prev_face, uint8_t target_face);
int render_plaque_duration_ms(int steps);
void render_draw(GContext *ctx, const WatchDisplayState *state);
