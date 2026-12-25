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
    return normalize_and_quantize_s8(looped, peak_target=20.0)


def generate_gear_loop() -> bytes:
    """Fine high-frequency Swiss lever escapement tick-tock (Rolex AK 28,800 vph = 8 Hz, 16 kHz, 500 ms = 8000 B)."""
    sr = GEAR_SAMPLE_RATE
    rng = random.Random(3130)
    fade_ms = 24
    loop_n = 8000  # 500 ms at 16 kHz = 4 exact 125 ms beats (28,800 vph, coprime with tread's 461 ms)
    total_n = loop_n + int(sr * fade_ms / 1000)

    sig = [0.0] * total_n
    num_beats = 4
    beat_step = loop_n / num_beats  # 2000 samples = 125.0 ms (8 Hz)

    for k in range(num_beats + 1):
        # Tiny organic escapement micro-jitter (< 0.4 ms)
        center = int(round(k * beat_step + rng.uniform(-5.0, 5.0)))
        is_entry = (k % 2 == 0)  # Entry vs exit ruby pallet slight timbre alternation
        amp = rng.uniform(0.92, 1.0) * (1.0 if is_entry else 0.90)

        # Stage 1 (0.0 ms): Needle-thin ruby pallet unlocking impulse (~0.9 ms)
        f_unlock = (5450.0 if is_entry else 5180.0) + rng.uniform(-80.0, 80.0)
        for j in range(28):  # 1.75 ms
            idx = center + j
            if 0 <= idx < total_n:
                t = j / sr
                env = math.exp(-t / 0.00032) * (1.0 - math.exp(-t / 0.00006))
                noise = rng.uniform(-1.0, 1.0) * 0.45 if j < 8 else 0.0
                sig[idx] += amp * 0.55 * env * (math.sin(2.0 * math.pi * f_unlock * t) + noise)

        # Stage 2 (+1.9 ms): Crisp steel escape-wheel tooth impulse on pallet stone
        imp_off = int(round(sr * 0.0019))
        f_imp1 = (4320.0 if is_entry else 4080.0) + rng.uniform(-60.0, 60.0)
        f_imp2 = (6480.0 if is_entry else 6180.0) + rng.uniform(-90.0, 90.0)
        for j in range(64):  # 4.0 ms
            idx = center + imp_off + j
            if 0 <= idx < total_n:
                t = j / sr
                env = math.exp(-t / 0.00065) * (1.0 - math.exp(-t / 0.00007))
                snap = rng.uniform(-1.0, 1.0) * math.exp(-t / 0.00025) * 0.55 if j < 14 else 0.0
                tone = (
                    0.52 * math.sin(2.0 * math.pi * f_imp1 * t)
                    + 0.48 * math.sin(2.0 * math.pi * f_imp2 * t)
                )
                sig[idx] += amp * 1.00 * env * (tone + snap)

        # Stage 3 (+4.3 ms): Delicate glassy drop & lock metallic shimmer inside steel case
        lock_off = int(round(sr * 0.0043))
        f_ring1 = (4960.0 if is_entry else 4740.0) + rng.uniform(-40.0, 40.0)
        f_ring2 = (6920.0 if is_entry else 6640.0) + rng.uniform(-50.0, 50.0)
        for j in range(224):  # 14 ms fine crystalline tail
            idx = center + lock_off + j
            if 0 <= idx < total_n:
                t = j / sr
                env_click = math.exp(-t / 0.00050) * (1.0 - math.exp(-t / 0.00006))
                env_ring  = math.exp(-t / 0.0042) * (1.0 - math.exp(-t / 0.00018))
                click = 0.60 * env_click * math.sin(2.0 * math.pi * 5850.0 * t)
                ring = 0.34 * env_ring * (
                    0.58 * math.sin(2.0 * math.pi * f_ring1 * t)
                    + 0.42 * math.sin(2.0 * math.pi * f_ring2 * t)
                )
                sig[idx] += amp * (click + ring)

    # Strictly carve to fine high-frequency wristwatch escapement band (2800 - 7500 Hz)
    sig = bandpass_filter(sig, 2800.0, 7500.0, sr=sr)

    looped = make_seamless_loop(sig, fade_ms=fade_ms, sr=sr)
    return normalize_and_quantize_s8(looped, peak_target=42.0)


def generate_flip_oneshot() -> bytes:
    """High-passed precision metallic watch-detent 'KA!' snap (16 kHz, 260 ms = 4160 B, peak at 200 ms)."""
    sr = GEAR_SAMPLE_RATE
    rng = random.Random(1337)
    n = int(sr * 0.260)  # 4160 bytes @ 16 kHz (total 3688 + 8000 + 4160 = 15848 <= 16384)
    out = [0.0] * n

    # 1. Feather-light high-frequency detent spring release tick at t = 12 ms
    t_rel = int(sr * 0.012)
    for j in range(48):  # 3 ms
        idx = t_rel + j
        if idx < n:
            t = j / sr
            env = math.exp(-t / 0.00055) * (1.0 - math.exp(-t / 0.00008))
            out[idx] += 0.16 * env * (
                0.55 * math.sin(2.0 * math.pi * 4620.0 * t)
                + 0.45 * math.sin(2.0 * math.pi * 6380.0 * t)
            )

    # 2. Decisive miniature machined-steel detent 'KA!' impact at t = 200 ms (bright high-frequency steel)
    t_slap = int(sr * 0.200)
    slap_raw = [rng.uniform(-1.0, 1.0) for _ in range(96)]
    slap_bp = bandpass_filter(slap_raw, 3000.0, 7600.0, sr=sr)

    # High-frequency inharmonic miniature steel plate / stop-pin modes (3.18 - 7.24 kHz)
    f_m1, f_m2, f_m3, f_m4 = 3180.0, 4680.0, 6120.0, 7240.0
    for j in range(640):  # 40 ms crisp metallic click + tight steel ring
        idx = t_slap + j
        if idx < n:
            t = j / sr
            # Needle-sharp zero-latency metal-on-metal contact impulse
            spike = math.exp(-t / 0.00018) * (1.0 if j < 2 else -0.42) if j < 8 else 0.0
            # High-frequency metallic broadband crack
            crack = slap_bp[j] * math.exp(-t / 0.00085) * 1.65 if j < len(slap_bp) else 0.0
            # Tightly damped high inharmonic steel modes (crisp horological snap, zero low-mid mud)
            m1 = 0.48 * math.exp(-t / 0.0032) * math.sin(2.0 * math.pi * f_m1 * t)
            m2 = 0.66 * math.exp(-t / 0.0048) * math.sin(2.0 * math.pi * f_m2 * t)
            m3 = 0.64 * math.exp(-t / 0.0065) * math.sin(2.0 * math.pi * f_m3 * t)
            m4 = 0.50 * math.exp(-t / 0.0042) * math.sin(2.0 * math.pi * f_m4 * t)

            out[idx] += 0.78 * spike + crack + m1 + m2 + m3 + m4

    # 3. Micro metallic latch-seat rebound click (+4.5 ms)
    t_bounce = t_slap + int(sr * 0.0045)
    for j in range(120):  # 7.5 ms
        idx = t_bounce + j
        if idx < n:
            t = j / sr
            env = math.exp(-t / 0.0012) * (1.0 - math.exp(-t / 0.00007))
            out[idx] += 0.28 * env * (
                0.55 * math.sin(2.0 * math.pi * 5120.0 * t)
                + 0.45 * math.sin(2.0 * math.pi * 6940.0 * t)
            )

    # Strictly strip everything below 2400 Hz for a bright, fine metallic watch detent snap
    out = bandpass_filter(out, 2400.0, 7700.0, sr=sr)

    tail = int(sr * 0.012)
    for i in range(tail):
        out[n - 1 - i] *= i / tail

    return normalize_and_quantize_s8(out, peak_target=65.0)


def main():
    OUT_DATA.mkdir(parents=True, exist_ok=True)

    assets = [
        ("sfx_tread.bin", "preview_sfx_tread.wav", generate_tread_loop(), SAMPLE_RATE),
        ("sfx_gear.bin", "preview_sfx_gear.wav", generate_gear_loop(), GEAR_SAMPLE_RATE),
        ("sfx_flip.bin", "preview_sfx_flip.wav", generate_flip_oneshot(), GEAR_SAMPLE_RATE),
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
