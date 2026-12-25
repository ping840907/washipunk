#!/usr/bin/env python3
"""Generate packed 2-bit (emery/gabbro) and 1-bit (diorite/flint) GenRyuMin glyph atlases and C header."""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONT_DIR = ROOT / "tools" / "fonts"
OUT_DATA = ROOT / "resources" / "data"
OUT_HEADER = ROOT / "src" / "c" / "glyph_atlas.h"
OUT_PREVIEW = ROOT / "tools" / "preview_atlas.png"
OUT_PREVIEW_BW = ROOT / "tools" / "preview_atlas_bw.png"

FONT_B = FONT_DIR / "GenRyuMin2TW-B.otf"
FONT_H = FONT_DIR / "GenRyuMin2TW-H.otf"

HOUR_GLYPHS = list("零壹貳參肆伍陸柒捌玖拾時點〇一二三四五六七八九十") + list("0123456789") + list("壱弐参漆")
WEEK_GLYPHS = list("週一二三四五六日月火水木金土") + list("壹貳參肆伍陸") + list("壱弐参")
MIN_GLYPHS = list("〇一二三四五六七八九十廿卅分整半刻零壹貳參肆伍陸柒捌玖拾") + list("0123456789") + list("壱弐参漆")
DATE_GLYPHS = list("〇一二三四五六七八九十廿卅零壹貳參肆伍陸柒捌玖拾月日") + list("0123456789") + list("壱弐参漆")

# (prefix, chars) in canonical enum order shared across all platforms
GLYPH_GROUPS = [
    ("HOUR", HOUR_GLYPHS),
    ("WEEK", WEEK_GLYPHS),
    ("MIN",  MIN_GLYPHS),
    ("DATE", DATE_GLYPHS),
]

# Platform atlas specifications:
# key -> list of (prefix, filename, chars, w, h, font_path, font_px, rotate_cw_deg, bpp, thresholds)
ATLAS_SETS = {
    "emery": [
        ("HOUR", "hour_atlas.bin", HOUR_GLYPHS, 44, 48, FONT_B, 42, 0.0, 2, (42, 110, 180)),
        ("WEEK", "week_atlas.bin", WEEK_GLYPHS, 22, 22, FONT_H, 21, 0.0, 2, (36, 98, 168)),
        ("MIN",  "min_atlas.bin",  MIN_GLYPHS,  30, 32, FONT_B, 30, 0.0, 2, (40, 108, 178)),
        ("DATE", "date_atlas.bin", DATE_GLYPHS, 22, 26, FONT_H, 22, 0.0, 2, (34, 92, 160)),
    ],
    "gabbro": [
        ("HOUR", "hour_atlas_gabbro.bin", HOUR_GLYPHS, 40, 44, FONT_B, 38, 0.0, 2, (42, 110, 180)),
        # Share emery's larger 22x22 WEEK and 22x26 DATE atlases
        ("WEEK", None,                    WEEK_GLYPHS, 22, 22, FONT_H, 21, 0.0, 2, (36, 98, 168)),
        ("MIN",  "min_atlas_gabbro.bin",  MIN_GLYPHS,  34, 36, FONT_B, 34, 0.0, 2, (40, 108, 178)),
        ("DATE", None,                    DATE_GLYPHS, 22, 26, FONT_H, 22, 0.0, 2, (34, 92, 160)),
    ],
    "bw": [
        ("HOUR", "hour_atlas_bw.bin", HOUR_GLYPHS, 30, 34, FONT_B, 30, 0.0, 1, (96,)),
        ("WEEK", "week_atlas_bw.bin", WEEK_GLYPHS, 16, 16, FONT_B, 16, 0.0, 1, (72,)),
        ("MIN",  "min_atlas_bw.bin",  MIN_GLYPHS,  22, 24, FONT_B, 22, 0.0, 1, (92,)),
        ("DATE", "date_atlas_bw.bin", DATE_GLYPHS, 16, 20, FONT_B, 16, 0.0, 1, (72,)),
    ],
}

# Per-character overrides for 1-bit BW atlases (diorite / flint).
# Value is either a threshold int (0-255, lower = darker/thicker) or (font_path, threshold).
BW_GLYPH_OVERRIDES = {
    "HOUR": {
        "七": 80,
        "十": 80,
    },
    "WEEK": {
        # Lower threshold (darker) to repair broken thin horizontal strokes
        "三": 44,
        "五": 56,
        "土": 56,
        "弐": 44,
        # Higher threshold (lighter) to open clogged counters in dense kanji
        "週": 88,
        "壹": 88,
        "參": 88,
        "肆": 88,
        "参": 84,
    },
    "MIN": {
        # Lower threshold to repair broken horizontals
        "三": 76,
        "五": 76,
        "七": 76,
        "十": 76,
        "卅": 76,
        "半": 76,
        "整": 80,
    },
    "DATE": {
        # Lower threshold / heavier weight to repair broken strokes
        "三": 44,
        "五": 56,
        "七": 44,
        "廿": (FONT_H, 72),  # FONT_H connects bottom bar cleanly without bloating verticals
        "卅": 56,
        "弐": 44,
        # Higher threshold to open clogged counters in dense kanji
        "零": 88,
        "壹": 88,
        "參": 88,
        "肆": 88,
        "参": 84,
    },
}

CHAR_NAMES = {
    "〇": "L0",
    "一": "L1",
    "二": "L2",
    "三": "L3",
    "四": "L4",
    "五": "L5",
    "六": "L6",
    "七": "L7",
    "八": "L8",
    "九": "L9",
    "十": "L10",
    "廿": "NIAN",
    "卅": "SA",
    "零": "U0",
    "壹": "U1",
    "貳": "U2",
    "參": "U3",
    "肆": "U4",
    "伍": "U5",
    "陸": "U6",
    "柒": "U7",
    "捌": "U8",
    "玖": "U9",
    "拾": "U10",
    "壱": "J1",
    "弐": "J2",
    "参": "J3",
    "漆": "J7",
    "時": "SHI",
    "點": "DIAN",
    "分": "FEN",
    "整": "ZHENG",
    "半": "BAN",
    "刻": "KE",
    "週": "ZHOU",
    "日": "RI",
    "月": "YUE",
    "火": "HUO",
    "水": "SHUI",
    "木": "MU",
    "金": "JIN",
    "土": "TU",
    "0": "A0",
    "1": "A1",
    "2": "A2",
    "3": "A3",
    "4": "A4",
    "5": "A5",
    "6": "A6",
    "7": "A7",
    "8": "A8",
    "9": "A9",
}


def render_glyph(ch: str, w: int, h: int, font: ImageFont.FreeTypeFont,
                 rotate_cw_deg: float, bpp: int, thresholds):
    pad = max(w, h) * 4
    canvas = Image.new("L", (pad, pad), 0)
    draw = ImageDraw.Draw(canvas)
    draw.text((pad // 2, pad // 2), ch, fill=255, font=font, anchor="mm")

    bbox = canvas.getbbox()
    if bbox is None:
        cropped = Image.new("L", (w, h), 0)
    else:
        ink = canvas.crop(bbox)
        margin = 1 if bpp == 1 and min(w, h) <= 16 else 2
        max_w = w - margin
        max_h = h - margin
        iw, ih = ink.size
        if iw > max_w or ih > max_h:
            scale = min(max_w / iw, max_h / ih)
            ink = ink.resize(
                (max(1, int(round(iw * scale))), max(1, int(round(ih * scale)))),
                Image.Resampling.LANCZOS,
            )
        cropped = Image.new("L", (w, h), 0)
        ox = (w - ink.size[0]) // 2
        oy = (h - ink.size[1]) // 2
        cropped.paste(ink, (ox, oy))

    if rotate_cw_deg != 0.0:
        cropped = cropped.rotate(
            -rotate_cw_deg,
            resample=Image.Resampling.BICUBIC,
            fillcolor=0,
        )

    pixels = list(cropped.get_flattened_data()) if hasattr(cropped, "get_flattened_data") else list(cropped.getdata())
    if bpp == 1:
        t0 = thresholds[0]
        return [1 if a >= t0 else 0 for a in pixels]

    t1, t2, t3 = thresholds
    levels = []
    for a in pixels:
        if a < t1:
            levels.append(0)
        elif a < t2:
            levels.append(1)
        elif a < t3:
            levels.append(2)
        else:
            levels.append(3)
    return levels


def pack_2bit(levels, w: int, h: int) -> bytes:
    stride = (w + 3) // 4
    out = bytearray(stride * h)
    for y in range(h):
        row_off = y * w
        out_off = y * stride
        for x in range(w):
            v = levels[row_off + x] & 0x03
            if v:
                out[out_off + (x >> 2)] |= v << ((x & 3) << 1)
    return bytes(out)


def pack_1bit(levels, w: int, h: int) -> bytes:
    stride = (w + 7) // 8
    out = bytearray(stride * h)
    for y in range(h):
        row_off = y * w
        out_off = y * stride
        for x in range(w):
            if levels[row_off + x]:
                out[out_off + (x >> 3)] |= 1 << (x & 7)
    return bytes(out)


def emit_dim_macros(lines, specs):
    bpp = specs[0][8]
    lines.append(f"#define GLYPH_BPP {bpp}")
    lines.append("")
    for prefix, _, _, w, h, _, _, _, sbpp, _ in specs:
        stride = (w + 7) // 8 if sbpp == 1 else (w + 3) // 4
        glyph_bytes = stride * h
        lines.append(f"#define {prefix}_GLYPH_W {w}")
        lines.append(f"#define {prefix}_GLYPH_H {h}")
        lines.append(f"#define {prefix}_GLYPH_STRIDE {stride}")
        lines.append(f"#define {prefix}_GLYPH_BYTES {glyph_bytes}")
        lines.append("")


def save_preview(preview_rows, path: Path):
    max_w = max(r.width for r in preview_rows)
    total_h = sum(r.height for r in preview_rows)
    sheet = Image.new("RGB", (max_w, total_h), (40, 40, 40))
    y = 0
    for r in preview_rows:
        sheet.paste(r, (0, y))
        y += r.height
    sheet.save(path)
    print(f"Saved preview sheet: {path}")


def main():
    OUT_DATA.mkdir(parents=True, exist_ok=True)
    OUT_HEADER.parent.mkdir(parents=True, exist_ok=True)

    for set_name, specs in ATLAS_SETS.items():
        preview_rows = []
        total_bytes = 0
        for prefix, filename, chars, w, h, font_path, font_px, rot_deg, bpp, thresholds in specs:
            stride = (w + 7) // 8 if bpp == 1 else (w + 3) // 4
            glyph_bytes = stride * h
            total_bytes += glyph_bytes * len(chars)
            if filename is None:
                print(f"[{set_name}] {prefix}: shared ({w}x{h}, {bpp}bpp, {glyph_bytes * len(chars)} bytes)")
                continue

            font_cache = {}
            def get_font(fp, px):
                key = (fp, px)
                if key not in font_cache:
                    font_cache[key] = ImageFont.truetype(str(fp), px)
                return font_cache[key]

            font = get_font(font_path, font_px)
            ov_map = BW_GLYPH_OVERRIDES.get(prefix, {}) if set_name == "bw" else {}
            blob = bytearray()
            row_imgs = []
            for ch in chars:
                ch_font = font
                ch_thresholds = thresholds
                if ch in ov_map:
                    ov = ov_map[ch]
                    if isinstance(ov, tuple):
                        ch_font = get_font(ov[0], font_px)
                        ch_thresholds = (ov[1],)
                    else:
                        ch_thresholds = (ov,)
                levels = render_glyph(ch, w, h, ch_font, rot_deg, bpp, ch_thresholds)
                if bpp == 1:
                    blob.extend(pack_1bit(levels, w, h))
                    shade_map = (255, 0)
                else:
                    blob.extend(pack_2bit(levels, w, h))
                    shade_map = (255, 192, 96, 0)
                pimg = Image.new("L", (w, h))
                pimg.putdata([shade_map[v] for v in levels])
                row_imgs.append(pimg)

            out_path = OUT_DATA / filename
            out_path.write_bytes(blob)
            print(f"[{set_name}] Wrote {out_path.name}: {len(chars)} glyphs, {w}x{h} ({bpp}bpp, stride={stride}), {len(blob)} bytes")

            strip = Image.new("RGB", (len(chars) * (w + 4) + 4, h + 8), (64, 64, 64))
            for i, pimg in enumerate(row_imgs):
                strip.paste(pimg.convert("RGB"), (4 + i * (w + 4), 4))
            preview_rows.append(strip)

        print(f"[{set_name}] Total atlas bytes: {total_bytes}")
        if set_name == "emery":
            save_preview(preview_rows, OUT_PREVIEW)
        elif set_name == "bw":
            save_preview(preview_rows, OUT_PREVIEW_BW)

    header_lines = [
        "#pragma once",
        "#include <stdint.h>",
        "",
        "// Auto-generated by tools/generate_glyphs.py - DO NOT EDIT",
        "",
        "#define GLYPH_NONE 0xFF",
        "",
        "#if defined(PBL_BW)",
        "",
    ]
    emit_dim_macros(header_lines, ATLAS_SETS["bw"])
    header_lines.extend(["#elif defined(PBL_PLATFORM_GABBRO)", ""])
    emit_dim_macros(header_lines, ATLAS_SETS["gabbro"])
    header_lines.extend(["#else", ""])
    emit_dim_macros(header_lines, ATLAS_SETS["emery"])
    header_lines.extend(["#endif", ""])

    for prefix, chars in GLYPH_GROUPS:
        header_lines.append(f"#define {prefix}_GLYPH_COUNT {len(chars)}")
        header_lines.append("")
        header_lines.append("typedef enum {")
        for idx, ch in enumerate(chars):
            cname = CHAR_NAMES[ch]
            header_lines.append(f"    {prefix}_{cname} = {idx},")
        header_lines.append(f"}} {prefix.capitalize()}GlyphId;")
        header_lines.append("")

    OUT_HEADER.write_text("\n".join(header_lines), encoding="utf-8")
    print(f"Wrote {OUT_HEADER}")


if __name__ == "__main__":
    main()
