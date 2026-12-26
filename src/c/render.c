#include "render.h"
#include "glyph_atlas.h"
#include "time_format.h"
#include <stdlib.h>
#include <string.h>

// ==================== Platform Geometry & Resource Specs ====================

#define MIN_SIN_FP 213
#define MIN_COS_FP 1002

#if defined(PBL_BW)
// ---- 144x168 Monochrome Rectangular (diorite / flint) ----
#define SCREEN_W 144
#define SCREEN_H 168

#define RES_ID_ATLAS_HOUR RESOURCE_ID_GLYPH_ATLAS_HOUR_BW
#define RES_ID_ATLAS_WEEK RESOURCE_ID_GLYPH_ATLAS_WEEK_BW
#define RES_ID_ATLAS_MIN  RESOURCE_ID_GLYPH_ATLAS_MIN_BW
#define RES_ID_ATLAS_DATE RESOURCE_ID_GLYPH_ATLAS_DATE_BW

#define HOUR_X0 4
#define HOUR_PITCH 35
#define HOUR_Y 5
#define HOUR_W 33
#define HOUR_H 45
#define HOUR_PAD_X 1
#define HOUR_PAD_Y 5
#define HOUR_SHAFT_Y 27
#define HOUR_CH 3
#define HOUR_RETRACT_X 3
#define HOUR_RETRACT_Y 4
#define HOUR_NOTCH_W 7

#define WEEK_X0 115
#define WEEK_X1 139
#define WEEK_Y0 6
#define WEEK_Y1 50
#define WEEK_ROLLER_TOP_Y 4
#define WEEK_ROLLER_BOT_Y 50
#define WEEK_ROLLER_H 2
#define WEEK_SHADOW_PX 4
#define WEEK_GLYPH_X 119
#define WEEK_SEP_X 123
#define WEEK_SEP_W 8
#define WEEK_ZH_WIN_Y0 8
#define WEEK_ZH_WIN_Y1 48
#define WEEK_ZH_PITCH 40
#define WEEK_ZH_CY0 18
#define WEEK_ZH_CY1 36
#define WEEK_JP_WIN_Y0 16
#define WEEK_JP_WIN_Y1 40
#define WEEK_JP_PITCH 24
#define WEEK_JP_CY 28

#define MIN_BELT_CY 93
#define MIN_HALF_L 31
#define MIN_ROLLER_THICK 2
#define MIN_PLAQUE_HALF_L 29
#define MIN_PLAQUE_HALF_W 15
#define MIN_SCAN_HALF_Y 40
#define MIN_AP_Y0 78
#define MIN_AP_Y1 108
#define MIN_HALF_W 13
#define MIN_EDGE_W 14
#define MIN_S_PITCH 32
#define MIN_SPROCKET_D0 11
#define MIN_SPROCKET_D1 12
#define MIN_GLYPH_CLIP_D 11
#define MIN_ROLLER_SCAN_Y 6
#define MIN_ROLLER_SCAN_X 18
#define MIN_BELT_SCAN_X 18
#define MIN_PLAQUE_SCAN_X 20
#define MIN_BELT_RETRACT_L 4
#define MIN_BELT_RETRACT_W 2
#define MIN_SCREW_SMALL 1
#define MIN_RAIL_X0 3
#define MIN_RAIL_X1 141
#define MIN_PTR_X_L 1
#define MIN_PTR_X_R 140
static const int MIN_BELT_CX[4] = { 23, 55, 87, 120 };

#define DATE_X0 3
#define DATE_PITCH 20
#define DATE_Y 136
#define DATE_W 18
#define DATE_H 28
#define DATE_PAD_X 1
#define DATE_PAD_Y 4
#define DATE_SHAFT_Y 150
#define DATE_CH 2
#define DATE_RETRACT_X 1
#define DATE_RETRACT_Y 2
#define DATE_NOTCH_W 4

#define GEAR_LUT_MAX_R 13

#define SHUTTER_TOOTH_H     7
#define SHUTTER_HALF_CREST  5
#define SHUTTER_SLOPE       6
#define SHUTTER_HALF_VALLEY 5
#define SHUTTER_SLAT_H      14
#define SHUTTER_RAIL_W      4

#elif defined(PBL_PLATFORM_GABBRO)
// ---- 260x260 Color Round (gabbro) ----
#define SCREEN_W 260
#define SCREEN_H 260
#define ROUND_CX 130
#define ROUND_CY 130
#define ROUND_INNER_R 125

#define RES_ID_ATLAS_HOUR RESOURCE_ID_GLYPH_ATLAS_HOUR_GABBRO
#define RES_ID_ATLAS_WEEK RESOURCE_ID_GLYPH_ATLAS_WEEK
#define RES_ID_ATLAS_MIN  RESOURCE_ID_GLYPH_ATLAS_MIN_GABBRO
#define RES_ID_ATLAS_DATE RESOURCE_ID_GLYPH_ATLAS_DATE

#define HOUR_X0 43
#define HOUR_PITCH 45
#define HOUR_Y 38
#define HOUR_W 43
#define HOUR_H 53
#define HOUR_PAD_X 1
#define HOUR_PAD_Y 4
#define HOUR_SHAFT_Y 64
#define HOUR_CH 4
#define HOUR_RETRACT_X 4
#define HOUR_RETRACT_Y 5
#define HOUR_NOTCH_W 9

#define WEEK_X0 183
#define WEEK_X1 211
#define WEEK_Y0 40
#define WEEK_Y1 92
#define WEEK_ROLLER_TOP_Y 37
#define WEEK_ROLLER_BOT_Y 92
#define WEEK_ROLLER_H 3
#define WEEK_SHADOW_PX 6
#define WEEK_GLYPH_X 186
#define WEEK_SEP_X 193
#define WEEK_SEP_W 8
#define WEEK_ZH_WIN_Y0 42
#define WEEK_ZH_WIN_Y1 90
#define WEEK_ZH_PITCH 48
#define WEEK_ZH_CY0 54
#define WEEK_ZH_CY1 78
#define WEEK_JP_WIN_Y0 50
#define WEEK_JP_WIN_Y1 82
#define WEEK_JP_PITCH 32
#define WEEK_JP_CY 66

#define MIN_BELT_CY 136
#define MIN_HALF_L 37
#define MIN_ROLLER_THICK 3
#define MIN_PLAQUE_HALF_L 35
#define MIN_PLAQUE_HALF_W 24
#define MIN_SCAN_HALF_Y 50
#define MIN_AP_Y0 115
#define MIN_AP_Y1 157
#define MIN_HALF_W 22
#define MIN_EDGE_W 23
#define MIN_S_PITCH 42
#define MIN_SPROCKET_D0 20
#define MIN_SPROCKET_D1 21
#define MIN_GLYPH_CLIP_D 18
#define MIN_ROLLER_SCAN_Y 8
#define MIN_ROLLER_SCAN_X 28
#define MIN_BELT_SCAN_X 28
#define MIN_PLAQUE_SCAN_X 30
#define MIN_BELT_RETRACT_L 5
#define MIN_BELT_RETRACT_W 3
#define MIN_SCREW_SMALL 0
#define MIN_RAIL_X0 11
#define MIN_RAIL_X1 249
#define MIN_PTR_X_L 10
#define MIN_PTR_X_R 246
static const int MIN_BELT_CX[4] = { 48, 102, 157, 212 };

#define DATE_X0 40
#define DATE_PITCH 26
#define DATE_Y 181
#define DATE_W 24
#define DATE_H 36
#define DATE_PAD_X 1
#define DATE_PAD_Y 5
#define DATE_SHAFT_Y 199
#define DATE_CH 2
#define DATE_RETRACT_X 2
#define DATE_RETRACT_Y 3
#define DATE_NOTCH_W 5

#define GEAR_LUT_MAX_R 17

#define SHUTTER_TOOTH_H     11
#define SHUTTER_HALF_CREST  7
#define SHUTTER_SLOPE       9
#define SHUTTER_HALF_VALLEY 7
#define SHUTTER_SLAT_H      20
#define SHUTTER_RAIL_W      0

#else
// ---- 200x228 Color Rectangular (emery - original exact layout) ----
#define SCREEN_W 200
#define SCREEN_H 228

#define RES_ID_ATLAS_HOUR RESOURCE_ID_GLYPH_ATLAS_HOUR
#define RES_ID_ATLAS_WEEK RESOURCE_ID_GLYPH_ATLAS_WEEK
#define RES_ID_ATLAS_MIN  RESOURCE_ID_GLYPH_ATLAS_MIN
#define RES_ID_ATLAS_DATE RESOURCE_ID_GLYPH_ATLAS_DATE

#define HOUR_X0 6
#define HOUR_PITCH 49
#define HOUR_Y 8
#define HOUR_W 46
#define HOUR_H 62
#define HOUR_PAD_X 1
#define HOUR_PAD_Y 7
#define HOUR_SHAFT_Y 39
#define HOUR_CH 4
#define HOUR_RETRACT_X 4
#define HOUR_RETRACT_Y 5
#define HOUR_NOTCH_W 10

#define WEEK_X0 161
#define WEEK_X1 193
#define WEEK_Y0 9
#define WEEK_Y1 69
#define WEEK_ROLLER_TOP_Y 6
#define WEEK_ROLLER_BOT_Y 69
#define WEEK_ROLLER_H 3
#define WEEK_SHADOW_PX 6
#define WEEK_GLYPH_X 166
#define WEEK_SEP_X 173
#define WEEK_SEP_W 8
#define WEEK_ZH_WIN_Y0 15
#define WEEK_ZH_WIN_Y1 63
#define WEEK_ZH_PITCH 48
#define WEEK_ZH_CY0 27
#define WEEK_ZH_CY1 51
#define WEEK_JP_WIN_Y0 23
#define WEEK_JP_WIN_Y1 55
#define WEEK_JP_PITCH 32
#define WEEK_JP_CY 39

#define MIN_BELT_CY 126
#define MIN_HALF_L 42
#define MIN_ROLLER_THICK 3
#define MIN_PLAQUE_HALF_L 39
#define MIN_PLAQUE_HALF_W 21
#define MIN_SCAN_HALF_Y 54
#define MIN_AP_Y0 106
#define MIN_AP_Y1 146
#define MIN_HALF_W 19
#define MIN_EDGE_W 20
#define MIN_S_PITCH 40
#define MIN_SPROCKET_D0 17
#define MIN_SPROCKET_D1 18
#define MIN_GLYPH_CLIP_D 16
#define MIN_ROLLER_SCAN_Y 8
#define MIN_ROLLER_SCAN_X 25
#define MIN_BELT_SCAN_X 25
#define MIN_PLAQUE_SCAN_X 27
#define MIN_BELT_RETRACT_L 5
#define MIN_BELT_RETRACT_W 3
#define MIN_SCREW_SMALL 0
#define MIN_RAIL_X0 4
#define MIN_RAIL_X1 196
#define MIN_PTR_X_L 2
#define MIN_PTR_X_R 194
static const int MIN_BELT_CX[4] = { 31, 77, 123, 169 };

#define DATE_X0 6
#define DATE_PITCH 27
#define DATE_Y 182
#define DATE_W 25
#define DATE_H 36
#define DATE_PAD_X 1
#define DATE_PAD_Y 5
#define DATE_SHAFT_Y 200
#define DATE_CH 2
#define DATE_RETRACT_X 2
#define DATE_RETRACT_Y 3
#define DATE_NOTCH_W 5

#define GEAR_LUT_MAX_R 17

#define SHUTTER_TOOTH_H     10
#define SHUTTER_HALF_CREST  6
#define SHUTTER_SLOPE       8
#define SHUTTER_HALF_VALLEY 6
#define SHUTTER_SLAT_H      18
#define SHUTTER_RAIL_W      5
#endif

// ==================== Monochrome Ordered-Dither Tokens ====================

#ifdef PBL_BW
#define TONE_BLACK 0
#define TONE_DARK  1
#define TONE_MID   2
#define TONE_LIGHT 3
#define TONE_WHITE 4
#else
#define TONE_BLACK GColorBlackARGB8
#define TONE_WHITE GColorWhiteARGB8
#endif

// ==================== Atlas & Theme Types ====================

typedef struct {
    uint8_t *data;
    uint16_t width;
    uint16_t height;
    uint16_t stride;
    uint16_t glyph_bytes;
    uint8_t count;
} GlyphAtlas;

typedef struct {
    uint8_t aa[4];    // 0=unused, 1..3 = ink levels (on BW, aa[3] = glyph ink)
    uint8_t dim;      // muted non-current belt ink
} InkRamp;

typedef struct {
    uint8_t chassis_bg;
    uint8_t mech;
    uint8_t mech_hi;
    uint8_t mech_lo;
    uint8_t paper[3]; // 0=bright front, 1=mid tilt, 2=steep tilt
    uint8_t paper_speckle;
    uint8_t paper_edge_hi;
    uint8_t paper_edge_lo;
    uint8_t plaque_hi;
    uint8_t plaque_base;
    uint8_t plaque_mid;
    uint8_t plaque_lo;
    uint8_t accent;
    uint8_t accent_dim;
    InkRamp hour_ink[3]; // per tilt tier
    InkRamp min_ink;
    InkRamp plaque_ink[3]; // per flip angle tier
    InkRamp date_ink[3]; // per tilt tier
    InkRamp tread_dim_ink; // non-current tread glyphs
    InkRamp tread_dim_shadow_ink[2]; // darkened dim ink on tread end-of-belt shadows
} ResolvedTheme;

typedef struct {
#if defined(PBL_ROUND)
    uint8_t *rows[SCREEN_H];
    uint16_t min_x[SCREEN_H];
    uint16_t max_x[SCREEN_H];
#else
    uint8_t *data;
    int stride;
#endif
} FbCanvas;

static GlyphAtlas s_hour_atlas;
static GlyphAtlas s_week_atlas;
static GlyphAtlas s_min_atlas;
static GlyphAtlas s_date_atlas;

#ifdef PBL_COLOR
static WatchTheme s_cached_theme_key;
static bool s_theme_cache_valid = false;
#endif
static ResolvedTheme s_cached_rt;
static FbCanvas s_canvas;

// Precomputed atan2_lookup(dy, dx) table for gear radii up to GEAR_LUT_MAX_R
#define GEAR_LUT_DIM (2 * GEAR_LUT_MAX_R + 1)
static uint16_t s_gear_atan2_lut[GEAR_LUT_DIM][GEAR_LUT_DIM];

// Precomputed shutter interlocking seam geometry & tooth phase LUTs
static uint8_t s_shutter_seam_y[SCREEN_W];
static uint8_t s_shutter_step_packed[SCREEN_W]; // low nibble = top_step, high nibble = bot_step
static uint8_t s_shutter_tooth_r[SCREEN_W];     // folded distance r_cx in [0, half_period]
#if SHUTTER_RAIL_W == 0
static int16_t s_slat_win_x0[2][12];
static int16_t s_slat_win_x1[2][12];
static bool s_slat_win_ready = false;
#endif

static void init_gear_atan2_lut(void) {
    for (int dy = -GEAR_LUT_MAX_R; dy <= GEAR_LUT_MAX_R; dy++) {
        for (int dx = -GEAR_LUT_MAX_R; dx <= GEAR_LUT_MAX_R; dx++) {
            s_gear_atan2_lut[dy + GEAR_LUT_MAX_R][dx + GEAR_LUT_MAX_R] =
                (uint16_t)(atan2_lookup((int16_t)dy, (int16_t)dx) & 0xFFFF);
        }
    }
}

static void init_shutter_lut(void) {
    const int y_mid = SCREEN_H / 2;
    const int half_period = SHUTTER_HALF_CREST + SHUTTER_SLOPE + SHUTTER_HALF_VALLEY;
    const int period = half_period * 2;
    for (int x = 0; x < SCREEN_W; x++) {
        int d = x - (SCREEN_W / 2);
        if (d < 0) d = -d;
        int r = d % period;
        if (r > half_period) r = period - r;
        s_shutter_tooth_r[x] = (uint8_t)r;

        int off;
        if (r <= SHUTTER_HALF_CREST) {
            off = SHUTTER_TOOTH_H;
        } else if (r < SHUTTER_HALF_CREST + SHUTTER_SLOPE) {
            int t = r - SHUTTER_HALF_CREST;
            off = SHUTTER_TOOTH_H - (2 * SHUTTER_TOOTH_H * t + SHUTTER_SLOPE / 2) / SHUTTER_SLOPE;
        } else {
            off = -SHUTTER_TOOTH_H;
        }
        s_shutter_seam_y[x] = (uint8_t)(y_mid + off);
    }
    for (int x = 0; x < SCREEN_W; x++) {
        int s = (int)s_shutter_seam_y[x];
        int sp = (x > 0) ? (int)s_shutter_seam_y[x - 1] : s;
        int sn = (x + 1 < SCREEN_W) ? (int)s_shutter_seam_y[x + 1] : s;
        int slo = s;
        if (sp < slo) slo = sp;
        if (sn < slo) slo = sn;
        int shi = s;
        if (sp > shi) shi = sp;
        if (sn > shi) shi = sn;
        uint8_t ts = (uint8_t)(s - slo);
        uint8_t bs = (uint8_t)(shi - s);
        s_shutter_step_packed[x] = (uint8_t)((ts & 0x0F) | ((bs & 0x0F) << 4));
    }
#if SHUTTER_RAIL_W == 0
    s_slat_win_ready = false;
#endif
}

static bool load_atlas(uint32_t res_id, GlyphAtlas *atlas,
                       uint16_t w, uint16_t h, uint16_t stride,
                       uint16_t glyph_bytes, uint8_t count) {
    ResHandle rh = resource_get_handle(res_id);
    size_t sz = resource_size(rh);
    if (sz < (size_t)glyph_bytes * count) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Atlas resource %lu too small: %zu", (unsigned long)res_id, sz);
        return false;
    }
    atlas->data = malloc(sz);
    if (!atlas->data) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to alloc %zu bytes for atlas", sz);
        return false;
    }
    resource_load(rh, atlas->data, sz);
    atlas->width = w;
    atlas->height = h;
    atlas->stride = stride;
    atlas->glyph_bytes = glyph_bytes;
    atlas->count = count;
    return true;
}

bool render_init(void) {
    init_gear_atan2_lut();
    init_shutter_lut();
#ifdef PBL_COLOR
    s_theme_cache_valid = false;
#else
    ResolvedTheme *rt = &s_cached_rt;
    rt->chassis_bg = TONE_BLACK;
    rt->mech_lo    = TONE_DARK;
    rt->mech       = TONE_MID;
    rt->mech_hi    = TONE_LIGHT;

    rt->paper[0]      = TONE_WHITE;
    rt->paper[1]      = TONE_LIGHT;
    rt->paper[2]      = TONE_MID;
    rt->paper_speckle = TONE_WHITE; // Keep 1-bit paper pristine for readability
    rt->paper_edge_hi = TONE_MID;
    rt->paper_edge_lo = TONE_DARK;

    // Clean white inner plate framed by dithered bevel + dark groove
    // Keep mid/steep tiers light enough that black Mincho strokes stay crisp mid-flip
    rt->plaque_hi   = TONE_WHITE;
    rt->plaque_base = TONE_WHITE;
    rt->plaque_mid  = TONE_LIGHT;
    rt->plaque_lo   = TONE_MID;

    rt->accent     = TONE_WHITE;
    rt->accent_dim = TONE_BLACK;

    for (int t = 0; t < 3; t++) {
        rt->hour_ink[t].aa[0] = rt->paper[t];
        rt->hour_ink[t].aa[1] = TONE_DARK;
        rt->hour_ink[t].aa[2] = TONE_BLACK;
        rt->hour_ink[t].aa[3] = TONE_BLACK;
        rt->hour_ink[t].dim   = TONE_MID;

        rt->date_ink[t] = rt->hour_ink[t];
        rt->plaque_ink[t] = rt->hour_ink[t];
    }
    rt->min_ink = rt->hour_ink[0];

    rt->tread_dim_ink.aa[0] = TONE_WHITE;
    rt->tread_dim_ink.aa[1] = TONE_MID;
    rt->tread_dim_ink.aa[2] = TONE_MID;
    rt->tread_dim_ink.aa[3] = TONE_MID;
    rt->tread_dim_ink.dim   = TONE_MID;

    rt->tread_dim_shadow_ink[0].aa[0] = TONE_LIGHT;
    rt->tread_dim_shadow_ink[0].aa[1] = TONE_DARK;
    rt->tread_dim_shadow_ink[0].aa[2] = TONE_DARK;
    rt->tread_dim_shadow_ink[0].aa[3] = TONE_DARK;
    rt->tread_dim_shadow_ink[0].dim   = TONE_DARK;

    rt->tread_dim_shadow_ink[1].aa[0] = TONE_MID;
    rt->tread_dim_shadow_ink[1].aa[1] = TONE_BLACK;
    rt->tread_dim_shadow_ink[1].aa[2] = TONE_BLACK;
    rt->tread_dim_shadow_ink[1].aa[3] = TONE_BLACK;
    rt->tread_dim_shadow_ink[1].dim   = TONE_BLACK;
#endif
    bool ok = true;
    ok &= load_atlas(RES_ID_ATLAS_HOUR, &s_hour_atlas,
                     HOUR_GLYPH_W, HOUR_GLYPH_H, HOUR_GLYPH_STRIDE, HOUR_GLYPH_BYTES, HOUR_GLYPH_COUNT);
    ok &= load_atlas(RES_ID_ATLAS_WEEK, &s_week_atlas,
                     WEEK_GLYPH_W, WEEK_GLYPH_H, WEEK_GLYPH_STRIDE, WEEK_GLYPH_BYTES, WEEK_GLYPH_COUNT);
    ok &= load_atlas(RES_ID_ATLAS_MIN, &s_min_atlas,
                     MIN_GLYPH_W, MIN_GLYPH_H, MIN_GLYPH_STRIDE, MIN_GLYPH_BYTES, MIN_GLYPH_COUNT);
    ok &= load_atlas(RES_ID_ATLAS_DATE, &s_date_atlas,
                     DATE_GLYPH_W, DATE_GLYPH_H, DATE_GLYPH_STRIDE, DATE_GLYPH_BYTES, DATE_GLYPH_COUNT);
    return ok;
}

void render_deinit(void) {
    free(s_hour_atlas.data);
    free(s_week_atlas.data);
    free(s_min_atlas.data);
    free(s_date_atlas.data);
    memset(&s_hour_atlas, 0, sizeof(s_hour_atlas));
    memset(&s_week_atlas, 0, sizeof(s_week_atlas));
    memset(&s_min_atlas, 0, sizeof(s_min_atlas));
    memset(&s_date_atlas, 0, sizeof(s_date_atlas));
#ifdef PBL_COLOR
    s_theme_cache_valid = false;
#endif
}

// ==================== 64-Color Theme Interpolation ====================

#ifdef PBL_COLOR
static uint8_t color_lerp(uint8_t c0, uint8_t c1, int w, int max_w) {
    int r0 = (c0 >> 4) & 3, g0 = (c0 >> 2) & 3, b0 = c0 & 3;
    int r1 = (c1 >> 4) & 3, g1 = (c1 >> 2) & 3, b1 = c1 & 3;
    int half = max_w / 2;
    int r = (r0 * (max_w - w) + r1 * w + half) / max_w;
    int g = (g0 * (max_w - w) + g1 * w + half) / max_w;
    int b = (b0 * (max_w - w) + b1 * w + half) / max_w;
    return (uint8_t)(0xC0 | (r << 4) | (g << 2) | b);
}

static void build_ink_ramp(InkRamp *ramp, uint8_t surface, uint8_t ink) {
    ramp->aa[0] = surface;
    ramp->aa[1] = color_lerp(surface, ink, 1, 3);
    ramp->aa[2] = color_lerp(surface, ink, 2, 3);
    ramp->aa[3] = ink;
    ramp->dim = ramp->aa[1];
}

static void resolve_theme(const WatchTheme *src, ResolvedTheme *rt) {
    rt->chassis_bg = src->chassis_bg;
    rt->mech = src->mech;
    rt->mech_hi = color_lerp(src->mech, GColorWhiteARGB8, 1, 2);
    rt->mech_lo = color_lerp(src->mech, GColorBlackARGB8, 2, 3);

    rt->paper[0] = src->paper;
    rt->paper[1] = color_lerp(src->paper, GColorBlackARGB8, 1, 3);
    rt->paper[2] = color_lerp(src->paper, GColorBlackARGB8, 2, 3);

    int luma = ((src->paper >> 4) & 3) + ((src->paper >> 2) & 3) + (src->paper & 3);
    rt->paper_speckle = (luma >= 5)
        ? color_lerp(src->paper, GColorBlackARGB8, 1, 3)
        : color_lerp(src->paper, GColorWhiteARGB8, 1, 3);

    rt->paper_edge_hi = color_lerp(src->paper, src->mech, 1, 3);
    rt->paper_edge_lo = color_lerp(src->paper, GColorBlackARGB8, 2, 3);

    if (luma >= 3) {
        rt->plaque_hi = rt->paper[0];
        rt->plaque_base = rt->paper[1];
        rt->plaque_mid = color_lerp(rt->paper[1], GColorBlackARGB8, 1, 3);
        rt->plaque_lo = rt->paper[2];
    } else {
        rt->plaque_hi = color_lerp(src->paper, GColorWhiteARGB8, 1, 2);
        rt->plaque_base = color_lerp(src->paper, GColorWhiteARGB8, 1, 4);
        rt->plaque_mid = src->paper;
        rt->plaque_lo = GColorBlackARGB8;
    }

    rt->accent = src->accent;
    rt->accent_dim = color_lerp(src->accent, GColorBlackARGB8, 1, 3);

    for (int t = 0; t < 3; t++) {
        build_ink_ramp(&rt->hour_ink[t], rt->paper[t], src->hour_text);
        build_ink_ramp(&rt->date_ink[t], rt->paper[t], src->date_text);
    }
    build_ink_ramp(&rt->min_ink, rt->paper[0], src->minute_text);
    build_ink_ramp(&rt->plaque_ink[0], rt->plaque_base, src->minute_text);
    build_ink_ramp(&rt->plaque_ink[1], rt->plaque_mid,  src->minute_text);
    build_ink_ramp(&rt->plaque_ink[2], rt->plaque_lo,   src->minute_text);
    build_ink_ramp(&rt->tread_dim_ink, rt->paper[0],    src->tread_dim_text);
    build_ink_ramp(&rt->tread_dim_shadow_ink[0], rt->paper[1],
                   color_lerp(src->tread_dim_text, GColorBlackARGB8, 1, 3));
    build_ink_ramp(&rt->tread_dim_shadow_ink[1], rt->paper[2],
                   color_lerp(src->tread_dim_text, GColorBlackARGB8, 2, 3));
}

static const ResolvedTheme *get_resolved_theme(const WatchDisplayState *state) {
    if (!s_theme_cache_valid || memcmp(&s_cached_theme_key, &state->theme, sizeof(WatchTheme)) != 0) {
        resolve_theme(&state->theme, &s_cached_rt);
        s_cached_theme_key = state->theme;
        s_theme_cache_valid = true;
    }
    return &s_cached_rt;
}
#else
static const ResolvedTheme *get_resolved_theme(const WatchDisplayState *state) {
    (void)state;
    return &s_cached_rt;
}
#endif

// ==================== Easing Helpers ====================

static int ease_out_cubic(int t) {
    if (t <= 0) return 0;
    if (t >= 1000) return 1000;
    int inv = 1000 - t;
    int inv3 = ((inv * inv) / 1000 * inv) / 1000;
    return 1000 - inv3;
}

static int ease_in_out_quad(int t) {
    if (t <= 0) return 0;
    if (t >= 1000) return 1000;
    if (t < 500) {
        return (2 * t * t) / 1000;
    } else {
        int u = 1000 - t;
        return 1000 - (2 * u * u) / 1000;
    }
}

static int calc_unidir_offset(int steps, int pitch, int anim_p) {
    if (anim_p >= 1000 || steps <= 0) return 0;
    int total = steps * pitch;
    int overshoot = (pitch >= 40) ? 3 : 2;
    if (anim_p < 820) {
        int u = (anim_p * 1000) / 820;
        return total - ((total + overshoot) * ease_in_out_quad(u)) / 1000;
    } else {
        int u = ((anim_p - 820) * 1000) / 180;
        return -overshoot + (overshoot * ease_out_cubic(u)) / 1000;
    }
}

// ==================== Hardware-Adaptive Framebuffer Primitives ====================

#ifdef PBL_BW
static inline bool bw_tone_bit(uint8_t tone, int px, int py) {
    switch (tone) {
        case TONE_BLACK: return false;
        case TONE_DARK:  return ((px & 1) == 0 && (py & 1) == 0);
        case TONE_MID:   return (((px ^ py) & 1) == 0);
        case TONE_LIGHT: return ((px & 1) == 0 || (py & 1) == 0);
        default:         return true;
    }
}

static inline void fb_put_pixel_row(uint8_t *row, int x, int y, uint8_t tone) {
    uint8_t *b = &row[x >> 3];
    uint8_t mask = (uint8_t)(1U << (x & 7));
    if (bw_tone_bit(tone, x, y)) {
        *b |= mask;
    } else {
        *b &= (uint8_t)~mask;
    }
}

static inline void fb_put_pixel(const FbCanvas *c, int x, int y, uint8_t tone) {
    if ((unsigned)x >= SCREEN_W || (unsigned)y >= SCREEN_H) return;
    fb_put_pixel_row(c->data + y * c->stride, x, y, tone);
}

static inline void fb_fill_span(const FbCanvas *c, int y, int x0, int x1, uint8_t tone) {
    if ((unsigned)y >= SCREEN_H) return;
    if (x0 < 0) x0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (x0 >= x1) return;
    uint8_t *row = c->data + y * c->stride;
    if (tone == TONE_BLACK || tone == TONE_WHITE) {
        uint8_t fill = (tone == TONE_WHITE) ? 0xFF : 0x00;
        int b0 = x0 >> 3;
        int b1 = (x1 - 1) >> 3;
        if (b0 == b1) {
            uint8_t m = (uint8_t)((0xFFU << (x0 & 7)) & (0xFFU >> (7 - ((x1 - 1) & 7))));
            if (fill) row[b0] |= m; else row[b0] &= (uint8_t)~m;
            return;
        }
        uint8_t m0 = (uint8_t)(0xFFU << (x0 & 7));
        if (fill) row[b0] |= m0; else row[b0] &= (uint8_t)~m0;
        if (b1 > b0 + 1) {
            memset(row + b0 + 1, fill, (size_t)(b1 - b0 - 1));
        }
        uint8_t m1 = (uint8_t)(0xFFU >> (7 - ((x1 - 1) & 7)));
        if (fill) row[b1] |= m1; else row[b1] &= (uint8_t)~m1;
        return;
    }
    for (int px = x0; px < x1; px++) {
        fb_put_pixel_row(row, px, y, tone);
    }
}

static inline bool fb_clip_row_x(const FbCanvas *c, int y, int *x0, int *x1, uint8_t **out_row) {
    if ((unsigned)y >= SCREEN_H) return false;
    if (*x0 < 0) *x0 = 0;
    if (*x1 > SCREEN_W) *x1 = SCREEN_W;
    if (*x0 >= *x1) return false;
    *out_row = c->data + y * c->stride;
    return true;
}

#elif defined(PBL_ROUND)
static inline void fb_put_pixel_row(uint8_t *row, int x, int y, uint8_t argb) {
    (void)y;
    row[x] = argb;
}

static inline void fb_put_pixel(const FbCanvas *c, int x, int y, uint8_t argb) {
    if ((unsigned)y >= SCREEN_H) return;
    if (x < (int)c->min_x[y] || x > (int)c->max_x[y]) return;
    c->rows[y][x] = argb;
}

static inline void fb_fill_span(const FbCanvas *c, int y, int x0, int x1, uint8_t argb) {
    if ((unsigned)y >= SCREEN_H) return;
    int rx0 = (int)c->min_x[y];
    int rx1 = (int)c->max_x[y] + 1;
    if (x0 < rx0) x0 = rx0;
    if (x1 > rx1) x1 = rx1;
    if (x0 >= x1) return;
    memset(c->rows[y] + x0, argb, (size_t)(x1 - x0));
}

static inline bool fb_clip_row_x(const FbCanvas *c, int y, int *x0, int *x1, uint8_t **out_row) {
    if ((unsigned)y >= SCREEN_H) return false;
    int rx0 = (int)c->min_x[y];
    int rx1 = (int)c->max_x[y] + 1;
    if (*x0 < rx0) *x0 = rx0;
    if (*x1 > rx1) *x1 = rx1;
    if (*x0 >= *x1) return false;
    *out_row = c->rows[y];
    return true;
}

#else
static inline void fb_put_pixel_row(uint8_t *row, int x, int y, uint8_t argb) {
    (void)y;
    row[x] = argb;
}

static inline void fb_put_pixel(const FbCanvas *c, int x, int y, uint8_t argb) {
    if ((unsigned)x >= SCREEN_W || (unsigned)y >= SCREEN_H) return;
    c->data[y * c->stride + x] = argb;
}

static inline void fb_fill_span(const FbCanvas *c, int y, int x0, int x1, uint8_t argb) {
    if ((unsigned)y >= SCREEN_H) return;
    if (x0 < 0) x0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (x0 >= x1) return;
    memset(c->data + y * c->stride + x0, argb, (size_t)(x1 - x0));
}

static inline bool fb_clip_row_x(const FbCanvas *c, int y, int *x0, int *x1, uint8_t **out_row) {
    if ((unsigned)y >= SCREEN_H) return false;
    if (*x0 < 0) *x0 = 0;
    if (*x1 > SCREEN_W) *x1 = SCREEN_W;
    if (*x0 >= *x1) return false;
    *out_row = c->data + y * c->stride;
    return true;
}
#endif

static void fb_fill_rect(const FbCanvas *c, int x, int y, int w, int h, uint8_t tone) {
    int y0 = y < 0 ? 0 : y;
    int y1 = (y + h) > SCREEN_H ? SCREEN_H : (y + h);
    int x0 = x < 0 ? 0 : x;
    int x1 = (x + w) > SCREEN_W ? SCREEN_W : (x + w);
    if (x0 >= x1 || y0 >= y1) return;
#if defined(PBL_COLOR) && !defined(PBL_ROUND)
    if (x0 == 0 && x1 == SCREEN_W && c->stride == SCREEN_W) {
        memset(&c->data[y0 * c->stride], tone, (size_t)((y1 - y0) * c->stride));
        return;
    }
#endif
    for (int py = y0; py < y1; py++) {
        fb_fill_span(c, py, x0, x1, tone);
    }
}

static void draw_washi_rect(const FbCanvas *c, const ResolvedTheme *rt,
                            int x, int y, int w, int h, int tier) {
    int y0 = y < 0 ? 0 : y;
    int y1 = (y + h) > SCREEN_H ? SCREEN_H : (y + h);
    int x0 = x < 0 ? 0 : x;
    int x1 = (x + w) > SCREEN_W ? SCREEN_W : (x + w);
    if (x0 >= x1 || y0 >= y1) return;

    uint8_t base = rt->paper[tier];
    for (int py = y0; py < y1; py++) {
        fb_fill_span(c, py, x0, x1, base);
    }
#ifdef PBL_COLOR
    if (tier != 0 || rt->paper_speckle == base) return;
    uint8_t speckle = rt->paper_speckle;
    for (int py = y0; py < y1; py++) {
        int rx0 = x0, rx1 = x1;
        uint8_t *row;
        if (!fb_clip_row_x(c, py, &rx0, &rx1, &row)) continue;
        int y_term = py * 139;
        for (int px = rx0; px < rx1; px++) {
            if (((px * 73 + y_term + (px ^ py) * 19) & 63) == 0) {
                row[px] = speckle;
            }
        }
    }
#endif
}

// ==================== Mechanical Movement Primitives ====================

static void draw_brushed_chassis_bg(const FbCanvas *c, const ResolvedTheme *rt, bool reverse) {
    fb_fill_rect(c, 0, 0, SCREEN_W, SCREEN_H, rt->chassis_bg);

#ifdef PBL_BW
    // Sparse crisp diagonal white brushing ticks on black background (1/16 pitch)
    for (int py = 2; py < SCREEN_H - 2; py += 2) {
        int rem = reverse ? (py & 15) : ((-py) & 15);
        int px_start = 2 + ((rem - 2) & 15);
        uint8_t *row = c->data + py * c->stride;
        for (int px = px_start; px < SCREEN_W - 2; px += 16) {
            fb_put_pixel_row(row, px, py, TONE_WHITE);
        }
    }
#else
    uint8_t stripe = rt->mech;
    if (stripe == rt->chassis_bg) return;

    for (int py = 2; py < SCREEN_H - 2; py++) {
        int x0 = 2, x1 = SCREEN_W - 2;
        uint8_t *row;
        if (!fb_clip_row_x(c, py, &x0, &x1, &row)) continue;
        int rem = reverse ? (py & 7) : ((-py) & 7);
        int px_start = 2 + ((rem - 2) & 7);
        if (px_start < x0) {
            px_start += ((x0 - px_start + 7) & ~7);
        }
        for (int px = px_start; px < x1; px += 8) {
            row[px] = stripe;
        }
    }
#endif
}

static void draw_bearing_bracket(const FbCanvas *c, const ResolvedTheme *rt,
                                 int x, int cy, bool open_right) {
#ifdef PBL_BW
    int bx = open_right ? x : (x - 3);
    fb_fill_rect(c, bx, cy - 4, 4, 9, rt->mech);
    fb_fill_rect(c, bx, cy - 4, 4, 1, rt->mech_hi);
    fb_fill_rect(c, bx, cy + 4, 4, 1, rt->mech_lo);
    if (open_right) {
        fb_fill_rect(c, bx, cy - 4, 1, 9, rt->mech_hi);
        fb_fill_rect(c, bx + 2, cy - 1, 2, 3, TONE_BLACK);
    } else {
        fb_fill_rect(c, bx + 3, cy - 4, 1, 9, rt->mech_lo);
        fb_fill_rect(c, bx, cy - 1, 2, 3, TONE_BLACK);
    }
#else
    int bx = open_right ? x : (x - 4);
    fb_fill_rect(c, bx, cy - 5, 5, 11, rt->mech);
    fb_fill_rect(c, bx, cy - 5, 5, 1, rt->mech_hi);
    fb_fill_rect(c, bx, cy + 5, 5, 1, rt->mech_lo);
    if (open_right) {
        fb_fill_rect(c, bx, cy - 5, 1, 11, rt->mech_hi);
        fb_fill_rect(c, bx + 2, cy - 2, 3, 5, rt->mech_lo);
    } else {
        fb_fill_rect(c, bx + 4, cy - 5, 1, 11, rt->mech_lo);
        fb_fill_rect(c, bx, cy - 2, 3, 5, rt->mech_lo);
    }
    fb_put_pixel(c, bx + 2, cy - 3, rt->mech_hi);
    fb_put_pixel(c, bx + 2, cy + 3, rt->mech_hi);
#endif
}

static void draw_case_bezel(const FbCanvas *c, const ResolvedTheme *rt) {
#if defined(PBL_ROUND)
    // Circular beveled watch bezel with 12 radial hour ticks & 4 cardinal jewels
    for (int py = 0; py < SCREEN_H; py++) {
        int dy = py - ROUND_CY;
        int dy2 = dy * dy;
        int x0 = 0, x1 = SCREEN_W;
        uint8_t *row;
        if (!fb_clip_row_x(c, py, &x0, &x1, &row)) continue;
        if (dy2 >= 125 * 125) {
            for (int px = x0; px < x1; px++) {
                int dx = px - ROUND_CX;
                int d2 = dx * dx + dy2;
                if (d2 < 126 * 126) {
                    row[px] = GColorBlackARGB8;
                } else if (d2 < 128 * 128) {
                    row[px] = rt->mech;
                } else {
                    row[px] = (dx + dy < 0) ? rt->mech_hi : rt->mech_lo;
                }
            }
        } else {
            for (int px = x0; px < x1; px++) {
                int dx = px - ROUND_CX;
                int d2 = dx * dx + dy2;
                if (d2 < 125 * 125) break;
                if (d2 < 126 * 126) {
                    row[px] = GColorBlackARGB8;
                } else if (d2 < 128 * 128) {
                    row[px] = rt->mech;
                } else {
                    row[px] = (dx + dy < 0) ? rt->mech_hi : rt->mech_lo;
                }
            }
            for (int px = x1 - 1; px >= x0; px--) {
                int dx = px - ROUND_CX;
                int d2 = dx * dx + dy2;
                if (d2 < 125 * 125) break;
                if (d2 < 126 * 126) {
                    row[px] = GColorBlackARGB8;
                } else if (d2 < 128 * 128) {
                    row[px] = rt->mech;
                } else {
                    row[px] = (dx + dy < 0) ? rt->mech_hi : rt->mech_lo;
                }
            }
        }
    }
    for (int h = 0; h < 12; h++) {
        int32_t ang = (h * TRIG_MAX_ANGLE) / 12;
        int32_t cs = cos_lookup(ang);
        int32_t sn = sin_lookup(ang);
        bool cardinal = (h % 3 == 0);
        int r_start = cardinal ? 120 : 121;
        int r_end = 124;
        for (int r = r_start; r <= r_end; r++) {
            int px = ROUND_CX + (r * sn) / TRIG_MAX_RATIO;
            int py = ROUND_CY - (r * cs) / TRIG_MAX_RATIO;
            if (cardinal && r >= 121 && r <= 123) {
                fb_put_pixel(c, px, py, rt->accent);
                fb_put_pixel(c, px - 1, py, rt->accent_dim);
                fb_put_pixel(c, px + 1, py, rt->accent_dim);
                fb_put_pixel(c, px, py - 1, rt->accent_dim);
                fb_put_pixel(c, px, py + 1, rt->accent_dim);
            } else {
                fb_put_pixel(c, px, py, rt->mech_hi);
            }
        }
    }
#elif defined(PBL_BW)
    // Crisp 1px white outer frame + 4 corner rivets
    fb_fill_rect(c, 0, 0, SCREEN_W, 1, TONE_WHITE);
    fb_fill_rect(c, 0, 0, 1, SCREEN_H, TONE_WHITE);
    fb_fill_rect(c, 0, SCREEN_H - 1, SCREEN_W, 1, TONE_WHITE);
    fb_fill_rect(c, SCREEN_W - 1, 0, 1, SCREEN_H, TONE_WHITE);
    fb_put_pixel(c, 1, 1, TONE_BLACK);
    fb_put_pixel(c, SCREEN_W - 2, 1, TONE_BLACK);
    fb_put_pixel(c, 1, SCREEN_H - 2, TONE_BLACK);
    fb_put_pixel(c, SCREEN_W - 2, SCREEN_H - 2, TONE_BLACK);
    fb_put_pixel(c, 2, 2, TONE_WHITE);
    fb_put_pixel(c, SCREEN_W - 3, 2, TONE_WHITE);
    fb_put_pixel(c, 2, SCREEN_H - 3, TONE_WHITE);
    fb_put_pixel(c, SCREEN_W - 3, SCREEN_H - 3, TONE_WHITE);
#else
    // Original Emery 200x228 beveled bezel
    fb_fill_rect(c, 0, 0, SCREEN_W, 1, rt->mech_hi);
    fb_fill_rect(c, 0, 0, 1, SCREEN_H, rt->mech_hi);
    fb_fill_rect(c, 0, SCREEN_H - 1, SCREEN_W, 1, rt->mech_lo);
    fb_fill_rect(c, SCREEN_W - 1, 0, 1, SCREEN_H, rt->mech_lo);

    fb_fill_rect(c, 1, 1, SCREEN_W - 2, 1, rt->mech);
    fb_fill_rect(c, 1, 1, 1, SCREEN_H - 2, rt->mech);
    fb_fill_rect(c, 1, SCREEN_H - 2, SCREEN_W - 2, 1, rt->mech);
    fb_fill_rect(c, SCREEN_W - 2, 1, 1, SCREEN_H - 2, rt->mech);

    fb_put_pixel(c, 2, 2, rt->mech_hi);
    fb_put_pixel(c, SCREEN_W - 3, 2, rt->mech_hi);
    fb_put_pixel(c, 2, SCREEN_H - 3, rt->mech_hi);
    fb_put_pixel(c, SCREEN_W - 3, SCREEN_H - 3, rt->mech_hi);
#endif
}

static void draw_screw(const FbCanvas *c, const ResolvedTheme *rt, int cx, int cy) {
#if MIN_SCREW_SMALL
    // Compact 3x3 cross screw for 144x168 monochrome
    fb_put_pixel(c, cx - 1, cy,     TONE_WHITE);
    fb_put_pixel(c, cx,     cy - 1, TONE_WHITE);
    fb_put_pixel(c, cx,     cy,     TONE_BLACK);
    fb_put_pixel(c, cx + 1, cy,     TONE_WHITE);
    fb_put_pixel(c, cx,     cy + 1, TONE_WHITE);
    fb_put_pixel(c, cx - 1, cy - 1, TONE_BLACK);
    fb_put_pixel(c, cx + 1, cy + 1, TONE_BLACK);
    (void)rt;
#else
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > 5) continue;
            uint8_t col;
            if (dx == dy) {
                col = rt->mech_lo;
            } else if (d2 <= 2) {
                col = rt->mech_hi;
            } else {
                col = rt->mech;
            }
            fb_put_pixel(c, cx + dx, cy + dy, col);
        }
    }
#endif
}

static void draw_gear(const FbCanvas *c, const ResolvedTheme *rt,
                      int cx, int cy, int r_outer, int r_inner, int num_teeth,
                      int32_t angle_offset, bool jewel_hub) {
    int r_rim = r_inner - (r_inner >= 8 ? 3 : 2);
    int r_hub = (r_inner / 3) + 1;
    int r_pinion = r_hub + 2;
    int r_outer2 = r_outer * r_outer;
    int r_inner2 = r_inner * r_inner;
    int r_inner_m1_2 = (r_inner - 1) * (r_inner - 1);
    int r_rim2 = r_rim * r_rim;
    int r_rim_p1_2 = (r_rim + 1) * (r_rim + 1);
    int r_hub2 = r_hub * r_hub;
    int r_pinion2 = r_pinion * r_pinion;
    bool has_pinion = (r_inner >= 11);

    int y0 = cy - r_outer;
    int y1 = cy + r_outer;
    if (y0 < 0) y0 = 0;
    if (y1 >= SCREEN_H) y1 = SCREEN_H - 1;

    bool use_lut = (r_outer <= GEAR_LUT_MAX_R);

    for (int py = y0; py <= y1; py++) {
        int dy = py - cy;
        int dy2 = dy * dy;
        int rem = r_outer2 - dy2;
        if (rem < 0) continue;
        int x_span = r_outer;
        while (x_span * x_span > rem) x_span--;
        int rx0 = cx - x_span;
        int rx1 = cx + x_span + 1;
        uint8_t *row;
        if (!fb_clip_row_x(c, py, &rx0, &rx1, &row)) continue;

        const uint16_t *lut_row = use_lut ? s_gear_atan2_lut[dy + GEAR_LUT_MAX_R] : NULL;

        for (int px = rx0; px < rx1; px++) {
            int dx = px - cx;
            int d2 = dx * dx + dy2;

            if (d2 <= (jewel_hub ? 2 : 0) && jewel_hub) {
#ifdef PBL_BW
                fb_put_pixel_row(row, px, py, (d2 == 0) ? TONE_WHITE : TONE_BLACK);
#else
                row[px] = (d2 <= 1) ? rt->accent : rt->accent_dim;
#endif
                continue;
            }
#ifndef PBL_BW
            if (d2 <= 3 && jewel_hub) {
                row[px] = (d2 <= 1) ? rt->accent : rt->accent_dim;
                continue;
            }
#endif
            if (d2 <= r_hub2) {
                uint8_t col = (dx + dy < 0 && d2 > r_hub2 - 4) ? rt->mech_hi :
                              (d2 <= r_hub2 - 3) ? rt->mech : rt->mech_lo;
                fb_put_pixel_row(row, px, py, col);
                continue;
            }

            int32_t base_ang = lut_row
                ? (int32_t)lut_row[dx + GEAR_LUT_MAX_R]
                : atan2_lookup((int16_t)dy, (int16_t)dx);
            int32_t ang = (base_ang + angle_offset) & 0xFFFF;

            if (has_pinion && d2 <= r_pinion2) {
                uint32_t pin = (((uint32_t)ang << 3)) >> 15;
                fb_put_pixel_row(row, px, py, ((pin & 1U) == 0U) ? rt->mech_hi : rt->mech_lo);
                continue;
            }

            if (d2 <= r_rim2) {
                uint32_t frac = ((uint32_t)ang * 5U) & 0xFFFFU;
                if (frac < 14000U || frac > 51535U) {
                    fb_put_pixel_row(row, px, py, (dx + dy < 0) ? rt->mech_hi : rt->mech);
                }
            } else if (d2 <= r_inner2) {
#ifdef PBL_BW
                if (d2 >= r_inner_m1_2) {
                    fb_put_pixel_row(row, px, py, TONE_WHITE);
                } else if (d2 <= r_rim_p1_2) {
                    fb_put_pixel_row(row, px, py, TONE_BLACK);
                } else {
                    fb_put_pixel_row(row, px, py, TONE_MID);
                }
#else
                if (dx + dy < -2 && d2 >= r_inner_m1_2) {
                    row[px] = rt->mech_hi;
                } else if (dx + dy > 2 && d2 <= r_rim_p1_2) {
                    row[px] = rt->mech_lo;
                } else {
                    row[px] = rt->mech;
                }
#endif
            } else {
                uint32_t tooth = (((uint32_t)ang * (uint32_t)num_teeth) >> 15) & 1U;
                if (tooth == 0U) {
                    fb_put_pixel_row(row, px, py, (dx + dy < 0) ? rt->mech_hi : rt->mech);
                }
            }
        }
    }
}

static void draw_cylindrical_roller(const FbCanvas *c, const ResolvedTheme *rt,
                                    int x, int y, int w, int h) {
    fb_fill_rect(c, x - 2, y + (h > 2 ? 1 : 0), 2, 1, rt->mech_hi);
    fb_fill_rect(c, x + w, y + (h > 2 ? 1 : 0), 2, 1, rt->mech_hi);

    fb_fill_rect(c, x, y, w, 1, rt->mech_hi);
    if (h > 2) {
        fb_fill_rect(c, x, y + 1, w, h - 2, rt->mech);
    }
    fb_fill_rect(c, x, y + h - 1, w, 1, rt->mech_lo);

    fb_fill_rect(c, x + 1, y, 2, h, rt->mech);
    fb_fill_rect(c, x + w - 3, y, 2, h, rt->mech);
}

static void draw_drive_axle(const FbCanvas *c, const ResolvedTheme *rt,
                            int x0, int x1, int y_center) {
    int w = x1 - x0;
    fb_fill_rect(c, x0, y_center - 1, w, 1, rt->mech_hi);
    fb_fill_rect(c, x0, y_center,     w, 1, rt->mech);
    fb_fill_rect(c, x0, y_center + 1, w, 1, rt->mech_lo);
}

static void draw_skeleton_bridge(const FbCanvas *c, const ResolvedTheme *rt,
                                 int x, int y, int w, int h) {
    fb_fill_rect(c, x, y, w, h, rt->mech);
    fb_fill_rect(c, x, y, w, 1, rt->mech_hi);
    fb_fill_rect(c, x, y + h - 1, w, 1, rt->mech_lo);
}

#if defined(PBL_PLATFORM_GABBRO)
static void draw_jewel_pivot(const FbCanvas *c, const ResolvedTheme *rt,
                             int cx, int cy, int r_collar) {
    int r2 = r_collar * r_collar;
    for (int dy = -r_collar; dy <= r_collar; dy++) {
        for (int dx = -r_collar; dx <= r_collar; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > r2) continue;
            uint8_t col;
            if (d2 <= 1) {
                col = rt->accent;
            } else if (d2 <= 3) {
                col = rt->accent_dim;
            } else if (d2 == r2 || dx + dy >= r_collar) {
                col = rt->mech_lo;
            } else if (dx + dy < 0) {
                col = rt->mech_hi;
            } else {
                col = rt->mech;
            }
            fb_put_pixel(c, cx + dx, cy + dy, col);
        }
    }
}

static void draw_case_clamp(const FbCanvas *c, const ResolvedTheme *rt,
                            int cx, int cy) {
    // Beveled 9x9 octagonal mounting lug bolted to the case rim
    for (int dy = -4; dy <= 4; dy++) {
        for (int dx = -4; dx <= 4; dx++) {
            int adx = dx < 0 ? -dx : dx;
            int ady = dy < 0 ? -dy : dy;
            if (adx + ady > 6) continue;
            bool edge = (adx == 4 || ady == 4 || adx + ady == 6);
            uint8_t col;
            if (edge) {
                col = (dx + dy < 0) ? rt->mech_hi : GColorBlackARGB8;
            } else if (dx + dy < -2) {
                col = rt->mech_hi;
            } else if (dx + dy > 2) {
                col = rt->mech_lo;
            } else {
                col = rt->mech;
            }
            fb_put_pixel(c, cx + dx, cy + dy, col);
        }
    }
    draw_screw(c, rt, cx, cy);
}

static void draw_arc_bridge(const FbCanvas *c, const ResolvedTheme *rt,
                            int r_in, int r_out,
                            int x_min, int x_max, int y_min, int y_max,
                            int slot_mod) {
    int r_in2 = r_in * r_in;
    int r_out2 = r_out * r_out;
    int r_in_b2 = (r_in + 1) * (r_in + 1);
    int r_out_b2 = (r_out - 1) * (r_out - 1);
    int r_mid_in = r_in + 3;
    int r_mid_out = r_out - 3;
    int r_mid_in2 = r_mid_in * r_mid_in;
    int r_mid_out2 = r_mid_out * r_mid_out;

    if (y_min < 0) y_min = 0;
    if (y_max >= SCREEN_H) y_max = SCREEN_H - 1;
    if (x_min < 0) x_min = 0;
    if (x_max >= SCREEN_W) x_max = SCREEN_W - 1;

    // Select axis roughly tangent to the arc for clean, distinct lightening pockets
    bool horiz = (x_max - x_min) >= (y_max - y_min);

    for (int py = y_min; py <= y_max; py++) {
        int dy = py - ROUND_CY;
        int dy2 = dy * dy;
        if (dy2 > r_out2) continue;
        int rx0 = x_min, rx1 = x_max + 1;
        uint8_t *row;
        if (!fb_clip_row_x(c, py, &rx0, &rx1, &row)) continue;

        int phase = 0;
        if (slot_mod > 0) {
            phase = horiz ? (rx0 % slot_mod) : (py % slot_mod);
        }
        int slot_end = slot_mod - 4;

        for (int px = rx0; px < rx1; px++) {
            int cur_phase = phase;
            if (slot_mod > 0 && horiz) {
                if (++phase == slot_mod) phase = 0;
            }
            int dx = px - ROUND_CX;
            int d2 = dx * dx + dy2;
            if (d2 < r_in2 || d2 > r_out2) continue;
            if (d2 >= r_out_b2) {
                row[px] = (dx + dy < 0) ? rt->mech_hi : GColorBlackARGB8;
            } else if (d2 <= r_in_b2) {
                row[px] = (dx + dy < 0) ? GColorBlackARGB8 : rt->mech_hi;
            } else if (slot_mod > 0 && d2 >= r_mid_in2 && d2 <= r_mid_out2) {
                if (cur_phase >= 4 && cur_phase < slot_end) {
                    row[px] = (cur_phase == 4) ? rt->mech_lo : GColorBlackARGB8;
                } else {
                    row[px] = (dx + dy < 0) ? rt->mech_hi : rt->mech;
                }
            } else {
                row[px] = (dx + dy < 0) ? rt->mech_hi : rt->mech;
            }
        }
    }
}

static void draw_linkage_rod(const FbCanvas *c, const ResolvedTheme *rt,
                             int x0, int y0, int x1, int y1,
                             int half_w, bool jewel0, bool jewel1) {
    int32_t dx = x1 - x0;
    int32_t dy = y1 - y0;
    int32_t len2 = dx * dx + dy * dy;
    if (len2 == 0) return;

    int pad = half_w + 3;
    int bx0 = (x0 < x1 ? x0 : x1) - pad;
    int bx1 = (x0 > x1 ? x0 : x1) + pad;
    int by0 = (y0 < y1 ? y0 : y1) - pad;
    int by1 = (y0 > y1 ? y0 : y1) + pad;
    if (by0 < 0) by0 = 0;
    if (by1 >= SCREEN_H) by1 = SCREEN_H - 1;
    if (bx0 < 0) bx0 = 0;
    if (bx1 >= SCREEN_W) bx1 = SCREEN_W - 1;

    // Integer squared thresholds (inner body, highlight core, dark outer border)
    int32_t hw_in = (int32_t)half_w * half_w;
    int32_t hw_out = (int32_t)(half_w + 1) * (half_w + 1);
    int32_t hw_in_len2 = hw_in * len2;
    int32_t hw_out_len2 = hw_out * len2;
    int32_t hw_m1_len2 = (int32_t)(half_w - 1) * (half_w - 1) * len2;
    int32_t len_approx = 1;
    while (len_approx * len_approx < len2) len_approx++;
    int32_t len_div3 = len_approx / 3;
    int32_t cross_lim = (int32_t)(half_w + 1) * len_approx;
    // Unit-ish normal pointing upper-left for bevel highlight
    int32_t nx = -dy, ny = dx;
    if (nx + ny > 0) { nx = -nx; ny = -ny; }

    for (int py = by0; py <= by1; py++) {
        int rx0 = bx0, rx1 = bx1 + 1;
        uint8_t *row;
        if (!fb_clip_row_x(c, py, &rx0, &rx1, &row)) continue;
        int32_t vy = py - y0;
        int32_t vx0 = rx0 - x0;
        int32_t proj = vx0 * dx + vy * dy;
        int32_t cross = vx0 * dy - vy * dx;
        int32_t side = vx0 * nx + vy * ny;
        int32_t vy2 = vy * vy;
        int32_t ey1 = py - y1;
        int32_t ey1_2 = ey1 * ey1;

        for (int px = rx0; px < rx1; px++, proj += dx, cross += dy, side += nx) {
            if (proj <= 0) {
                int32_t ex = px - x0;
                int32_t d2 = ex * ex + vy2;
                if (d2 <= hw_in) {
                    row[px] = rt->mech;
                } else if (d2 <= hw_out) {
                    row[px] = GColorBlackARGB8;
                }
            } else if (proj >= len2) {
                int32_t ex = px - x1;
                int32_t d2 = ex * ex + ey1_2;
                if (d2 <= hw_in) {
                    row[px] = rt->mech;
                } else if (d2 <= hw_out) {
                    row[px] = GColorBlackARGB8;
                }
            } else {
                // Perpendicular distance squared * len2 = cross^2
                if (cross > cross_lim || cross < -cross_lim) continue;
                int32_t cross2 = cross * cross;
                if (cross2 > hw_out_len2) continue;
                if (cross2 > hw_in_len2) {
                    row[px] = GColorBlackARGB8;
                } else if (cross2 >= hw_m1_len2 && half_w >= 2) {
                    row[px] = (side >= 0) ? rt->mech_hi : rt->mech_lo;
                } else {
                    row[px] = (side > len_div3) ? rt->mech_hi : rt->mech;
                }
            }
        }
    }

    int r_end = half_w + 2;
    if (jewel0) {
        draw_jewel_pivot(c, rt, x0, y0, r_end);
    } else {
        draw_screw(c, rt, x0, y0);
    }
    if (jewel1) {
        draw_jewel_pivot(c, rt, x1, y1, r_end);
    } else {
        draw_screw(c, rt, x1, y1);
    }
}

static void draw_guide_slot(const FbCanvas *c, const ResolvedTheme *rt,
                            int x0, int y0, int x1, int y1) {
    // Subtle recessed cam guide track showing the detent pivot's travel path
    for (int s = 0; s <= 4; s++) {
        int px = x0 + ((x1 - x0) * s + 2) / 4;
        int py = y0 + ((y1 - y0) * s + 2) / 4;
        fb_fill_rect(c, px - 1, py - 1, 3, 3, rt->mech_lo);
        fb_put_pixel(c, px, py, GColorBlackARGB8);
    }
}

static int anim_trapezoid(int p) {
    if (p <= 0 || p >= 1000) return 0;
    if (p < 180) return (p * 1000) / 180;
    if (p > 820) return ((1000 - p) * 1000) / 180;
    return 1000;
}

static int compute_linkage_engage(const WatchDisplayState *state) {
    int e = 0;
    int v;
    v = anim_trapezoid(state->hour_anim_p); if (v > e) e = v;
    v = anim_trapezoid(state->week_anim_p); if (v > e) e = v;
    v = anim_trapezoid(state->date_anim_p); if (v > e) e = v;
    for (int i = 0; i < 4; i++) {
        v = anim_trapezoid(state->min_anim_p[i]);
        if (v > e) e = v;
    }
    return e;
}
#endif

// ==================== Unified Skeletonized Chassis ====================

static int32_t compute_gear_rot(const WatchDisplayState *state) {
    int32_t gear_rot = 0;
    for (int i = 0; i < 3; i++) {
        if (state->min_anim_p[i] < 1000) {
            int steps = render_min_belt_steps(i, state->prev_min_slots[i], state->min_slots[i],
                                              state->min_uppercase, state->jp_daiji,
                                              state->use_nian_sa, state->min_pad_zero,
                                              state->use_arabic, state->min_zheng_ban);
            if (steps > 0) {
                gear_rot += (state->min_anim_p[i] * 5460 * steps) / 1000;
            }
        }
    }
    if (state->min_anim_p[3] < 1000) {
        int psteps = render_plaque_steps(state->prev_plaque_face, state->plaque_face);
        if (psteps > 0) {
            gear_rot += (state->min_anim_p[3] * 5460 * psteps) / 1000;
        }
    }
    if (state->hour_anim_p < 1000) {
        gear_rot += (state->hour_anim_p * 8192) / 1000;
    }
    if (state->week_anim_p < 1000) {
        int wsteps = render_week_belt_steps(state->prev_week[1], state->week[1],
                                            state->weekday_style, state->jp_daiji);
        if (wsteps > 0) {
            gear_rot += (state->week_anim_p * 5460 * wsteps) / 1000;
        }
    }
    if (state->date_anim_p < 1000) {
        gear_rot += (state->date_anim_p * 5460) / 1000;
    }
    return gear_rot;
}

static void draw_mechanical_chassis(const FbCanvas *c,
                                    const WatchDisplayState *state,
                                    const ResolvedTheme *rt) {
    bool rev = state->min_slope_reverse;
    draw_brushed_chassis_bg(c, rt, rev);
    int32_t gear_rot = compute_gear_rot(state);

#if defined(PBL_BW)
    // Compact 144x168 monochrome skeleton bridges
    draw_skeleton_bridge(c, rt, 3, 53, 138, 4);
    draw_skeleton_bridge(c, rt, 2, 129, 140, 4);
    draw_skeleton_bridge(c, rt, 109, 5, 4, 128);

    // Side L-brackets mirrored to belt slope
    if (!rev) {
        draw_skeleton_bridge(c, rt, 2, 114, 12, 3);
        draw_skeleton_bridge(c, rt, 2, 86, 3, 44);
        draw_skeleton_bridge(c, rt, 130, 72, 12, 3);
        draw_skeleton_bridge(c, rt, 139, 57, 3, 40);
    } else {
        draw_skeleton_bridge(c, rt, 2, 72, 12, 3);
        draw_skeleton_bridge(c, rt, 2, 57, 3, 40);
        draw_skeleton_bridge(c, rt, 130, 114, 12, 3);
        draw_skeleton_bridge(c, rt, 139, 86, 3, 44);
    }

    // Compact meshing gears with crisp white jewel centers
    draw_gear(c, rt, 15, 55, 11, 8, 10, gear_rot, true);
    draw_gear(c, rt, 52, 54, 9, 6, 8, -gear_rot + 1800, false);
    draw_gear(c, rt, 111, 53, 11, 8, 10, gear_rot + 900, true);
    draw_gear(c, rt, 39, 93, 11, 8, 10, -gear_rot, false);
    draw_gear(c, rt, 71, 93, 12, 9, 12, gear_rot + 1200, true);
    draw_gear(c, rt, 103, 93, 11, 8, 10, -gear_rot + 600, false);
    draw_gear(c, rt, 12, 131, 10, 7, 10, gear_rot + 400, true);
    draw_gear(c, rt, 131, 131, 10, 7, 10, -gear_rot, true);

    // Horizontal drive axles + compact saddles
    draw_drive_axle(c, rt, 1, 112, HOUR_SHAFT_Y);
    draw_drive_axle(c, rt, 1, 143, DATE_SHAFT_Y);
    draw_bearing_bracket(c, rt, 1, HOUR_SHAFT_Y, true);
    draw_bearing_bracket(c, rt, 112, HOUR_SHAFT_Y, false);
    draw_bearing_bracket(c, rt, 1, DATE_SHAFT_Y, true);
    draw_bearing_bracket(c, rt, 142, DATE_SHAFT_Y, false);

    draw_screw(c, rt, 111, 55);
    draw_screw(c, rt, 111, 131);

#elif defined(PBL_PLATFORM_GABBRO)
    // Round 260x260 skeletonized movement with perimeter C-flanges, arched bridges & crank linkages
    // 1. Perimeter C-flanges hugging the circular case (notched around 9/3 o'clock cardinal jewels)
    draw_arc_bridge(c, rt, 113, 121, 8, 46, 48, 124, 20);
    draw_arc_bridge(c, rt, 113, 121, 8, 46, 136, 212, 20);
    draw_arc_bridge(c, rt, 113, 121, 214, 252, 48, 124, 20);
    draw_arc_bridge(c, rt, 113, 121, 214, 252, 136, 212, 20);

    // 2. Full-span structural cross-bridges & vertical spine
    draw_skeleton_bridge(c, rt, 12, 92, 236, 5);
    draw_skeleton_bridge(c, rt, 14, 176, 232, 5);
    draw_skeleton_bridge(c, rt, 177, 33, 5, 145);

    // Fine machined graduation marks along upper & lower bridges
    for (int gx = 46; gx < 174; gx += 12) {
        fb_fill_rect(c, gx, 94, 1, 2, rt->mech_lo);
    }
    for (int gx = 44; gx < 216; gx += 12) {
        fb_fill_rect(c, gx, 178, 1, 2, rt->mech_lo);
    }

    // Twin diagonal tension struts behind slanted minute treads
    for (int y = 97; y < 176; y++) {
        int x_s1 = 68 + ((y - 97) * 18) / 79;
        int x_s2 = 172 - ((y - 97) * 18) / 79;
        if (rev) {
            x_s1 = SCREEN_W - 4 - x_s1;
            x_s2 = SCREEN_W - 4 - x_s2;
        }
        fb_fill_rect(c, x_s1, y, 4, 1, rt->mech);
        fb_fill_rect(c, x_s2, y, 4, 1, rt->mech);
    }

    // 3. Meshing gear train (drawn beneath arched bridges & linkages)
    // Top crown gear train + outer transfer pinions
    draw_gear(c, rt, 130, 21, 15, 11, 14, gear_rot + 500, true);
    draw_gear(c, rt, 101, 25, 11, 8, 10, -gear_rot + 1400, false);
    draw_gear(c, rt, 159, 25, 11, 8, 10, -gear_rot + 800, false);
    draw_gear(c, rt, 74, 31, 9, 6, 8, gear_rot + 900, false);
    draw_gear(c, rt, 186, 31, 9, 6, 8, gear_rot + 300, false);

    // Bottom date-cam gear train + outer transfer pinions
    draw_gear(c, rt, 130, 239, 15, 11, 14, -gear_rot + 300, true);
    draw_gear(c, rt, 101, 235, 11, 8, 10, gear_rot + 1100, false);
    draw_gear(c, rt, 159, 235, 11, 8, 10, gear_rot + 700, false);
    draw_gear(c, rt, 74, 229, 9, 6, 8, -gear_rot + 400, false);
    draw_gear(c, rt, 186, 229, 9, 6, 8, -gear_rot + 1000, false);

    // Flank, seam & equator meshing train
    draw_gear(c, rt, 27, 94, 13, 9, 12, gear_rot, true);
    draw_gear(c, rt, 233, 94, 13, 9, 12, -gear_rot + 600, true);
    draw_gear(c, rt, 80, 94, 12, 9, 10, -gear_rot + 1800, false);
    draw_gear(c, rt, 136, 94, 11, 8, 10, gear_rot + 600, false);
    draw_gear(c, rt, 180, 92, 14, 10, 12, gear_rot + 900, true);

    draw_gear(c, rt, 78, 136, 15, 11, 12, -gear_rot, false);
    draw_gear(c, rt, 130, 136, 17, 13, 14, gear_rot + 1200, true);
    draw_gear(c, rt, 182, 136, 15, 11, 12, -gear_rot + 600, false);

    draw_gear(c, rt, 27, 178, 13, 9, 12, gear_rot + 400, true);
    draw_gear(c, rt, 88, 178, 10, 7, 10, -gear_rot + 900, false);
    draw_gear(c, rt, 166, 178, 10, 7, 10, gear_rot + 300, false);
    draw_gear(c, rt, 233, 178, 13, 9, 12, -gear_rot, true);

    // 4. Arched skeletonized top & bottom bridges physically securing the crown/cam trains
    draw_arc_bridge(c, rt, 104, 112, 62, 198, 14, 39, 22);
    draw_skeleton_bridge(c, rt, 124, 24, 4, 15);
    draw_skeleton_bridge(c, rt, 132, 24, 4, 15);
    draw_jewel_pivot(c, rt, 101, 25, 4);
    draw_jewel_pivot(c, rt, 130, 21, 5);
    draw_jewel_pivot(c, rt, 159, 25, 4);
    draw_screw(c, rt, 66, 32);
    draw_screw(c, rt, 194, 32);

    draw_arc_bridge(c, rt, 104, 112, 62, 198, 221, 246, 22);
    draw_skeleton_bridge(c, rt, 124, 216, 4, 20);
    draw_skeleton_bridge(c, rt, 132, 216, 4, 20);
    draw_jewel_pivot(c, rt, 101, 235, 4);
    draw_jewel_pivot(c, rt, 130, 239, 5);
    draw_jewel_pivot(c, rt, 159, 235, 4);
    draw_screw(c, rt, 66, 228);
    draw_screw(c, rt, 194, 228);

    // 5. Horizontal case-anchored drive axles with pillow-block brackets
    draw_drive_axle(c, rt, 19, 183, HOUR_SHAFT_Y);
    draw_drive_axle(c, rt, 211, 241, HOUR_SHAFT_Y);
    draw_drive_axle(c, rt, 21, 239, DATE_SHAFT_Y);
    draw_bearing_bracket(c, rt, 19, HOUR_SHAFT_Y, true);
    draw_bearing_bracket(c, rt, 183, HOUR_SHAFT_Y, false);
    draw_bearing_bracket(c, rt, 240, HOUR_SHAFT_Y, false);
    draw_bearing_bracket(c, rt, 21, DATE_SHAFT_Y, true);
    draw_bearing_bracket(c, rt, 238, DATE_SHAFT_Y, false);

    // 6. Articulated detent/clutch levers: smoothly lift outward along guide slots when any
    //    gear train runs, hold steady while running, and smoothly seat back home on settle.
    int engage = compute_linkage_engage(state);
    int lift_x = (engage * 3 + 500) / 1000; // 0..3 px outward
    int lift_y = (engage * 4 + 500) / 1000; // 0..4 px outward (5px travel)
    draw_guide_slot(c, rt, 74, 31, 71, 27);
    draw_guide_slot(c, rt, 186, 31, 189, 27);
    draw_guide_slot(c, rt, 74, 229, 71, 233);
    draw_guide_slot(c, rt, 186, 229, 189, 233);

    draw_linkage_rod(c, rt, 74 - lift_x, 31 - lift_y, 26, HOUR_SHAFT_Y, 2, true, true);
    draw_linkage_rod(c, rt, 186 + lift_x, 31 - lift_y, 234, HOUR_SHAFT_Y, 2, true, true);
    draw_linkage_rod(c, rt, 26, HOUR_SHAFT_Y, 17, 115, 2, false, false);
    draw_linkage_rod(c, rt, 17, 157, 27, DATE_SHAFT_Y, 2, false, false);
    draw_linkage_rod(c, rt, 234, HOUR_SHAFT_Y, 243, 115, 2, false, false);
    draw_linkage_rod(c, rt, 243, 157, 233, DATE_SHAFT_Y, 2, false, false);
    draw_linkage_rod(c, rt, 74 - lift_x, 229 + lift_y, 27, DATE_SHAFT_Y, 2, true, true);
    draw_linkage_rod(c, rt, 186 + lift_x, 229 + lift_y, 233, DATE_SHAFT_Y, 2, true, true);

    // 7. Diagonal case-mounting clamps, rail mounting blocks & junction screws
    draw_case_clamp(c, rt, 54, 34);
    draw_case_clamp(c, rt, 206, 34);
    draw_case_clamp(c, rt, 54, 226);
    draw_case_clamp(c, rt, 206, 226);
    draw_case_clamp(c, rt, 15, 115);
    draw_case_clamp(c, rt, 15, 157);
    draw_case_clamp(c, rt, 245, 115);
    draw_case_clamp(c, rt, 245, 157);
    draw_screw(c, rt, 180, 94);
    draw_screw(c, rt, 180, 178);

#else
    // Original Emery 200x228 skeletonized chassis
    draw_skeleton_bridge(c, rt, 6, 74, 186, 5);
    draw_skeleton_bridge(c, rt, 2, 173, 196, 5);
    draw_skeleton_bridge(c, rt, 152, 8, 8, 170);

    for (int gx = 32; gx < 144; gx += 12) {
        fb_fill_rect(c, gx, 76, 1, 2, rt->mech_lo);
        fb_fill_rect(c, gx, 175, 1, 2, rt->mech_lo);
    }

    if (!rev) {
        draw_skeleton_bridge(c, rt, 2, 156, 18, 4);
        draw_skeleton_bridge(c, rt, 2, 118, 4, 58);
        draw_skeleton_bridge(c, rt, 180, 96, 18, 4);
        draw_skeleton_bridge(c, rt, 194, 78, 4, 56);
    } else {
        draw_skeleton_bridge(c, rt, 2, 96, 18, 4);
        draw_skeleton_bridge(c, rt, 2, 78, 4, 56);
        draw_skeleton_bridge(c, rt, 180, 156, 18, 4);
        draw_skeleton_bridge(c, rt, 194, 118, 4, 58);
    }

    for (int y = 80; y < 174; y++) {
        int x_s1 = 44 + ((y - 80) * 20) / 94;
        int x_s2 = 136 - ((y - 80) * 18) / 94;
        if (rev) {
            x_s1 = SCREEN_W - 4 - x_s1;
            x_s2 = SCREEN_W - 4 - x_s2;
        }
        fb_fill_rect(c, x_s1, y, 4, 1, rt->mech);
        fb_fill_rect(c, x_s2, y, 4, 1, rt->mech);
    }

    draw_gear(c, rt, 20, 76, 16, 12, 14, gear_rot, true);
    draw_gear(c, rt, 64, 74, 12, 9, 10, -gear_rot + 1800, false);
    draw_gear(c, rt, 112, 75, 11, 8, 10, gear_rot + 600, false);
    draw_gear(c, rt, 154, 72, 16, 12, 14, gear_rot + 900, true);
    draw_gear(c, rt, rev ? 10 : 190, 114, 14, 10, 12, -gear_rot + 1100, true);

    draw_gear(c, rt, 54, 126, 15, 11, 12, -gear_rot, false);
    draw_gear(c, rt, 100, 126, 17, 13, 14, gear_rot + 1200, true);
    draw_gear(c, rt, 146, 126, 15, 11, 12, -gear_rot + 600, false);

    draw_gear(c, rt, rev ? 192 : 8, 140, 12, 9, 10, gear_rot + 2400, false);
    draw_gear(c, rt, 16, 175, 15, 11, 12, gear_rot + 400, true);
    draw_gear(c, rt, 72, 176, 10, 7, 10, -gear_rot + 900, false);
    draw_gear(c, rt, 130, 176, 10, 7, 10, gear_rot + 300, false);
    draw_gear(c, rt, 184, 175, 14, 10, 12, -gear_rot, true);

    draw_drive_axle(c, rt, 1, 156, 39);
    draw_drive_axle(c, rt, 1, 199, 200);
    draw_bearing_bracket(c, rt, 1, 39, true);
    draw_bearing_bracket(c, rt, 157, 39, false);
    draw_bearing_bracket(c, rt, 1, 200, true);
    draw_bearing_bracket(c, rt, 198, 200, false);

    draw_screw(c, rt, rev ? 193 : 6, 158);
    draw_screw(c, rt, rev ? 6 : 193, 98);
    draw_screw(c, rt, 156, 76);
    draw_screw(c, rt, 156, 175);
#endif
}

// ==================== 1-bit / 2-bit Glyph Blitters ====================

static inline uint8_t read_glyph_level(const uint8_t *grow, int sx) {
#if GLYPH_BPP == 1
    return ((grow[sx >> 3] >> (sx & 7)) & 1U) ? 3U : 0U;
#else
    return (uint8_t)((grow[sx >> 2] >> ((sx & 3) << 1)) & 0x03U);
#endif
}

static void blit_glyph(const FbCanvas *c,
                       const GlyphAtlas *atlas, uint8_t glyph_id,
                       int dst_x, int dst_y, int dst_h,
                       int clip_x0, int clip_y0, int clip_x1, int clip_y1,
                       const InkRamp *ramp, bool dim) {
    if (!atlas->data || glyph_id == GLYPH_NONE || glyph_id >= atlas->count || dst_h <= 0) {
        return;
    }

    const uint8_t *gdata = atlas->data + (size_t)glyph_id * atlas->glyph_bytes;
    int gw = atlas->width;
    int gh = atlas->height;
    int gstride = atlas->stride;

    int y0 = dst_y < clip_y0 ? clip_y0 : dst_y;
    int y1 = (dst_y + dst_h) > clip_y1 ? clip_y1 : (dst_y + dst_h);
    if (y0 < 0) y0 = 0;
    if (y1 > SCREEN_H) y1 = SCREEN_H;

    int bx0 = dst_x < clip_x0 ? clip_x0 : dst_x;
    int bx1 = (dst_x + gw) > clip_x1 ? clip_x1 : (dst_x + gw);
    if (bx0 >= bx1 || y0 >= y1) return;

    bool unscaled = (dst_h == gh);
    uint8_t bg_c = ramp->aa[0];

    for (int py = y0; py < y1; py++) {
        int x0 = bx0, x1 = bx1;
        uint8_t *fb_row;
        if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;

        int sy = unscaled ? (py - dst_y) : (((py - dst_y) * gh) / dst_h);
        if (sy < 0) sy = 0;
        if (sy >= gh) sy = gh - 1;
        const uint8_t *grow = gdata + sy * gstride;

#if GLYPH_BPP == 1
        uint8_t ink_c = ramp->aa[3];
        if (dim && ink_c == bg_c) continue;
        for (int px = x0; px < x1; px++) {
            int sx = px - dst_x;
            if ((grow[sx >> 3] >> (sx & 7)) & 1U) {
                fb_put_pixel_row(fb_row, px, py, ink_c);
            }
        }
#else
        int px = x0;
        while (px < x1) {
            int sx = px - dst_x;
            uint8_t packed = grow[sx >> 2];
            int sub = sx & 3;
            int chunk = 4 - sub;
            if (px + chunk > x1) chunk = x1 - px;
            if (packed == 0) {
                px += chunk;
                continue;
            }
            packed >>= (sub << 1);
            if (dim) {
                for (int k = 0; k < chunk; k++, px++, packed >>= 2) {
                    uint8_t level = packed & 0x03;
                    if (level != 0) {
                        uint8_t col = ramp->aa[level];
                        if (col != bg_c) fb_row[px] = col;
                    }
                }
            } else {
                for (int k = 0; k < chunk; k++, px++, packed >>= 2) {
                    uint8_t level = packed & 0x03;
                    if (level != 0) {
                        fb_row[px] = ramp->aa[level];
                    }
                }
            }
        }
#endif
    }
}

static void blit_glyph_scaled(const FbCanvas *c,
                              const GlyphAtlas *atlas, uint8_t glyph_id,
                              int dst_x, int dst_y, int dst_w, int dst_h,
                              int clip_x0, int clip_y0, int clip_x1, int clip_y1,
                              const InkRamp *ramp, bool dim) {
    if (!atlas->data || glyph_id == GLYPH_NONE || glyph_id >= atlas->count ||
        dst_w <= 0 || dst_h <= 0) {
        return;
    }
    if (dst_w == atlas->width) {
        blit_glyph(c, atlas, glyph_id, dst_x, dst_y, dst_h,
                   clip_x0, clip_y0, clip_x1, clip_y1, ramp, dim);
        return;
    }

    const uint8_t *gdata = atlas->data + (size_t)glyph_id * atlas->glyph_bytes;
    int gw = atlas->width;
    int gh = atlas->height;
    int gstride = atlas->stride;

    int y0 = dst_y < clip_y0 ? clip_y0 : dst_y;
    int y1 = (dst_y + dst_h) > clip_y1 ? clip_y1 : (dst_y + dst_h);
    if (y0 < 0) y0 = 0;
    if (y1 > SCREEN_H) y1 = SCREEN_H;

    int bx0 = dst_x < clip_x0 ? clip_x0 : dst_x;
    int bx1 = (dst_x + dst_w) > clip_x1 ? clip_x1 : (dst_x + dst_w);
    if (bx0 >= bx1 || y0 >= y1) return;

    uint32_t sy_step = ((uint32_t)gh << 16) / (uint32_t)dst_h;
    uint32_t sx_step = ((uint32_t)gw << 16) / (uint32_t)dst_w;
    uint32_t sy_acc = (uint32_t)(y0 - dst_y) * sy_step;
    uint8_t bg_c = ramp->aa[0];

    for (int py = y0; py < y1; py++, sy_acc += sy_step) {
        int x0 = bx0, x1 = bx1;
        uint8_t *fb_row;
        if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;

        int sy = (int)(sy_acc >> 16);
        if (sy >= gh) sy = gh - 1;
        const uint8_t *grow = gdata + sy * gstride;
        uint32_t sx_acc = (uint32_t)(x0 - dst_x) * sx_step;

        if (dim) {
            for (int px = x0; px < x1; px++, sx_acc += sx_step) {
                int sx = (int)(sx_acc >> 16);
                if (sx >= gw) sx = gw - 1;
                uint8_t level = read_glyph_level(grow, sx);
                if (level != 0) {
                    uint8_t col = ramp->aa[level];
                    if (col != bg_c) fb_put_pixel_row(fb_row, px, py, col);
                }
            }
        } else {
            for (int px = x0; px < x1; px++, sx_acc += sx_step) {
                int sx = (int)(sx_acc >> 16);
                if (sx >= gw) sx = gw - 1;
                uint8_t level = read_glyph_level(grow, sx);
                if (level != 0) {
                    fb_put_pixel_row(fb_row, px, py, ramp->aa[level]);
                }
            }
        }
    }
}

static void compute_retract_flip_phase(int anim_p, int p_ret,
                                       int *out_retract_p, int *out_flip_p) {
    if (anim_p <= 0) {
        *out_retract_p = 0;
        *out_flip_p = 0;
        return;
    }
    if (anim_p >= 1000) {
        *out_retract_p = 0;
        *out_flip_p = 1000;
        return;
    }
    if (p_ret < 1) p_ret = 1;
    if (p_ret > 450) p_ret = 450;

    if (anim_p < p_ret) {
        int u = (anim_p * 1000) / p_ret;
        *out_retract_p = ease_out_cubic(u);
        *out_flip_p = 0;
    } else if (anim_p <= 1000 - p_ret) {
        int span = 1000 - 2 * p_ret;
        *out_retract_p = 1000;
        *out_flip_p = (span > 0) ? (((anim_p - p_ret) * 1000) / span) : 1000;
    } else {
        int u = ((anim_p - (1000 - p_ret)) * 1000) / p_ret;
        *out_retract_p = 1000 - ease_out_cubic(u);
        *out_flip_p = 1000;
    }
}

// ==================== 3D Cube Flip Tile (Hour & Date) ====================

static void fb_fill_chamfer_rect(const FbCanvas *c,
                                 int x, int y, int w, int h,
                                 int ch_top, int ch_bot, uint8_t tone) {
    if (w <= 0 || h <= 0) return;
    for (int row = 0; row < h; row++) {
        int inset = 0;
        if (row < ch_top) {
            inset = ch_top - row;
        } else if (h - 1 - row < ch_bot) {
            inset = ch_bot - (h - 1 - row);
        }
        int rw = w - 2 * inset;
        if (rw > 0) {
            fb_fill_span(c, y + row, x + inset, x + inset + rw, tone);
        }
    }
}

static void draw_chamfer_washi_rect(const FbCanvas *c, const ResolvedTheme *rt,
                                    int x, int y, int w, int h,
                                    int ch_top, int ch_bot, int tier) {
    if (w <= 0 || h <= 0) return;
#ifdef PBL_BW
    if (tier > 1) tier = 1;
#endif
    uint8_t base = rt->paper[tier];
#ifdef PBL_COLOR
    uint8_t speckle = rt->paper_speckle;
    bool do_speckle = (tier == 0 && speckle != base);
#endif
    for (int row = 0; row < h; row++) {
        int py = y + row;
        if ((unsigned)py >= SCREEN_H) continue;
        int inset = 0;
        if (row < ch_top) {
            inset = ch_top - row;
        } else if (h - 1 - row < ch_bot) {
            inset = ch_bot - (h - 1 - row);
        }
        int x0 = x + inset;
        int x1 = x + w - inset;
        fb_fill_span(c, py, x0, x1, base);
#ifdef PBL_COLOR
        if (do_speckle) {
            uint8_t *fb_row;
            if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;
            int y_term = py * 139;
            for (int px = x0; px < x1; px++) {
                if (((px * 73 + y_term + (px ^ py) * 19) & 63) == 0) {
                    fb_row[px] = speckle;
                }
            }
        }
#endif
    }
}

static void draw_cartridge_frame(const FbCanvas *c, const ResolvedTheme *rt,
                                 int x, int y, int w, int h,
                                 int ch_top, int ch_bot,
                                 bool is_large, bool draw_top, bool draw_bot) {
    if (w < 8 || h < 4) return;

    int v_y0 = y + ch_top;
    int v_y1 = y + h - ch_bot;
    if (v_y1 > v_y0) {
        fb_fill_rect(c, x, v_y0, 1, v_y1 - v_y0, rt->mech_hi);
        fb_fill_rect(c, x + w - 1, v_y0, 1, v_y1 - v_y0, rt->mech_lo);
#ifndef PBL_BW
        if (is_large) {
            fb_fill_rect(c, x + 1, v_y0, 1, v_y1 - v_y0, rt->paper_edge_hi);
            fb_fill_rect(c, x + w - 2, v_y0, 1, v_y1 - v_y0, rt->paper_edge_lo);
        }
#endif
    }

    int nw = is_large ? HOUR_NOTCH_W : DATE_NOTCH_W;

    if (draw_top && h >= ch_top + 2) {
        int top_span = w - 2 * ch_top;
        if (top_span > 0) {
            fb_fill_rect(c, x + ch_top, y, top_span, 1, rt->mech_hi);
#ifndef PBL_BW
            if (is_large && h >= 8 && top_span > 2) {
                fb_fill_rect(c, x + ch_top + 1, y + 2, top_span - 2, 1, rt->paper_edge_hi);
            }
#endif
        }
        for (int k = 0; k <= ch_top; k++) {
            int lx = x + ch_top - k;
            int rx = x + w - 1 - ch_top + k;
            int py = y + k;
            fb_put_pixel(c, lx, py, rt->mech_hi);
            fb_put_pixel(c, rx, py, rt->mech);
#ifndef PBL_BW
            if (is_large && k > 0 && k < ch_top) {
                fb_put_pixel(c, lx + 1, py, rt->mech);
                fb_put_pixel(c, rx - 1, py, rt->mech_lo);
            }
#endif
        }
        if (top_span >= nw + 4) {
            int nx = x + (w - nw) / 2;
            fb_fill_rect(c, nx, y, nw, 1, TONE_BLACK);
            if (nw > 2) {
                fb_fill_rect(c, nx + 1, y + 1, nw - 2, 1, rt->mech_lo);
            }
            fb_put_pixel(c, nx, y + 1, rt->mech_hi);
            fb_put_pixel(c, nx + nw - 1, y + 1, rt->mech_lo);
#ifndef PBL_BW
            if (is_large && h >= 8 && nw > 2) {
                fb_fill_rect(c, nx + 1, y + 2, nw - 2, 1, rt->mech);
            }
#endif
        }
#ifndef PBL_BW
        if (is_large && h >= ch_top + 10) {
            fb_fill_rect(c, x + 1, y + ch_top + 2, 2, 2, rt->mech);
            fb_fill_rect(c, x + w - 3, y + ch_top + 2, 2, 2, rt->mech_lo);
        }
#endif
    }

    if (draw_bot && h >= ch_bot + 2) {
        int bot_span = w - 2 * ch_bot;
        int by = y + h - 1;
        if (bot_span > 0) {
            fb_fill_rect(c, x + ch_bot, by, bot_span, 1, rt->mech_lo);
#ifndef PBL_BW
            if (is_large && h >= 8 && bot_span > 2) {
                fb_fill_rect(c, x + ch_bot + 1, by - 2, bot_span - 2, 1, rt->paper_edge_lo);
            }
#endif
        }
        for (int k = 0; k <= ch_bot; k++) {
            int lx = x + ch_bot - k;
            int rx = x + w - 1 - ch_bot + k;
            int py = by - k;
            fb_put_pixel(c, lx, py, rt->mech);
            fb_put_pixel(c, rx, py, rt->mech_lo);
#ifndef PBL_BW
            if (is_large && k > 0 && k < ch_bot) {
                fb_put_pixel(c, lx + 1, py, rt->mech_lo);
                fb_put_pixel(c, rx - 1, py, rt->mech_lo);
            }
#endif
        }
        if (bot_span >= nw + 4) {
            int nx = x + (w - nw) / 2;
            fb_fill_rect(c, nx, by, nw, 1, TONE_BLACK);
            if (nw > 2) {
                fb_fill_rect(c, nx + 1, by - 1, nw - 2, 1, rt->mech);
            }
            fb_put_pixel(c, nx, by - 1, rt->mech_hi);
            fb_put_pixel(c, nx + nw - 1, by - 1, rt->mech_lo);
#ifndef PBL_BW
            if (is_large && h >= 8 && nw > 2) {
                fb_fill_rect(c, nx + 1, by - 2, nw - 2, 1, rt->mech_lo);
            }
#endif
        }
#ifndef PBL_BW
        if (is_large && h >= ch_bot + 10) {
            fb_fill_rect(c, x + 1, by - ch_bot - 3, 2, 2, rt->mech);
            fb_fill_rect(c, x + w - 3, by - ch_bot - 3, 2, 2, rt->mech_lo);
        }
#endif
    }
}

static void draw_cube_flip_tile(const FbCanvas *c, const ResolvedTheme *rt,
                                const GlyphAtlas *atlas,
                                const InkRamp ink_tiers[3],
                                uint8_t old_glyph, uint8_t new_glyph,
                                int tx, int ty, int tw, int th,
                                int pad_x, int pad_y,
                                int anim_p, int shaft_y) {
    bool is_large = (tw >= HOUR_W - 2);
    int ch = is_large ? HOUR_CH : DATE_CH;

    if (anim_p >= 1000 || old_glyph == new_glyph) {
        int sh = is_large ? 2 : 1;
        fb_fill_chamfer_rect(c, tx + sh, ty + sh, tw, th, ch, ch, TONE_BLACK);
        draw_chamfer_washi_rect(c, rt, tx, ty, tw, th, ch, ch, 0);
        draw_cartridge_frame(c, rt, tx, ty, tw, th, ch, ch, is_large, true, true);

        blit_glyph(c, atlas, new_glyph,
                   tx + pad_x, ty + pad_y, atlas->height,
                   tx + 1, ty + 1, tx + tw - 1, ty + th - 1,
                   &ink_tiers[0], false);

        fb_fill_rect(c, tx, shaft_y - 1, 2, 3, rt->mech);
        fb_fill_rect(c, tx + tw - 2, shaft_y - 1, 2, 3, rt->mech);
        return;
    }

    int retract_p = 0;
    int flip_p = 0;
    compute_retract_flip_phase(anim_p, 200, &retract_p, &flip_p);

    int max_ix = is_large ? HOUR_RETRACT_X : DATE_RETRACT_X;
    int max_iy = is_large ? HOUR_RETRACT_Y : DATE_RETRACT_Y;
    int ix = (max_ix * retract_p + 500) / 1000;
    int iy = (max_iy * retract_p + 500) / 1000;
    int rx = tx + ix;
    int ry = ty + iy;
    int rw = tw - 2 * ix;
    int rh = th - 2 * iy;
    int rch = is_large ? ((retract_p >= 500 && ch > 2) ? (ch - 1) : ch) : ch;

    int eased = ease_out_cubic(flip_p);
    int32_t angle = (eased * (TRIG_MAX_ANGLE / 4)) / 1000;
    int32_t cs = cos_lookup(angle);
    int32_t sn = sin_lookup(angle);

    int h_a = (rh * cs) / TRIG_MAX_RATIO;
    int h_b = (rh * sn) / TRIG_MAX_RATIO;
    int total_h = h_a + h_b;
    int max_rot_h = rh + (is_large ? 4 : 3);
    if (total_h > max_rot_h) {
        h_a = (h_a * max_rot_h) / total_h;
        h_b = max_rot_h - h_a;
        total_h = max_rot_h;
    }

    int cy = ry + rh / 2;
    int y_top = cy - total_h / 2;
    int y_seam = y_top + h_a;

    int sh_off = (2 * (1000 - retract_p) + 500) / 1000;
    if (sh_off > 0) {
        fb_fill_chamfer_rect(c, rx + sh_off, y_top + sh_off, rw, total_h,
                             rch, rch, TONE_BLACK);
    }
    if (retract_p > 0) {
        fb_fill_chamfer_rect(c, rx - 1, y_top - 1, rw + 2, total_h + 2,
                             rch + 1, rch + 1, TONE_BLACK);
    }

    int depth_bias = (retract_p >= 600) ? 1 : 0;
    int tier_a = ((h_a * 3 > rh * 2) ? 0 : (h_a * 3 > rh ? 1 : 2)) + depth_bias;
    int tier_b = ((h_b * 3 > rh * 2) ? 0 : (h_b * 3 > rh ? 1 : 2)) + depth_bias;
    if (tier_a > 2) tier_a = 2;
    if (tier_b > 2) tier_b = 2;

    int gw_scaled = (atlas->width * rw + tw / 2) / tw;
    if (gw_scaled < 1) gw_scaled = 1;
    int gx = rx + (rw - gw_scaled) / 2;
    int base_gh = (atlas->height * rh + th / 2) / th;
    int base_py = (pad_y * rh + th / 2) / th;
    bool flat = (h_a <= 1 || h_b <= 1);

    if (h_a > 1) {
        int ch_a_top = (h_a > rch + 2) ? rch : 0;
        int ch_a_bot = (flat && h_a > rch + 2) ? rch : 0;
        draw_chamfer_washi_rect(c, rt, rx, y_top, rw, h_a, ch_a_top, ch_a_bot, tier_a);
        draw_cartridge_frame(c, rt, rx, y_top, rw, h_a, ch_a_top, ch_a_bot,
                             is_large, ch_a_top > 0, flat && ch_a_bot > 0);

        int gh_a = (base_gh * h_a) / rh;
        int gy_a = y_top + (base_py * h_a) / rh;
        blit_glyph_scaled(c, atlas, old_glyph,
                          gx, gy_a, gw_scaled, gh_a,
                          rx + 1, y_top + 1, rx + rw - 1, y_seam,
                          &ink_tiers[tier_a], false);
    }

    if (h_b > 1) {
        int ch_b_top = (flat && h_b > rch + 2) ? rch : 0;
        int ch_b_bot = (h_b > rch + 2) ? rch : 0;
        draw_chamfer_washi_rect(c, rt, rx, y_seam, rw, h_b, ch_b_top, ch_b_bot, tier_b);
        draw_cartridge_frame(c, rt, rx, y_seam, rw, h_b, ch_b_top, ch_b_bot,
                             is_large, flat && ch_b_top > 0, ch_b_bot > 0);

        int gh_b = (base_gh * h_b) / rh;
        int gy_b = y_seam + (base_py * h_b) / rh;
        blit_glyph_scaled(c, atlas, new_glyph,
                          gx, gy_b, gw_scaled, gh_b,
                          rx + 1, y_seam, rx + rw - 1, y_seam + h_b - 1,
                          &ink_tiers[tier_b], false);
    }

    if (!flat) {
        fb_fill_rect(c, rx, y_seam, rw, 1, TONE_BLACK);
        if (y_seam > y_top + 1) {
            fb_fill_rect(c, rx + 1, y_seam - 1, rw - 2, 1, rt->mech_lo);
        }
    } else {
        fb_fill_rect(c, rx, shaft_y - 1, 2, 3, rt->mech);
        fb_fill_rect(c, rx + rw - 2, shaft_y - 1, 2, 3, rt->mech);
    }
}

// ==================== Top-Left Hour Flip Blocks ====================

static void draw_hour_section(const FbCanvas *c,
                              const WatchDisplayState *state,
                              const ResolvedTheme *rt) {
    for (int i = 0; i < 3; i++) {
        int tx = HOUR_X0 + i * HOUR_PITCH;
        draw_cube_flip_tile(c, rt, &s_hour_atlas, rt->hour_ink,
                            state->prev_hour[i], state->hour[i],
                            tx, HOUR_Y, HOUR_W, HOUR_H, HOUR_PAD_X, HOUR_PAD_Y,
                            state->hour_anim_p, HOUR_SHAFT_Y);
    }
}

// ==================== Top-Right Weekday Vertical Belt ====================

static const uint8_t WEEK_TRACK_ZH_LOWER[7] = {
    WEEK_RI, WEEK_L1, WEEK_L2, WEEK_L3, WEEK_L4, WEEK_L5, WEEK_L6
};
static const uint8_t WEEK_TRACK_ZH_UPPER[7] = {
    WEEK_RI, WEEK_U1, WEEK_U2, WEEK_U3, WEEK_U4, WEEK_U5, WEEK_U6
};
static const uint8_t WEEK_TRACK_ZH_UPPER_JP[7] = {
    WEEK_RI, WEEK_J1, WEEK_J2, WEEK_J3, WEEK_U4, WEEK_U5, WEEK_U6
};
static const uint8_t WEEK_TRACK_JP[7] = {
    WEEK_RI, WEEK_YUE, WEEK_HUO, WEEK_SHUI, WEEK_MU, WEEK_JIN, WEEK_TU
};

static const uint8_t *get_week_track(uint8_t weekday_style, bool jp_daiji) {
    if (weekday_style == WEEKDAY_STYLE_JP) return WEEK_TRACK_JP;
    if (weekday_style == WEEKDAY_STYLE_ZH_UPPER) {
        return jp_daiji ? WEEK_TRACK_ZH_UPPER_JP : WEEK_TRACK_ZH_UPPER;
    }
    return WEEK_TRACK_ZH_LOWER;
}

static int find_in_week_track(uint8_t day_glyph, uint8_t weekday_style, bool jp_daiji) {
    const uint8_t *track = get_week_track(weekday_style, jp_daiji);
    for (int i = 0; i < 7; i++) {
        if (track[i] == day_glyph) return i;
    }
    return 0;
}

int render_week_belt_steps(uint8_t prev_day_glyph, uint8_t curr_day_glyph,
                           uint8_t weekday_style, bool jp_daiji) {
    if (prev_day_glyph == curr_day_glyph) return 0;
    int idx_prev = find_in_week_track(prev_day_glyph, weekday_style, jp_daiji);
    int idx_curr = find_in_week_track(curr_day_glyph, weekday_style, jp_daiji);
    return (idx_curr - idx_prev + 7) % 7;
}

static void draw_weekday_tread(const FbCanvas *c,
                               const WatchDisplayState *state,
                               const ResolvedTheme *rt) {
    const uint8_t ws = state->weekday_style;
    const bool jp = (ws == WEEKDAY_STYLE_JP);
    const bool jd = state->jp_daiji;
    const uint8_t *track = get_week_track(ws, jd);
    const int belt_x0 = WEEK_X0;
    const int belt_x1 = WEEK_X1;
    const int belt_y0 = WEEK_Y0;
    const int belt_y1 = WEEK_Y1;
    const int win_y0 = jp ? WEEK_JP_WIN_Y0 : WEEK_ZH_WIN_Y0;
    const int win_y1 = jp ? WEEK_JP_WIN_Y1 : WEEK_ZH_WIN_Y1;
    const int glyph_x = WEEK_GLYPH_X;
    const int week_pitch = jp ? WEEK_JP_PITCH : WEEK_ZH_PITCH;
    const int clip_pad = (WEEK_X1 - WEEK_X0 <= 26) ? 2 : 3;

    fb_fill_rect(c, belt_x0 + 2, belt_y0, belt_x1 - belt_x0, belt_y1 - belt_y0, TONE_BLACK);
    draw_washi_rect(c, rt, belt_x0, belt_y0, belt_x1 - belt_x0, belt_y1 - belt_y0, 0);

    // Top & bottom roller-curvature roll-off shadows
    uint8_t p0 = rt->paper[0];
    uint8_t p1 = rt->paper[1];
    uint8_t p2 = rt->paper[2];
    for (int edge = 0; edge < WEEK_SHADOW_PX; edge++) {
        int ys[2] = { belt_y0 + edge, belt_y1 - 1 - edge };
        for (int s = 0; s < 2; s++) {
            int py = ys[s];
            int rx0 = belt_x0, rx1 = belt_x1;
            uint8_t *row;
            if (!fb_clip_row_x(c, py, &rx0, &rx1, &row)) continue;
#ifdef PBL_BW
            uint8_t sh_t = (edge <= 1) ? p2 : p1;
            fb_fill_span(c, py, rx0, rx1, sh_t);
#else
            if (edge <= 1) {
                memset(row + rx0, p2, (size_t)(rx1 - rx0));
            } else if (edge == 2) {
                for (int px = rx0; px < rx1; px++) {
                    row[px] = ((px ^ py) & 1) ? p2 : p1;
                }
            } else if (edge <= 4) {
                memset(row + rx0, p1, (size_t)(rx1 - rx0));
            } else {
                for (int px = rx0; px < rx1; px++) {
                    row[px] = ((px ^ py) & 1) ? p1 : p0;
                }
            }
#endif
        }
    }
    (void)p0;

    fb_fill_rect(c, belt_x0 - 1, belt_y0, 1, belt_y1 - belt_y0, rt->mech);
    fb_fill_rect(c, belt_x1, belt_y0, 1, belt_y1 - belt_y0, rt->mech);

    int steps = render_week_belt_steps(state->prev_week[1], state->week[1], ws, jd);
    int offset_y = calc_unidir_offset(steps, week_pitch, state->week_anim_p);

    for (int py = belt_y0; py < belt_y1; py++) {
        if (((py - belt_y0 - offset_y) & 7) < 2) {
            fb_put_pixel(c, belt_x0 + 1, py, rt->chassis_bg);
            fb_put_pixel(c, belt_x1 - 2, py, rt->chassis_bg);
#ifndef PBL_BW
            fb_put_pixel(c, belt_x0 + 2, py, rt->chassis_bg);
            fb_put_pixel(c, belt_x1 - 3, py, rt->chassis_bg);
#endif
        }
    }

    int idx_curr = find_in_week_track(state->week[1], ws, jd);
    int center_rel = -(offset_y / week_pitch);

    for (int rel = center_rel - 2; rel <= center_rel + 2; rel++) {
        int base_y = offset_y + rel * week_pitch;
        int seq_idx = ((idx_curr + rel) % 7 + 7) % 7;

        int glyph_count;
        uint8_t glyphs[2];
        int cys[2];
        if (jp) {
            glyph_count = 1;
            glyphs[0] = track[seq_idx];
            cys[0] = WEEK_JP_CY + base_y;
        } else {
            glyph_count = 2;
            glyphs[0] = WEEK_ZHOU;
            glyphs[1] = track[seq_idx];
            cys[0] = WEEK_ZH_CY0 + base_y;
            cys[1] = WEEK_ZH_CY1 + base_y;
        }

        int sh_deep = (WEEK_SHADOW_PX >= 6) ? 2 : 1;
        int sh_mid  = WEEK_SHADOW_PX;

        for (int g = 0; g < glyph_count; g++) {
            int gy = cys[g] - WEEK_GLYPH_H / 2;
            if (gy + WEEK_GLYPH_H <= belt_y0 || gy >= belt_y1) continue;
            // Top roller shadow zone
            blit_glyph(c, &s_week_atlas, glyphs[g], glyph_x, gy, WEEK_GLYPH_H,
                       belt_x0 + clip_pad, belt_y0, belt_x1 - clip_pad, belt_y0 + sh_deep,
                       &rt->tread_dim_shadow_ink[1], true);
            blit_glyph(c, &s_week_atlas, glyphs[g], glyph_x, gy, WEEK_GLYPH_H,
                       belt_x0 + clip_pad, belt_y0 + sh_deep, belt_x1 - clip_pad, belt_y0 + sh_mid,
                       &rt->tread_dim_shadow_ink[0], true);
            if (win_y0 > belt_y0 + sh_mid) {
                blit_glyph(c, &s_week_atlas, glyphs[g], glyph_x, gy, WEEK_GLYPH_H,
                           belt_x0 + clip_pad, belt_y0 + sh_mid, belt_x1 - clip_pad, win_y0,
                           &rt->tread_dim_ink, true);
            }
            // Center active reading window
            blit_glyph(c, &s_week_atlas, glyphs[g], glyph_x, gy, WEEK_GLYPH_H,
                       belt_x0 + clip_pad, win_y0, belt_x1 - clip_pad, win_y1,
                       &rt->date_ink[0], false);
            // Bottom dimmed & roller shadow zone
            if (belt_y1 - sh_mid > win_y1) {
                blit_glyph(c, &s_week_atlas, glyphs[g], glyph_x, gy, WEEK_GLYPH_H,
                           belt_x0 + clip_pad, win_y1, belt_x1 - clip_pad, belt_y1 - sh_mid,
                           &rt->tread_dim_ink, true);
            }
            blit_glyph(c, &s_week_atlas, glyphs[g], glyph_x, gy, WEEK_GLYPH_H,
                       belt_x0 + clip_pad, belt_y1 - sh_mid, belt_x1 - clip_pad, belt_y1 - sh_deep,
                       &rt->tread_dim_shadow_ink[0], true);
            blit_glyph(c, &s_week_atlas, glyphs[g], glyph_x, gy, WEEK_GLYPH_H,
                       belt_x0 + clip_pad, belt_y1 - sh_deep, belt_x1 - clip_pad, belt_y1,
                       &rt->tread_dim_shadow_ink[1], true);
        }

        int sep_y = (jp ? WEEK_JP_WIN_Y0 : WEEK_ZH_WIN_Y0) + base_y;
        if (sep_y >= belt_y0 && sep_y < belt_y1) {
            fb_fill_rect(c, WEEK_SEP_X, sep_y, WEEK_SEP_W, 1, rt->date_ink[0].dim);
        }
    }

    draw_cylindrical_roller(c, rt, belt_x0 - 1, WEEK_ROLLER_TOP_Y, (belt_x1 - belt_x0) + 2, WEEK_ROLLER_H);
    draw_cylindrical_roller(c, rt, belt_x0 - 1, WEEK_ROLLER_BOT_Y, (belt_x1 - belt_x0) + 2, WEEK_ROLLER_H);

    int ptr_ys[2] = { win_y0, win_y1 };
    for (int i = 0; i < 2; i++) {
        int py = ptr_ys[i];
#ifdef PBL_BW
        fb_fill_rect(c, belt_x0 - 3, py - 1, 3, 3, TONE_WHITE);
        fb_put_pixel(c, belt_x0 - 1, py, TONE_BLACK);
        fb_fill_rect(c, belt_x1 + 1, py - 1, 3, 3, TONE_WHITE);
        fb_put_pixel(c, belt_x1 + 1, py, TONE_BLACK);
#else
        fb_fill_rect(c, belt_x0 - 3, py - 1, 2, 3, rt->accent);
        fb_put_pixel(c, belt_x0 - 1, py, rt->accent);
        fb_fill_rect(c, belt_x1 + 2, py - 1, 2, 3, rt->accent);
        fb_put_pixel(c, belt_x1 + 1, py, rt->accent);
#endif
    }
}

// ==================== Middle 4 Individual Slanted Minute Belts ====================

static uint8_t min_digit_glyph(int d, bool uppercase, bool jp_daiji) {
    static const uint8_t upper[11] = {
        MIN_U0, MIN_U1, MIN_U2, MIN_U3, MIN_U4,
        MIN_U5, MIN_U6, MIN_U7, MIN_U8, MIN_U9, MIN_U10
    };
    static const uint8_t lower[11] = {
        MIN_L0, MIN_L1, MIN_L2, MIN_L3, MIN_L4,
        MIN_L5, MIN_L6, MIN_L7, MIN_L8, MIN_L9, MIN_L10
    };
    if (!uppercase) return lower[d];
    if (jp_daiji) {
        if (d == 1) return MIN_J1;
        if (d == 2) return MIN_J2;
        if (d == 3) return MIN_J3;
        if (d == 7) return MIN_J7;
    }
    return upper[d];
}

static int get_belt_track(int belt_idx, bool uppercase, bool jp_daiji, bool use_nian_sa,
                          bool pad_zero, bool use_arabic, bool min_zheng_ban, uint8_t seq[16]) {
    if (belt_idx == 3) {
        seq[0] = MIN_FEN;
        return 1;
    }
    if (use_arabic) {
        if (belt_idx == 0) {
            seq[0] = GLYPH_NONE;
            return 1;
        }
        if (belt_idx == 1) {
            int pos = 0;
            seq[pos++] = GLYPH_NONE;
            if (pad_zero) {
                seq[pos++] = MIN_A0;
            }
            seq[pos++] = MIN_A1;
            seq[pos++] = MIN_A2;
            seq[pos++] = MIN_A3;
            seq[pos++] = MIN_A4;
            seq[pos++] = MIN_A5;
            return pos;
        }
        int pos = 0;
        if (min_zheng_ban) {
            seq[pos++] = GLYPH_NONE;
        }
        seq[pos++] = MIN_A0; seq[pos++] = MIN_A1; seq[pos++] = MIN_A2;
        seq[pos++] = MIN_A3; seq[pos++] = MIN_A4; seq[pos++] = MIN_A5;
        seq[pos++] = MIN_A6; seq[pos++] = MIN_A7; seq[pos++] = MIN_A8;
        seq[pos++] = MIN_A9;
        return pos;
    }
    if (belt_idx == 0) {
        seq[0] = GLYPH_NONE;
        seq[1] = min_digit_glyph(2, uppercase, jp_daiji);
        seq[2] = min_digit_glyph(3, uppercase, jp_daiji);
        seq[3] = min_digit_glyph(4, uppercase, jp_daiji);
        seq[4] = min_digit_glyph(5, uppercase, jp_daiji);
        return 5;
    }
    if (belt_idx == 1) {
        int pos = 0;
        seq[pos++] = GLYPH_NONE;
        if (pad_zero) {
            seq[pos++] = min_digit_glyph(0, uppercase, jp_daiji);
        }
        seq[pos++] = min_digit_glyph(10, uppercase, jp_daiji);
        seq[pos++] = use_nian_sa ? MIN_NIAN : min_digit_glyph(2, uppercase, jp_daiji);
        seq[pos++] = use_nian_sa ? MIN_SA   : min_digit_glyph(3, uppercase, jp_daiji);
        seq[pos++] = min_digit_glyph(4, uppercase, jp_daiji);
        seq[pos++] = min_digit_glyph(5, uppercase, jp_daiji);
        return pos;
    }
    int len = 0;
    if (min_zheng_ban) {
        seq[len++] = GLYPH_NONE;
    }
    for (int i = 0; i <= 10; i++) {
        seq[len++] = min_digit_glyph(i, uppercase, jp_daiji);
    }
    if (use_nian_sa) {
        seq[len++] = MIN_NIAN;
        seq[len++] = MIN_SA;
    }
    return len;
}

static int find_in_track(const uint8_t *seq, int len, uint8_t glyph) {
    for (int i = 0; i < len; i++) {
        if (seq[i] == glyph) return i;
    }
    return 0;
}

int render_min_belt_steps(int belt_idx, uint8_t prev_g, uint8_t curr_g,
                          bool uppercase, bool jp_daiji, bool use_nian_sa,
                          bool pad_zero, bool use_arabic, bool min_zheng_ban) {
    if (belt_idx == 3 || prev_g == curr_g) return 0;

    uint8_t seq[16];
    int len = get_belt_track(belt_idx, uppercase, jp_daiji, use_nian_sa, pad_zero,
                             use_arabic, min_zheng_ban, seq);
    int idx_prev = find_in_track(seq, len, prev_g);
    int idx_curr = find_in_track(seq, len, curr_g);

    return (idx_curr - idx_prev + len) % len;
}

static inline int fp_div_1024_round(int v) {
    return (v >= 0) ? ((v + 512) >> 10) : -((-v + 512) >> 10);
}

static inline int belt_s_coord(int dx, int dy, int sin_fp) {
    return (dx * sin_fp + dy * MIN_COS_FP + 512) >> 10;
}

static void draw_slanted_roller(const FbCanvas *c, const ResolvedTheme *rt, int sin_fp,
                                int belt_cx, int s_start) {
    int s_mid = s_start + (MIN_ROLLER_THICK / 2);
    int rcx = belt_cx + (s_mid * sin_fp) / 1024;
    int rcy = MIN_BELT_CY + (s_mid * MIN_COS_FP) / 1024;

    int y0 = rcy - MIN_ROLLER_SCAN_Y;
    int y1 = rcy + MIN_ROLLER_SCAN_Y;
    if (y0 < 0) y0 = 0;
    if (y1 >= SCREEN_H) y1 = SCREEN_H - 1;

    for (int py = y0; py <= y1; py++) {
        int dy = py - MIN_BELT_CY;
        int x0 = rcx - MIN_ROLLER_SCAN_X;
        int x1 = rcx + MIN_ROLLER_SCAN_X + 1;
        uint8_t *fb_row;
        if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;

        int dx0 = x0 - belt_cx;
        int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
        int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;

        for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
            int rs = (s_acc >> 10) - s_start;
            if (rs < 0 || rs >= MIN_ROLLER_THICK) continue;

            int d_perp = d_acc >> 10;
            int abs_d = d_perp < 0 ? -d_perp : d_perp;

            if (abs_d <= MIN_EDGE_W) {
                uint8_t col;
                if (abs_d == MIN_EDGE_W - 1 || abs_d == MIN_EDGE_W - 2) {
                    col = rt->mech;
                } else if (rs == 0) {
                    col = rt->mech_hi;
                } else if (rs == MIN_ROLLER_THICK - 1) {
                    col = rt->mech_lo;
                } else {
                    col = rt->mech;
                }
                fb_put_pixel_row(fb_row, px, py, col);
            } else if (rs == (MIN_ROLLER_THICK > 2 ? 1 : 0) &&
                       (abs_d == MIN_EDGE_W + 1 || abs_d == MIN_EDGE_W + 2)) {
                fb_put_pixel_row(fb_row, px, py, rt->mech_hi);
            }
        }
    }
}

static void blit_slanted_belt_glyph(const FbCanvas *c, const ResolvedTheme *rt, int sin_fp,
                                    int belt_cx, uint8_t glyph_id, int s_pos) {
    if (glyph_id == GLYPH_NONE || glyph_id >= s_min_atlas.count || !s_min_atlas.data) return;

    int cx = belt_cx + fp_div_1024_round(s_pos * sin_fp);
    int cy = MIN_BELT_CY + fp_div_1024_round(s_pos * MIN_COS_FP);

    int dst_x = cx - MIN_GLYPH_W / 2;
    int dst_y = cy - MIN_GLYPH_H / 2;

    int y0 = dst_y < 0 ? 0 : dst_y;
    int y1 = (dst_y + MIN_GLYPH_H) > SCREEN_H ? SCREEN_H : (dst_y + MIN_GLYPH_H);
    int bx0 = dst_x < 0 ? 0 : dst_x;
    int bx1 = (dst_x + MIN_GLYPH_W) > SCREEN_W ? SCREEN_W : (dst_x + MIN_GLYPH_W);
    if (bx0 >= bx1 || y0 >= y1) return;

    const uint8_t *gdata = s_min_atlas.data + (size_t)glyph_id * s_min_atlas.glyph_bytes;

    for (int py = y0; py < y1; py++) {
        int x0 = bx0, x1 = bx1;
        uint8_t *fb_row;
        if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;

        int sy = py - dst_y;
        const uint8_t *grow = gdata + sy * MIN_GLYPH_STRIDE;
        int dy = py - MIN_BELT_CY;
        bool in_aperture = (py >= MIN_AP_Y0 && py < MIN_AP_Y1);
        int dx0 = x0 - belt_cx;
        int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
        int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;

        for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
            int sx = px - dst_x;
            uint8_t level = read_glyph_level(grow, sx);
            if (level == 0) continue;

            int d_perp = d_acc >> 10;
            if (d_perp < -MIN_GLYPH_CLIP_D || d_perp > MIN_GLYPH_CLIP_D) continue;

            int s_pix = s_acc >> 10;
            int abs_s = s_pix < 0 ? -s_pix : s_pix;
            if (abs_s > MIN_HALF_L) continue;

            if (in_aperture) {
                fb_put_pixel_row(fb_row, px, py, rt->min_ink.aa[level]);
            } else {
                int edge_dist = MIN_HALF_L - abs_s;
                const InkRamp *ramp = (edge_dist <= 1) ? &rt->tread_dim_shadow_ink[1]
                                    : (edge_dist <= 5) ? &rt->tread_dim_shadow_ink[0]
                                                       : &rt->tread_dim_ink;
                uint8_t col = ramp->aa[level];
                if (col != ramp->aa[0]) {
                    fb_put_pixel_row(fb_row, px, py, col);
                }
            }
        }
    }
}

static void draw_roller_bearing(const FbCanvas *c, const ResolvedTheme *rt, int cx, int cy) {
#ifdef PBL_BW
    for (int dy = -3; dy <= 3; dy++) {
        for (int dx = -3; dx <= 3; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > 10) continue;
            uint8_t col = (d2 <= 1) ? TONE_WHITE : (d2 <= 4 ? TONE_BLACK : TONE_MID);
            fb_put_pixel(c, cx + dx, cy + dy, col);
        }
    }
#else
    for (int dy = -4; dy <= 4; dy++) {
        for (int dx = -4; dx <= 4; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > 18) continue;
            uint8_t col;
            if (d2 <= 2) {
                col = (d2 <= 1) ? rt->accent : rt->accent_dim;
            } else if (d2 <= 5) {
                col = GColorBlackARGB8;
            } else if (d2 <= 13) {
                if (dx + dy < -1) {
                    col = rt->mech_hi;
                } else if (dx + dy > 1) {
                    col = rt->mech_lo;
                } else {
                    col = rt->mech;
                }
            } else {
                col = GColorBlackARGB8;
            }
            fb_put_pixel(c, cx + dx, cy + dy, col);
        }
    }
#endif
}

static void get_plaque_faces(bool min_zheng_ban, bool min_ke, uint8_t faces[4]) {
    if (min_zheng_ban && min_ke) {
        faces[0] = MIN_FEN;
        faces[1] = MIN_KE;
        faces[2] = MIN_BAN;
        faces[3] = MIN_ZHENG;
    } else if (min_zheng_ban) {
        faces[0] = MIN_FEN;
        faces[1] = MIN_ZHENG;
        faces[2] = MIN_FEN;
        faces[3] = MIN_BAN;
    } else if (min_ke) {
        faces[0] = MIN_FEN;
        faces[1] = MIN_KE;
        faces[2] = MIN_FEN;
        faces[3] = MIN_KE;
    } else {
        faces[0] = MIN_FEN;
        faces[1] = MIN_FEN;
        faces[2] = MIN_FEN;
        faces[3] = MIN_FEN;
    }
}

uint8_t render_plaque_target_face(uint8_t prev_face, uint8_t target_g,
                                  bool min_zheng_ban, bool min_ke) {
    uint8_t faces[4];
    get_plaque_faces(min_zheng_ban, min_ke, faces);
    uint8_t start = prev_face & 3;
    for (int k = 0; k < 4; k++) {
        uint8_t f = (uint8_t)((start + k) & 3);
        if (faces[f] == target_g) return f;
    }
    return start;
}

int render_plaque_steps(uint8_t prev_face, uint8_t target_face) {
    return (int)(((target_face & 3) - (prev_face & 3) + 4) & 3);
}

int render_plaque_duration_ms(int steps) {
    if (steps <= 0) return 0;
    return 2 * PLAQUE_RETRACT_MS + steps * PLAQUE_STEP_MS;
}

typedef struct {
    int d0;
    int d1;
    int width;
    int tier;
    int groove_d0;
    int groove_d1;
    bool has_groove;
    bool has_bevel2;
    uint8_t base;
    uint8_t mid;
    uint8_t hi;
    uint8_t lo;
    const uint8_t *gdata;
} PrismFaceSpec;

static void init_prism_face(PrismFaceSpec *f, const ResolvedTheme *rt,
                            int d0, int d1, int full_w, int depth_bias,
                            uint8_t glyph_id) {
    f->d0 = d0;
    f->d1 = d1;
    f->width = d1 - d0;
    int tier = (f->width * 3 > full_w * 2) ? 0
             : (f->width * 3 > full_w ? 1 : 2);
    tier += depth_bias;
    if (tier > 2) tier = 2;
    f->tier = tier;
    f->base = (f->tier == 0) ? rt->plaque_base : ((f->tier == 1) ? rt->plaque_mid : rt->plaque_lo);
    f->mid  = (f->tier == 0) ? rt->plaque_mid  : ((f->tier == 1) ? rt->plaque_lo  : TONE_BLACK);
    f->hi   = (f->tier == 0) ? rt->plaque_hi   : ((f->tier == 1) ? rt->plaque_base : rt->plaque_mid);
    f->lo   = (f->tier == 2) ? TONE_BLACK : rt->plaque_lo;

    int inset = (3 * f->width + full_w / 2) / full_w;
    if (inset < 2) inset = 2;
    f->groove_d0 = d0 + inset;
    f->groove_d1 = d1 - inset;
    f->has_groove = (f->width >= 12 && f->groove_d1 - f->groove_d0 >= 4);
    f->has_bevel2 = (f->width >= 24 && inset >= 3);

    f->gdata = NULL;
    if (f->width >= 6 && s_min_atlas.data &&
        glyph_id != GLYPH_NONE && glyph_id < s_min_atlas.count) {
        f->gdata = s_min_atlas.data + (size_t)glyph_id * s_min_atlas.glyph_bytes;
    }
}

static void draw_slanted_plaque(const FbCanvas *c, const ResolvedTheme *rt, int sin_fp,
                                int belt_cx, uint8_t prev_face, uint8_t curr_face,
                                uint8_t settled_glyph, bool min_zheng_ban,
                                bool min_ke, int anim_p) {
    int scan_y0 = MIN_BELT_CY - MIN_SCAN_HALF_Y;
    int scan_y1 = MIN_BELT_CY + MIN_SCAN_HALF_Y;
    if (scan_y0 < 0) scan_y0 = 0;
    if (scan_y1 > SCREEN_H) scan_y1 = SCREEN_H;

    int steps = render_plaque_steps(prev_face, curr_face);
    bool rolling = (anim_p < 1000 && steps > 0);

    if (!rolling) {
        for (int py = scan_y0; py < scan_y1; py++) {
            int dy = py - MIN_BELT_CY;
            int xc_est = belt_cx + (dy * sin_fp) / MIN_COS_FP;
            int x0 = xc_est - MIN_PLAQUE_SCAN_X;
            int x1 = xc_est + MIN_PLAQUE_SCAN_X;
            uint8_t *fb_row;
            if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;

            int dx0 = x0 - belt_cx;
            int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
            int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;
            int y_hash = py * 139;

            for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
                int s_pix = s_acc >> 10;
                int d_perp = d_acc >> 10;
                int abs_s = s_pix < 0 ? -s_pix : s_pix;
                int abs_d = d_perp < 0 ? -d_perp : d_perp;

                if ((d_perp == MIN_PLAQUE_HALF_W + 1 || d_perp == MIN_PLAQUE_HALF_W + 2) &&
                    s_pix >= -MIN_PLAQUE_HALF_L + 2 && s_pix <= MIN_PLAQUE_HALF_L + 2) {
                    fb_put_pixel_row(fb_row, px, py, TONE_BLACK);
                    continue;
                }
                if ((s_pix == MIN_PLAQUE_HALF_L + 1 || s_pix == MIN_PLAQUE_HALF_L + 2) &&
                    d_perp >= -MIN_PLAQUE_HALF_W + 2 && d_perp <= MIN_PLAQUE_HALF_W + 2) {
                    fb_put_pixel_row(fb_row, px, py, TONE_BLACK);
                    continue;
                }

                if (abs_s > MIN_PLAQUE_HALF_L || abs_d > MIN_PLAQUE_HALF_W) continue;

                uint8_t col;
                if (abs_s == MIN_PLAQUE_HALF_L || abs_d == MIN_PLAQUE_HALF_W) {
                    col = TONE_BLACK;
                } else if (s_pix <= -MIN_PLAQUE_HALF_L + 2 || d_perp <= -MIN_PLAQUE_HALF_W + 2) {
                    if (s_pix >= MIN_PLAQUE_HALF_L - 2 || d_perp >= MIN_PLAQUE_HALF_W - 2) {
                        col = rt->plaque_mid;
                    } else if (s_pix == -MIN_PLAQUE_HALF_L + 1 || d_perp == -MIN_PLAQUE_HALF_W + 1) {
                        col = rt->plaque_hi;
                    } else {
                        col = rt->plaque_base;
                    }
                } else if (s_pix >= MIN_PLAQUE_HALF_L - 2 || d_perp >= MIN_PLAQUE_HALF_W - 2) {
                    col = (s_pix == MIN_PLAQUE_HALF_L - 1 || d_perp == MIN_PLAQUE_HALF_W - 1)
                        ? rt->plaque_lo : rt->plaque_mid;
                } else if (abs_s == MIN_PLAQUE_HALF_L - 3 || abs_d == MIN_PLAQUE_HALF_W - 3) {
                    col = (s_pix == -(MIN_PLAQUE_HALF_L - 3) || d_perp == -(MIN_PLAQUE_HALF_W - 3))
                        ? rt->plaque_lo : rt->plaque_hi;
                } else {
#ifdef PBL_BW
                    (void)y_hash;
                    col = rt->plaque_base; // Crisp clean white interior on 1-bit monochrome
#else
                    uint32_t h = (uint32_t)(px * 73 + y_hash + (px ^ py) * 19);
                    if ((h & 63) == 0) {
                        col = rt->plaque_lo;
                    } else if ((s_pix & 7) == 0 && (d_perp & 3) == 0) {
                        col = rt->plaque_mid;
                    } else {
                        col = rt->plaque_base;
                    }
#endif
                }
                fb_put_pixel_row(fb_row, px, py, col);
            }
        }

        const int screw_s[2] = { -(MIN_PLAQUE_HALF_L - (MIN_SCREW_SMALL ? 5 : 7)),
                                  (MIN_PLAQUE_HALF_L - (MIN_SCREW_SMALL ? 5 : 7)) };
        const int screw_d[2] = { -(MIN_PLAQUE_HALF_W - (MIN_SCREW_SMALL ? 4 : 6)),
                                  (MIN_PLAQUE_HALF_W - (MIN_SCREW_SMALL ? 4 : 6)) };
        for (int si = 0; si < 2; si++) {
            for (int di = 0; di < 2; di++) {
                int rx = belt_cx + (screw_s[si] * sin_fp + screw_d[di] * MIN_COS_FP) / 1024;
                int ry = MIN_BELT_CY + (screw_s[si] * MIN_COS_FP - screw_d[di] * sin_fp) / 1024;
                draw_screw(c, rt, rx, ry);
            }
        }

        if (s_min_atlas.data && settled_glyph != GLYPH_NONE && settled_glyph < s_min_atlas.count) {
            int dst_x = belt_cx - MIN_GLYPH_W / 2;
            int dst_y = MIN_BELT_CY - MIN_GLYPH_H / 2;
            int y0 = dst_y < 0 ? 0 : dst_y;
            int y1 = (dst_y + MIN_GLYPH_H) > SCREEN_H ? SCREEN_H : (dst_y + MIN_GLYPH_H);
            int bx0 = dst_x < 0 ? 0 : dst_x;
            int bx1 = (dst_x + MIN_GLYPH_W) > SCREEN_W ? SCREEN_W : (dst_x + MIN_GLYPH_W);
            const uint8_t *gdata = s_min_atlas.data + (size_t)settled_glyph * s_min_atlas.glyph_bytes;

            for (int py = y0; py < y1; py++) {
                int x0 = bx0, x1 = bx1;
                uint8_t *fb_row;
                if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;

                int sy = py - dst_y;
                const uint8_t *grow = gdata + sy * MIN_GLYPH_STRIDE;
                int dy = py - MIN_BELT_CY;
                int dx0 = x0 - belt_cx;
                int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
                int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;

                for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
                    int sx = px - dst_x;
                    uint8_t level = read_glyph_level(grow, sx);
                    if (level == 0) continue;

                    int d_perp = d_acc >> 10;
                    if (d_perp < -(MIN_PLAQUE_HALF_W - 4) || d_perp > (MIN_PLAQUE_HALF_W - 4)) continue;

                    int s_pix = s_acc >> 10;
                    if (s_pix < -(MIN_PLAQUE_HALF_L - 4) || s_pix > (MIN_PLAQUE_HALF_L - 4)) continue;

                    fb_put_pixel_row(fb_row, px, py, rt->plaque_ink[0].aa[level]);
                }
            }
        }
        return;
    }

    // ---- 4-Sided Square-Prism Retract -> Unidirectional Roll -> Return ----
    uint8_t faces[4];
    get_plaque_faces(min_zheng_ban, min_ke, faces);

    int pdur = render_plaque_duration_ms(steps);
    int p_ret = (PLAQUE_RETRACT_MS * 1000) / pdur;
    int retract_p = 0;
    int flip_p = 0;
    compute_retract_flip_phase(anim_p, p_ret, &retract_p, &flip_p);

    int eff_half_w = MIN_PLAQUE_HALF_W - (MIN_BELT_RETRACT_W * retract_p + 500) / 1000;
    int eff_half_l = MIN_PLAQUE_HALF_L - (MIN_BELT_RETRACT_L * retract_p + 500) / 1000;
    int full_w = 2 * eff_half_w;
    int depth_bias = (retract_p >= 600) ? 1 : 0;
    int sh_off = (2 * (1000 - retract_p) + 500) / 1000;

    const int32_t quarter = TRIG_MAX_ANGLE / 4;
    int total_scaled = flip_p * steps;
    int q_idx = total_scaled / 1000;
    if (q_idx >= steps) q_idx = steps - 1;
    int q_p = total_scaled - q_idx * 1000;
    int32_t local_angle = (ease_in_out_quad(q_p) * quarter) / 1000;

    uint8_t face_a = (uint8_t)((prev_face + q_idx) & 3);
    uint8_t face_b = (uint8_t)((face_a + 1) & 3);
    uint8_t glyph_a = faces[face_a];
    uint8_t glyph_b = faces[face_b];

    int32_t cos_val = cos_lookup(local_angle);
    int32_t sin_val = sin_lookup(local_angle);
    int w_a = (full_w * cos_val) / TRIG_MAX_RATIO;
    int w_b = (full_w * sin_val) / TRIG_MAX_RATIO;
    int total_w = w_a + w_b;
    if (total_w > full_w + 4) {
        w_a = (w_a * (full_w + 4)) / total_w;
        w_b = (full_w + 4) - w_a;
        total_w = full_w + 4;
    }
    if (total_w < 2) total_w = 2;

    int d_left = -(total_w / 2);
    int d_right = d_left + total_w;
    int flip_dir = (sin_fp >= 0) ? 1 : -1;
    int d_seam = (flip_dir > 0) ? (d_left + w_b) : (d_left + w_a);

    PrismFaceSpec left_f, right_f;
    if (flip_dir > 0) {
        init_prism_face(&left_f,  rt, d_left, d_seam,  full_w, depth_bias, glyph_b);
        init_prism_face(&right_f, rt, d_seam, d_right, full_w, depth_bias, glyph_a);
    } else {
        init_prism_face(&left_f,  rt, d_left, d_seam,  full_w, depth_bias, glyph_a);
        init_prism_face(&right_f, rt, d_seam, d_right, full_w, depth_bias, glyph_b);
    }

    int protrude = (2 * sin_lookup(local_angle * 2)) / TRIG_MAX_RATIO;

    int8_t s_half_lut[65];
    int8_t d_orig_lut[65];
    uint16_t s_scale_lut[65];
    for (int d = -32; d <= 32; d++) {
        int dist = d - d_seam;
        if (dist < 0) dist = -dist;
        int sh = eff_half_l + protrude - (protrude * 2 * dist) / total_w;
        if (sh < eff_half_l - 2) sh = eff_half_l - 2;
        if (sh > eff_half_l + 2) sh = eff_half_l + 2;
        s_half_lut[d + 32] = (int8_t)sh;
        s_scale_lut[d + 32] = (uint16_t)((MIN_PLAQUE_HALF_L * 1024 + sh / 2) / sh);

        const PrismFaceSpec *pf = (d < d_seam) ? &left_f : &right_f;
        if (pf->width > 0 && d >= pf->d0 && d <= pf->d1) {
            int rel = (d - pf->d0) * 2 - pf->width;
            d_orig_lut[d + 32] = (int8_t)((rel * MIN_PLAQUE_HALF_W) / pf->width);
        } else {
            d_orig_lut[d + 32] = 0;
        }
    }

    int x_pad_l = d_left - 2;
    int x_pad_r = d_right + sh_off + 3;
    for (int py = scan_y0; py < scan_y1; py++) {
        int dy = py - MIN_BELT_CY;
        int xc_est = belt_cx + (dy * sin_fp) / MIN_COS_FP;
        int x0 = xc_est + x_pad_l;
        int x1 = xc_est + x_pad_r;
        uint8_t *fb_row;
        if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;

        int dx0 = x0 - belt_cx;
        int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
        int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;
        int y_hash = py * 139;

        for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
            int s_pix = s_acc >> 10;
            int d_perp = d_acc >> 10;
            int abs_s = s_pix < 0 ? -s_pix : s_pix;

            if (d_perp < d_left || d_perp > d_right + sh_off) continue;

            int lut_idx = (d_perp >= -32 && d_perp <= 32) ? (d_perp + 32) : 32;
            int s_half_eff = (int)s_half_lut[lut_idx];

            if (sh_off > 0) {
                if ((d_perp > d_right && d_perp <= d_right + sh_off) &&
                    s_pix >= -s_half_eff + sh_off && s_pix <= s_half_eff + sh_off) {
                    fb_put_pixel_row(fb_row, px, py, TONE_BLACK);
                    continue;
                }
                if ((s_pix > s_half_eff && s_pix <= s_half_eff + sh_off) &&
                    d_perp >= d_left + sh_off && d_perp <= d_right + sh_off) {
                    fb_put_pixel_row(fb_row, px, py, TONE_BLACK);
                    continue;
                }
            }

            if (abs_s > s_half_eff || d_perp > d_right) continue;

            if (abs_s == s_half_eff || d_perp == d_left || d_perp == d_right ||
                (left_f.width > 0 && right_f.width > 0 && d_perp == d_seam)) {
                fb_put_pixel_row(fb_row, px, py, TONE_BLACK);
                continue;
            }

            const PrismFaceSpec *pf = (d_perp < d_seam) ? &left_f : &right_f;
            if (pf->width <= 1) {
                fb_put_pixel_row(fb_row, px, py, TONE_BLACK);
                continue;
            }

            int d_orig = (int)d_orig_lut[lut_idx];
            int sc = (int)s_scale_lut[lut_idx];
            int s_orig = (s_pix >= 0) ? ((s_pix * sc) >> 10) : -(((-s_pix) * sc) >> 10);
            int groove_s = s_half_eff - 3;

            uint8_t col;
            if (pf->width >= 6 && (s_pix == -s_half_eff + 1 || d_perp == pf->d0 + 1)) {
                if (s_pix >= s_half_eff - (pf->has_bevel2 ? 2 : 1) ||
                    d_perp >= pf->d1 - (pf->has_bevel2 ? 2 : 1)) {
                    col = pf->mid;
                } else {
                    col = pf->hi;
                }
            } else if (pf->width >= 6 && (s_pix == s_half_eff - 1 || d_perp == pf->d1 - 1)) {
                col = pf->lo;
            } else if (pf->has_bevel2 && (s_pix == -s_half_eff + 2 || d_perp == pf->d0 + 2)) {
                col = (s_pix >= s_half_eff - 2 || d_perp >= pf->d1 - 2)
                    ? pf->mid : pf->base;
            } else if (pf->has_bevel2 && (s_pix == s_half_eff - 2 || d_perp == pf->d1 - 2)) {
                col = pf->mid;
            } else if (pf->has_groove &&
                       ((abs_s == groove_s && d_perp >= pf->groove_d0 && d_perp <= pf->groove_d1) ||
                        ((d_perp == pf->groove_d0 || d_perp == pf->groove_d1) && abs_s <= groove_s))) {
                col = (s_pix == -groove_s || d_perp == pf->groove_d0) ? pf->lo : pf->hi;
            } else {
#ifdef PBL_BW
                (void)y_hash;
                col = pf->base;
#else
                uint32_t h = (uint32_t)(px * 73 + y_hash + (px ^ py) * 19);
                if (pf->tier == 0 && (h & 63) == 0) {
                    col = rt->plaque_lo;
                } else if (pf->width >= 10 &&
                           (s_orig & 7) == 0 &&
                           (d_orig & 3) == 0) {
                    col = pf->mid;
                } else {
                    col = pf->base;
                }
#endif
            }
            fb_put_pixel_row(fb_row, px, py, col);

            if (pf->gdata && d_perp >= pf->d0 + 2 && d_perp <= pf->d1 - 2 && abs_s <= s_half_eff - 3) {
                int dx_orig = (s_orig * sin_fp + d_orig * MIN_COS_FP + 512) >> 10;
                int dy_orig = (s_orig * MIN_COS_FP - d_orig * sin_fp + 512) >> 10;
                int sx = dx_orig + MIN_GLYPH_W / 2;
                int sy = dy_orig + MIN_GLYPH_H / 2;
                if ((unsigned)sx < MIN_GLYPH_W && (unsigned)sy < MIN_GLYPH_H) {
                    const uint8_t *grow = pf->gdata + sy * MIN_GLYPH_STRIDE;
                    uint8_t level = read_glyph_level(grow, sx);
                    if (level > 0) {
                        fb_put_pixel_row(fb_row, px, py, rt->plaque_ink[pf->tier].aa[level]);
                    }
                }
            }
        }
    }

    const PrismFaceSpec *vis_faces[2] = { &left_f, &right_f };
    int sc_inset = (7 * eff_half_l + MIN_PLAQUE_HALF_L / 2) / MIN_PLAQUE_HALF_L;
    if (sc_inset < (MIN_SCREW_SMALL ? 4 : 5)) sc_inset = (MIN_SCREW_SMALL ? 4 : 5);
    const int screw_s[2] = { -(eff_half_l - sc_inset), (eff_half_l - sc_inset) };
    for (int fi = 0; fi < 2; fi++) {
        const PrismFaceSpec *pf = vis_faces[fi];
        if (pf->width < (MIN_SCREW_SMALL ? 14 : 18)) continue;
        int pad = (6 * pf->width + full_w / 2) / full_w;
        if (pad < 3) pad = 3;
        int sd[2] = { pf->d0 + pad, pf->d1 - pad };
        for (int si = 0; si < 2; si++) {
            for (int di = 0; di < 2; di++) {
                int rx = belt_cx + (screw_s[si] * sin_fp + sd[di] * MIN_COS_FP) / 1024;
                int ry = MIN_BELT_CY + (screw_s[si] * MIN_COS_FP - sd[di] * sin_fp) / 1024;
                draw_screw(c, rt, rx, ry);
            }
        }
    }
}

static void draw_plaque_swivel_bearings(const FbCanvas *c, const ResolvedTheme *rt, int sin_fp,
                                        int belt_cx, uint8_t prev_face,
                                        uint8_t curr_face, int anim_p) {
    int steps = render_plaque_steps(prev_face, curr_face);
    bool flipping = (anim_p < 1000 && steps > 0);
    int flip_dir = (sin_fp >= 0) ? 1 : -1;
    int collar_phase = 0;
    int pin_d = 0;
    int eff_half_l = MIN_PLAQUE_HALF_L;
    bool rotating = false;

    if (flipping) {
        int pdur = render_plaque_duration_ms(steps);
        int p_ret = (PLAQUE_RETRACT_MS * 1000) / pdur;
        int retract_p = 0;
        int flip_p = 0;
        compute_retract_flip_phase(anim_p, p_ret, &retract_p, &flip_p);
        eff_half_l = MIN_PLAQUE_HALF_L - (MIN_BELT_RETRACT_L * retract_p + 500) / 1000;
        rotating = (flip_p > 0 && flip_p < 1000);

        const int32_t quarter = TRIG_MAX_ANGLE / 4;
        int total_scaled = flip_p * steps;
        int q_idx = total_scaled / 1000;
        if (q_idx >= steps) q_idx = steps - 1;
        int q_p = total_scaled - q_idx * 1000;
        int q_eased = ease_in_out_quad(q_p);
        int32_t total_angle = q_idx * quarter + (q_eased * quarter) / 1000;
        collar_phase = ((q_idx * 1000 + q_eased) * 7 * flip_dir) / 1000;
        int pin_amp = MIN_SCREW_SMALL ? 3 : 5;
        pin_d = (pin_amp * sin_lookup(total_angle) * flip_dir) / TRIG_MAX_RATIO;
    }

    const int neck_end   = MIN_PLAQUE_HALF_L + (MIN_SCREW_SMALL ? 1 : 2);
    const int collar_end = MIN_PLAQUE_HALF_L + (MIN_SCREW_SMALL ? 4 : 6);
    const int yoke_end   = MIN_PLAQUE_HALF_L + (MIN_SCREW_SMALL ? 6 : 9);
    const int cap_end    = MIN_PLAQUE_HALF_L + (MIN_SCREW_SMALL ? 9 : 13);
    const int max_d      = MIN_SCREW_SMALL ? 6 : 9;
    const int collar_d   = MIN_SCREW_SMALL ? 4 : 6;

    const int signs[2] = { -1, 1 };
    for (int end = 0; end < 2; end++) {
        int sign = signs[end];
        int s_mid = sign * ((MIN_PLAQUE_HALF_L + cap_end) / 2);
        int cx = belt_cx + (s_mid * sin_fp) / 1024;
        int cy = MIN_BELT_CY + (s_mid * MIN_COS_FP) / 1024;

        int y0 = cy - (MIN_SCREW_SMALL ? 12 : 16);
        int y1 = cy + (MIN_SCREW_SMALL ? 12 : 16);
        int x_pad = MIN_SCREW_SMALL ? 10 : 14;
        if (y0 < 0) y0 = 0;
        if (y1 >= SCREEN_H) y1 = SCREEN_H - 1;

        for (int py = y0; py <= y1; py++) {
            int dy = py - MIN_BELT_CY;
            int x0 = cx - x_pad;
            int x1 = cx + x_pad + 1;
            uint8_t *fb_row;
            if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;

            int dx0 = x0 - belt_cx;
            int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
            int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;

            for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
                int s_out = (s_acc >> 10) * sign;
                if (s_out < eff_half_l || s_out > cap_end) continue;

                int d_perp = d_acc >> 10;
                int abs_d = d_perp < 0 ? -d_perp : d_perp;
                if (abs_d > max_d) continue;

                uint8_t col;
                if (s_out == eff_half_l) {
                    if (rotating || abs_d > 3) continue;
                    col = (abs_d == 3) ? TONE_BLACK :
                          (d_perp < 0) ? rt->plaque_hi :
                          (d_perp == 0) ? rt->mech_hi : rt->mech;
                } else if (s_out <= neck_end) {
                    if (abs_d > (MIN_SCREW_SMALL ? 2 : 3)) continue;
                    col = (abs_d >= (MIN_SCREW_SMALL ? 2 : 2)) ? TONE_BLACK :
                          (d_perp == -1) ? rt->plaque_hi :
                          (d_perp == 0) ? rt->mech_hi : rt->mech;
                } else if (s_out <= collar_end) {
                    if (abs_d > collar_d) continue;
                    if (abs_d == collar_d) {
                        col = TONE_BLACK;
                    } else if (s_out == neck_end + 1) {
                        col = (d_perp <= -1) ? rt->plaque_hi :
                              (d_perp <= 2) ? rt->mech_hi : rt->mech;
                    } else if (s_out == collar_end) {
                        col = (d_perp <= -2) ? rt->mech : rt->mech_lo;
                    } else {
                        if (d_perp == pin_d) {
                            col = rt->accent;
                        } else if (((d_perp - collar_phase) & 1) != 0) {
                            col = TONE_BLACK;
                        } else {
                            col = (d_perp <= 0) ? rt->plaque_hi : rt->mech_hi;
                        }
                    }
                } else if (s_out <= yoke_end) {
                    if (abs_d <= 2) {
                        col = (abs_d == 2) ? TONE_BLACK :
                              (d_perp == -1) ? rt->plaque_hi :
                              (d_perp == 0) ? rt->mech_hi : rt->mech;
                    } else if (abs_d == 3 || abs_d == max_d || abs_d == (MIN_SCREW_SMALL ? 4 : 4)) {
                        col = TONE_BLACK;
                    } else if (s_out == collar_end + 1) {
                        col = (d_perp < 0) ? rt->plaque_hi : rt->mech_hi;
                    } else if (abs_d == 5) {
                        col = (d_perp < 0) ? rt->mech_hi : rt->mech;
                    } else if (abs_d == 6 || abs_d == 7) {
                        col = rt->mech;
                    } else {
                        col = (d_perp < 0) ? rt->mech : rt->mech_lo;
                    }
                } else {
                    if (s_out == cap_end || abs_d == max_d) {
                        col = TONE_BLACK;
                    } else if (s_out == yoke_end + 1) {
                        col = (d_perp <= 2) ? rt->mech_hi : rt->mech;
                    } else if (s_out == cap_end - 2 || (MIN_SCREW_SMALL && s_out == cap_end - 1)) {
                        if (d_perp == 0) {
                            col = rt->accent;
                        } else if (abs_d == 1) {
                            col = rt->accent_dim;
                        } else {
                            col = (d_perp < -2) ? rt->mech_hi :
                                  (d_perp > 3) ? rt->mech_lo : rt->mech;
                        }
                    } else {
                        col = (d_perp == 0) ? rt->accent_dim : rt->mech_lo;
                    }
                }
                fb_put_pixel_row(fb_row, px, py, col);
            }
        }
    }
}

static void draw_reading_row_rails(const FbCanvas *c, const ResolvedTheme *rt, int sin_fp,
                                   const int belt_cx[4]) {
    int rail_ys[2] = { MIN_AP_Y0, MIN_AP_Y1 };

    for (int r = 0; r < 2; r++) {
        int ry = rail_ys[r];
        int dy = ry - MIN_BELT_CY;
        int plaque_left_x = belt_cx[3] + (dy * sin_fp) / MIN_COS_FP - MIN_PLAQUE_HALF_W - 1;
        if (plaque_left_x > MIN_RAIL_X0) {
            fb_fill_rect(c, MIN_RAIL_X0, ry - 1, plaque_left_x - MIN_RAIL_X0, 1, rt->mech_hi);
            fb_fill_rect(c, MIN_RAIL_X0, ry,     plaque_left_x - MIN_RAIL_X0, 1, rt->mech);
            fb_fill_rect(c, MIN_RAIL_X0, ry + 1, plaque_left_x - MIN_RAIL_X0, 1, TONE_BLACK);
        }

        int plaque_right_x = belt_cx[3] + (dy * sin_fp) / MIN_COS_FP + MIN_PLAQUE_HALF_W + 2;
        if (plaque_right_x < MIN_RAIL_X1) {
            int rw = MIN_RAIL_X1 - plaque_right_x;
            fb_fill_rect(c, plaque_right_x, ry - 1, rw, 1, rt->mech_hi);
            fb_fill_rect(c, plaque_right_x, ry,     rw, 1, rt->mech);
            fb_fill_rect(c, plaque_right_x, ry + 1, rw, 1, TONE_BLACK);
        }

        int dx_shift = (dy * sin_fp) / MIN_COS_FP;
        for (int k = 0; k < 3; k++) {
            int gx = (belt_cx[k] + belt_cx[k + 1]) / 2 + dx_shift;
#ifdef PBL_BW
            fb_fill_rect(c, gx - 1, ry - 1, 3, 3, TONE_WHITE);
            fb_put_pixel(c, gx, ry, TONE_BLACK);
#else
            fb_fill_rect(c, gx - 2, ry - 2, 5, 5, GColorBlackARGB8);
            fb_fill_rect(c, gx - 1, ry - 1, 3, 3, GColorWhiteARGB8);
            fb_put_pixel(c, gx, ry, rt->accent);
#endif
        }
    }
}

static void draw_pointer_brackets(const FbCanvas *c, const ResolvedTheme *rt) {
    int by0 = MIN_AP_Y0 - 2;
    int by1 = MIN_AP_Y1 + 3;
    int bh = by1 - by0;

#ifdef PBL_BW
    // Slim high-contrast monochrome brackets + black triangles in white collars
    fb_fill_rect(c, MIN_PTR_X_L, by0, 3, bh, rt->mech_hi);
    fb_fill_rect(c, MIN_PTR_X_L + 2, by0, 1, bh, TONE_BLACK);
    fb_fill_rect(c, MIN_PTR_X_L + 1, MIN_BELT_CY - 4, 5, 9, TONE_WHITE);
    fb_fill_rect(c, MIN_PTR_X_L + 2, MIN_BELT_CY - 2, 1, 5, TONE_BLACK);
    fb_fill_rect(c, MIN_PTR_X_L + 3, MIN_BELT_CY - 1, 1, 3, TONE_BLACK);
    fb_put_pixel(c, MIN_PTR_X_L + 4, MIN_BELT_CY, TONE_BLACK);

    fb_fill_rect(c, MIN_PTR_X_R, by0, 3, bh, rt->mech_hi);
    fb_fill_rect(c, MIN_PTR_X_R, by0, 1, bh, TONE_BLACK);
    fb_fill_rect(c, MIN_PTR_X_R - 3, MIN_BELT_CY - 4, 5, 9, TONE_WHITE);
    fb_fill_rect(c, MIN_PTR_X_R - 1, MIN_BELT_CY - 2, 1, 5, TONE_BLACK);
    fb_fill_rect(c, MIN_PTR_X_R - 2, MIN_BELT_CY - 1, 1, 3, TONE_BLACK);
    fb_put_pixel(c, MIN_PTR_X_R - 3, MIN_BELT_CY, TONE_BLACK);
#else
    fb_fill_rect(c, MIN_PTR_X_L, by0, 4, bh, rt->mech);
    fb_fill_rect(c, MIN_PTR_X_L, by0, 1, bh, rt->mech_hi);
    fb_fill_rect(c, MIN_PTR_X_L + 3, by0, 1, bh, GColorBlackARGB8);
    fb_fill_rect(c, MIN_PTR_X_L, MIN_AP_Y0 - 2, 5, 5, rt->mech_hi);
    fb_put_pixel(c, MIN_PTR_X_L + 2, MIN_AP_Y0, rt->mech_lo);
    fb_fill_rect(c, MIN_PTR_X_L, MIN_AP_Y1 - 2, 5, 5, rt->mech_hi);
    fb_put_pixel(c, MIN_PTR_X_L + 2, MIN_AP_Y1, rt->mech_lo);
    fb_fill_rect(c, MIN_PTR_X_L + 2, MIN_BELT_CY - 4, 6, 9, GColorBlackARGB8);
    fb_fill_rect(c, MIN_PTR_X_L + 3, MIN_BELT_CY - 3, 5, 7, GColorWhiteARGB8);
    fb_fill_rect(c, MIN_PTR_X_L + 4, MIN_BELT_CY - 2, 1, 5, rt->accent);
    fb_fill_rect(c, MIN_PTR_X_L + 5, MIN_BELT_CY - 1, 1, 3, rt->accent);
    fb_put_pixel(c, MIN_PTR_X_L + 6, MIN_BELT_CY, rt->accent);

    fb_fill_rect(c, MIN_PTR_X_R, by0, 4, bh, rt->mech);
    fb_fill_rect(c, MIN_PTR_X_R, by0, 1, bh, rt->mech_hi);
    fb_fill_rect(c, MIN_PTR_X_R + 3, by0, 1, bh, GColorBlackARGB8);
    fb_fill_rect(c, MIN_PTR_X_R - 1, MIN_AP_Y0 - 2, 5, 5, rt->mech_hi);
    fb_put_pixel(c, MIN_PTR_X_R + 1, MIN_AP_Y0, rt->mech_lo);
    fb_fill_rect(c, MIN_PTR_X_R - 1, MIN_AP_Y1 - 2, 5, 5, rt->mech_hi);
    fb_put_pixel(c, MIN_PTR_X_R + 1, MIN_AP_Y1, rt->mech_lo);
    fb_fill_rect(c, MIN_PTR_X_R - 3, MIN_BELT_CY - 4, 6, 9, GColorBlackARGB8);
    fb_fill_rect(c, MIN_PTR_X_R - 3, MIN_BELT_CY - 3, 5, 7, GColorWhiteARGB8);
    fb_fill_rect(c, MIN_PTR_X_R, MIN_BELT_CY - 2, 1, 5, rt->accent);
    fb_fill_rect(c, MIN_PTR_X_R - 1, MIN_BELT_CY - 1, 1, 3, rt->accent);
    fb_put_pixel(c, MIN_PTR_X_R - 2, MIN_BELT_CY, rt->accent);
#endif
}

static void draw_single_slanted_belt(const FbCanvas *c, const ResolvedTheme *rt, int sin_fp,
                                     int belt_idx, int belt_cx,
                                     uint8_t prev_g, uint8_t curr_g,
                                     bool uppercase, bool jp_daiji, bool use_nian_sa,
                                     bool pad_zero, bool use_arabic,
                                     bool min_zheng_ban, int anim_p) {
    uint8_t seq[16];
    int len = get_belt_track(belt_idx, uppercase, jp_daiji, use_nian_sa, pad_zero,
                             use_arabic, min_zheng_ban, seq);
    int idx_curr = find_in_track(seq, len, curr_g);
    int steps = 0;
    if (anim_p < 1000 && prev_g != curr_g) {
        int idx_prev = find_in_track(seq, len, prev_g);
        steps = (idx_curr - idx_prev + len) % len;
    }
    int offset_s = calc_unidir_offset(steps, MIN_S_PITCH, anim_p);

    int scan_y0 = MIN_BELT_CY - MIN_SCAN_HALF_Y;
    int scan_y1 = MIN_BELT_CY + MIN_SCAN_HALF_Y;
    if (scan_y0 < 0) scan_y0 = 0;
    if (scan_y1 > SCREEN_H) scan_y1 = SCREEN_H;

    uint8_t paper0 = rt->paper[0];
    uint8_t paper1 = rt->paper[1];
    uint8_t paper2 = rt->paper[2];
    uint8_t speckle = rt->paper_speckle;
    (void)speckle;

    for (int py = scan_y0; py < scan_y1; py++) {
        int dy = py - MIN_BELT_CY;
        int xc_est = belt_cx + (dy * sin_fp) / MIN_COS_FP;
        int x0 = xc_est - MIN_BELT_SCAN_X;
        int x1 = xc_est + MIN_BELT_SCAN_X;
        uint8_t *fb_row;
        if (!fb_clip_row_x(c, py, &x0, &x1, &fb_row)) continue;

        int dx0 = x0 - belt_cx;
        int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
        int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;
        int y_hash = py * 139;
        (void)y_hash;

        for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
            int s_pix = s_acc >> 10;
            int abs_s = s_pix < 0 ? -s_pix : s_pix;
            if (abs_s > MIN_HALF_L) continue;

            int d_perp = d_acc >> 10;
            int abs_d = d_perp < 0 ? -d_perp : d_perp;

            if (abs_d <= MIN_HALF_W) {
                uint8_t col;
                if ((abs_d == MIN_SPROCKET_D0 || abs_d == MIN_SPROCKET_D1) &&
                    (((s_pix - offset_s) & 7) < 2)) {
                    col = rt->chassis_bg;
                } else {
                    int edge_dist = MIN_HALF_L - abs_s;
#ifdef PBL_BW
                    col = (edge_dist <= 1) ? paper2 :
                          (edge_dist <= 3) ? paper1 : paper0;
#else
                    if (edge_dist <= 1) {
                        col = paper2;
                    } else if (edge_dist == 2) {
                        col = ((px ^ py) & 1) ? paper2 : paper1;
                    } else if (edge_dist <= 5) {
                        col = paper1;
                    } else if (edge_dist <= 7) {
                        col = ((px ^ py) & 1) ? paper1 : paper0;
                    } else {
                        col = (((px * 73 + y_hash + (px ^ py) * 19) & 63) == 0)
                            ? speckle : paper0;
                    }
#endif
                }
                fb_put_pixel_row(fb_row, px, py, col);
            } else if (abs_d == MIN_EDGE_W) {
                fb_put_pixel_row(fb_row, px, py, rt->mech);
            } else if (d_perp == MIN_EDGE_W + 1 || d_perp == MIN_EDGE_W + 2) {
                fb_put_pixel_row(fb_row, px, py, TONE_BLACK);
            }
        }
    }

    if (use_arabic && belt_idx == 0) {
        int m_out = MIN_HALF_L - 7;
        int m_in  = MIN_HALF_L / 2 - 2;
        int mark_s[4] = { -m_out, -m_in, m_in, m_out };
        for (int i = 0; i < 4; i++) {
            int cx = belt_cx + (mark_s[i] * sin_fp) / 1024;
            int cy = MIN_BELT_CY + (mark_s[i] * MIN_COS_FP) / 1024;
            int half_len = (i == 0 || i == 3) ? (MIN_SCREW_SMALL ? 5 : 7) : (MIN_SCREW_SMALL ? 3 : 4);
            for (int k = -half_len; k <= half_len; k++) {
                int px = cx + k;
                int s_pix = belt_s_coord(px - belt_cx, cy - MIN_BELT_CY, sin_fp);
                if (s_pix >= -MIN_HALF_L && s_pix <= MIN_HALF_L) {
                    fb_put_pixel(c, px, cy, rt->min_ink.dim);
                }
            }
        }
    } else {
        int center_rel = -(offset_s / MIN_S_PITCH);
        for (int rel = center_rel - 3; rel <= center_rel + 3; rel++) {
            int s_pos = offset_s + rel * MIN_S_PITCH;
            if (s_pos < -(MIN_HALF_L + 22) || s_pos > (MIN_HALF_L + 22)) continue;

            int seq_idx = ((idx_curr + rel) % len + len) % len;
            blit_slanted_belt_glyph(c, rt, sin_fp, belt_cx, seq[seq_idx], s_pos);

            int sep_s = s_pos - (MIN_S_PITCH / 2);
            int sx = belt_cx + fp_div_1024_round(sep_s * sin_fp);
            int sy = MIN_BELT_CY + fp_div_1024_round(sep_s * MIN_COS_FP);
            int half_sep = MIN_SCREW_SMALL ? 3 : 4;
            for (int k = -half_sep; k <= half_sep; k++) {
                int px = sx + k;
                int s_pix = belt_s_coord(px - belt_cx, sy - MIN_BELT_CY, sin_fp);
                if (s_pix >= -MIN_HALF_L && s_pix <= MIN_HALF_L) {
                    fb_put_pixel(c, px, sy, rt->min_ink.dim);
                }
            }
        }
    }

    draw_slanted_roller(c, rt, sin_fp, belt_cx, -(MIN_HALF_L + MIN_ROLLER_THICK));
    draw_slanted_roller(c, rt, sin_fp, belt_cx, MIN_HALF_L + 1);
}

static void draw_minute_treads(const FbCanvas *c,
                               const WatchDisplayState *state,
                               const ResolvedTheme *rt) {
    int sin_fp = state->min_slope_reverse ? -MIN_SIN_FP : MIN_SIN_FP;
    int dir = (sin_fp >= 0) ? 1 : -1;

    for (int i = 0; i < 3; i++) {
        draw_single_slanted_belt(c, rt, sin_fp, i, MIN_BELT_CX[i],
                                 state->prev_min_slots[i], state->min_slots[i],
                                 state->min_uppercase, state->jp_daiji,
                                 state->use_nian_sa, state->min_pad_zero,
                                 state->use_arabic, state->min_zheng_ban,
                                 state->min_anim_p[i]);
    }

    for (int i = 0; i < 3; i++) {
        int ps_top = -(MIN_HALF_L + (MIN_ROLLER_THICK > 2 ? 2 : 1));
        int pd_top = (MIN_EDGE_W - 1) * dir;
        int ptx = MIN_BELT_CX[i] + (ps_top * sin_fp + pd_top * MIN_COS_FP) / 1024;
        int pty = MIN_BELT_CY + (ps_top * MIN_COS_FP - pd_top * sin_fp) / 1024;
        draw_screw(c, rt, ptx, pty);

        int ps_bot = (MIN_HALF_L + (MIN_ROLLER_THICK > 2 ? 2 : 1));
        int pd_bot = -(MIN_EDGE_W - 1) * dir;
        int pbx = MIN_BELT_CX[i] + (ps_bot * sin_fp + pd_bot * MIN_COS_FP) / 1024;
        int pby = MIN_BELT_CY + (ps_bot * MIN_COS_FP - pd_bot * sin_fp) / 1024;
        draw_screw(c, rt, pbx, pby);
    }

    draw_reading_row_rails(c, rt, sin_fp, MIN_BELT_CX);

    draw_slanted_plaque(c, rt, sin_fp, MIN_BELT_CX[3],
                        state->prev_plaque_face, state->plaque_face,
                        state->min_slots[3], state->min_zheng_ban,
                        state->min_ke, state->min_anim_p[3]);

    int brg_s = MIN_HALF_L + (MIN_SCREW_SMALL ? 4 : 6);
    for (int i = 0; i < 3; i++) {
        int tx = MIN_BELT_CX[i] + (-brg_s * sin_fp) / 1024;
        int ty = MIN_BELT_CY + (-brg_s * MIN_COS_FP) / 1024;
        draw_roller_bearing(c, rt, tx, ty);

        int bx = MIN_BELT_CX[i] + (brg_s * sin_fp) / 1024;
        int by = MIN_BELT_CY + (brg_s * MIN_COS_FP) / 1024;
        draw_roller_bearing(c, rt, bx, by);
    }

    draw_plaque_swivel_bearings(c, rt, sin_fp, MIN_BELT_CX[3],
                                state->prev_plaque_face, state->plaque_face,
                                state->min_anim_p[3]);

    draw_pointer_brackets(c, rt);
}

// ==================== Bottom Date Flip Blocks ====================

static void draw_date_section(const FbCanvas *c,
                              const WatchDisplayState *state,
                              const ResolvedTheme *rt) {
    for (int i = 0; i < 7; i++) {
        int tx = DATE_X0 + i * DATE_PITCH;
        draw_cube_flip_tile(c, rt, &s_date_atlas, rt->date_ink,
                            state->prev_date[i], state->date[i],
                            tx, DATE_Y, DATE_W, DATE_H, DATE_PAD_X, DATE_PAD_Y,
                            state->date_anim_p, DATE_SHAFT_Y);
    }
}

// ==================== Interlocking Flat Sleep Shutters ====================

static inline int shutter_calc_shift(int p) {
    int eased = ease_in_out_quad(p);
    int travel = (SCREEN_H / 2) + SHUTTER_TOOTH_H + 3;
    return (travel * (1000 - eased) + 500) / 1000;
}

static inline void fill_shutter_shoulder_span(const FbCanvas *c, uint8_t *row,
                                              int py, int a, int b,
                                              uint8_t slat_base, uint8_t slat_grain,
                                              bool rev) {
    fb_fill_span(c, py, a, b, slat_base);
    if ((py & 1) == 0) {
#ifdef PBL_BW
        const int g_step = 16;
        const int g_mask = 15;
#else
        const int g_step = 8;
        const int g_mask = 7;
#endif
        int rem = (rev ? (a - py) : (a + py)) & g_mask;
        int first = a + ((g_step - rem) & g_mask);
        for (int px = first; px < b; px += g_step) {
            fb_put_pixel_row(row, px, py, slat_grain);
        }
    }
}

static void draw_sleep_shutter(const FbCanvas *c,
                               const WatchDisplayState *state,
                               const ResolvedTheme *rt) {
    int p = state->shutter_close_p;
    if (p <= 0) return;
    if (p > 1000) p = 1000;

    const int y_mid = SCREEN_H / 2;
    const int shift = shutter_calc_shift(p);
    const bool rev = state->min_slope_reverse;

#ifdef PBL_BW
    // High-contrast monochrome alignment: crisp white machined jaws + dark brushed-iron slats
    const uint8_t jaw_base    = TONE_WHITE;
    const uint8_t jaw_hi      = TONE_WHITE;
    const uint8_t jaw_lo      = TONE_MID;
    const uint8_t slat_base   = TONE_BLACK;
    const uint8_t slat_grain  = TONE_WHITE;
    const uint8_t slat_hi     = TONE_WHITE;
    const uint8_t shoulder_hi = TONE_MID;
    const uint8_t seam_col    = TONE_BLACK;
    const uint8_t shadow_col  = TONE_BLACK;
    const uint8_t accent_col  = TONE_BLACK;
#else
    // Color alignment: plaque-material machined jaws + chassis-style brushed dark-steel slats
    const uint8_t jaw_base    = rt->plaque_base;
    const uint8_t jaw_hi      = rt->plaque_hi;
    const uint8_t jaw_lo      = rt->plaque_lo;
    const uint8_t slat_base   = rt->mech;
    const uint8_t slat_grain  = rt->mech_lo;
    const uint8_t slat_hi     = rt->mech_hi;
    const uint8_t shoulder_hi = slat_hi;
    const uint8_t seam_col    = GColorBlackARGB8;
    const uint8_t shadow_col  = GColorBlackARGB8;
    const uint8_t accent_col  = rt->accent;
#endif

    // Header height gives clean solid room behind the trapezoidal jaw (matching plaque proportions)
    const int header_h = SHUTTER_TOOTH_H + (SCREEN_W < 180 ? 10 : 14);
    const int top_base = y_mid - shift;
    const int bot_base = y_mid + shift;
    const int half_period = SHUTTER_HALF_CREST + SHUTTER_SLOPE + SHUTTER_HALF_VALLEY;

#if SHUTTER_RAIL_W > 0
    const int rect_wx0 = (SCREEN_W < 180) ? (SHUTTER_RAIL_W + 8) : (SHUTTER_RAIL_W + 13);
    const int rect_wx1 = SCREEN_W - 1 - rect_wx0;
#else
    // Cache per-slat horizontal washi inlay window bounds [x0, x1] at closed rest position
    // so rigid slats maintain constant width and never stretch/shrink while sliding on round gabbro
    if (!s_slat_win_ready) {
        for (int half = 0; half < 2; half++) {
            for (int si = 0; si < 12; si++) {
                int top_d = header_h + si * SHUTTER_SLAT_H;
                int y_a = (half == 0) ? (y_mid - (top_d + SHUTTER_SLAT_H - 2))
                                      : (y_mid + top_d + 1);
                int y_b = (half == 0) ? (y_mid - (top_d + 1))
                                      : (y_mid + top_d + SHUTTER_SLAT_H - 2);
                if (y_a < 0) y_a = 0;
                if (y_a >= SCREEN_H) y_a = SCREEN_H - 1;
                if (y_b < 0) y_b = 0;
                if (y_b >= SCREEN_H) y_b = SCREEN_H - 1;
                int lim_l = (int)c->min_x[y_a];
                if ((int)c->min_x[y_b] > lim_l) lim_l = (int)c->min_x[y_b];
                int lim_r = (int)c->max_x[y_a];
                if ((int)c->max_x[y_b] < lim_r) lim_r = (int)c->max_x[y_b];
                int wx0 = lim_l + 18;
                int wx1 = lim_r - 18;
                if (wx1 - wx0 >= 24) {
                    s_slat_win_x0[half][si] = (int16_t)wx0;
                    s_slat_win_x1[half][si] = (int16_t)wx1;
                } else {
                    s_slat_win_x0[half][si] = 1;
                    s_slat_win_x1[half][si] = 0;
                }
            }
        }
        s_slat_win_ready = true;
    }
#endif

    const int top_slat_y_lim = top_base - header_h;
    const int bot_slat_y_lim = bot_base + header_h;
    const int gap_y0 = y_mid + SHUTTER_TOOTH_H - shift + 3;
    const int gap_y1 = y_mid - SHUTTER_TOOTH_H + shift - 3;

    for (int py = 0; py < SCREEN_H; py++) {
        if (shift > 0 && py >= gap_y0 && py <= gap_y1) continue;

        int x0 = 0, x1 = SCREEN_W;
        uint8_t *row;
        if (!fb_clip_row_x(c, py, &x0, &x1, &row)) continue;

#ifndef PBL_BW
        int y_hash = py * 139;
#endif

        // Fast path: pure-slat rows (guaranteed >= header_h from jaw seam across all px)
        if (py <= top_slat_y_lim || py >= bot_slat_y_lim) {
            bool is_top = (py <= top_slat_y_lim);
            int dist = is_top ? (top_base - py) : (py - bot_base);
            int slat_off = dist - header_h;
            int slat_idx = slat_off / SHUTTER_SLAT_H;
            int slat_local = slat_off % SHUTTER_SLAT_H;
            int slat_y = is_top ? (SHUTTER_SLAT_H - 1 - slat_local) : slat_local;

            if (slat_y == 0) {
                // 1px upper metal rim / dark joint edge of this slat
                fb_fill_span(c, py, x0, x1, seam_col);
                continue;
            }
            if (slat_y == SHUTTER_SLAT_H - 1) {
                // 1px lower metal rim of this slat (meets next slat's slat_y==0 for exact 2px spacing)
                fb_fill_span(c, py, x0, x1, slat_base);
                continue;
            }

#if SHUTTER_RAIL_W > 0
            int wx0 = (slat_idx < 12) ? rect_wx0 : 1;
            int wx1 = (slat_idx < 12) ? rect_wx1 : 0;
#else
            int half_id = is_top ? 0 : 1;
            int wx0 = (slat_idx < 12) ? s_slat_win_x0[half_id][slat_idx] : 1;
            int wx1 = (slat_idx < 12) ? s_slat_win_x1[half_id][slat_idx] : 0;
#endif
            if (wx0 >= wx1) {
                if (slat_y == 1) {
                    fb_fill_span(c, py, x0, x1, shoulder_hi);
                } else {
                    fill_shutter_shoulder_span(c, row, py, x0, x1, slat_base, slat_grain, rev);
                }
                continue;
            }

            // Left steel shoulder
            int ls1 = (x1 < wx0) ? x1 : wx0;
            if (x0 < ls1) {
                if (slat_y == 1) {
                    fb_fill_span(c, py, x0, ls1, shoulder_hi);
                } else {
                    fill_shutter_shoulder_span(c, row, py, x0, ls1, slat_base, slat_grain, rev);
                }
            }

            // Washi paper aperture + 1px vertical metal edges + 1px inner chamfer corners
            if (wx0 >= x0 && wx0 < x1) {
                fb_put_pixel_row(row, wx0, py, seam_col);
            }
            if (wx1 >= x0 && wx1 < x1) {
                fb_put_pixel_row(row, wx1, py, seam_col);
            }
            int in0 = (x0 > wx0 + 1) ? x0 : (wx0 + 1);
            int in1 = (x1 < wx1) ? x1 : wx1;
            if (in0 < in1) {
#ifdef PBL_BW
                fb_fill_span(c, py, in0, in1, rt->paper[0]);
#else
                memset(row + in0, rt->paper[0], (size_t)(in1 - in0));
                uint8_t speck = rt->paper_speckle;
                int acc = in0 * 73 + y_hash;
                for (int px = in0; px < in1; px++, acc += 73) {
                    if ((((uint32_t)(acc + (px ^ py) * 19)) & 63U) == 0U) {
                        row[px] = speck;
                    }
                }
#endif
            }
            if (slat_y == 1 || slat_y == SHUTTER_SLAT_H - 2) {
                if (wx0 + 1 >= x0 && wx0 + 1 < x1 && wx0 + 1 < wx1) {
                    fb_put_pixel_row(row, wx0 + 1, py, slat_base);
                }
                if (wx1 - 1 >= x0 && wx1 - 1 < x1 && wx1 - 1 > wx0) {
                    fb_put_pixel_row(row, wx1 - 1, py, slat_base);
                }
            }

            // Right steel shoulder + aperture lip highlight
            int rs0 = (x0 > wx1 + 1) ? x0 : (wx1 + 1);
            if (rs0 < x1) {
                if (slat_y == 1) {
                    fb_fill_span(c, py, rs0, x1, shoulder_hi);
                } else {
                    fill_shutter_shoulder_span(c, row, py, rs0, x1, slat_base, slat_grain, rev);
                    if (wx1 + 1 >= x0 && wx1 + 1 < x1) {
                        fb_put_pixel_row(row, wx1 + 1, py, shoulder_hi);
                    }
                }
            }
            continue;
        }

        // Jaw & interlocking transition zone (dist < header_h guaranteed whenever py <= te || py >= be)
        for (int px = x0; px < x1; px++) {
            int s = (int)s_shutter_seam_y[px];
            int te = s - shift;
            int be = s + shift;

            if (py <= te || py >= be) {
                bool is_top = (py <= te);
                int dy = is_top ? (te - py) : (py - be);
                uint8_t packed = s_shutter_step_packed[px];
                int st = is_top ? (packed & 0x0F) : (packed >> 4);
                int bw = (st > 1) ? ((st + 1) / 2) : 1;
                int bev = (st > 1) ? 2 : 1;
                int dist = is_top ? (top_base - py) : (py - bot_base);
                uint8_t col;

                if (dy < bw) {
                    // Bold 1px black interlocking jaw contour (matches plaque & block outlines)
                    col = seam_col;
                } else if (dy < bw + bev) {
                    // Crisp machined bevel along the trapezoidal teeth
                    col = is_top ? jaw_lo : jaw_hi;
                } else {
                    // Machined flat interlocking jaw plate (styled identically to draw_slanted_plaque)
                    int jaw_back = header_h - dist; // distance from back edge of jaw (1..header_h)
                    if (jaw_back == 1) {
                        col = seam_col;
                    } else if (jaw_back == 2) {
                        col = is_top ? jaw_hi : jaw_lo;
                    } else if (jaw_back == 4 && px > SHUTTER_RAIL_W + 6 && px < SCREEN_W - SHUTTER_RAIL_W - 7) {
                        // Signature recessed double-line hairline inset (matches plaque inner frame)
                        col = is_top ? jaw_lo : jaw_hi;
                    } else {
#ifdef PBL_BW
                        col = jaw_base;
#else
                        uint32_t h = (uint32_t)(px * 73 + y_hash + (px ^ py) * 19);
                        if ((h & 63) == 0) {
                            col = jaw_lo;
                        } else if (((px & 7) == 0) && ((py & 3) == 0)) {
                            col = rt->plaque_mid;
                        } else {
                            col = jaw_base;
                        }
#endif
                        // Crisp alignment lock notch centered on each protruding trapezoidal tooth
                        int r_cx = (int)s_shutter_tooth_r[px];
                        int tooth_r = is_top ? r_cx : (half_period - r_cx);
                        if (tooth_r <= 2 && dy >= bw + bev + 2 && dy <= bw + bev + 4) {
                            if (tooth_r <= 1 && dy == bw + bev + 3) {
                                col = accent_col;
                            } else {
                                col = seam_col;
                            }
                        }
                    }
                }
                fb_put_pixel_row(row, px, py, col);
            } else if (shift > 0) {
                // Crisp 2px black drop shadow cast onto underlying dial while shutters glide
                if (py <= te + 2 || py >= be - 2) {
                    fb_put_pixel_row(row, px, py, shadow_col);
                }
            }
        }
    }

    // Side structural guide rails (rectangular platforms, matching skeleton bridges)
#if SHUTTER_RAIL_W > 0
    int te_l = (int)s_shutter_seam_y[0] - shift;
    int be_l = (int)s_shutter_seam_y[0] + shift;
    for (int py = 0; py < SCREEN_H; py++) {
        if (py <= te_l || py >= be_l) {
            fb_fill_span(c, py, 0, SHUTTER_RAIL_W - 1, slat_base);
            fb_put_pixel(c, SHUTTER_RAIL_W - 1, py, seam_col);
            fb_put_pixel(c, SHUTTER_RAIL_W, py, slat_hi);

            fb_put_pixel(c, SCREEN_W - SHUTTER_RAIL_W - 1, py, slat_hi);
            fb_put_pixel(c, SCREEN_W - SHUTTER_RAIL_W, py, seam_col);
            fb_fill_span(c, py, SCREEN_W - SHUTTER_RAIL_W + 1, SCREEN_W, slat_base);
        }
    }
#endif

    // Signature watchmaker slotted screws anchored into each slat's rigid steel shoulders
#if SHUTTER_RAIL_W > 0
    const int screw_inset = (SCREEN_W < 180) ? 4 : 6;
#endif
    for (int half = 0; half < 2; half++) {
        for (int slat_idx = 0; slat_idx < 12; slat_idx++) {
            int center_dist = header_h + slat_idx * SHUTTER_SLAT_H + (SHUTTER_SLAT_H / 2);
            int ry = (half == 0) ? (top_base - center_dist) : (bot_base + center_dist);
            if (ry < 5 || ry > SCREEN_H - 6) continue;

#if SHUTTER_RAIL_W > 0
            int rx_l = SHUTTER_RAIL_W + screw_inset;
            int rx_r = SCREEN_W - SHUTTER_RAIL_W - screw_inset - 1;
            draw_screw(c, rt, rx_l, ry);
            draw_screw(c, rt, rx_r, ry);
#else
            int wx0 = s_slat_win_x0[half][slat_idx];
            int wx1 = s_slat_win_x1[half][slat_idx];
            int rx_l, rx_r;
            if (wx0 < wx1) {
                rx_l = wx0 - 6;
                rx_r = wx1 + 6;
            } else {
                int ry_closed = (half == 0) ? (y_mid - center_dist) : (y_mid + center_dist);
                if (ry_closed < 5 || ry_closed > SCREEN_H - 6) continue;
                int row_min = (int)c->min_x[ry_closed];
                int row_max = (int)c->max_x[ry_closed];
                if (row_max - row_min < 54) continue;
                rx_l = row_min + 13;
                rx_r = row_max - 13;
            }
            if (rx_l >= (int)c->min_x[ry] + 2 && rx_l <= (int)c->max_x[ry] - 2) {
                draw_screw(c, rt, rx_l, ry);
            }
            if (rx_r >= (int)c->min_x[ry] + 2 && rx_r <= (int)c->max_x[ry] - 2) {
                draw_screw(c, rt, rx_r, ry);
            }
#endif
        }
    }

    // Signature watchmaker screws / accent jewel bearings anchored along the machined jaw bar
    const int jaw_mid_dist = SHUTTER_TOOTH_H + (header_h - SHUTTER_TOOTH_H) / 2;
    for (int half = 0; half < 2; half++) {
        int jy = (half == 0) ? (top_base - jaw_mid_dist) : (bot_base + jaw_mid_dist);
        if (jy < 5 || jy > SCREEN_H - 6) continue;
        draw_roller_bearing(c, rt, SCREEN_W / 2, jy);
#if SHUTTER_RAIL_W > 0
        int sx_l = SHUTTER_RAIL_W + screw_inset;
        int sx_r = SCREEN_W - SHUTTER_RAIL_W - screw_inset - 1;
        draw_screw(c, rt, sx_l, jy);
        draw_screw(c, rt, sx_r, jy);
#else
        int jy_closed = (half == 0) ? (y_mid - jaw_mid_dist) : (y_mid + jaw_mid_dist);
        int sx_l = (int)c->min_x[jy_closed] + 22;
        int sx_r = (int)c->max_x[jy_closed] - 22;
        if (sx_l >= (int)c->min_x[jy] + 2 && sx_l <= (int)c->max_x[jy] - 2) {
            draw_screw(c, rt, sx_l, jy);
        }
        if (sx_r >= (int)c->min_x[jy] + 2 && sx_r <= (int)c->max_x[jy] - 2) {
            draw_screw(c, rt, sx_r, jy);
        }
#endif
    }
}

// ==================== Full Frame Render ====================

void render_draw(GContext *ctx, const WatchDisplayState *state) {
    if (!ctx || !state) return;

    GBitmap *fb = graphics_capture_frame_buffer(ctx);
    if (!fb) return;

#if defined(PBL_ROUND)
    for (int y = 0; y < SCREEN_H; y++) {
        GBitmapDataRowInfo info = gbitmap_get_data_row_info(fb, (uint16_t)y);
        s_canvas.rows[y] = info.data;
        s_canvas.min_x[y] = info.min_x;
        s_canvas.max_x[y] = info.max_x;
    }
#else
    s_canvas.data = gbitmap_get_data(fb);
    s_canvas.stride = (int)gbitmap_get_bytes_per_row(fb);
#endif

    const ResolvedTheme *rt = get_resolved_theme(state);

    if (state->shutter_close_p < 1000) {
        int top_cover_y = -1;
        int bot_cover_y = SCREEN_H;
        if (state->shutter_close_p > 0) {
            int shift = shutter_calc_shift(state->shutter_close_p);
            top_cover_y = (SCREEN_H / 2) - SHUTTER_TOOTH_H - shift;
            bot_cover_y = (SCREEN_H / 2) + SHUTTER_TOOTH_H + shift;
        }
        draw_mechanical_chassis(&s_canvas, state, rt);
        if (top_cover_y < HOUR_Y + HOUR_H + 3) {
            draw_hour_section(&s_canvas, state, rt);
        }
        if (top_cover_y < WEEK_ROLLER_BOT_Y + WEEK_ROLLER_H) {
            draw_weekday_tread(&s_canvas, state, rt);
        }
        draw_minute_treads(&s_canvas, state, rt);
        if (bot_cover_y > DATE_Y - 3) {
            draw_date_section(&s_canvas, state, rt);
        }
    }
    if (state->shutter_close_p > 0) {
        draw_sleep_shutter(&s_canvas, state, rt);
    }
    draw_case_bezel(&s_canvas, rt);

    graphics_release_frame_buffer(ctx, fb);
}
