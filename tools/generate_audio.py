#!/usr/bin/env python3
"""Generate gentle, resonance-free 8kHz signed 8-bit mono PCM audio assets for Pebble Speaker API.

Anti-resonance & anti-clipping design:
  1. Frequency-band separation (EQ carving) so simultaneous tracks never share resonant peaks:
     - sfx_tread.bin: Warm low-mid washi paper band (480-1150 Hz)
     - sfx_gear.bin:  Delicate upper-mid brass escapement band (1650-2750 Hz, high-passed >1400 Hz)
     - sfx_flip.bin:  Low body thud (360-500 Hz) + brief high latch click (2900-3300 Hz)
  2. Coprime loop lengths (461 ms = 3688 B vs 373 ms = 2984 B) + micro-jitter so tread & gear
     never phase-lock or produce periodic beating during long rolls (up to 2000 ms).
  3. Strict peak headroom budget: 40 (tread) + 32 (gear) + 54 (flip) = 126 <= 127,
     guaranteeing zero signed 8-bit PCM clipping even at worst-case simultaneous peaks.
"""

import math
import random
import struct
import wave
from pathlib import Path

SAMPLE_RATE = 8000
GEAR_SAMPLE_RATE = 16000
ROOT = Path(__file__).resolve().parent.parent
OUT_DATA = ROOT / "resources" / "data"
OUT_PREVIEW_DIR = ROOT / "tools"


def highpass_filter(samples, cutoff_hz: float, passes: int = 2, sr: int = SAMPLE_RATE):
    rc = 1.0 / (2.0 * math.pi * cutoff_hz)
    dt = 1.0 / sr
    alpha = rc / (rc + dt)
    buf = list(samples)
    for _ in range(passes):
        out = [0.0] * len(buf)
        prev_y = 0.0
        prev_x = 0.0
        for i, x in enumerate(buf):
            y = alpha * (prev_y + x - prev_x)
            out[i] = y
            prev_y = y
            prev_x = x
        buf = out
    return buf


def lowpass_filter(samples, cutoff_hz: float, passes: int = 2, sr: int = SAMPLE_RATE):
    rc = 1.0 / (2.0 * math.pi * cutoff_hz)
    dt = 1.0 / sr
    alpha = dt / (rc + dt)
    buf = list(samples)
    for _ in range(passes):
        out = [0.0] * len(buf)
        prev = 0.0
        for i, x in enumerate(buf):
            prev = prev + alpha * (x - prev)
            out[i] = prev
        buf = out
    return buf


def bandpass_filter(samples, low_hz: float, high_hz: float, sr: int = SAMPLE_RATE):
    return lowpass_filter(highpass_filter(samples, low_hz, passes=2, sr=sr), high_hz, passes=2, sr=sr)


def make_seamless_loop(samples, fade_ms: int = 32, sr: int = SAMPLE_RATE):
    """Overlap-add raised-cosine crossfade so loop=true has zero seam click."""
    fade_n = int(sr * fade_ms / 1000)
    n = len(samples) - fade_n
    out = samples[:n]
    for i in range(fade_n):
        w = 0.5 * (1.0 - math.cos(math.pi * i / fade_n))
        out[i] = out[i] * w + samples[n + i] * (1.0 - w)
    return out


def remove_dc(samples):
    mean = sum(samples) / (len(samples) or 1)
    return [x - mean for x in samples]


def normalize_and_quantize_s8(samples, peak_target: float) -> bytes:
    """Remove DC offset, normalize peak to peak_target (0..127), pack as signed 8-bit PCM."""
    samples = remove_dc(samples)
    peak = max(abs(x) for x in samples) or 1.0
    scale = peak_target / peak
    pcm = bytearray(len(samples))
    for i, x in enumerate(samples):
        v = int(round(x * scale))
        if v > 127:
            v = 127
        elif v < -127:
            v = -127
        pcm[i] = v & 0xFF
    return bytes(pcm)


def save_wav_preview(path: Path, pcm_s8: bytes, sr: int = SAMPLE_RATE):
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(sr)
        frames = bytearray()
        for b in pcm_s8:
            s = b - 256 if b >= 128 else b
            frames.extend(struct.pack("<h", s * 256))
        wf.writeframes(frames)


def generate_tread_loop() -> bytes:
    """Warm low-mid washi paper belt rolling loop (461 ms = 3688 bytes, band: 480-1150 Hz)."""
    rng = random.Random(4201)
    fade_ms = 32
    loop_n = 3688  # 461 ms (coprime-like against gear's 373 ms)
    total_n = loop_n + int(SAMPLE_RATE * fade_ms / 1000)

    # 1. Soft brushed washi-paper friction bed carved to 480-1150 Hz
    raw_noise = [rng.uniform(-1.0, 1.0) for _ in range(total_n)]
    paper_bed = bandpass_filter(raw_noise, 480.0, 1150.0)

    # 2. Gentle paper-sprocket feed micro-taps (~13 Hz -> 6 taps per 461 ms) with organic jitter
    num_taps = 6
    step = loop_n / num_taps
    taps = [0.0] * total_n
    for k in range(num_taps + 2):
        center = int(round(k * step + rng.uniform(-14.0, 14.0)))
        amp = rng.uniform(0.70, 1.0)
        f1 = rng.uniform(620.0, 720.0)
        f2 = rng.uniform(960.0, 1080.0)
        for j in range(104):  # 13 ms soft paper-fiber thump
            idx = center + j
            if 0 <= idx < total_n:
                t = j / SAMPLE_RATE
                env = math.exp(-t / 0.0036) * (1.0 - math.exp(-t / 0.0006))
                sig = 0.70 * math.sin(2.0 * math.pi * f1 * t) + 0.30 * math.sin(2.0 * math.pi * f2 * t)
                taps[idx] += amp * env * sig

    # Keep taps strictly inside the warm low-mid pocket so upper-mid stays clear for gears
    taps = lowpass_filter(taps, 1180.0, passes=2)

    mixed = [0.0] * total_n
    for i in range(total_n):
        mod = 0.90 + 0.10 * math.sin(2.0 * math.pi * (i / loop_n))
        mixed[i] = (paper_bed[i] * 1.55 + taps[i] * 0.34) * mod

    looped = make_seamless_loop(mixed, fade_ms=fade_ms)
    return normalize_and_quantize_s8(looped, peak_target=28.0)


def generate_gear_loop() -> bytes:
    """High ethereal gear chimes blended with mechanical brass gear-teeth clacks (16 kHz, 373 ms = 5968 B)."""
    sr = GEAR_SAMPLE_RATE
    rng = random.Random(8409)
    fade_ms = 40
    loop_n = 5968  # 373 ms at 16 kHz (coprime-like against tread's 461 ms)
    total_n = loop_n + int(sr * fade_ms / 1000)

    # Layer 1: Original mechanical brass/steel gear-teeth "ka-ka" clacks (~24 Hz -> 9 teeth)
    clack = [0.0] * total_n
    num_teeth = 9
    tick_step = loop_n / num_teeth
    for k in range(num_teeth + 2):
        center = int(round(k * tick_step + rng.uniform(-10.0, 10.0)))
        is_accent = (k % 3 == 0)
        amp = rng.uniform(0.76, 1.0) * (1.12 if is_accent else (0.82 if (k % 2 == 1) else 0.94))
        f_tooth = rng.uniform(1340.0, 1480.0)
        f_ring = rng.uniform(2160.0, 2420.0)
        ring_len = int(sr * (0.014 if is_accent else 0.011))
        for j in range(ring_len):
            idx = center + j
            if 0 <= idx < total_n:
                t = j / sr
                env_impact = math.exp(-t / 0.00085)
                env_click = math.exp(-t / 0.0024) * (1.0 - math.exp(-t / 0.00022))
                strike = rng.uniform(-1.0, 1.0) * env_impact * 0.50 if j < 22 else 0.0
                tooth = (
                    0.56 * math.sin(2.0 * math.pi * f_tooth * t)
                    + 0.44 * math.sin(2.0 * math.pi * f_ring * t)
                ) * env_click
                clack[idx] += amp * (tooth + strike)

        # Subtle secondary tooth-backlash micro-clack (~3.5 ms after primary contact)
        backlash_off = int(round(rng.uniform(48.0, 64.0)))
        fb1 = rng.uniform(1860.0, 2120.0)
        fb2 = fb1 * 1.42
        for j in range(96):  # 6 ms
            idx = center + backlash_off + j
            if 0 <= idx < total_n:
                t = j / sr
                env_b = math.exp(-t / 0.0016) * (1.0 - math.exp(-t / 0.00018))
                clack[idx] += amp * 0.42 * env_b * (
                    0.58 * math.sin(2.0 * math.pi * fb1 * t)
                    + 0.42 * math.sin(2.0 * math.pi * fb2 * t)
                )

    # Keep mechanical clacks cleanly above the 480-1150 Hz tread band
    clack = bandpass_filter(clack, 1250.0, 3200.0, sr=sr)

    # Layer 2: High fixed-pitch ethereal metallic "ding-ding" blooms (no melody / no pitch jumps)
    ding = [0.0] * total_n
    f_ethereal = 3520.0  # A7: luminous, airy high watch-crystal resonance
    f_shimmer  = 3527.0  # +7.0 Hz gentle beating pair for floating ethereal halo
    f_fifth    = 5274.0  # E8: crystalline upper fifth shimmer (cleanly resolved at 16 kHz)

    num_dings = 2
    ding_step = loop_n / num_dings
    for k in range(num_dings + 2):
        center = int(round(k * ding_step + rng.uniform(-12.0, 12.0)))
        amp = rng.uniform(0.78, 0.96)
        for j in range(1360):  # 85 ms ethereal sustain at 16 kHz
            idx = center + j
            if 0 <= idx < total_n:
                t = j / sr
                env_main = math.exp(-t / 0.032) * (1.0 - math.exp(-t / 0.0010))
                env_air  = math.exp(-t / 0.018) * (1.0 - math.exp(-t / 0.0005))
                env_ping = math.exp(-t / 0.0012) * (1.0 - math.exp(-t / 0.00014))
                halo = (
                    0.54 * math.sin(2.0 * math.pi * f_ethereal * t)
                    + 0.34 * math.sin(2.0 * math.pi * f_shimmer * t)
                ) * env_main
                overtone = 0.28 * env_air * math.sin(2.0 * math.pi * f_fifth * t)
                ping = 0.22 * env_ping * math.sin(2.0 * math.pi * 6120.0 * t)
                ding[idx] += amp * (halo + overtone + ping)

    ding = bandpass_filter(ding, 2600.0, 6800.0, sr=sr)

    # Keep mechanical clacks as the dominant voice; tuck ethereal dings underneath as a faint shimmer
    clack_peak = max(abs(x) for x in clack) or 1.0
    ding_peak = max(abs(x) for x in ding) or 1.0
    sig = [
        1.00 * (clack[i] / clack_peak) + 0.18 * (ding[i] / ding_peak)
        for i in range(total_n)
    ]

    looped = make_seamless_loop(sig, fade_ms=fade_ms, sr=sr)
    return normalize_and_quantize_s8(looped, peak_target=34.0)


def generate_flip_oneshot() -> bytes:
    """Decisive, higher-pitched miniature tile 'PA!' snap sound (420 ms = 3360 bytes)."""
    rng = random.Random(1337)
    n = int(SAMPLE_RATE * 0.42)  # 3360 bytes (matches ANIM_DURATION_MS = 420 ms)
    out = [0.0] * n

    # 1. Tiny crisp latch release micro-click at t = 10 ms
    t_rel = int(SAMPLE_RATE * 0.010)
    for j in range(36):
        idx = t_rel + j
        if idx < n:
            t = j / SAMPLE_RATE
            env = math.exp(-t / 0.0010) * (1.0 - math.exp(-t / 0.00015))
            out[idx] += 0.20 * env * math.sin(2.0 * math.pi * 3320.0 * t)

    # 2. Very light miniature air-flick (45 ms .. 255 ms)
    raw_noise = [rng.uniform(-1.0, 1.0) for _ in range(n)]
    whoosh_bed = bandpass_filter(raw_noise, 900.0, 1850.0)
    w_start = int(SAMPLE_RATE * 0.045)
    w_end = int(SAMPLE_RATE * 0.255)
    w_len = w_end - w_start
    for i in range(w_start, w_end):
        u = (i - w_start) / w_len
        env = math.sin(math.pi * u) ** 1.8
        out[i] += 0.14 * env * whoosh_bed[i]

    # 3. Decisive miniature-tile 'PA!' slap at t = 290 ms (higher pitch, tighter decay)
    t_slap = int(SAMPLE_RATE * 0.290)
    slap_raw = [rng.uniform(-1.0, 1.0) for _ in range(56)]
    slap_bp = bandpass_filter(slap_raw, 1100.0, 3750.0)
    for j in range(200):  # 25 ms ultra-crisp, compact miniature impact
        idx = t_slap + j
        if idx < n:
            t = j / SAMPLE_RATE
            # Sharp zero-latency pressure spike for decisive 'PA!'
            spike = math.exp(-t / 0.00040) * (1.0 if j < 2 else -0.45) if j < 6 else 0.0
            # Higher-pitched broadband miniature flat-plate crack
            crack = slap_bp[j] * math.exp(-t / 0.0013) * 1.55 if j < len(slap_bp) else 0.0
            # Compact high-pitched tile body (1380 -> 980 Hz, tight 3.4 ms decay)
            env_body = math.exp(-t / 0.0034)
            body = math.sin(2.0 * math.pi * (1380.0 - 400.0 * min(1.0, t / 0.006)) * t)
            # Crisp miniature plate-edge snap harmonics (2150 Hz + 3080 Hz + 3640 Hz)
            env_mid = math.exp(-t / 0.0020)
            env_hi  = math.exp(-t / 0.0011)
            mid_snap = math.sin(2.0 * math.pi * 2150.0 * t)
            hi_snap  = 0.58 * math.sin(2.0 * math.pi * 3080.0 * t) + 0.42 * math.sin(2.0 * math.pi * 3640.0 * t)

            out[idx] += (
                0.72 * spike
                + crack
                + 0.68 * env_body * body
                + 0.58 * env_mid * mid_snap
                + 0.52 * env_hi * hi_snap
            )

    # 4. Tiny high-pitched secondary seat click (+5.5 ms) as miniature tile settles flat
    t_bounce = t_slap + int(SAMPLE_RATE * 0.0055)
    for j in range(40):
        idx = t_bounce + j
        if idx < n:
            t = j / SAMPLE_RATE
            env = math.exp(-t / 0.0011)
            out[idx] += 0.24 * env * (
                0.55 * math.sin(2.0 * math.pi * 2360.0 * t)
                + 0.45 * math.sin(2.0 * math.pi * 3480.0 * t)
            )

    tail = int(SAMPLE_RATE * 0.015)
    for i in range(tail):
        out[n - 1 - i] *= i / tail

    return normalize_and_quantize_s8(out, peak_target=65.0)


def main():
    OUT_DATA.mkdir(parents=True, exist_ok=True)

    assets = [
        ("sfx_tread.bin", "preview_sfx_tread.wav", generate_tread_loop(), SAMPLE_RATE),
        ("sfx_gear.bin", "preview_sfx_gear.wav", generate_gear_loop(), GEAR_SAMPLE_RATE),
        ("sfx_flip.bin", "preview_sfx_flip.wav", generate_flip_oneshot(), SAMPLE_RATE),
    ]

    total_bytes = 0
    peaks = []
    for bin_name, wav_name, pcm, sr in assets:
        bin_path = OUT_DATA / bin_name
        bin_path.write_bytes(pcm)
        save_wav_preview(OUT_PREVIEW_DIR / wav_name, pcm, sr=sr)
        total_bytes += len(pcm)
        dur_ms = int(round(len(pcm) * 1000 / sr))
        signed = [b - 256 if b >= 128 else b for b in pcm]
        pk = max(abs(x) for x in signed)
        peaks.append(pk)
        print(f"Wrote {bin_name}: {len(pcm)} bytes ({dur_ms} ms @ {sr}Hz, peak=+/-{pk}/127)")

    sum_peaks = sum(peaks)
    print(f"Total audio sample bytes: {total_bytes} / 16384 (SPEAKER_MAX_SAMPLE_BYTES_TOTAL)")
    print(f"Worst-case 3-track peak sum: {sum_peaks} / 127 (guaranteed clip-free)")
    assert total_bytes <= 16384, "Total sample bytes exceed SPEAKER_MAX_SAMPLE_BYTES_TOTAL!"
    assert sum_peaks <= 127, "Combined worst-case peak exceeds s8 headroom!"


if __name__ == "__main__":
    main()
