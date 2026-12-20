#include "time_format.h"
#include "glyph_atlas.h"

static uint8_t hour_digit(int d, bool uppercase) {
    static const uint8_t upper[11] = {
        HOUR_U0, HOUR_U1, HOUR_U2, HOUR_U3, HOUR_U4,
        HOUR_U5, HOUR_U6, HOUR_U7, HOUR_U8, HOUR_U9, HOUR_U10
    };
    static const uint8_t lower[11] = {
        HOUR_L0, HOUR_L1, HOUR_L2, HOUR_L3, HOUR_L4,
        HOUR_L5, HOUR_L6, HOUR_L7, HOUR_L8, HOUR_L9, HOUR_L10
    };
    return uppercase ? upper[d] : lower[d];
}

static uint8_t hour_roman(int d) {
    static const uint8_t map[11] = {
        HOUR_R0, HOUR_R1, HOUR_R2, HOUR_R3, HOUR_R4,
        HOUR_R5, HOUR_R6, HOUR_R7, HOUR_R8, HOUR_R9, HOUR_R10
    };
    return map[d];
}

static uint8_t min_digit(int d, bool uppercase) {
    static const uint8_t upper[11] = {
        MIN_U0, MIN_U1, MIN_U2, MIN_U3, MIN_U4,
        MIN_U5, MIN_U6, MIN_U7, MIN_U8, MIN_U9, MIN_U10
    };
    static const uint8_t lower[11] = {
        MIN_L0, MIN_L1, MIN_L2, MIN_L3, MIN_L4,
        MIN_L5, MIN_L6, MIN_L7, MIN_L8, MIN_L9, MIN_L10
    };
    return uppercase ? upper[d] : lower[d];
}

static uint8_t min_roman_ones(int d) {
    static const uint8_t map[10] = {
        MIN_R0, MIN_R1, MIN_R2, MIN_R3, MIN_R4,
        MIN_R5, MIN_R6, MIN_R7, MIN_R8, MIN_R9
    };
    return map[d];
}

static uint8_t min_roman_tens(int t) {
    static const uint8_t map[6] = {
        GLYPH_NONE, MIN_R10, MIN_R20, MIN_R30, MIN_R40, MIN_R50
    };
    return map[t];
}

static uint8_t date_digit(int d, bool uppercase) {
    static const uint8_t upper[11] = {
        DATE_U0, DATE_U1, DATE_U2, DATE_U3, DATE_U4,
        DATE_U5, DATE_U6, DATE_U7, DATE_U8, DATE_U9, DATE_U10
    };
    static const uint8_t lower[11] = {
        DATE_L0, DATE_L1, DATE_L2, DATE_L3, DATE_L4,
        DATE_L5, DATE_L6, DATE_L7, DATE_L8, DATE_L9, DATE_L10
    };
    return uppercase ? upper[d] : lower[d];
}

static uint8_t date_roman_ones(int d) {
    static const uint8_t map[11] = {
        GLYPH_NONE, DATE_R1, DATE_R2, DATE_R3, DATE_R4,
        DATE_R5, DATE_R6, DATE_R7, DATE_R8, DATE_R9, DATE_R10
    };
    return map[d];
}

void format_hour_glyphs(int tm_hour, bool is_24h, bool uppercase,
                        bool use_dian, bool pad_zero, bool use_roman, uint8_t out[3]) {
    out[0] = GLYPH_NONE;
    out[1] = GLYPH_NONE;
    out[2] = GLYPH_NONE;

    int h = tm_hour;
    if (!is_24h) {
        h = h % 12;
        if (h == 0) h = 12;
    }

    uint8_t unit = use_dian ? HOUR_DIAN : HOUR_SHI;

    if (use_roman) {
        if (h == 0) {
            out[0] = HOUR_R0;
            out[1] = unit;
        } else if (h <= 9) {
            if (pad_zero) {
                out[0] = HOUR_R0;
                out[1] = hour_roman(h);
                out[2] = unit;
            } else {
                out[0] = hour_roman(h);
                out[1] = unit;
            }
        } else if (h == 10) {
            out[0] = HOUR_R10;
            out[1] = unit;
        } else if (h <= 19) {
            out[0] = HOUR_R10;
            out[1] = hour_roman(h % 10);
            out[2] = unit;
        } else if (h == 20) {
            out[0] = HOUR_R20;
            out[1] = unit;
        } else {
            out[0] = HOUR_R20;
            out[1] = hour_roman(h % 10);
            out[2] = unit;
        }
        return;
    }

    uint8_t ten = hour_digit(10, uppercase);

    if (h == 0) {
        out[0] = hour_digit(0, uppercase);
        out[1] = unit;
    } else if (h <= 9) {
        if (pad_zero) {
            out[0] = hour_digit(0, uppercase);
            out[1] = hour_digit(h, uppercase);
            out[2] = unit;
        } else {
            out[0] = hour_digit(h, uppercase);
            out[1] = unit;
        }
    } else if (h == 10) {
        out[0] = ten;
        out[1] = unit;
    } else if (h <= 19) {
        out[0] = ten;
        out[1] = hour_digit(h % 10, uppercase);
        out[2] = unit;
    } else if (h == 20) {
        out[0] = hour_digit(2, uppercase);
        out[1] = ten;
        out[2] = unit;
    } else {
        // 21..23: drop 時/點 to stay within 3 characters
        out[0] = hour_digit(2, uppercase);
        out[1] = ten;
        out[2] = hour_digit(h % 10, uppercase);
    }
}

void format_weekday_glyphs(int tm_wday, uint8_t out[2]) {
    static const uint8_t wday_map[7] = {
        WEEK_RI, WEEK_L1, WEEK_L2, WEEK_L3, WEEK_L4, WEEK_L5, WEEK_L6
    };
    int idx = tm_wday % 7;
    if (idx < 0) idx += 7;
    out[0] = WEEK_ZHOU;
    out[1] = wday_map[idx];
}

int format_minute_glyphs(int minute, bool uppercase, bool use_nian_sa,
                         bool pad_zero, bool use_roman, uint8_t out[4]) {
    for (int i = 0; i < 4; i++) out[i] = GLYPH_NONE;

    int m = minute % 60;
    if (m < 0) m += 60;

    if (use_roman) {
        if (m == 0) {
            out[0] = MIN_R0;
            out[1] = MIN_FEN;
            return 2;
        } else if (m <= 9) {
            if (pad_zero) {
                out[0] = MIN_R0;
                out[1] = min_roman_ones(m);
                out[2] = MIN_FEN;
                return 3;
            } else {
                out[0] = min_roman_ones(m);
                out[1] = MIN_FEN;
                return 2;
            }
        } else {
            int t = m / 10;
            int o = m % 10;
            if (o == 0) {
                out[0] = min_roman_tens(t);
                out[1] = MIN_FEN;
                return 2;
            } else {
                out[0] = min_roman_tens(t);
                out[1] = min_roman_ones(o);
                out[2] = MIN_FEN;
                return 3;
            }
        }
    }

    uint8_t ten = min_digit(10, uppercase);
    int len = 0;

    if (m == 0 || m == 10) {
        out[0] = min_digit(m, uppercase);
        out[1] = MIN_FEN;
        len = 2;
    } else if (m <= 9) {
        if (pad_zero) {
            out[0] = min_digit(0, uppercase);
            out[1] = min_digit(m, uppercase);
            out[2] = MIN_FEN;
            len = 3;
        } else {
            out[0] = min_digit(m, uppercase);
            out[1] = MIN_FEN;
            len = 2;
        }
    } else if (m <= 19) {
        out[0] = ten;
        out[1] = min_digit(m % 10, uppercase);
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
                out[1] = min_digit(o, uppercase);
                out[2] = MIN_FEN;
                len = 3;
            }
        } else {
            if (o == 0) {
                out[0] = min_digit(t, uppercase);
                out[1] = ten;
                out[2] = MIN_FEN;
                len = 3;
            } else {
                out[0] = min_digit(t, uppercase);
                out[1] = ten;
                out[2] = min_digit(o, uppercase);
                out[3] = MIN_FEN;
                len = 4;
            }
        }
    }
    return len;
}

int format_date_glyphs(int month, int day, bool month_upper, bool day_upper,
                       bool use_roman, uint8_t out[7]) {
    for (int i = 0; i < 7; i++) out[i] = GLYPH_NONE;

    int pos = 0;
    if (use_roman) {
        if (month <= 10) {
            out[pos++] = date_roman_ones(month);
        } else {
            out[pos++] = DATE_R10;
            out[pos++] = date_roman_ones(month % 10);
        }
        out[pos++] = DATE_YUE;

        if (day <= 10) {
            out[pos++] = date_roman_ones(day);
        } else if (day <= 19) {
            out[pos++] = DATE_R10;
            out[pos++] = date_roman_ones(day % 10);
        } else if (day == 20) {
            out[pos++] = DATE_R20;
        } else if (day <= 29) {
            out[pos++] = DATE_R20;
            out[pos++] = date_roman_ones(day % 10);
        } else if (day == 30) {
            out[pos++] = DATE_R30;
        } else {
            out[pos++] = DATE_R30;
            out[pos++] = DATE_R1;
        }
        out[pos++] = DATE_RI;
        return pos;
    }

    if (month <= 10) {
        out[pos++] = date_digit(month, month_upper);
    } else {
        out[pos++] = date_digit(10, month_upper);
        out[pos++] = date_digit(month % 10, month_upper);
    }
    out[pos++] = DATE_YUE;

    if (day <= 10) {
        out[pos++] = date_digit(day, day_upper);
    } else if (day <= 19) {
        out[pos++] = date_digit(10, day_upper);
        out[pos++] = date_digit(day % 10, day_upper);
    } else {
        int t = day / 10;
        int o = day % 10;
        out[pos++] = date_digit(t, day_upper);
        out[pos++] = date_digit(10, day_upper);
        if (o != 0) {
            out[pos++] = date_digit(o, day_upper);
        }
    }
    out[pos++] = DATE_RI;
    return pos;
}
