#include "time_format.h"
#include "glyph_atlas.h"

static uint8_t hour_digit(int d, bool uppercase, bool jp_daiji) {
    static const uint8_t upper[11] = {
        HOUR_U0, HOUR_U1, HOUR_U2, HOUR_U3, HOUR_U4,
        HOUR_U5, HOUR_U6, HOUR_U7, HOUR_U8, HOUR_U9, HOUR_U10
    };
    static const uint8_t lower[11] = {
        HOUR_L0, HOUR_L1, HOUR_L2, HOUR_L3, HOUR_L4,
        HOUR_L5, HOUR_L6, HOUR_L7, HOUR_L8, HOUR_L9, HOUR_L10
    };
    if (!uppercase) return lower[d];
    if (jp_daiji) {
        if (d == 1) return HOUR_J1;
        if (d == 2) return HOUR_J2;
        if (d == 3) return HOUR_J3;
        if (d == 7) return HOUR_J7;
    }
    return upper[d];
}

static uint8_t hour_arabic(int d) {
    static const uint8_t map[10] = {
        HOUR_A0, HOUR_A1, HOUR_A2, HOUR_A3, HOUR_A4,
        HOUR_A5, HOUR_A6, HOUR_A7, HOUR_A8, HOUR_A9
    };
    return map[d];
}

static uint8_t min_digit(int d, bool uppercase, bool jp_daiji) {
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

static uint8_t min_arabic(int d) {
    static const uint8_t map[10] = {
        MIN_A0, MIN_A1, MIN_A2, MIN_A3, MIN_A4,
        MIN_A5, MIN_A6, MIN_A7, MIN_A8, MIN_A9
    };
    return map[d];
}

static uint8_t date_digit(int d, bool uppercase, bool jp_daiji) {
    static const uint8_t upper[11] = {
        DATE_U0, DATE_U1, DATE_U2, DATE_U3, DATE_U4,
        DATE_U5, DATE_U6, DATE_U7, DATE_U8, DATE_U9, DATE_U10
    };
    static const uint8_t lower[11] = {
        DATE_L0, DATE_L1, DATE_L2, DATE_L3, DATE_L4,
        DATE_L5, DATE_L6, DATE_L7, DATE_L8, DATE_L9, DATE_L10
    };
    if (!uppercase) return lower[d];
    if (jp_daiji) {
        if (d == 1) return DATE_J1;
        if (d == 2) return DATE_J2;
        if (d == 3) return DATE_J3;
        if (d == 7) return DATE_J7;
    }
    return upper[d];
}

static uint8_t date_arabic(int d) {
    static const uint8_t map[10] = {
        DATE_A0, DATE_A1, DATE_A2, DATE_A3, DATE_A4,
        DATE_A5, DATE_A6, DATE_A7, DATE_A8, DATE_A9
    };
    return map[d];
}

void format_hour_glyphs(int tm_hour, bool is_24h, bool uppercase,
                        bool use_dian, bool pad_zero, bool use_arabic,
                        bool jp_daiji, uint8_t out[3]) {
    out[0] = GLYPH_NONE;
    out[1] = GLYPH_NONE;
    out[2] = GLYPH_NONE;

    int h = tm_hour;
    if (!is_24h) {
        h = h % 12;
        if (h == 0) h = 12;
    }

    uint8_t unit = use_dian ? HOUR_DIAN : HOUR_SHI;

    if (use_arabic) {
        if (h == 0) {
            out[0] = HOUR_A0;
            out[1] = unit;
        } else if (h <= 9) {
            if (pad_zero) {
                out[0] = HOUR_A0;
                out[1] = hour_arabic(h);
                out[2] = unit;
            } else {
                out[0] = hour_arabic(h);
                out[1] = unit;
            }
        } else {
            out[0] = hour_arabic(h / 10);
            out[1] = hour_arabic(h % 10);
            out[2] = unit;
        }
        return;
    }

    uint8_t ten = hour_digit(10, uppercase, jp_daiji);

    if (h == 0) {
        out[0] = hour_digit(0, uppercase, jp_daiji);
        out[1] = unit;
    } else if (h <= 9) {
        if (pad_zero) {
            out[0] = hour_digit(0, uppercase, jp_daiji);
            out[1] = hour_digit(h, uppercase, jp_daiji);
            out[2] = unit;
        } else {
            out[0] = hour_digit(h, uppercase, jp_daiji);
            out[1] = unit;
        }
    } else if (h == 10) {
        out[0] = ten;
        out[1] = unit;
    } else if (h <= 19) {
        out[0] = ten;
        out[1] = hour_digit(h % 10, uppercase, jp_daiji);
        out[2] = unit;
    } else if (h == 20) {
        out[0] = hour_digit(2, uppercase, jp_daiji);
        out[1] = ten;
        out[2] = unit;
    } else {
        // 21..23: drop 時/點 to stay within 3 characters
        out[0] = hour_digit(2, uppercase, jp_daiji);
        out[1] = ten;
        out[2] = hour_digit(h % 10, uppercase, jp_daiji);
    }
}

void format_weekday_glyphs(int tm_wday, uint8_t weekday_style, bool jp_daiji,
                           uint8_t out[2]) {
    static const uint8_t wday_zh_lower[7] = {
        WEEK_RI, WEEK_L1, WEEK_L2, WEEK_L3, WEEK_L4, WEEK_L5, WEEK_L6
    };
    static const uint8_t wday_zh_upper[7] = {
        WEEK_RI, WEEK_U1, WEEK_U2, WEEK_U3, WEEK_U4, WEEK_U5, WEEK_U6
    };
    static const uint8_t wday_zh_upper_jp[7] = {
        WEEK_RI, WEEK_J1, WEEK_J2, WEEK_J3, WEEK_U4, WEEK_U5, WEEK_U6
    };
    static const uint8_t wday_jp[7] = {
        WEEK_RI, WEEK_YUE, WEEK_HUO, WEEK_SHUI, WEEK_MU, WEEK_JIN, WEEK_TU
    };
    int idx = tm_wday % 7;
    if (idx < 0) idx += 7;
    if (weekday_style == WEEKDAY_STYLE_JP) {
        out[0] = GLYPH_NONE;
        out[1] = wday_jp[idx];
    } else {
        out[0] = WEEK_ZHOU;
        if (weekday_style == WEEKDAY_STYLE_ZH_UPPER) {
            out[1] = jp_daiji ? wday_zh_upper_jp[idx] : wday_zh_upper[idx];
        } else {
            out[1] = wday_zh_lower[idx];
        }
    }
}

int format_minute_glyphs(int minute, bool uppercase, bool use_nian_sa,
                         bool pad_zero, bool use_arabic, bool min_zheng_ban,
                         bool min_ke, bool jp_daiji, uint8_t out[4]) {
    for (int i = 0; i < 4; i++) out[i] = GLYPH_NONE;

    int m = minute % 60;
    if (m < 0) m += 60;

    if (min_zheng_ban) {
        if (m == 0) {
            out[0] = MIN_ZHENG;
            return 1;
        }
        if (m == 30) {
            out[0] = MIN_BAN;
            return 1;
        }
    }

    if (min_ke && (m == 15 || m == 45)) {
        int q = (m == 15) ? 1 : 3;
        out[0] = use_arabic ? min_arabic(q) : min_digit(q, uppercase, jp_daiji);
        out[1] = MIN_KE;
        return 2;
    }

    if (use_arabic) {
        if (m == 0) {
            out[0] = MIN_A0;
            out[1] = MIN_FEN;
            return 2;
        } else if (m <= 9) {
            if (pad_zero) {
                out[0] = MIN_A0;
                out[1] = min_arabic(m);
                out[2] = MIN_FEN;
                return 3;
            } else {
                out[0] = min_arabic(m);
                out[1] = MIN_FEN;
                return 2;
            }
        } else {
            out[0] = min_arabic(m / 10);
            out[1] = min_arabic(m % 10);
            out[2] = MIN_FEN;
            return 3;
        }
    }

    uint8_t ten = min_digit(10, uppercase, jp_daiji);
    int len = 0;

    if (m == 0 || m == 10) {
        out[0] = min_digit(m, uppercase, jp_daiji);
        out[1] = MIN_FEN;
        len = 2;
    } else if (m <= 9) {
        if (pad_zero) {
            out[0] = min_digit(0, uppercase, jp_daiji);
            out[1] = min_digit(m, uppercase, jp_daiji);
            out[2] = MIN_FEN;
            len = 3;
        } else {
            out[0] = min_digit(m, uppercase, jp_daiji);
            out[1] = MIN_FEN;
            len = 2;
        }
    } else if (m <= 19) {
        out[0] = ten;
        out[1] = min_digit(m % 10, uppercase, jp_daiji);
        out[2] = MIN_FEN;
        len = 3;
    } else {
        int t = m / 10;
        int o = m % 10;
        if (use_nian_sa && (t == 2 || t == 3)) {
            uint8_t abbr = (t == 2) ? MIN_NIAN : MIN_SA;
            if (o == 0) {
                out[0] = abbr;
                out[1] = MIN_FEN;
                len = 2;
            } else {
                out[0] = abbr;
                out[1] = min_digit(o, uppercase, jp_daiji);
                out[2] = MIN_FEN;
                len = 3;
            }
        } else {
            if (o == 0) {
                out[0] = min_digit(t, uppercase, jp_daiji);
                out[1] = ten;
                out[2] = MIN_FEN;
                len = 3;
            } else {
                out[0] = min_digit(t, uppercase, jp_daiji);
                out[1] = ten;
                out[2] = min_digit(o, uppercase, jp_daiji);
                out[3] = MIN_FEN;
                len = 4;
            }
        }
    }
    return len;
}

int format_date_glyphs(int month, int day, bool month_upper, bool day_upper,
                       bool use_arabic, bool jp_daiji, uint8_t out[7]) {
    for (int i = 0; i < 7; i++) out[i] = GLYPH_NONE;

    int pos = 0;
    if (use_arabic) {
        if (month <= 9) {
            out[pos++] = date_arabic(month);
        } else {
            out[pos++] = date_arabic(month / 10);
            out[pos++] = date_arabic(month % 10);
        }
        out[pos++] = DATE_YUE;

        if (day <= 9) {
            out[pos++] = date_arabic(day);
        } else {
            out[pos++] = date_arabic(day / 10);
            out[pos++] = date_arabic(day % 10);
        }
        out[pos++] = DATE_RI;
        return pos;
    }

    if (month <= 10) {
        out[pos++] = date_digit(month, month_upper, jp_daiji);
    } else {
        out[pos++] = date_digit(10, month_upper, jp_daiji);
        out[pos++] = date_digit(month % 10, month_upper, jp_daiji);
    }
    out[pos++] = DATE_YUE;

    if (day <= 10) {
        out[pos++] = date_digit(day, day_upper, jp_daiji);
    } else if (day <= 19) {
        out[pos++] = date_digit(10, day_upper, jp_daiji);
        out[pos++] = date_digit(day % 10, day_upper, jp_daiji);
    } else {
        int t = day / 10;
        int o = day % 10;
        out[pos++] = date_digit(t, day_upper, jp_daiji);
        out[pos++] = date_digit(10, day_upper, jp_daiji);
        if (o != 0) {
            out[pos++] = date_digit(o, day_upper, jp_daiji);
        }
    }
    out[pos++] = DATE_RI;
    return pos;
}
