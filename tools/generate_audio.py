#!/usr/bin/env python3
"""Generate gentle mechanical 8kHz signed 8-bit mono PCM audio assets for Pebble Speaker API."""

import math
import random
import struct
import wave
from pathlib import Path

SAMPLE_RATE = 8000
ROOT = Path(__file__).resolve().parent.parent
OUT_DATA = ROOT / "resources" / "data"
OUT_PREVIEW_DIR = ROOT / "tools"


def bandpass_filter(samples, low_hz: float, high_hz: float, sr: int = SAMPLE_RATE):
    """Simple 1-pole high-pass + 1-pole low-pass cascade (no external DSP deps)."""
    # High-pass
    rc_hp = 1.0 / (2.0 * math.pi * low_hz)
    dt = 1.0 / sr
    alpha_hp = rc_hp / (rc_hp + dt)
    hp = [0.0] * len(samples)
    prev_y = 0.0
    prev_x = 0.0
    for i, x in enumerate(samples):
        y = alpha_hp * (prev_y + x - prev_x)
        hp[i] = y
        prev_y = y
        prev_x = x

    # Low-pass (2 passes for smoother roll-off)
    rc_lp = 1.0 / (2.0 * math.pi * high_hz)
    alpha_lp = dt / (rc_lp + dt)
    lp = hp
    for _ in range(2):
        out = [0.0] * len(lp)
        prev = 0.0
        for i, x in enumerate(lp):
            prev = prev + alpha_lp * (x - prev)
            out[i] = prev
        lp = out
    return lp


def make_seamless_loop(samples, fade_ms: int = 32):
    """Overlap-add crossfade tail onto head so loop=true has zero seam click."""
    fade_n = int(SAMPLE_RATE * fade_ms / 1000)
    n = len(samples) - fade_n
    out = samples[:n]
    for i in range(fade_n):
        w = 0.5 * (1.0 - math.cos(math.pi * i / fade_n))  # raised-cosine 0..1
        out[i] = out[i] * w + samples[n + i] * (1.0 - w)
    return out


def normalize_and_quantize_s8(samples, peak_target: float):
    """Normalize peak to peak_target (0..127) and pack as signed 8-bit PCM."""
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


def save_wav_preview(path: Path, pcm_s8: bytes):
    """Save a 16-bit WAV preview in tools/ (gitignored) for optional desktop auditioning."""
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for b in pcm_s8:
            s = b - 256 if b >= 128 else b
            frames.extend(struct.pack("<h", s * 256))
        wf.writeframes(frames)


def generate_tread_loop() -> bytes:
    """Gentle washi-paper conveyor belt rolling loop (~0.45s, 3600 bytes)."""
    rng = random.Random(4201)
    fade_ms = 32
    loop_n = int(SAMPLE_RATE * 0.45)  # 3600 bytes
    total_n = loop_n + int(SAMPLE_RATE * fade_ms / 1000)

    # 1. Soft brushed washi-paper friction whisper
    raw_noise = [rng.uniform(-1.0, 1.0) for _ in range(total_n)]
    paper_bed = bandpass_filter(raw_noise, 650.0, 1750.0)

    # 2. Gentle sprocket-hole paper feed micro-taps (~13.3 Hz -> 6 taps per 0.45s)
    num_taps = 6
    step = loop_n / num_taps
    taps = [0.0] * total_n
    for k in range(num_taps + 2):
        center = int(round(k * step + rng.uniform(-6.0, 6.0)))
        amp = rng.uniform(0.75, 1.0)
        f1 = rng.uniform(860.0, 960.0)
        f2 = rng.uniform(1420.0, 1560.0)
        for j in range(96):  # 12ms soft damped paper impulse
            idx = center + j
            if 0 <= idx < total_n:
                t = j / SAMPLE_RATE
                env = math.exp(-t / 0.0032) * (1.0 - math.exp(-t / 0.0005))
                sig = 0.65 * math.sin(2.0 * math.pi * f1 * t) + 0.35 * math.sin(2.0 * math.pi * f2 * t)
                taps[idx] += amp * env * sig

    # Combine with subtle rolling modulation
    mixed = [0.0] * total_n
    for i in range(total_n):
        mod = 0.88 + 0.12 * math.sin(2.0 * math.pi * (i / loop_n) * 2.0)
        mixed[i] = (paper_bed[i] * 1.45 + taps[i] * 0.38) * mod

    looped = make_seamless_loop(mixed, fade_ms=fade_ms)
    return normalize_and_quantize_s8(looped, peak_target=58.0)


def generate_gear_loop() -> bytes:
    """Delicate watchmaking brass gear-train whir loop (~0.40s, 3200 bytes)."""
    rng = random.Random(8409)
    fade_ms = 32
    loop_n = int(SAMPLE_RATE * 0.40)  # 3200 bytes
    total_n = loop_n + int(SAMPLE_RATE * fade_ms / 1000)

    # Fine meshing gear teeth (~25 Hz -> 10 teeth per 0.40s)
    num_teeth = 10
    step = loop_n / num_teeth
    sig = [0.0] * total_n

    for k in range(num_teeth + 2):
        center = int(round(k * step + rng.uniform(-3.0, 3.0)))
        amp = rng.uniform(0.72, 1.0) * (1.0 if (k % 2 == 0) else 0.82)
        f_body = rng.uniform(660.0, 720.0)
        f_tooth = rng.uniform(1320.0, 1440.0)
        f_ring = rng.uniform(2150.0, 2380.0)
        for j in range(88):  # 11ms delicate brass tooth click
            idx = center + j
            if 0 <= idx < total_n:
                t = j / SAMPLE_RATE
                env_click = math.exp(-t / 0.0020) * (1.0 - math.exp(-t / 0.0003))
                env_body = math.exp(-t / 0.0045)
                s = (
                    0.35 * env_body * math.sin(2.0 * math.pi * f_body * t)
                    + 0.45 * env_click * math.sin(2.0 * math.pi * f_tooth * t)
                    + 0.25 * env_click * math.sin(2.0 * math.pi * f_ring * t)
                )
                sig[idx] += amp * s

    # Subtle mechanical bearing hum bed
    raw_noise = [rng.uniform(-1.0, 1.0) for _ in range(total_n)]
    bed = bandpass_filter(raw_noise, 900.0, 2200.0)
    mixed = [sig[i] * 0.85 + bed[i] * 0.30 for i in range(total_n)]

    looped = make_seamless_loop(mixed, fade_ms=fade_ms)
    return normalize_and_quantize_s8(looped, peak_target=48.0)


def generate_flip_oneshot() -> bytes:
    """Soft split-flap / swivel plaque flip sound (~0.42s, 3360 bytes)."""
    rng = random.Random(1337)
    n = int(SAMPLE_RATE * 0.42)  # 3360 bytes (matches ANIM_DURATION_MS = 420ms)
    out = [0.0] * n

    # 1. Soft latch release tick at t = 12ms
    t_rel = int(SAMPLE_RATE * 0.012)
    for j in range(120):
        idx = t_rel + j
        if idx < n:
            t = j / SAMPLE_RATE
            env = math.exp(-t / 0.0035) * (1.0 - math.exp(-t / 0.0004))
            out[idx] += 0.42 * env * (
                0.55 * math.sin(2.0 * math.pi * 1120.0 * t)
                + 0.45 * math.sin(2.0 * math.pi * 2180.0 * t)
            )

    # 2. Gentle air-whoosh / swivel spindle brush (40ms .. 300ms, peaking ~160ms)
    raw_noise = [rng.uniform(-1.0, 1.0) for _ in range(n)]
    whoosh_bed = bandpass_filter(raw_noise, 550.0, 1650.0)
    w_start = int(SAMPLE_RATE * 0.035)
    w_end = int(SAMPLE_RATE * 0.305)
    w_len = w_end - w_start
    for i in range(w_start, w_end):
        u = (i - w_start) / w_len
        env = math.sin(math.pi * u) ** 1.6
        out[i] += 0.85 * env * whoosh_bed[i]

    # 3. Warm damped detent settle clack at t = 315ms (locks tile/plaque into place)
    t_settle = int(SAMPLE_RATE * 0.315)
    for j in range(520):  # 65ms warm damped thud + brass catch
        idx = t_settle + j
        if idx < n:
            t = j / SAMPLE_RATE
            env_thud = math.exp(-t / 0.014) * (1.0 - math.exp(-t / 0.0008))
            env_tap = math.exp(-t / 0.0045) * (1.0 - math.exp(-t / 0.0004))
            env_crisp = math.exp(-t / 0.0018)
            thud = math.sin(2.0 * math.pi * (490.0 - 90.0 * min(1.0, t / 0.03)) * t)
            tap = math.sin(2.0 * math.pi * 1280.0 * t)
            crisp = math.sin(2.0 * math.pi * 2420.0 * t)
            out[idx] += 0.72 * env_thud * thud + 0.48 * env_tap * tap + 0.24 * env_crisp * crisp

    # Smooth fade-out on final 15ms to guarantee zero end click
    tail = int(SAMPLE_RATE * 0.015)
    for i in range(tail):
        out[n - 1 - i] *= i / tail

    return normalize_and_quantize_s8(out, peak_target=72.0)


def main():
    OUT_DATA.mkdir(parents=True, exist_ok=True)

    assets = [
        ("sfx_tread.bin", "preview_sfx_tread.wav", generate_tread_loop()),
        ("sfx_gear.bin", "preview_sfx_gear.wav", generate_gear_loop()),
        ("sfx_flip.bin", "preview_sfx_flip.wav", generate_flip_oneshot()),
    ]

    total_bytes = 0
    for bin_name, wav_name, pcm in assets:
        bin_path = OUT_DATA / bin_name
        bin_path.write_bytes(pcm)
        save_wav_preview(OUT_PREVIEW_DIR / wav_name, pcm)
        total_bytes += len(pcm)
        dur_ms = int(round(len(pcm) * 1000 / SAMPLE_RATE))
        print(f"Wrote {bin_name}: {len(pcm)} bytes ({dur_ms} ms, 8kHz s8 PCM)")

    print(f"Total audio sample bytes: {total_bytes} / 16384 (SPEAKER_MAX_SAMPLE_BYTES_TOTAL)")
    assert total_bytes <= 16384, "Total sample bytes exceed SPEAKER_MAX_SAMPLE_BYTES_TOTAL!"


if __name__ == "__main__":
    main()
