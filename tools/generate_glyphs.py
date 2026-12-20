#!/usr/bin/env python3
"""Generate packed 2-bit-per-pixel GenRyuMin glyph atlases and C header."""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONT_DIR = ROOT / "tools" / "fonts"
OUT_DATA = ROOT / "resources" / "data"
OUT_HEADER = ROOT / "src" / "c" / "glyph_atlas.h"
OUT_PREVIEW = ROOT / "tools" / "preview_atlas.png"

FONT_B = FONT_DIR / "GenRyuMin2TW-B.otf"
FONT_H = FONT_DIR / "GenRyuMin2TW-H.otf"

# Each atlas specification:
# (id_prefix, filename, glyph_list, width, height, font_path, font_px, rotate_cw_deg, thresholds)
HOUR_GLYPHS = list("零壹貳參肆伍陸柒捌玖拾時點〇一二三四五六七八九十") + [
    "0", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XX",
]
WEEK_GLYPHS = list("週一二三四五六日")
MIN_GLYPHS = list("〇一二三四五六七八九十廿卅分零壹貳參肆伍陸柒捌玖拾") + [
    "0", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XX", "XXX", "XL", "L",
]
DATE_GLYPHS = list("〇一二三四五六七八九十廿卅零壹貳參肆伍陸柒捌玖拾月日") + [
    "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XX", "XXX",
]

ATLAS_SPECS = [
    (
        "HOUR",
        "hour_atlas.bin",
        HOUR_GLYPHS,
        44,
        48,
        FONT_B,
        42,
        0.0,
        (42, 110, 180),
    ),
    (
        "WEEK",
        "week_atlas.bin",
        WEEK_GLYPHS,
        22,
        22,
        FONT_H,
        21,
        0.0,
        (36, 98, 168),
    ),
    (
        "MIN",
        "min_atlas.bin",
        MIN_GLYPHS,
        30,
        32,
        FONT_B,
        30,
        0.0,
        (40, 108, 178),
    ),
    (
        "DATE",
        "date_atlas.bin",
        DATE_GLYPHS,
        22,
        26,
        FONT_H,
        22,
        0.0,
        (34, 92, 160),
    ),
]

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
    "時": "SHI",
    "點": "DIAN",
    "分": "FEN",
    "週": "ZHOU",
    "日": "RI",
    "月": "YUE",
    "0": "R0",
    "I": "R1",
    "II": "R2",
    "III": "R3",
    "IV": "R4",
    "V": "R5",
    "VI": "R6",
    "VII": "R7",
    "VIII": "R8",
    "IX": "R9",
    "X": "R10",
    "XX": "R20",
    "XXX": "R30",
    "XL": "R40",
    "L": "R50",
}


def render_glyph(ch: str, w: int, h: int, font: ImageFont.FreeTypeFont, rotate_cw_deg: float, thresholds):
    # Render onto a generous canvas first, crop to ink bbox, center in target (w, h)
    pad = max(w, h) * 4
    canvas = Image.new("L", (pad, pad), 0)
    draw = ImageDraw.Draw(canvas)
    draw.text((pad // 2, pad // 2), ch, fill=255, font=font, anchor="mm")

    bbox = canvas.getbbox()
    if bbox is None:
        cropped = Image.new("L", (w, h), 0)
    else:
        ink = canvas.crop(bbox)
        # Scale down if glyph ink exceeds target box minus 2px margin.
        # For multi-letter Roman numerals, condense horizontally (up to 55%)
        # so they stay tall and visually balanced next to single numerals.
        max_w = w - 2
        max_h = h - 2
        iw, ih = ink.size
        if iw > max_w or ih > max_h:
            if len(ch) >= 2 and ch.isascii():
                new_h = min(ih, max_h)
                new_w = min(iw, max_w)
                # Prevent extreme squishing on wide glyphs like VIII
                min_aspect_w = int(round(iw * (new_h / ih) * 0.50))
                if new_w < min_aspect_w:
                    scale = max_w / iw
                    new_w = max_w
                    new_h = max(1, int(round(ih * scale / 0.50)))
                    if new_h > max_h:
                        new_h = max_h
                ink = ink.resize(
                    (max(1, new_w), max(1, new_h)),
                    Image.Resampling.LANCZOS,
                )
            else:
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
        # PIL rotate positive = counter-clockwise, so negate for clockwise tilt
        cropped = cropped.rotate(
            -rotate_cw_deg,
            resample=Image.Resampling.BICUBIC,
            fillcolor=0,
        )

    t1, t2, t3 = thresholds
    pixels = list(cropped.getdata())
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


def main():
    OUT_DATA.mkdir(parents=True, exist_ok=True)
    OUT_HEADER.parent.mkdir(parents=True, exist_ok=True)

    header_lines = [
        "#pragma once",
        "#include <stdint.h>",
        "",
        "// Auto-generated by tools/generate_glyphs.py - DO NOT EDIT",
        "",
        "#define GLYPH_NONE 0xFF",
        "",
    ]

    preview_rows = []
    total_bytes = 0

    for prefix, filename, chars, w, h, font_path, font_px, rot_deg, thresholds in ATLAS_SPECS:
        font = ImageFont.truetype(str(font_path), font_px)
        stride = (w + 3) // 4
        glyph_bytes = stride * h

        blob = bytearray()
        row_imgs = []
        for idx, ch in enumerate(chars):
            levels = render_glyph(ch, w, h, font, rot_deg, thresholds)
            blob.extend(pack_2bit(levels, w, h))

            # Preview image (white paper, ink levels)
            shade_map = (255, 192, 96, 0)
            pimg = Image.new("L", (w, h))
            pimg.putdata([shade_map[v] for v in levels])
            row_imgs.append(pimg)

        out_path = OUT_DATA / filename
        out_path.write_bytes(blob)
        total_bytes += len(blob)
        print(f"Wrote {out_path.name}: {len(chars)} glyphs, {w}x{h} (stride={stride}), {len(blob)} bytes")

        header_lines.append(f"#define {prefix}_GLYPH_W {w}")
        header_lines.append(f"#define {prefix}_GLYPH_H {h}")
        header_lines.append(f"#define {prefix}_GLYPH_STRIDE {stride}")
        header_lines.append(f"#define {prefix}_GLYPH_BYTES {glyph_bytes}")
        header_lines.append(f"#define {prefix}_GLYPH_COUNT {len(chars)}")
        header_lines.append("")
        header_lines.append("typedef enum {")
        for idx, ch in enumerate(chars):
            cname = CHAR_NAMES[ch]
            header_lines.append(f"    {prefix}_{cname} = {idx},")
        header_lines.append(f"}} {prefix.capitalize()}GlyphId;")
        header_lines.append("")

        # Compose preview strip
        strip = Image.new("RGB", (len(chars) * (w + 4) + 4, h + 8), (64, 64, 64))
        for i, pimg in enumerate(row_imgs):
            rgb = pimg.convert("RGB")
            strip.paste(rgb, (4 + i * (w + 4), 4))
        preview_rows.append(strip)

    OUT_HEADER.write_text("\n".join(header_lines), encoding="utf-8")
    print(f"Wrote {OUT_HEADER} (total atlas bytes: {total_bytes})")

    max_w = max(r.width for r in preview_rows)
    total_h = sum(r.height for r in preview_rows)
    sheet = Image.new("RGB", (max_w, total_h), (40, 40, 40))
    y = 0
    for r in preview_rows:
        sheet.paste(r, (0, y))
        y += r.height
    sheet.save(OUT_PREVIEW)
    print(f"Saved preview sheet: {OUT_PREVIEW}")


if __name__ == "__main__":
    main()
