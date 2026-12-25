#pragma once
#include <stdbool.h>
#include <stdint.h>

#define WEEKDAY_STYLE_ZH_LOWER 0
#define WEEKDAY_STYLE_ZH_UPPER 1
#define WEEKDAY_STYLE_JP       2

void format_hour_glyphs(int tm_hour, bool is_24h, bool uppercase,
                        bool use_dian, bool pad_zero, bool use_arabic,
                        bool jp_daiji, uint8_t out[3]);
void format_weekday_glyphs(int tm_wday, uint8_t weekday_style, bool jp_daiji,
                           uint8_t out[2]);
int format_minute_glyphs(int minute, bool uppercase, bool use_nian_sa,
                         bool pad_zero, bool use_arabic, bool min_zheng_ban,
                         bool min_ke, bool jp_daiji, uint8_t out[4]);
int format_date_glyphs(int month, int day, bool month_upper, bool day_upper,
                       bool use_arabic, bool jp_daiji, uint8_t out[7]);
