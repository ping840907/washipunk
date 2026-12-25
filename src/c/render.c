#include "render.h"
#include "glyph_atlas.h"
#include <stdlib.h>
#include <string.h>

#define SCREEN_W 200
#define SCREEN_H 228

// 4 individual slanted minute belts tilted +12 deg clockwise from vertical (\)
// sin(12°) ≈ 0.2079 (213/1024), cos(12°) ≈ 0.9781 (1002/1024)
#define MIN_SIN_FP 213
#define MIN_COS_FP 1002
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

typedef struct {
    uint8_t *data;
    uint16_t width;
    uint16_t height;
    uint16_t stride;
    uint16_t glyph_bytes;
    uint8_t count;
} GlyphAtlas;

typedef struct {
    uint8_t aa[4];    // 0=unused, 1..3 = 2-bit ink levels blended on paper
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
    InkRamp tread_dim_ink; // custom color for exposed non-current tread glyphs
    InkRamp tread_dim_shadow_ink[2]; // darkened dim ink on tread end-of-belt curvature shadows
} ResolvedTheme;

static GlyphAtlas s_hour_atlas;
static GlyphAtlas s_week_atlas;
static GlyphAtlas s_min_atlas;
static GlyphAtlas s_date_atlas;

// Cached theme resolution (recomputed only when WatchTheme changes)
static WatchTheme s_cached_theme_key;
static ResolvedTheme s_cached_rt;
static bool s_theme_cache_valid = false;

// Precomputed 35x35 atan2_lookup(dy, dx) table for gear radii up to 17px (~2.4 KB BSS, 0 heap)
#define GEAR_LUT_MAX_R 17
#define GEAR_LUT_DIM (2 * GEAR_LUT_MAX_R + 1)
static uint16_t s_gear_atan2_lut[GEAR_LUT_DIM][GEAR_LUT_DIM];

static void init_gear_atan2_lut(void) {
    for (int dy = -GEAR_LUT_MAX_R; dy <= GEAR_LUT_MAX_R; dy++) {
        for (int dx = -GEAR_LUT_MAX_R; dx <= GEAR_LUT_MAX_R; dx++) {
            s_gear_atan2_lut[dy + GEAR_LUT_MAX_R][dx + GEAR_LUT_MAX_R] =
                (uint16_t)(atan2_lookup((int16_t)dy, (int16_t)dx) & 0xFFFF);
        }
    }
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
    s_theme_cache_valid = false;
    bool ok = true;
    ok &= load_atlas(RESOURCE_ID_GLYPH_ATLAS_HOUR, &s_hour_atlas,
                     HOUR_GLYPH_W, HOUR_GLYPH_H, HOUR_GLYPH_STRIDE, HOUR_GLYPH_BYTES, HOUR_GLYPH_COUNT);
    ok &= load_atlas(RESOURCE_ID_GLYPH_ATLAS_WEEK, &s_week_atlas,
                     WEEK_GLYPH_W, WEEK_GLYPH_H, WEEK_GLYPH_STRIDE, WEEK_GLYPH_BYTES, WEEK_GLYPH_COUNT);
    ok &= load_atlas(RESOURCE_ID_GLYPH_ATLAS_MIN, &s_min_atlas,
                     MIN_GLYPH_W, MIN_GLYPH_H, MIN_GLYPH_STRIDE, MIN_GLYPH_BYTES, MIN_GLYPH_COUNT);
    ok &= load_atlas(RESOURCE_ID_GLYPH_ATLAS_DATE, &s_date_atlas,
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
    s_theme_cache_valid = false;
}

// ==================== 64-Color Theme Interpolation ====================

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

    // Metallic plaque derived from paper color, one tier darker for brushed-metal depth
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

static const ResolvedTheme *get_resolved_theme(const WatchTheme *src) {
    if (!s_theme_cache_valid || memcmp(&s_cached_theme_key, src, sizeof(WatchTheme)) != 0) {
        resolve_theme(src, &s_cached_rt);
        s_cached_theme_key = *src;
        s_theme_cache_valid = true;
    }
    return &s_cached_rt;
}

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

// Fixed-pixel mechanical detent overshoot for unidirectional rolling:
// uses ease-in-out so intermediate characters visibly scroll through the
// reading window without jumping past on the first frame, eases from
// +steps*pitch down to -3px, then settles cleanly back to 0px.
static int calc_unidir_offset(int steps, int pitch, int anim_p) {
    if (anim_p >= 1000 || steps <= 0) return 0;
    int total = steps * pitch;
    if (anim_p < 820) {
        int u = (anim_p * 1000) / 820;
        return total - ((total + 3) * ease_in_out_quad(u)) / 1000;
    } else {
        int u = ((anim_p - 820) * 1000) / 180;
        return -3 + (3 * ease_out_cubic(u)) / 1000;
    }
}

// ==================== Framebuffer Primitives ====================

static inline void fb_put_pixel(uint8_t *fb_data, int stride, int x, int y, uint8_t argb) {
    if ((unsigned)x >= SCREEN_W || (unsigned)y >= SCREEN_H) return;
    fb_data[y * stride + x] = argb;
}

static void fb_fill_rect(uint8_t *fb_data, int stride, int x, int y, int w, int h, uint8_t argb) {
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w) > SCREEN_W ? SCREEN_W : (x + w);
    int y1 = (y + h) > SCREEN_H ? SCREEN_H : (y + h);
    if (x0 >= x1 || y0 >= y1) return;
    if (x0 == 0 && x1 == SCREEN_W && stride == SCREEN_W) {
        memset(&fb_data[y0 * stride], argb, (size_t)((y1 - y0) * stride));
        return;
    }
    size_t len = (size_t)(x1 - x0);
    for (int py = y0; py < y1; py++) {
        memset(&fb_data[py * stride + x0], argb, len);
    }
}

static void draw_washi_rect(uint8_t *fb_data, int stride, const ResolvedTheme *rt,
                            int x, int y, int w, int h, int tier) {
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w) > SCREEN_W ? SCREEN_W : (x + w);
    int y1 = (y + h) > SCREEN_H ? SCREEN_H : (y + h);
    if (x0 >= x1 || y0 >= y1) return;

    // Fast block memset for base paper tone; overlay sparse 1/64 fibers only for tier 0
    uint8_t base = rt->paper[tier];
    size_t row_len = (size_t)(x1 - x0);
    for (int py = y0; py < y1; py++) {
        memset(&fb_data[py * stride + x0], base, row_len);
    }
    if (tier != 0 || rt->paper_speckle == base) {
        return;
    }
    uint8_t speckle = rt->paper_speckle;
    for (int py = y0; py < y1; py++) {
        uint8_t *row = &fb_data[py * stride];
        int y_term = py * 139;
        for (int px = x0; px < x1; px++) {
            if (((px * 73 + y_term + (px ^ py) * 19) & 63) == 0) {
                row[px] = speckle;
            }
        }
    }
}

// ==================== Mechanical Movement Primitives ====================

static void draw_brushed_chassis_bg(uint8_t *fb_data, int stride,
                                    const ResolvedTheme *rt, bool reverse) {
    fb_fill_rect(fb_data, stride, 0, 0, SCREEN_W, SCREEN_H, rt->chassis_bg);

    // Subtle dark machined diagonal brushing (Côtes de Genève feel):
    // Step directly by 8 pixels instead of testing every pixel (93% fewer iterations).
    uint8_t stripe = rt->mech;
    if (stripe == rt->chassis_bg) return;

    for (int py = 2; py < SCREEN_H - 2; py++) {
        uint8_t *row = fb_data + py * stride;
        // band == 0 requires (px - py) % 8 == 0 (reverse) or (px + py) % 8 == 0 (!reverse),
        // which automatically implies (px ^ py) & 1 == 0 since 8 is even.
        int rem = reverse ? (py & 7) : ((-py) & 7);
        int px_start = 2 + ((rem - 2) & 7);
        for (int px = px_start; px < SCREEN_W - 2; px += 8) {
            row[px] = stripe;
        }
    }
}

static void draw_bearing_bracket(uint8_t *fb_data, int stride, const ResolvedTheme *rt,
                                 int x, int cy, bool open_right) {
    // Compact U-shaped axle saddle anchoring horizontal drive shafts
    int bx = open_right ? x : (x - 4);
    fb_fill_rect(fb_data, stride, bx, cy - 5, 5, 11, rt->mech);
    fb_fill_rect(fb_data, stride, bx, cy - 5, 5, 1, rt->mech_hi);
    fb_fill_rect(fb_data, stride, bx, cy + 5, 5, 1, rt->mech_lo);
    if (open_right) {
        fb_fill_rect(fb_data, stride, bx, cy - 5, 1, 11, rt->mech_hi);
        fb_fill_rect(fb_data, stride, bx + 2, cy - 2, 3, 5, rt->mech_lo);
    } else {
        fb_fill_rect(fb_data, stride, bx + 4, cy - 5, 1, 11, rt->mech_lo);
        fb_fill_rect(fb_data, stride, bx, cy - 2, 3, 5, rt->mech_lo);
    }
    fb_put_pixel(fb_data, stride, bx + 2, cy - 3, rt->mech_hi);
    fb_put_pixel(fb_data, stride, bx + 2, cy + 3, rt->mech_hi);
}

static void draw_case_bezel(uint8_t *fb_data, int stride, const ResolvedTheme *rt) {
    // 1px outer chamfer framing the 200x228 watch movement
    fb_fill_rect(fb_data, stride, 0, 0, SCREEN_W, 1, rt->mech_hi);
    fb_fill_rect(fb_data, stride, 0, 0, 1, SCREEN_H, rt->mech_hi);
    fb_fill_rect(fb_data, stride, 0, SCREEN_H - 1, SCREEN_W, 1, rt->mech_lo);
    fb_fill_rect(fb_data, stride, SCREEN_W - 1, 0, 1, SCREEN_H, rt->mech_lo);

    // Inner recessed lip
    fb_fill_rect(fb_data, stride, 1, 1, SCREEN_W - 2, 1, rt->mech);
    fb_fill_rect(fb_data, stride, 1, 1, 1, SCREEN_H - 2, rt->mech);
    fb_fill_rect(fb_data, stride, 1, SCREEN_H - 2, SCREEN_W - 2, 1, rt->mech);
    fb_fill_rect(fb_data, stride, SCREEN_W - 2, 1, 1, SCREEN_H - 2, rt->mech);

    // 4 corner micro-rivets
    fb_put_pixel(fb_data, stride, 2, 2, rt->mech_hi);
    fb_put_pixel(fb_data, stride, SCREEN_W - 3, 2, rt->mech_hi);
    fb_put_pixel(fb_data, stride, 2, SCREEN_H - 3, rt->mech_hi);
    fb_put_pixel(fb_data, stride, SCREEN_W - 3, SCREEN_H - 3, rt->mech_hi);
}

static void draw_screw(uint8_t *fb_data, int stride, const ResolvedTheme *rt, int cx, int cy) {
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > 5) continue;
            uint8_t c;
            if (dx == dy) {
                c = rt->mech_lo;
            } else if (d2 <= 2) {
                c = rt->mech_hi;
            } else {
                c = rt->mech;
            }
            fb_put_pixel(fb_data, stride, cx + dx, cy + dy, c);
        }
    }
}

static void draw_gear(uint8_t *fb_data, int stride, const ResolvedTheme *rt,
                      int cx, int cy, int r_outer, int r_inner, int num_teeth,
                      int32_t angle_offset, bool ruby_hub) {
    int r_rim = r_inner - 3;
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
    int x0 = cx - r_outer;
    int x1 = cx + r_outer;
    if (y0 < 0) y0 = 0;
    if (y1 >= SCREEN_H) y1 = SCREEN_H - 1;
    if (x0 < 0) x0 = 0;
    if (x1 >= SCREEN_W) x1 = SCREEN_W - 1;

    bool use_lut = (r_outer <= GEAR_LUT_MAX_R);

    for (int py = y0; py <= y1; py++) {
        int dy = py - cy;
        int dy2 = dy * dy;
        int rem = r_outer2 - dy2;
        if (rem < 0) continue;
        // Fast integer sqrt for small rem (<= 289)
        int x_span = r_outer;
        while (x_span * x_span > rem) x_span--;
        int rx0 = cx - x_span;
        int rx1 = cx + x_span;
        if (rx0 < x0) rx0 = x0;
        if (rx1 > x1) rx1 = x1;

        uint8_t *row = fb_data + py * stride;
        const uint16_t *lut_row = use_lut ? s_gear_atan2_lut[dy + GEAR_LUT_MAX_R] : NULL;

        for (int px = rx0; px <= rx1; px++) {
            int dx = px - cx;
            int d2 = dx * dx + dy2;

            if (d2 <= 3 && ruby_hub) {
                row[px] = (d2 <= 1) ? rt->accent : rt->accent_dim;
                continue;
            }
            if (d2 <= r_hub2) {
                row[px] = (dx + dy < 0 && d2 > r_hub2 - 4) ? rt->mech_hi :
                          (d2 <= r_hub2 - 3) ? rt->mech : rt->mech_lo;
                continue;
            }

            int32_t base_ang = lut_row
                ? (int32_t)lut_row[dx + GEAR_LUT_MAX_R]
                : atan2_lookup((int16_t)dy, (int16_t)dx);
            int32_t ang = (base_ang + angle_offset) & 0xFFFF;

            // Stepped inner pinion ring for 2-layer depth
            if (has_pinion && d2 <= r_pinion2) {
                uint32_t pin = (((uint32_t)ang << 3)) >> 15;
                row[px] = ((pin & 1U) == 0U) ? rt->mech_hi : rt->mech_lo;
                continue;
            }

            if (d2 <= r_rim2) {
                uint32_t frac = ((uint32_t)ang * 5U) & 0xFFFFU;
                if (frac < 14000U || frac > 51535U) {
                    row[px] = (dx + dy < 0) ? rt->mech_hi : rt->mech;
                }
            } else if (d2 <= r_inner2) {
                // Beveled rim ring (top-left lit, bottom-right shaded)
                if (dx + dy < -2 && d2 >= r_inner_m1_2) {
                    row[px] = rt->mech_hi;
                } else if (dx + dy > 2 && d2 <= r_rim_p1_2) {
                    row[px] = rt->mech_lo;
                } else {
                    row[px] = rt->mech;
                }
            } else {
                uint32_t tooth = (((uint32_t)ang * (uint32_t)num_teeth) >> 15) & 1U;
                if (tooth == 0U) {
                    row[px] = (dx + dy < 0) ? rt->mech_hi : rt->mech;
                }
            }
        }
    }
}

static void draw_cylindrical_roller(uint8_t *fb_data, int stride, const ResolvedTheme *rt,
                                    int x, int y, int w, int h) {
    fb_fill_rect(fb_data, stride, x - 2, y + 1, 2, 1, rt->mech_hi);
    fb_fill_rect(fb_data, stride, x + w, y + 1, 2, 1, rt->mech_hi);

    fb_fill_rect(fb_data, stride, x, y, w, 1, rt->mech_hi);
    if (h > 2) {
        fb_fill_rect(fb_data, stride, x, y + 1, w, h - 2, rt->mech);
    }
    fb_fill_rect(fb_data, stride, x, y + h - 1, w, 1, rt->mech_lo);

    fb_fill_rect(fb_data, stride, x + 1, y, 2, h, rt->mech);
    fb_fill_rect(fb_data, stride, x + w - 3, y, 2, h, rt->mech);
}

static void draw_drive_axle(uint8_t *fb_data, int stride, const ResolvedTheme *rt,
                            int x0, int x1, int y_center) {
    int w = x1 - x0;
    fb_fill_rect(fb_data, stride, x0, y_center - 1, w, 1, rt->mech_hi);
    fb_fill_rect(fb_data, stride, x0, y_center,     w, 1, rt->mech);
    fb_fill_rect(fb_data, stride, x0, y_center + 1, w, 1, rt->mech_lo);
}

static void draw_skeleton_bridge(uint8_t *fb_data, int stride, const ResolvedTheme *rt,
                                 int x, int y, int w, int h) {
    fb_fill_rect(fb_data, stride, x, y, w, h, rt->mech);
    fb_fill_rect(fb_data, stride, x, y, w, 1, rt->mech_hi);
    fb_fill_rect(fb_data, stride, x, y + h - 1, w, 1, rt->mech_lo);
}

// ==================== Unified Skeletonized Chassis ====================

static void draw_mechanical_chassis(uint8_t *fb_data, int stride,
                                    const WatchDisplayState *state,
                                    const ResolvedTheme *rt) {
    bool rev = state->min_slope_reverse;
    draw_brushed_chassis_bg(fb_data, stride, rt, rev);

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
                                            state->jp_weekday, state->week_uppercase,
                                            state->jp_daiji);
        if (wsteps > 0) {
            gear_rot += (state->week_anim_p * 5460 * wsteps) / 1000;
        }
    }
    if (state->date_anim_p < 1000) {
        gear_rot += (state->date_anim_p * 5460) / 1000;
    }

    draw_skeleton_bridge(fb_data, stride, rt, 6, 74, 186, 5);
    draw_skeleton_bridge(fb_data, stride, rt, 2, 173, 196, 5);
    draw_skeleton_bridge(fb_data, stride, rt, 152, 8, 8, 170);

    // Subtle bridge graduation marks along upper & lower crossbridges
    for (int gx = 32; gx < 144; gx += 12) {
        fb_fill_rect(fb_data, stride, gx, 76, 1, 2, rt->mech_lo);
        fb_fill_rect(fb_data, stride, gx, 175, 1, 2, rt->mech_lo);
    }

    // Side L-brackets & tension struts mirrored to match active belt slope (\ or /)
    if (!rev) {
        draw_skeleton_bridge(fb_data, stride, rt, 2, 156, 18, 4);
        draw_skeleton_bridge(fb_data, stride, rt, 2, 118, 4, 58);
        draw_skeleton_bridge(fb_data, stride, rt, 180, 96, 18, 4);
        draw_skeleton_bridge(fb_data, stride, rt, 194, 78, 4, 56);
    } else {
        draw_skeleton_bridge(fb_data, stride, rt, 2, 96, 18, 4);
        draw_skeleton_bridge(fb_data, stride, rt, 2, 78, 4, 56);
        draw_skeleton_bridge(fb_data, stride, rt, 180, 156, 18, 4);
        draw_skeleton_bridge(fb_data, stride, rt, 194, 118, 4, 58);
    }

    for (int y = 80; y < 174; y++) {
        int x_s1 = 44 + ((y - 80) * 20) / 94;
        int x_s2 = 136 - ((y - 80) * 18) / 94;
        if (rev) {
            x_s1 = SCREEN_W - 4 - x_s1;
            x_s2 = SCREEN_W - 4 - x_s2;
        }
        fb_fill_rect(fb_data, stride, x_s1, y, 4, 1, rt->mech);
        fb_fill_rect(fb_data, stride, x_s2, y, 4, 1, rt->mech);
    }

    // Exposed meshing gear train (2-layer beveled gears)
    // Upper seam & outer triangle
    draw_gear(fb_data, stride, rt, 20, 76, 16, 12, 14, gear_rot, true);
    draw_gear(fb_data, stride, rt, 64, 74, 12, 9, 10, -gear_rot + 1800, false);
    draw_gear(fb_data, stride, rt, 112, 75, 11, 8, 10, gear_rot + 600, false);
    draw_gear(fb_data, stride, rt, 154, 72, 16, 12, 14, gear_rot + 900, true);
    draw_gear(fb_data, stride, rt, rev ? 10 : 190, 114, 14, 10, 12, -gear_rot + 1100, true);

    // Mid-chassis peeking gears behind slanted belts
    draw_gear(fb_data, stride, rt, 54, 126, 15, 11, 12, -gear_rot, false);
    draw_gear(fb_data, stride, rt, 100, 126, 17, 13, 14, gear_rot + 1200, true);
    draw_gear(fb_data, stride, rt, 146, 126, 15, 11, 12, -gear_rot + 600, false);

    // Lower triangle tension pulley & lower seam gears
    draw_gear(fb_data, stride, rt, rev ? 192 : 8, 140, 12, 9, 10, gear_rot + 2400, false);
    draw_gear(fb_data, stride, rt, 16, 175, 15, 11, 12, gear_rot + 400, true);
    draw_gear(fb_data, stride, rt, 72, 176, 10, 7, 10, -gear_rot + 900, false);
    draw_gear(fb_data, stride, rt, 130, 176, 10, 7, 10, gear_rot + 300, false);
    draw_gear(fb_data, stride, rt, 184, 175, 14, 10, 12, -gear_rot, true);

    // Exposed horizontal drive axles with U-shaped bearing brackets
    draw_drive_axle(fb_data, stride, rt, 1, 156, 39);
    draw_drive_axle(fb_data, stride, rt, 1, 199, 200);
    draw_bearing_bracket(fb_data, stride, rt, 1, 39, true);
    draw_bearing_bracket(fb_data, stride, rt, 157, 39, false);
    draw_bearing_bracket(fb_data, stride, rt, 1, 200, true);
    draw_bearing_bracket(fb_data, stride, rt, 198, 200, false);

    // Bridge & bracket anchor screws
    draw_screw(fb_data, stride, rt, rev ? 193 : 6, 158);
    draw_screw(fb_data, stride, rt, rev ? 6 : 193, 98);
    draw_screw(fb_data, stride, rt, 156, 76);
    draw_screw(fb_data, stride, rt, 156, 175);
}

// ==================== 2-bit Glyph Blitter ====================

static void blit_glyph_2bit(uint8_t *fb_data, int stride,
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

    int x0 = dst_x < clip_x0 ? clip_x0 : dst_x;
    int x1 = (dst_x + gw) > clip_x1 ? clip_x1 : (dst_x + gw);
    if (x0 < 0) x0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (x0 >= x1 || y0 >= y1) return;

    bool unscaled = (dst_h == gh);
    uint8_t bg_c = ramp->aa[0];

    for (int py = y0; py < y1; py++) {
        int sy = unscaled ? (py - dst_y) : (((py - dst_y) * gh) / dst_h);
        if (sy < 0) sy = 0;
        if (sy >= gh) sy = gh - 1;
        const uint8_t *grow = gdata + sy * gstride;
        uint8_t *fb_row = fb_data + py * stride;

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
                        uint8_t c = ramp->aa[level];
                        if (c != bg_c) fb_row[px] = c;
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
    }
}

static void blit_glyph_2bit_scaled(uint8_t *fb_data, int stride,
                                   const GlyphAtlas *atlas, uint8_t glyph_id,
                                   int dst_x, int dst_y, int dst_w, int dst_h,
                                   int clip_x0, int clip_y0, int clip_x1, int clip_y1,
                                   const InkRamp *ramp, bool dim) {
    if (!atlas->data || glyph_id == GLYPH_NONE || glyph_id >= atlas->count ||
        dst_w <= 0 || dst_h <= 0) {
        return;
    }
    if (dst_w == atlas->width) {
        blit_glyph_2bit(fb_data, stride, atlas, glyph_id,
                        dst_x, dst_y, dst_h,
                        clip_x0, clip_y0, clip_x1, clip_y1,
                        ramp, dim);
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

    int x0 = dst_x < clip_x0 ? clip_x0 : dst_x;
    int x1 = (dst_x + dst_w) > clip_x1 ? clip_x1 : (dst_x + dst_w);
    if (x0 < 0) x0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (x0 >= x1 || y0 >= y1) return;

    uint32_t sy_step = ((uint32_t)gh << 16) / (uint32_t)dst_h;
    uint32_t sx_step = ((uint32_t)gw << 16) / (uint32_t)dst_w;
    uint32_t sy_acc = (uint32_t)(y0 - dst_y) * sy_step;
    uint32_t sx_start = (uint32_t)(x0 - dst_x) * sx_step;
    uint8_t bg_c = ramp->aa[0];

    for (int py = y0; py < y1; py++, sy_acc += sy_step) {
        int sy = (int)(sy_acc >> 16);
        if (sy >= gh) sy = gh - 1;
        const uint8_t *grow = gdata + sy * gstride;
        uint8_t *fb_row = fb_data + py * stride;
        uint32_t sx_acc = sx_start;

        if (dim) {
            for (int px = x0; px < x1; px++, sx_acc += sx_step) {
                int sx = (int)(sx_acc >> 16);
                if (sx >= gw) sx = gw - 1;
                uint8_t level = (grow[sx >> 2] >> ((sx & 3) << 1)) & 0x03;
                if (level != 0) {
                    uint8_t c = ramp->aa[level];
                    if (c != bg_c) fb_row[px] = c;
                }
            }
        } else {
            for (int px = x0; px < x1; px++, sx_acc += sx_step) {
                int sx = (int)(sx_acc >> 16);
                if (sx >= gw) sx = gw - 1;
                uint8_t level = (grow[sx >> 2] >> ((sx & 3) << 1)) & 0x03;
                if (level != 0) {
                    fb_row[px] = ramp->aa[level];
                }
            }
        }
    }
}

// 3-phase mechanical prism clearance curve:
//   [0, p_ret)           : retract into chassis clearance (retract_p 0 -> 1000, flip_p = 0)
//   [p_ret, 1000-p_ret]  : rotate freely while retracted  (retract_p = 1000,    flip_p 0 -> 1000)
//   (1000-p_ret, 1000]   : rise back flush with surface   (retract_p 1000 -> 0, flip_p = 1000)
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

static void fb_fill_chamfer_rect(uint8_t *fb_data, int stride,
                                 int x, int y, int w, int h,
                                 int ch_top, int ch_bot, uint8_t argb) {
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
            fb_fill_rect(fb_data, stride, x + inset, y + row, rw, 1, argb);
        }
    }
}

static void draw_chamfer_washi_rect(uint8_t *fb_data, int stride,
                                    const ResolvedTheme *rt,
                                    int x, int y, int w, int h,
                                    int ch_top, int ch_bot, int tier) {
    if (w <= 0 || h <= 0) return;
    uint8_t base = rt->paper[tier];
    uint8_t speckle = rt->paper_speckle;
    bool do_speckle = (tier == 0 && speckle != base);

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
        if (x0 < 0) x0 = 0;
        if (x1 > SCREEN_W) x1 = SCREEN_W;
        if (x0 >= x1) continue;

        uint8_t *fb_row = fb_data + py * stride;
        memset(fb_row + x0, base, (size_t)(x1 - x0));
        if (do_speckle) {
            int y_term = py * 139;
            for (int px = x0; px < x1; px++) {
                if (((px * 73 + y_term + (px ^ py) * 19) & 63) == 0) {
                    fb_row[px] = speckle;
                }
            }
        }
    }
}

// Draws machined chamfered metallic carrier frame, corner retaining lugs, and
// top/bottom slidable-faceplate extraction notches on Hour & Date blocks.
static void draw_cartridge_frame(uint8_t *fb_data, int stride,
                                 const ResolvedTheme *rt,
                                 int x, int y, int w, int h,
                                 int ch_top, int ch_bot,
                                 bool is_large, bool draw_top, bool draw_bot) {
    if (w < 8 || h < 4) return;

    // 1. Vertical metallic slide-rail edges (between top & bottom chamfers)
    int v_y0 = y + ch_top;
    int v_y1 = y + h - ch_bot;
    if (v_y1 > v_y0) {
        fb_fill_rect(fb_data, stride, x, v_y0, 1, v_y1 - v_y0, rt->mech_hi);
        fb_fill_rect(fb_data, stride, x + w - 1, v_y0, 1, v_y1 - v_y0, rt->mech_lo);
        if (is_large) {
            // Subtle inner slide-channel shadow inside the vertical carrier rails
            fb_fill_rect(fb_data, stride, x + 1, v_y0, 1, v_y1 - v_y0, rt->paper_edge_hi);
            fb_fill_rect(fb_data, stride, x + w - 2, v_y0, 1, v_y1 - v_y0, rt->paper_edge_lo);
        }
    }

    // 2. Top edge, 45-degree chamfered corner clips, and slidable cartridge extraction notch
    if (draw_top && h >= ch_top + 2) {
        int top_span = w - 2 * ch_top;
        if (top_span > 0) {
            fb_fill_rect(fb_data, stride, x + ch_top, y, top_span, 1, rt->mech_hi);
            // Recessed insert seam line showing the removable washi card edge
            if (is_large && h >= 8 && top_span > 2) {
                fb_fill_rect(fb_data, stride, x + ch_top + 1, y + 2, top_span - 2, 1, rt->paper_edge_hi);
            }
        }
        // 45-degree chamfered metallic corner lugs (top-left lit, top-right mid)
        for (int k = 0; k <= ch_top; k++) {
            int lx = x + ch_top - k;
            int rx = x + w - 1 - ch_top + k;
            int py = y + k;
            fb_put_pixel(fb_data, stride, lx, py, rt->mech_hi);
            fb_put_pixel(fb_data, stride, rx, py, rt->mech);
            if (is_large && k > 0 && k < ch_top) {
                fb_put_pixel(fb_data, stride, lx + 1, py, rt->mech);
                fb_put_pixel(fb_data, stride, rx - 1, py, rt->mech_lo);
            }
        }
        // Centered top cartridge extraction thumb-notch (抽換卡榫缺口)
        int nw = is_large ? 10 : 5;
        if (top_span >= nw + 4) {
            int nx = x + (w - nw) / 2;
            fb_fill_rect(fb_data, stride, nx, y, nw, 1, GColorBlackARGB8);
            fb_fill_rect(fb_data, stride, nx + 1, y + 1, nw - 2, 1, rt->mech_lo);
            fb_put_pixel(fb_data, stride, nx, y + 1, rt->mech_hi);
            fb_put_pixel(fb_data, stride, nx + nw - 1, y + 1, rt->mech_lo);
            if (is_large && h >= 8) {
                fb_fill_rect(fb_data, stride, nx + 1, y + 2, nw - 2, 1, rt->mech);
            }
        }
        // Tiny side retaining clip teeth just below top chamfer (Hour blocks)
        if (is_large && h >= ch_top + 10) {
            fb_fill_rect(fb_data, stride, x + 1, y + ch_top + 2, 2, 2, rt->mech);
            fb_fill_rect(fb_data, stride, x + w - 3, y + ch_top + 2, 2, 2, rt->mech_lo);
        }
    }

    // 3. Bottom edge, 45-degree chamfered corner clips, and cartridge retention latch
    if (draw_bot && h >= ch_bot + 2) {
        int bot_span = w - 2 * ch_bot;
        int by = y + h - 1;
        if (bot_span > 0) {
            fb_fill_rect(fb_data, stride, x + ch_bot, by, bot_span, 1, rt->mech_lo);
            if (is_large && h >= 8 && bot_span > 2) {
                fb_fill_rect(fb_data, stride, x + ch_bot + 1, by - 2, bot_span - 2, 1, rt->paper_edge_lo);
            }
        }
        // 45-degree chamfered metallic corner lugs (bottom-left mid, bottom-right shaded)
        for (int k = 0; k <= ch_bot; k++) {
            int lx = x + ch_bot - k;
            int rx = x + w - 1 - ch_bot + k;
            int py = by - k;
            fb_put_pixel(fb_data, stride, lx, py, rt->mech);
            fb_put_pixel(fb_data, stride, rx, py, rt->mech_lo);
            if (is_large && k > 0 && k < ch_bot) {
                fb_put_pixel(fb_data, stride, lx + 1, py, rt->mech_lo);
                fb_put_pixel(fb_data, stride, rx - 1, py, rt->mech_lo);
            }
        }
        // Centered bottom retention detent latch
        int nw = is_large ? 10 : 5;
        if (bot_span >= nw + 4) {
            int nx = x + (w - nw) / 2;
            fb_fill_rect(fb_data, stride, nx, by, nw, 1, GColorBlackARGB8);
            fb_fill_rect(fb_data, stride, nx + 1, by - 1, nw - 2, 1, rt->mech);
            fb_put_pixel(fb_data, stride, nx, by - 1, rt->mech_hi);
            fb_put_pixel(fb_data, stride, nx + nw - 1, by - 1, rt->mech_lo);
            if (is_large && h >= 8) {
                fb_fill_rect(fb_data, stride, nx + 1, by - 2, nw - 2, 1, rt->mech_lo);
            }
        }
        // Tiny side retaining clip teeth just above bottom chamfer (Hour blocks)
        if (is_large && h >= ch_bot + 10) {
            fb_fill_rect(fb_data, stride, x + 1, by - ch_bot - 3, 2, 2, rt->mech);
            fb_fill_rect(fb_data, stride, x + w - 3, by - ch_bot - 3, 2, 2, rt->mech_lo);
        }
    }
}

static void draw_cube_flip_tile(uint8_t *fb_data, int stride,
                                const ResolvedTheme *rt,
                                const GlyphAtlas *atlas,
                                const InkRamp ink_tiers[3],
                                uint8_t old_glyph, uint8_t new_glyph,
                                int tx, int ty, int tw, int th,
                                int pad_x, int pad_y,
                                int anim_p, int shaft_y) {
    bool is_large = (tw >= 40);
    int ch = is_large ? 4 : 2;

    if (anim_p >= 1000 || old_glyph == new_glyph) {
        fb_fill_chamfer_rect(fb_data, stride, tx + 2, ty + 2, tw, th, ch, ch, GColorBlackARGB8);
        draw_chamfer_washi_rect(fb_data, stride, rt, tx, ty, tw, th, ch, ch, 0);
        draw_cartridge_frame(fb_data, stride, rt, tx, ty, tw, th, ch, ch, is_large, true, true);

        blit_glyph_2bit(fb_data, stride, atlas, new_glyph,
                        tx + pad_x, ty + pad_y, atlas->height,
                        tx + 2, ty + 2, tx + tw - 2, ty + th - 2,
                        &ink_tiers[0], false);

        fb_fill_rect(fb_data, stride, tx, shaft_y - 1, 2, 3, rt->mech);
        fb_fill_rect(fb_data, stride, tx + tw - 2, shaft_y - 1, 2, 3, rt->mech);
        return;
    }

    int retract_p = 0;
    int flip_p = 0;
    compute_retract_flip_phase(anim_p, 200, &retract_p, &flip_p);

    // 1. Retracted footprint (shrinks inward so 45-deg diagonal clears neighbors,
    //    leaving underlying brushed chassis, drive axle, and complete spinning gears intact)
    int max_ix = is_large ? 4 : 2;
    int max_iy = (th >= 50) ? 5 : 3;
    int ix = (max_ix * retract_p + 500) / 1000;
    int iy = (max_iy * retract_p + 500) / 1000;
    int rx = tx + ix;
    int ry = ty + iy;
    int rw = tw - 2 * ix;
    int rh = th - 2 * iy;
    int rch = is_large ? ((retract_p >= 500) ? 3 : 4) : 2;

    // 2. 90-degree cube rotation while retracted
    int eased = ease_out_cubic(flip_p);
    int32_t angle = (eased * (TRIG_MAX_ANGLE / 4)) / 1000;
    int32_t c = cos_lookup(angle);
    int32_t s = sin_lookup(angle);

    int h_a = (rh * c) / TRIG_MAX_RATIO;
    int h_b = (rh * s) / TRIG_MAX_RATIO;
    int total_h = h_a + h_b;
    int max_rot_h = rh + ((th >= 50) ? 4 : 3);
    if (total_h > max_rot_h) {
        h_a = (h_a * max_rot_h) / total_h;
        h_b = max_rot_h - h_a;
        total_h = max_rot_h;
    }

    int cy = ry + rh / 2;
    int y_top = cy - total_h / 2;
    int y_seam = y_top + h_a;

    // Chamfered 1px dark rim around the retracted cube + fading chamfered drop shadow
    int sh_off = (2 * (1000 - retract_p) + 500) / 1000;
    if (sh_off > 0) {
        fb_fill_chamfer_rect(fb_data, stride, rx + sh_off, y_top + sh_off, rw, total_h,
                             rch, rch, GColorBlackARGB8);
    }
    if (retract_p > 0) {
        fb_fill_chamfer_rect(fb_data, stride, rx - 1, y_top - 1, rw + 2, total_h + 2,
                             rch + 1, rch + 1, GColorBlackARGB8);
    }

    // Ambient occlusion: dim 1 tier while deep inside the recessed chassis pocket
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
        draw_chamfer_washi_rect(fb_data, stride, rt, rx, y_top, rw, h_a, ch_a_top, ch_a_bot, tier_a);
        draw_cartridge_frame(fb_data, stride, rt, rx, y_top, rw, h_a, ch_a_top, ch_a_bot,
                             is_large, ch_a_top > 0, flat && ch_a_bot > 0);

        int gh_a = (base_gh * h_a) / rh;
        int gy_a = y_top + (base_py * h_a) / rh;
        blit_glyph_2bit_scaled(fb_data, stride, atlas, old_glyph,
                               gx, gy_a, gw_scaled, gh_a,
                               rx + 2, y_top + 1, rx + rw - 2, y_seam,
                               &ink_tiers[tier_a], false);
    }

    if (h_b > 1) {
        int ch_b_top = (flat && h_b > rch + 2) ? rch : 0;
        int ch_b_bot = (h_b > rch + 2) ? rch : 0;
        draw_chamfer_washi_rect(fb_data, stride, rt, rx, y_seam, rw, h_b, ch_b_top, ch_b_bot, tier_b);
        draw_cartridge_frame(fb_data, stride, rt, rx, y_seam, rw, h_b, ch_b_top, ch_b_bot,
                             is_large, flat && ch_b_top > 0, ch_b_bot > 0);

        int gh_b = (base_gh * h_b) / rh;
        int gy_b = y_seam + (base_py * h_b) / rh;
        blit_glyph_2bit_scaled(fb_data, stride, atlas, new_glyph,
                               gx, gy_b, gw_scaled, gh_b,
                               rx + 2, y_seam, rx + rw - 2, y_seam + h_b - 1,
                               &ink_tiers[tier_b], false);
    }

    if (!flat) {
        // Metallic 90-degree carrier corner ridge separating the two cartridge faces
        fb_fill_rect(fb_data, stride, rx, y_seam, rw, 1, GColorBlackARGB8);
        if (y_seam > y_top + 1) {
            fb_fill_rect(fb_data, stride, rx + 1, y_seam - 1, rw - 2, 1, rt->mech_lo);
        }
    } else {
        fb_fill_rect(fb_data, stride, rx, shaft_y - 1, 2, 3, rt->mech);
        fb_fill_rect(fb_data, stride, rx + rw - 2, shaft_y - 1, 2, 3, rt->mech);
    }
}

// ==================== Top-Left Hour Flip Blocks ====================

static void draw_hour_section(uint8_t *fb_data, int stride,
                              const WatchDisplayState *state,
                              const ResolvedTheme *rt) {
    for (int i = 0; i < 3; i++) {
        int tx = 6 + i * 49;
        int ty = 8;
        draw_cube_flip_tile(fb_data, stride, rt, &s_hour_atlas, rt->hour_ink,
                            state->prev_hour[i], state->hour[i],
                            tx, ty, 46, 62, 1, 7,
                            state->hour_anim_p, 39);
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

static const uint8_t *get_week_track(bool jp_weekday, bool week_uppercase, bool jp_daiji) {
    if (jp_weekday) return WEEK_TRACK_JP;
    if (!week_uppercase) return WEEK_TRACK_ZH_LOWER;
    return jp_daiji ? WEEK_TRACK_ZH_UPPER_JP : WEEK_TRACK_ZH_UPPER;
}

static int find_in_week_track(uint8_t day_glyph, bool jp_weekday,
                              bool week_uppercase, bool jp_daiji) {
    const uint8_t *track = get_week_track(jp_weekday, week_uppercase, jp_daiji);
    for (int i = 0; i < 7; i++) {
        if (track[i] == day_glyph) return i;
    }
    return 0;
}

int render_week_belt_steps(uint8_t prev_day_glyph, uint8_t curr_day_glyph,
                           bool jp_weekday, bool week_uppercase, bool jp_daiji) {
    if (prev_day_glyph == curr_day_glyph) return 0;
    int idx_prev = find_in_week_track(prev_day_glyph, jp_weekday, week_uppercase, jp_daiji);
    int idx_curr = find_in_week_track(curr_day_glyph, jp_weekday, week_uppercase, jp_daiji);
    return (idx_curr - idx_prev + 7) % 7;
}

static void draw_weekday_tread(uint8_t *fb_data, int stride,
                               const WatchDisplayState *state,
                               const ResolvedTheme *rt) {
    const bool jp = state->jp_weekday;
    const bool wu = state->week_uppercase;
    const bool jd = state->jp_daiji;
    const uint8_t *track = get_week_track(jp, wu, jd);
    const int belt_x0 = 161;
    const int belt_x1 = 193;
    const int belt_y0 = 9;
    const int belt_y1 = 69;
    const int win_y0 = jp ? 23 : 15;
    const int win_y1 = jp ? 55 : 63;
    const int glyph_x = 166;
    const int week_pitch = jp ? 32 : 48;

    fb_fill_rect(fb_data, stride, belt_x0 + 2, belt_y0, belt_x1 - belt_x0, belt_y1 - belt_y0, GColorBlackARGB8);

    draw_washi_rect(fb_data, stride, rt, belt_x0, belt_y0, belt_x1 - belt_x0, belt_y1 - belt_y0, 0);

    // Top & bottom roller-curvature roll-off shadows (6px smooth dithered gradient)
    uint8_t p0 = rt->paper[0];
    uint8_t p1 = rt->paper[1];
    uint8_t p2 = rt->paper[2];
    for (int edge = 0; edge < 6; edge++) {
        int ys[2] = { belt_y0 + edge, belt_y1 - 1 - edge };
        for (int s = 0; s < 2; s++) {
            int py = ys[s];
            uint8_t *row = fb_data + py * stride;
            if (edge <= 1) {
                memset(row + belt_x0, p2, (size_t)(belt_x1 - belt_x0));
            } else if (edge == 2) {
                for (int px = belt_x0; px < belt_x1; px++) {
                    row[px] = ((px ^ py) & 1) ? p2 : p1;
                }
            } else if (edge <= 4) {
                memset(row + belt_x0, p1, (size_t)(belt_x1 - belt_x0));
            } else {
                for (int px = belt_x0; px < belt_x1; px++) {
                    row[px] = ((px ^ py) & 1) ? p1 : p0;
                }
            }
        }
    }

    fb_fill_rect(fb_data, stride, belt_x0 - 1, belt_y0, 1, belt_y1 - belt_y0, rt->mech);
    fb_fill_rect(fb_data, stride, belt_x1, belt_y0, 1, belt_y1 - belt_y0, rt->mech);

    int steps = render_week_belt_steps(state->prev_week[1], state->week[1], jp, wu, jd);
    int offset_y = calc_unidir_offset(steps, week_pitch, state->week_anim_p);

    for (int py = belt_y0; py < belt_y1; py++) {
        if (((py - belt_y0 - offset_y) & 7) < 2) {
            fb_put_pixel(fb_data, stride, belt_x0 + 1, py, rt->chassis_bg);
            fb_put_pixel(fb_data, stride, belt_x0 + 2, py, rt->chassis_bg);
            fb_put_pixel(fb_data, stride, belt_x1 - 3, py, rt->chassis_bg);
            fb_put_pixel(fb_data, stride, belt_x1 - 2, py, rt->chassis_bg);
        }
    }

    int idx_curr = find_in_week_track(state->week[1], jp, wu, jd);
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
            cys[0] = 39 + base_y;
        } else {
            glyph_count = 2;
            glyphs[0] = WEEK_ZHOU;
            glyphs[1] = track[seq_idx];
            cys[0] = 27 + base_y;
            cys[1] = 51 + base_y;
        }

        for (int g = 0; g < glyph_count; g++) {
            int gy = cys[g] - WEEK_GLYPH_H / 2;
            if (gy + WEEK_GLYPH_H <= belt_y0 || gy >= belt_y1) continue;
            // Top roller shadow zone: deep (belt_y0..+2) + mid (+2..+6)
            blit_glyph_2bit(fb_data, stride, &s_week_atlas, glyphs[g],
                            glyph_x, gy, WEEK_GLYPH_H,
                            belt_x0 + 3, belt_y0, belt_x1 - 3, belt_y0 + 2,
                            &rt->tread_dim_shadow_ink[1], true);
            blit_glyph_2bit(fb_data, stride, &s_week_atlas, glyphs[g],
                            glyph_x, gy, WEEK_GLYPH_H,
                            belt_x0 + 3, belt_y0 + 2, belt_x1 - 3, belt_y0 + 6,
                            &rt->tread_dim_shadow_ink[0], true);
            // Non-shadow dimmed zone above reading window (JP mode)
            if (win_y0 > belt_y0 + 6) {
                blit_glyph_2bit(fb_data, stride, &s_week_atlas, glyphs[g],
                                glyph_x, gy, WEEK_GLYPH_H,
                                belt_x0 + 3, belt_y0 + 6, belt_x1 - 3, win_y0,
                                &rt->tread_dim_ink, true);
            }
            // Center active reading window
            blit_glyph_2bit(fb_data, stride, &s_week_atlas, glyphs[g],
                            glyph_x, gy, WEEK_GLYPH_H,
                            belt_x0 + 3, win_y0, belt_x1 - 3, win_y1,
                            &rt->date_ink[0], false);
            // Non-shadow dimmed zone below reading window (JP mode)
            if (belt_y1 - 6 > win_y1) {
                blit_glyph_2bit(fb_data, stride, &s_week_atlas, glyphs[g],
                                glyph_x, gy, WEEK_GLYPH_H,
                                belt_x0 + 3, win_y1, belt_x1 - 3, belt_y1 - 6,
                                &rt->tread_dim_ink, true);
            }
            // Bottom roller shadow zone: mid (belt_y1-6..belt_y1-2) + deep (belt_y1-2..belt_y1)
            blit_glyph_2bit(fb_data, stride, &s_week_atlas, glyphs[g],
                            glyph_x, gy, WEEK_GLYPH_H,
                            belt_x0 + 3, belt_y1 - 6, belt_x1 - 3, belt_y1 - 2,
                            &rt->tread_dim_shadow_ink[0], true);
            blit_glyph_2bit(fb_data, stride, &s_week_atlas, glyphs[g],
                            glyph_x, gy, WEEK_GLYPH_H,
                            belt_x0 + 3, belt_y1 - 2, belt_x1 - 3, belt_y1,
                            &rt->tread_dim_shadow_ink[1], true);
        }

        int sep_y = (jp ? 23 : 15) + base_y;
        if (sep_y >= belt_y0 && sep_y < belt_y1) {
            fb_fill_rect(fb_data, stride, 173, sep_y, 8, 1, rt->date_ink[0].dim);
        }
    }

    draw_cylindrical_roller(fb_data, stride, rt, belt_x0 - 1, 6, (belt_x1 - belt_x0) + 2, 3);
    draw_cylindrical_roller(fb_data, stride, rt, belt_x0 - 1, 69, (belt_x1 - belt_x0) + 2, 3);

    int ptr_ys[2] = { win_y0, win_y1 };
    for (int i = 0; i < 2; i++) {
        int py = ptr_ys[i];
        fb_fill_rect(fb_data, stride, belt_x0 - 3, py - 1, 2, 3, rt->accent);
        fb_put_pixel(fb_data, stride, belt_x0 - 1, py, rt->accent);
        fb_fill_rect(fb_data, stride, belt_x1 + 2, py - 1, 2, 3, rt->accent);
        fb_put_pixel(fb_data, stride, belt_x1 + 1, py, rt->accent);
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

static inline int belt_d_coord(int dx, int dy, int sin_fp) {
    return (dx * MIN_COS_FP - dy * sin_fp + 512) >> 10;
}

static void draw_slanted_roller(uint8_t *fb_data, int stride,
                                const ResolvedTheme *rt, int sin_fp,
                                int belt_cx, int s_start) {
    int s_mid = s_start + (MIN_ROLLER_THICK / 2);
    int rcx = belt_cx + (s_mid * sin_fp) / 1024;
    int rcy = MIN_BELT_CY + (s_mid * MIN_COS_FP) / 1024;

    int y0 = rcy - 8;
    int y1 = rcy + 8;
    int x0 = rcx - 25;
    int x1 = rcx + 25;
    if (y0 < 0) y0 = 0;
    if (y1 >= SCREEN_H) y1 = SCREEN_H - 1;
    if (x0 < 0) x0 = 0;
    if (x1 >= SCREEN_W) x1 = SCREEN_W - 1;

    for (int py = y0; py <= y1; py++) {
        int dy = py - MIN_BELT_CY;
        uint8_t *fb_row = fb_data + py * stride;
        int dx0 = x0 - belt_cx;
        int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
        int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;

        for (int px = x0; px <= x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
            int rs = (s_acc >> 10) - s_start;
            if (rs < 0 || rs >= MIN_ROLLER_THICK) continue;

            int d_perp = d_acc >> 10;
            int abs_d = d_perp < 0 ? -d_perp : d_perp;

            if (abs_d <= MIN_EDGE_W) {
                if (abs_d == MIN_EDGE_W - 1 || abs_d == MIN_EDGE_W - 2) {
                    fb_row[px] = rt->mech;
                } else if (rs == 0) {
                    fb_row[px] = rt->mech_hi;
                } else if (rs == MIN_ROLLER_THICK - 1) {
                    fb_row[px] = rt->mech_lo;
                } else {
                    fb_row[px] = rt->mech;
                }
            } else if (rs == 1 && (abs_d == MIN_EDGE_W + 1 || abs_d == MIN_EDGE_W + 2)) {
                fb_row[px] = rt->mech_hi;
            }
        }
    }
}

static void blit_slanted_belt_glyph(uint8_t *fb_data, int stride,
                                    const ResolvedTheme *rt, int sin_fp,
                                    int belt_cx, uint8_t glyph_id, int s_pos) {
    if (glyph_id == GLYPH_NONE || glyph_id >= s_min_atlas.count || !s_min_atlas.data) return;

    int cx = belt_cx + fp_div_1024_round(s_pos * sin_fp);
    int cy = MIN_BELT_CY + fp_div_1024_round(s_pos * MIN_COS_FP);

    int dst_x = cx - MIN_GLYPH_W / 2;
    int dst_y = cy - MIN_GLYPH_H / 2;

    int y0 = dst_y < 0 ? 0 : dst_y;
    int y1 = (dst_y + MIN_GLYPH_H) > SCREEN_H ? SCREEN_H : (dst_y + MIN_GLYPH_H);
    int x0 = dst_x < 0 ? 0 : dst_x;
    int x1 = (dst_x + MIN_GLYPH_W) > SCREEN_W ? SCREEN_W : (dst_x + MIN_GLYPH_W);
    if (x0 >= x1 || y0 >= y1) return;

    const uint8_t *gdata = s_min_atlas.data + (size_t)glyph_id * s_min_atlas.glyph_bytes;

    for (int py = y0; py < y1; py++) {
        int sy = py - dst_y;
        const uint8_t *grow = gdata + sy * MIN_GLYPH_STRIDE;
        uint8_t *fb_row = fb_data + py * stride;
        int dy = py - MIN_BELT_CY;
        bool in_aperture = (py >= MIN_AP_Y0 && py < MIN_AP_Y1);
        int dx0 = x0 - belt_cx;
        int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
        int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;

        for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
            int sx = px - dst_x;
            uint8_t level = (grow[sx >> 2] >> ((sx & 3) << 1)) & 0x03;
            if (level == 0) continue;

            int d_perp = d_acc >> 10;
            if (d_perp < -16 || d_perp > 16) continue;

            int s_pix = s_acc >> 10;
            int abs_s = s_pix < 0 ? -s_pix : s_pix;
            if (abs_s > MIN_HALF_L) continue;

            if (in_aperture) {
                fb_row[px] = rt->min_ink.aa[level];
            } else {
                int edge_dist = MIN_HALF_L - abs_s;
                const InkRamp *ramp = (edge_dist <= 1) ? &rt->tread_dim_shadow_ink[1]
                                    : (edge_dist <= 5) ? &rt->tread_dim_shadow_ink[0]
                                                       : &rt->tread_dim_ink;
                uint8_t c = ramp->aa[level];
                if (c != ramp->aa[0]) {
                    fb_row[px] = c;
                }
            }
        }
    }
}

static void draw_roller_bearing(uint8_t *fb_data, int stride,
                                const ResolvedTheme *rt, int cx, int cy) {
    for (int dy = -4; dy <= 4; dy++) {
        for (int dx = -4; dx <= 4; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > 18) continue;
            uint8_t c;
            if (d2 <= 2) {
                c = (d2 <= 1) ? rt->accent : rt->accent_dim;
            } else if (d2 <= 5) {
                c = GColorBlackARGB8;
            } else if (d2 <= 13) {
                if (dx + dy < -1) {
                    c = rt->mech_hi;
                } else if (dx + dy > 1) {
                    c = rt->mech_lo;
                } else {
                    c = rt->mech;
                }
            } else {
                c = GColorBlackARGB8;
            }
            fb_put_pixel(fb_data, stride, cx + dx, cy + dy, c);
        }
    }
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
    f->mid  = (f->tier == 0) ? rt->plaque_mid  : ((f->tier == 1) ? rt->plaque_lo  : GColorBlackARGB8);
    f->hi   = (f->tier == 0) ? rt->plaque_hi   : ((f->tier == 1) ? rt->plaque_base : rt->plaque_mid);
    f->lo   = (f->tier == 2) ? GColorBlackARGB8 : rt->plaque_lo;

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

static void draw_slanted_plaque(uint8_t *fb_data, int stride,
                                const ResolvedTheme *rt, int sin_fp,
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
        // 1. Raised 3D beveled metal plaque body + drop shadow + top/bottom pivot tabs
        for (int py = scan_y0; py < scan_y1; py++) {
            int dy = py - MIN_BELT_CY;
            int xc_est = belt_cx + (dy * sin_fp) / MIN_COS_FP;
            int x0 = xc_est - 27;
            int x1 = xc_est + 27;
            if (x0 < 0) x0 = 0;
            if (x1 > SCREEN_W) x1 = SCREEN_W;

            uint8_t *fb_row = fb_data + py * stride;
            int dx0 = x0 - belt_cx;
            int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
            int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;
            int y_hash = py * 139;

            for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
                int s_pix = s_acc >> 10;
                int d_perp = d_acc >> 10;
                int abs_s = s_pix < 0 ? -s_pix : s_pix;
                int abs_d = d_perp < 0 ? -d_perp : d_perp;

                // Drop shadow below & right of raised plaque
                if ((d_perp == MIN_PLAQUE_HALF_W + 1 || d_perp == MIN_PLAQUE_HALF_W + 2) &&
                    s_pix >= -MIN_PLAQUE_HALF_L + 2 && s_pix <= MIN_PLAQUE_HALF_L + 2) {
                    fb_row[px] = GColorBlackARGB8;
                    continue;
                }
                if ((s_pix == MIN_PLAQUE_HALF_L + 1 || s_pix == MIN_PLAQUE_HALF_L + 2) &&
                    d_perp >= -MIN_PLAQUE_HALF_W + 2 && d_perp <= MIN_PLAQUE_HALF_W + 2) {
                    fb_row[px] = GColorBlackARGB8;
                    continue;
                }

                if (abs_s > MIN_PLAQUE_HALF_L || abs_d > MIN_PLAQUE_HALF_W) continue;

                // Outer dark outline
                if (abs_s == MIN_PLAQUE_HALF_L || abs_d == MIN_PLAQUE_HALF_W) {
                    fb_row[px] = GColorBlackARGB8;
                }
                // Thick raised 3D bevel (2px highlight top-left, 2px shadow bottom-right)
                else if (s_pix <= -MIN_PLAQUE_HALF_L + 2 || d_perp <= -MIN_PLAQUE_HALF_W + 2) {
                    if (s_pix >= MIN_PLAQUE_HALF_L - 2 || d_perp >= MIN_PLAQUE_HALF_W - 2) {
                        fb_row[px] = rt->plaque_mid;
                    } else if (s_pix == -MIN_PLAQUE_HALF_L + 1 || d_perp == -MIN_PLAQUE_HALF_W + 1) {
                        fb_row[px] = rt->plaque_hi;
                    } else {
                        fb_row[px] = rt->plaque_base;
                    }
                } else if (s_pix >= MIN_PLAQUE_HALF_L - 2 || d_perp >= MIN_PLAQUE_HALF_W - 2) {
                    fb_row[px] = (s_pix == MIN_PLAQUE_HALF_L - 1 || d_perp == MIN_PLAQUE_HALF_W - 1)
                        ? rt->plaque_lo : rt->plaque_mid;
                }
                // Inner recessed bezel groove (machined metallic catch-light)
                else if (abs_s == MIN_PLAQUE_HALF_L - 3 || abs_d == MIN_PLAQUE_HALF_W - 3) {
                    fb_row[px] = (s_pix == -(MIN_PLAQUE_HALF_L - 3) || d_perp == -(MIN_PLAQUE_HALF_W - 3))
                        ? rt->plaque_lo : rt->plaque_hi;
                }
                // Subtle darker brushed-metal nameplate surface derived from paper color
                else {
                    uint32_t h = (uint32_t)(px * 73 + y_hash + (px ^ py) * 19);
                    if ((h & 63) == 0) {
                        fb_row[px] = rt->plaque_lo;
                    } else if ((s_pix & 7) == 0 && (d_perp & 3) == 0) {
                        fb_row[px] = rt->plaque_mid;
                    } else {
                        fb_row[px] = rt->plaque_base;
                    }
                }
            }
        }

        // 2. 4 corner screws/rivets
        const int screw_s[2] = { -(MIN_PLAQUE_HALF_L - 7), (MIN_PLAQUE_HALF_L - 7) };
        const int screw_d[2] = { -(MIN_PLAQUE_HALF_W - 6), (MIN_PLAQUE_HALF_W - 6) };
        for (int si = 0; si < 2; si++) {
            for (int di = 0; di < 2; di++) {
                int rx = belt_cx + (screw_s[si] * sin_fp + screw_d[di] * MIN_COS_FP) / 1024;
                int ry = MIN_BELT_CY + (screw_s[si] * MIN_COS_FP - screw_d[di] * sin_fp) / 1024;
                draw_screw(fb_data, stride, rt, rx, ry);
            }
        }

        // 3. Settled glyph ("分" / "整" / "半" / "刻") centered on the metallic plaque
        if (s_min_atlas.data && settled_glyph != GLYPH_NONE && settled_glyph < s_min_atlas.count) {
            int dst_x = belt_cx - MIN_GLYPH_W / 2;
            int dst_y = MIN_BELT_CY - MIN_GLYPH_H / 2;
            int y0 = dst_y < 0 ? 0 : dst_y;
            int y1 = (dst_y + MIN_GLYPH_H) > SCREEN_H ? SCREEN_H : (dst_y + MIN_GLYPH_H);
            int x0 = dst_x < 0 ? 0 : dst_x;
            int x1 = (dst_x + MIN_GLYPH_W) > SCREEN_W ? SCREEN_W : (dst_x + MIN_GLYPH_W);
            const uint8_t *gdata = s_min_atlas.data + (size_t)settled_glyph * s_min_atlas.glyph_bytes;

            for (int py = y0; py < y1; py++) {
                int sy = py - dst_y;
                const uint8_t *grow = gdata + sy * MIN_GLYPH_STRIDE;
                uint8_t *fb_row = fb_data + py * stride;
                int dy = py - MIN_BELT_CY;
                int dx0 = x0 - belt_cx;
                int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
                int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;

                for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
                    int sx = px - dst_x;
                    uint8_t level = (grow[sx >> 2] >> ((sx & 3) << 1)) & 0x03;
                    if (level == 0) continue;

                    int d_perp = d_acc >> 10;
                    if (d_perp < -(MIN_PLAQUE_HALF_W - 4) || d_perp > (MIN_PLAQUE_HALF_W - 4)) continue;

                    int s_pix = s_acc >> 10;
                    if (s_pix < -(MIN_PLAQUE_HALF_L - 4) || s_pix > (MIN_PLAQUE_HALF_L - 4)) continue;

                    fb_row[px] = rt->plaque_ink[0].aa[level];
                }
            }
        }
        return;
    }

    // ---- 4-Sided Square-Prism Retract -> Unidirectional Roll -> Return ----
    // Retracts into a dark recessed diagonal bay so its 90-degree corners clear
    // adjacent belts/brackets, rolls strictly in one direction by steps * 90 deg,
    // then rises back flush with the watchface surface.
    uint8_t faces[4];
    get_plaque_faces(min_zheng_ban, min_ke, faces);

    int pdur = render_plaque_duration_ms(steps);
    int p_ret = (PLAQUE_RETRACT_MS * 1000) / pdur;
    int retract_p = 0;
    int flip_p = 0;
    compute_retract_flip_phase(anim_p, p_ret, &retract_p, &flip_p);

    int eff_half_w = MIN_PLAQUE_HALF_W - (3 * retract_p + 500) / 1000;
    int eff_half_l = MIN_PLAQUE_HALF_L - (5 * retract_p + 500) / 1000;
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

    // Protruding 90-degree corner keystone: corner at d_seam leans closer (+2px at 45 deg)
    int protrude = (2 * sin_lookup(local_angle * 2)) / TRIG_MAX_RATIO;

    // Precompute 1D tables indexed by d_perp in [-32..32]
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
        if (x0 < 0) x0 = 0;
        if (x1 > SCREEN_W) x1 = SCREEN_W;

        uint8_t *fb_row = fb_data + py * stride;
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

            // Fading drop shadow right & below the prism as it retracts / returns
            if (sh_off > 0) {
                if ((d_perp > d_right && d_perp <= d_right + sh_off) &&
                    s_pix >= -s_half_eff + sh_off && s_pix <= s_half_eff + sh_off) {
                    fb_row[px] = GColorBlackARGB8;
                    continue;
                }
                if ((s_pix > s_half_eff && s_pix <= s_half_eff + sh_off) &&
                    d_perp >= d_left + sh_off && d_perp <= d_right + sh_off) {
                    fb_row[px] = GColorBlackARGB8;
                    continue;
                }
            }

            if (abs_s > s_half_eff || d_perp > d_right) continue;

            // Outer dark outline and crisp 90-degree corner seam between the two visible faces
            if (abs_s == s_half_eff || d_perp == d_left || d_perp == d_right ||
                (left_f.width > 0 && right_f.width > 0 && d_perp == d_seam)) {
                fb_row[px] = GColorBlackARGB8;
                continue;
            }

            const PrismFaceSpec *pf = (d_perp < d_seam) ? &left_f : &right_f;
            if (pf->width <= 1) {
                fb_row[px] = GColorBlackARGB8;
                continue;
            }

            int d_orig = (int)d_orig_lut[lut_idx];
            int sc = (int)s_scale_lut[lut_idx];
            int s_orig = (s_pix >= 0) ? ((s_pix * sc) >> 10) : -(((-s_pix) * sc) >> 10);
            int groove_s = s_half_eff - 3;

            if (pf->width >= 6 && (s_pix == -s_half_eff + 1 || d_perp == pf->d0 + 1)) {
                if (s_pix >= s_half_eff - (pf->has_bevel2 ? 2 : 1) ||
                    d_perp >= pf->d1 - (pf->has_bevel2 ? 2 : 1)) {
                    fb_row[px] = pf->mid;
                } else {
                    fb_row[px] = pf->hi;
                }
            } else if (pf->width >= 6 && (s_pix == s_half_eff - 1 || d_perp == pf->d1 - 1)) {
                fb_row[px] = pf->lo;
            } else if (pf->has_bevel2 && (s_pix == -s_half_eff + 2 || d_perp == pf->d0 + 2)) {
                fb_row[px] = (s_pix >= s_half_eff - 2 || d_perp >= pf->d1 - 2)
                    ? pf->mid : pf->base;
            } else if (pf->has_bevel2 && (s_pix == s_half_eff - 2 || d_perp == pf->d1 - 2)) {
                fb_row[px] = pf->mid;
            } else if (pf->has_groove &&
                       ((abs_s == groove_s && d_perp >= pf->groove_d0 && d_perp <= pf->groove_d1) ||
                        ((d_perp == pf->groove_d0 || d_perp == pf->groove_d1) && abs_s <= groove_s))) {
                fb_row[px] = (s_pix == -groove_s || d_perp == pf->groove_d0)
                    ? pf->lo : pf->hi;
            } else {
                uint32_t h = (uint32_t)(px * 73 + y_hash + (px ^ py) * 19);
                if (pf->tier == 0 && (h & 63) == 0) {
                    fb_row[px] = rt->plaque_lo;
                } else if (pf->width >= 10 &&
                           (s_orig & 7) == 0 &&
                           (d_orig & 3) == 0) {
                    fb_row[px] = pf->mid;
                } else {
                    fb_row[px] = pf->base;
                }
            }

            // Obliquely foreshortened glyph mapped onto this prism face
            if (pf->gdata && d_perp >= pf->d0 + 2 && d_perp <= pf->d1 - 2 && abs_s <= s_half_eff - 3) {
                int dx_orig = (s_orig * sin_fp + d_orig * MIN_COS_FP + 512) >> 10;
                int dy_orig = (s_orig * MIN_COS_FP - d_orig * sin_fp + 512) >> 10;
                int sx = dx_orig + MIN_GLYPH_W / 2;
                int sy = dy_orig + MIN_GLYPH_H / 2;
                if ((unsigned)sx < MIN_GLYPH_W && (unsigned)sy < MIN_GLYPH_H) {
                    const uint8_t *grow = pf->gdata + sy * MIN_GLYPH_STRIDE;
                    uint8_t level = (grow[sx >> 2] >> ((sx & 3) << 1)) & 0x03;
                    if (level > 0) {
                        fb_row[px] = rt->plaque_ink[pf->tier].aa[level];
                    }
                }
            }
        }
    }

    // Scaled corner screws on whichever prism face(s) are wide enough
    const PrismFaceSpec *vis_faces[2] = { &left_f, &right_f };
    int sc_inset = (7 * eff_half_l + MIN_PLAQUE_HALF_L / 2) / MIN_PLAQUE_HALF_L;
    if (sc_inset < 5) sc_inset = 5;
    const int screw_s[2] = { -(eff_half_l - sc_inset), (eff_half_l - sc_inset) };
    for (int fi = 0; fi < 2; fi++) {
        const PrismFaceSpec *pf = vis_faces[fi];
        if (pf->width < 18) continue;
        int pad = (6 * pf->width + full_w / 2) / full_w;
        if (pad < 3) pad = 3;
        int sd[2] = { pf->d0 + pad, pf->d1 - pad };
        for (int si = 0; si < 2; si++) {
            for (int di = 0; di < 2; di++) {
                int rx = belt_cx + (screw_s[si] * sin_fp + sd[di] * MIN_COS_FP) / 1024;
                int ry = MIN_BELT_CY + (screw_s[si] * MIN_COS_FP - sd[di] * sin_fp) / 1024;
                draw_screw(fb_data, stride, rt, rx, ry);
            }
        }
    }
}

static void draw_plaque_swivel_bearings(uint8_t *fb_data, int stride,
                                        const ResolvedTheme *rt, int sin_fp,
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
        eff_half_l = MIN_PLAQUE_HALF_L - (5 * retract_p + 500) / 1000;
        rotating = (flip_p > 0 && flip_p < 1000);

        const int32_t quarter = TRIG_MAX_ANGLE / 4;
        int total_scaled = flip_p * steps;
        int q_idx = total_scaled / 1000;
        if (q_idx >= steps) q_idx = steps - 1;
        int q_p = total_scaled - q_idx * 1000;
        int q_eased = ease_in_out_quad(q_p);
        int32_t total_angle = q_idx * quarter + (q_eased * quarter) / 1000;
        collar_phase = ((q_idx * 1000 + q_eased) * 7 * flip_dir) / 1000;
        // Ruby index mark orbits smoothly across each 90-degree quarter-turn
        pin_d = (5 * sin_lookup(total_angle) * flip_dir) / TRIG_MAX_RATIO;
    }

    const int signs[2] = { -1, 1 };
    for (int end = 0; end < 2; end++) {
        int sign = signs[end];
        int s_mid = sign * 46;
        int cx = belt_cx + (s_mid * sin_fp) / 1024;
        int cy = MIN_BELT_CY + (s_mid * MIN_COS_FP) / 1024;

        int y0 = cy - 16;
        int y1 = cy + 16;
        int x0 = cx - 14;
        int x1 = cx + 14;
        if (y0 < 0) y0 = 0;
        if (y1 >= SCREEN_H) y1 = SCREEN_H - 1;
        if (x0 < 0) x0 = 0;
        if (x1 >= SCREEN_W) x1 = SCREEN_W - 1;

        for (int py = y0; py <= y1; py++) {
            int dy = py - MIN_BELT_CY;
            uint8_t *fb_row = fb_data + py * stride;
            int dx0 = x0 - belt_cx;
            int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
            int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;

            for (int px = x0; px <= x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
                int s_out = (s_acc >> 10) * sign;
                if (s_out < eff_half_l || s_out > 52) continue;

                int d_perp = d_acc >> 10;
                int abs_d = d_perp < 0 ? -d_perp : d_perp;
                if (abs_d > 9) continue;

                // 1. Plaque-side steel spindle boss where shaft enters the metal plate
                if (s_out == eff_half_l) {
                    if (!rotating && abs_d <= 3) {
                        if (abs_d == 3) {
                            fb_row[px] = GColorBlackARGB8;
                        } else if (d_perp < 0) {
                            fb_row[px] = rt->plaque_hi;
                        } else if (d_perp == 0) {
                            fb_row[px] = rt->mech_hi;
                        } else {
                            fb_row[px] = rt->mech;
                        }
                    }
                    continue;
                }

                // 2. Inner exposed cylindrical steel spindle neck (extends seamlessly during retract)
                if (s_out <= 41) {
                    if (abs_d > 3) continue;
                    if (abs_d >= 2) {
                        fb_row[px] = GColorBlackARGB8;
                    } else if (d_perp == -1) {
                        fb_row[px] = rt->plaque_hi;
                    } else if (d_perp == 0) {
                        fb_row[px] = rt->mech_hi;
                    } else {
                        fb_row[px] = rt->mech;
                    }
                    continue;
                }

                // 3. 4px-tall rotating knurled swivel collar with 2px orbiting ruby index stripe
                if (s_out <= 45) {
                    if (abs_d > 6) continue;
                    if (abs_d == 6) {
                        fb_row[px] = GColorBlackARGB8;
                    } else if (s_out == 42) {
                        // Top cylindrical bevel of collar
                        fb_row[px] = (d_perp <= -1) ? rt->plaque_hi :
                                     (d_perp <= 2)  ? rt->mech_hi : rt->mech;
                    } else if (s_out == 45) {
                        // Bottom cylindrical shadow rim of collar
                        fb_row[px] = (d_perp <= -2) ? rt->mech : rt->mech_lo;
                    } else {
                        // 2px knurled center band (s_out == 43..44)
                        if (d_perp == pin_d) {
                            fb_row[px] = rt->accent;
                        } else if (((d_perp - collar_phase) & 1) != 0) {
                            fb_row[px] = GColorBlackARGB8;
                        } else {
                            fb_row[px] = (d_perp <= 0) ? rt->plaque_hi : rt->mech_hi;
                        }
                    }
                    continue;
                }

                // 4. Outer spindle journal + U-shaped pivot yoke cheeks cradling the collar
                if (s_out <= 48) {
                    if (abs_d <= 2) {
                        if (abs_d == 2) {
                            fb_row[px] = GColorBlackARGB8;
                        } else if (d_perp == -1) {
                            fb_row[px] = rt->plaque_hi;
                        } else if (d_perp == 0) {
                            fb_row[px] = rt->mech_hi;
                        } else {
                            fb_row[px] = rt->mech;
                        }
                    } else if (abs_d == 3) {
                        // Dark rotational clearance recess between shaft and U-yoke
                        fb_row[px] = GColorBlackARGB8;
                    } else if (abs_d == 9 || abs_d == 4) {
                        // Crisp black outer silhouette & inner bore wall
                        fb_row[px] = GColorBlackARGB8;
                    } else if (s_out == 46) {
                        // Bright chamfered tip of U-yoke arms
                        fb_row[px] = (d_perp < 0) ? rt->plaque_hi : rt->mech_hi;
                    } else if (abs_d == 5) {
                        fb_row[px] = (d_perp < 0) ? rt->mech_hi : rt->mech;
                    } else if (abs_d == 6 || abs_d == 7) {
                        fb_row[px] = rt->mech;
                    } else {
                        fb_row[px] = (d_perp < 0) ? rt->mech : rt->mech_lo;
                    }
                    continue;
                }

                // 5. U-yoke crossbar cap anchored to bridge with ruby thrust jewel
                if (s_out == 52 || abs_d == 9) {
                    fb_row[px] = GColorBlackARGB8;
                } else if (s_out == 49) {
                    fb_row[px] = (d_perp <= 2) ? rt->mech_hi : rt->mech;
                } else if (s_out == 50) {
                    if (d_perp == 0) {
                        fb_row[px] = rt->accent;
                    } else if (abs_d == 1) {
                        fb_row[px] = rt->accent_dim;
                    } else if (abs_d == 6) {
                        fb_row[px] = rt->plaque_hi;
                    } else {
                        fb_row[px] = (d_perp < -3) ? rt->mech_hi :
                                     (d_perp > 4)  ? rt->mech_lo : rt->mech;
                    }
                } else {
                    fb_row[px] = (d_perp == 0) ? rt->accent_dim : rt->mech_lo;
                }
            }
        }
    }
}

static void draw_reading_row_rails(uint8_t *fb_data, int stride,
                                   const ResolvedTheme *rt, int sin_fp,
                                   const int belt_cx[4]) {
    int rail_ys[2] = { MIN_AP_Y0, MIN_AP_Y1 };

    // Two thin horizontal guide rails framing the 3 left tracks up to the "分" plaque
    for (int r = 0; r < 2; r++) {
        int ry = rail_ys[r];
        int dy = ry - MIN_BELT_CY;
        int plaque_left_x = belt_cx[3] + (dy * sin_fp) / MIN_COS_FP - MIN_PLAQUE_HALF_W - 1;
        int x_start = 4;
        int x_end = plaque_left_x;
        if (x_end > x_start) {
            fb_fill_rect(fb_data, stride, x_start, ry - 1, x_end - x_start, 1, rt->mech_hi);
            fb_fill_rect(fb_data, stride, x_start, ry,     x_end - x_start, 1, rt->mech);
            fb_fill_rect(fb_data, stride, x_start, ry + 1, x_end - x_start, 1, GColorBlackARGB8);
        }

        // Right-side horizontal linkage arm from "分" plaque right edge to outer right bracket
        int plaque_right_x = belt_cx[3] + (dy * sin_fp) / MIN_COS_FP + MIN_PLAQUE_HALF_W + 2;
        if (plaque_right_x < SCREEN_W - 4) {
            int rw = (SCREEN_W - 4) - plaque_right_x;
            fb_fill_rect(fb_data, stride, plaque_right_x, ry - 1, rw, 1, rt->mech_hi);
            fb_fill_rect(fb_data, stride, plaque_right_x, ry,     rw, 1, rt->mech);
            fb_fill_rect(fb_data, stride, plaque_right_x, ry + 1, rw, 1, GColorBlackARGB8);
        }

        // Small red-dotted guide clamps at the gaps between tracks
        int dx_shift = (dy * sin_fp) / MIN_COS_FP;
        for (int k = 0; k < 3; k++) {
            int gx = (belt_cx[k] + belt_cx[k + 1]) / 2 + dx_shift;
            fb_fill_rect(fb_data, stride, gx - 2, ry - 2, 5, 5, GColorBlackARGB8);
            fb_fill_rect(fb_data, stride, gx - 1, ry - 1, 3, 3, GColorWhiteARGB8);
            fb_put_pixel(fb_data, stride, gx, ry, rt->accent);
        }
    }
}

static void draw_pointer_brackets(uint8_t *fb_data, int stride,
                                  const ResolvedTheme *rt) {
    int by0 = MIN_AP_Y0 - 2;
    int by1 = MIN_AP_Y1 + 3;
    int bh = by1 - by0;

    // Left anchored mechanical linkage bracket + red "▶" pointer
    fb_fill_rect(fb_data, stride, 2, by0, 4, bh, rt->mech);
    fb_fill_rect(fb_data, stride, 2, by0, 1, bh, rt->mech_hi);
    fb_fill_rect(fb_data, stride, 5, by0, 1, bh, GColorBlackARGB8);
    fb_fill_rect(fb_data, stride, 2, MIN_AP_Y0 - 2, 5, 5, rt->mech_hi);
    fb_put_pixel(fb_data, stride, 4, MIN_AP_Y0, rt->mech_lo);
    fb_fill_rect(fb_data, stride, 2, MIN_AP_Y1 - 2, 5, 5, rt->mech_hi);
    fb_put_pixel(fb_data, stride, 4, MIN_AP_Y1, rt->mech_lo);
    fb_fill_rect(fb_data, stride, 4, MIN_BELT_CY - 4, 6, 9, GColorBlackARGB8);
    fb_fill_rect(fb_data, stride, 5, MIN_BELT_CY - 3, 5, 7, GColorWhiteARGB8);
    fb_fill_rect(fb_data, stride, 6, MIN_BELT_CY - 2, 1, 5, rt->accent);
    fb_fill_rect(fb_data, stride, 7, MIN_BELT_CY - 1, 1, 3, rt->accent);
    fb_put_pixel(fb_data, stride, 8, MIN_BELT_CY, rt->accent);

    // Right anchored mechanical linkage bracket + red "◀" pointer
    fb_fill_rect(fb_data, stride, SCREEN_W - 6, by0, 4, bh, rt->mech);
    fb_fill_rect(fb_data, stride, SCREEN_W - 6, by0, 1, bh, rt->mech_hi);
    fb_fill_rect(fb_data, stride, SCREEN_W - 3, by0, 1, bh, GColorBlackARGB8);
    fb_fill_rect(fb_data, stride, SCREEN_W - 7, MIN_AP_Y0 - 2, 5, 5, rt->mech_hi);
    fb_put_pixel(fb_data, stride, SCREEN_W - 5, MIN_AP_Y0, rt->mech_lo);
    fb_fill_rect(fb_data, stride, SCREEN_W - 7, MIN_AP_Y1 - 2, 5, 5, rt->mech_hi);
    fb_put_pixel(fb_data, stride, SCREEN_W - 5, MIN_AP_Y1, rt->mech_lo);
    fb_fill_rect(fb_data, stride, SCREEN_W - 9, MIN_BELT_CY - 4, 6, 9, GColorBlackARGB8);
    fb_fill_rect(fb_data, stride, SCREEN_W - 9, MIN_BELT_CY - 3, 5, 7, GColorWhiteARGB8);
    fb_fill_rect(fb_data, stride, SCREEN_W - 6, MIN_BELT_CY - 2, 1, 5, rt->accent);
    fb_fill_rect(fb_data, stride, SCREEN_W - 7, MIN_BELT_CY - 1, 1, 3, rt->accent);
    fb_put_pixel(fb_data, stride, SCREEN_W - 8, MIN_BELT_CY, rt->accent);
}

static void draw_single_slanted_belt(uint8_t *fb_data, int stride,
                                     const ResolvedTheme *rt, int sin_fp,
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

    for (int py = scan_y0; py < scan_y1; py++) {
        int dy = py - MIN_BELT_CY;
        int xc_est = belt_cx + (dy * sin_fp) / MIN_COS_FP;
        int x0 = xc_est - 25;
        int x1 = xc_est + 25;
        if (x0 < 0) x0 = 0;
        if (x1 > SCREEN_W) x1 = SCREEN_W;

        uint8_t *fb_row = fb_data + py * stride;
        int dx0 = x0 - belt_cx;
        int s_acc = dx0 * sin_fp + dy * MIN_COS_FP + 512;
        int d_acc = dx0 * MIN_COS_FP - dy * sin_fp + 512;
        int y_hash = py * 139;

        for (int px = x0; px < x1; px++, s_acc += sin_fp, d_acc += MIN_COS_FP) {
            int s_pix = s_acc >> 10;
            int abs_s = s_pix < 0 ? -s_pix : s_pix;
            if (abs_s > MIN_HALF_L) continue;

            int d_perp = d_acc >> 10;
            int abs_d = d_perp < 0 ? -d_perp : d_perp;

            if (abs_d <= MIN_HALF_W) {
                if ((abs_d == 17 || abs_d == 18) && (((s_pix - offset_s) & 7) < 2)) {
                    fb_row[px] = rt->chassis_bg;
                } else {
                    int edge_dist = MIN_HALF_L - abs_s;
                    if (edge_dist <= 1) {
                        fb_row[px] = paper2;
                    } else if (edge_dist == 2) {
                        fb_row[px] = ((px ^ py) & 1) ? paper2 : paper1;
                    } else if (edge_dist <= 5) {
                        fb_row[px] = paper1;
                    } else if (edge_dist <= 7) {
                        fb_row[px] = ((px ^ py) & 1) ? paper1 : paper0;
                    } else {
                        fb_row[px] = (((px * 73 + y_hash + (px ^ py) * 19) & 63) == 0)
                            ? speckle : paper0;
                    }
                }
            } else if (abs_d == MIN_EDGE_W) {
                fb_row[px] = rt->mech;
            } else if (d_perp == MIN_EDGE_W + 1 || d_perp == MIN_EDGE_W + 2) {
                fb_row[px] = GColorBlackARGB8;
            }
        }
    }

    if (use_arabic && belt_idx == 0) {
        int mark_s[4] = { -35, -19, 19, 35 };
        for (int i = 0; i < 4; i++) {
            int cx = belt_cx + (mark_s[i] * sin_fp) / 1024;
            int cy = MIN_BELT_CY + (mark_s[i] * MIN_COS_FP) / 1024;
            int half_len = (i == 0 || i == 3) ? 7 : 4;
            for (int k = -half_len; k <= half_len; k++) {
                int px = cx + k;
                int s_pix = belt_s_coord(px - belt_cx, cy - MIN_BELT_CY, sin_fp);
                if (s_pix >= -MIN_HALF_L && s_pix <= MIN_HALF_L) {
                    fb_put_pixel(fb_data, stride, px, cy, rt->min_ink.dim);
                }
            }
        }
    } else {
        int center_rel = -(offset_s / MIN_S_PITCH);
        for (int rel = center_rel - 3; rel <= center_rel + 3; rel++) {
            int s_pos = offset_s + rel * MIN_S_PITCH;
            if (s_pos < -64 || s_pos > 64) continue;

            int seq_idx = ((idx_curr + rel) % len + len) % len;
            blit_slanted_belt_glyph(fb_data, stride, rt, sin_fp, belt_cx, seq[seq_idx], s_pos);

            int sep_s = s_pos - (MIN_S_PITCH / 2);
            int sx = belt_cx + fp_div_1024_round(sep_s * sin_fp);
            int sy = MIN_BELT_CY + fp_div_1024_round(sep_s * MIN_COS_FP);
            for (int k = -4; k <= 4; k++) {
                int px = sx + k;
                int s_pix = belt_s_coord(px - belt_cx, sy - MIN_BELT_CY, sin_fp);
                if (s_pix >= -MIN_HALF_L && s_pix <= MIN_HALF_L) {
                    fb_put_pixel(fb_data, stride, px, sy, rt->min_ink.dim);
                }
            }
        }
    }

    draw_slanted_roller(fb_data, stride, rt, sin_fp, belt_cx, -(MIN_HALF_L + MIN_ROLLER_THICK));
    draw_slanted_roller(fb_data, stride, rt, sin_fp, belt_cx, MIN_HALF_L + 1);
}

static void draw_minute_treads(uint8_t *fb_data, int stride,
                               const WatchDisplayState *state,
                               const ResolvedTheme *rt) {
    static const int belt_cx[4] = { 31, 77, 123, 169 };
    int sin_fp = state->min_slope_reverse ? -MIN_SIN_FP : MIN_SIN_FP;
    int dir = (sin_fp >= 0) ? 1 : -1;

    // 1. Draw the 3 left moving paper belts
    for (int i = 0; i < 3; i++) {
        draw_single_slanted_belt(fb_data, stride, rt, sin_fp, i, belt_cx[i],
                                 state->prev_min_slots[i], state->min_slots[i],
                                 state->min_uppercase, state->jp_daiji,
                                 state->use_nian_sa, state->min_pad_zero,
                                 state->use_arabic, state->min_zheng_ban,
                                 state->min_anim_p[i]);
    }

    // 2. Linkage end-pivot bosses on the 3 left tracks' rollers
    for (int i = 0; i < 3; i++) {
        int ps_top = -(MIN_HALF_L + 2);
        int pd_top = 19 * dir;
        int ptx = belt_cx[i] + (ps_top * sin_fp + pd_top * MIN_COS_FP) / 1024;
        int pty = MIN_BELT_CY + (ps_top * MIN_COS_FP - pd_top * sin_fp) / 1024;
        draw_screw(fb_data, stride, rt, ptx, pty);

        int ps_bot = (MIN_HALF_L + 2);
        int pd_bot = -19 * dir;
        int pbx = belt_cx[i] + (ps_bot * sin_fp + pd_bot * MIN_COS_FP) / 1024;
        int pby = MIN_BELT_CY + (ps_bot * MIN_COS_FP - pd_bot * sin_fp) / 1024;
        draw_screw(fb_data, stride, rt, pbx, pby);
    }

    // 3. Horizontal reading-row guide rails (underneath raised "分" plaque)
    draw_reading_row_rails(fb_data, stride, rt, sin_fp, belt_cx);

    // 4. Raised 4-sided slanted industrial metal prism with unidirectional 90-deg rolling
    draw_slanted_plaque(fb_data, stride, rt, sin_fp, belt_cx[3],
                        state->prev_plaque_face, state->plaque_face,
                        state->min_slots[3], state->min_zheng_ban,
                        state->min_ke, state->min_anim_p[3]);

    // 5. Centered interlocking roller bearings at head and tail of the 3 paper belts
    for (int i = 0; i < 3; i++) {
        int ts = -(MIN_HALF_L + 6);
        int tx = belt_cx[i] + (ts * sin_fp) / 1024;
        int ty = MIN_BELT_CY + (ts * MIN_COS_FP) / 1024;
        draw_roller_bearing(fb_data, stride, rt, tx, ty);

        int bs = (MIN_HALF_L + 6);
        int bx = belt_cx[i] + (bs * sin_fp) / 1024;
        int by = MIN_BELT_CY + (bs * MIN_COS_FP) / 1024;
        draw_roller_bearing(fb_data, stride, rt, bx, by);
    }

    // 5b. Top & bottom U-yoke swivel spindle bearings with rotating knurled collars for "分" plaque
    draw_plaque_swivel_bearings(fb_data, stride, rt, sin_fp, belt_cx[3],
                                state->prev_plaque_face, state->plaque_face,
                                state->min_anim_p[3]);

    // 6. Anchored left/right pointer brackets with red "▶" and "◀" (always clearly visible)
    draw_pointer_brackets(fb_data, stride, rt);
}

// ==================== Bottom Date Flip Blocks ====================

static void draw_date_section(uint8_t *fb_data, int stride,
                              const WatchDisplayState *state,
                              const ResolvedTheme *rt) {
    for (int i = 0; i < 7; i++) {
        int tx = 6 + i * 27;
        int ty = 182;
        draw_cube_flip_tile(fb_data, stride, rt, &s_date_atlas, rt->date_ink,
                            state->prev_date[i], state->date[i],
                            tx, ty, 25, 36, 1, 5,
                            state->date_anim_p, 200);
    }
}

// ==================== Full Frame Render ====================

void render_draw(GContext *ctx, const WatchDisplayState *state) {
    if (!ctx || !state) return;

    GBitmap *fb = graphics_capture_frame_buffer(ctx);
    if (!fb) return;

    uint8_t *fb_data = gbitmap_get_data(fb);
    int stride = gbitmap_get_bytes_per_row(fb);

    const ResolvedTheme *rt = get_resolved_theme(&state->theme);

    draw_mechanical_chassis(fb_data, stride, state, rt);
    draw_hour_section(fb_data, stride, state, rt);
    draw_weekday_tread(fb_data, stride, state, rt);
    draw_minute_treads(fb_data, stride, state, rt);
    draw_date_section(fb_data, stride, state, rt);
    draw_case_bezel(fb_data, stride, rt);

    graphics_release_frame_buffer(ctx, fb);
}
