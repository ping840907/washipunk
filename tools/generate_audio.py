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


def make_seamless_loop(samples, fade_ms: int = 32):
    """Overlap-add raised-cosine crossfade so loop=true has zero seam click."""
    fade_n = int(SAMPLE_RATE * fade_ms / 1000)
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


def save_wav_preview(path: Path, pcm_s8: bytes):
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
    """Warm low-mid washi paper belt rolling loop (461 ms = 3688 bytes, band: 480-1150 Hz)."""
    rng = random.Random(4201)
    fade_ms = 32
    loop_n = 3688  # 461 ms (coprime-like against gear's 2984 B / 373 ms)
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
    return normalize_and_quantize_s8(looped, peak_target=30.0)


def generate_gear_loop() -> bytes:
    """Metallic brass/steel gear-train meshing loop (373 ms = 2984 bytes, band: 1450-3550 Hz)."""
    rng = random.Random(8409)
    fade_ms = 32
    loop_n = 2984  # 373 ms (coprime-like against tread's 461 ms)
    total_n = loop_n + int(SAMPLE_RATE * fade_ms / 1000)

    # Fine meshing watchmaking gear teeth (~24 Hz -> 9 teeth per 373 ms) with metallic clinks
    num_teeth = 9
    step = loop_n / num_teeth
    sig = [0.0] * total_n

    for k in range(num_teeth + 2):
        center = int(round(k * step + rng.uniform(-7.0, 7.0)))
        # Every 3rd tooth has a slightly brighter brass pinion clink for organic mechanical rhythm
        is_accent = (k % 3 == 0)
        amp = rng.uniform(0.76, 1.0) * (1.15 if is_accent else (0.85 if (k % 2 == 1) else 0.95))

        # Inharmonic metallic partial ratios (1.0 : 1.47 : 1.98) for authentic steel/brass clink
        f1 = rng.uniform(1660.0, 1820.0)
        f2 = f1 * rng.uniform(1.44, 1.50)  # ~2420-2700 Hz
        f3 = min(3580.0, f1 * rng.uniform(1.92, 2.02))  # ~3250-3580 Hz crisp metallic edge

        # 1. Primary metal-on-metal tooth impact + inharmonic metallic ring
        ring_len = 144 if is_accent else 104  # 18 ms / 13 ms
        tau_ring = 0.0048 if is_accent else 0.0032
        for j in range(ring_len):
            idx = center + j
            if 0 <= idx < total_n:
                t = j / SAMPLE_RATE
                env_impact = math.exp(-t / 0.0009)
                env_ring = math.exp(-t / tau_ring) * (1.0 - math.exp(-t / 0.00018))
                # Brief metallic strike burst at t < 1.5 ms
                strike = rng.uniform(-1.0, 1.0) * env_impact * 0.55 if j < 14 else 0.0
                metal = (
                    0.44 * math.sin(2.0 * math.pi * f1 * t)
                    + 0.36 * math.sin(2.0 * math.pi * f2 * t)
                    + 0.30 * math.sin(2.0 * math.pi * f3 * t)
                ) * env_ring
                sig[idx] += amp * (metal + strike)

        # 2. Subtle secondary tooth-backlash micro-clink (~3-4 ms after primary contact)
        backlash_off = int(round(rng.uniform(22.0, 32.0)))
        fb1 = rng.uniform(2180.0, 2420.0)
        fb2 = min(3620.0, fb1 * 1.43)
        for j in range(56):
            idx = center + backlash_off + j
            if 0 <= idx < total_n:
                t = j / SAMPLE_RATE
                env_b = math.exp(-t / 0.0018) * (1.0 - math.exp(-t / 0.0002))
                s_b = 0.55 * math.sin(2.0 * math.pi * fb1 * t) + 0.45 * math.sin(2.0 * math.pi * fb2 * t)
                sig[idx] += amp * 0.42 * env_b * s_b

    # Carve cleanly above tread (480-1150 Hz) while preserving bright metallic clink up to 3550 Hz
    sig = bandpass_filter(sig, 1450.0, 3550.0)

    raw_noise = [rng.uniform(-1.0, 1.0) for _ in range(total_n)]
    bed = bandpass_filter(raw_noise, 1800.0, 3200.0)
    mixed = [sig[i] * 0.94 + bed[i] * 0.14 for i in range(total_n)]

    looped = make_seamless_loop(mixed, fade_ms=fade_ms)
    return normalize_and_quantize_s8(looped, peak_target=32.0)


def generate_flip_oneshot() -> bytes:
    """Crisp split-flap / swivel plaque flip sound (420 ms = 3360 bytes)."""
    rng = random.Random(1337)
    n = int(SAMPLE_RATE * 0.42)  # 3360 bytes (matches ANIM_DURATION_MS = 420 ms)
    out = [0.0] * n

    # 1. Crisp latch release snap at t = 12 ms
    t_rel = int(SAMPLE_RATE * 0.012)
    for j in range(64):
        idx = t_rel + j
        if idx < n:
            t = j / SAMPLE_RATE
            env = math.exp(-t / 0.0018) * (1.0 - math.exp(-t / 0.00018))
            snap = rng.uniform(-1.0, 1.0) * math.exp(-t / 0.0006) * 0.40 if j < 10 else 0.0
            out[idx] += 0.46 * env * (
                0.55 * math.sin(2.0 * math.pi * 2880.0 * t)
                + 0.45 * math.sin(2.0 * math.pi * 3520.0 * t)
            ) + snap * 0.35

    # 2. Light air-whoosh / swivel brush (35 ms .. 300 ms, band: 560-1320 Hz)
    raw_noise = [rng.uniform(-1.0, 1.0) for _ in range(n)]
    whoosh_bed = bandpass_filter(raw_noise, 560.0, 1320.0)
    w_start = int(SAMPLE_RATE * 0.035)
    w_end = int(SAMPLE_RATE * 0.300)
    w_len = w_end - w_start
    for i in range(w_start, w_end):
        u = (i - w_start) / w_len
        env = math.sin(math.pi * u) ** 1.6
        out[i] += 0.50 * env * whoosh_bed[i]

    # 3. Crisp, snappy split-flap detent clack at t = 315 ms
    t_settle = int(SAMPLE_RATE * 0.315)
    # Pre-build a crisp high-passed impact burst for tactile snap
    burst_raw = [rng.uniform(-1.0, 1.0) for _ in range(48)]
    burst_hp = highpass_filter(burst_raw, 1900.0, passes=2)
    for j in range(420):
        idx = t_settle + j
        if idx < n:
            t = j / SAMPLE_RATE
            env_body = math.exp(-t / 0.0085) * (1.0 - math.exp(-t / 0.0004))
            env_slap = math.exp(-t / 0.0030) * (1.0 - math.exp(-t / 0.0002))
            env_crisp = math.exp(-t / 0.0015) * (1.0 - math.exp(-t / 0.00015))
            body = math.sin(2.0 * math.pi * (540.0 - 95.0 * min(1.0, t / 0.02)) * t)
            slap = math.sin(2.0 * math.pi * 1580.0 * t)
            crisp1 = math.sin(2.0 * math.pi * 2920.0 * t)
            crisp2 = math.sin(2.0 * math.pi * 3510.0 * t)
            impact = burst_hp[j] * math.exp(-t / 0.0009) * 0.75 if j < len(burst_hp) else 0.0
            out[idx] += (
                0.56 * env_body * body
                + 0.58 * env_slap * slap
                + 0.48 * env_crisp * crisp1
                + 0.38 * env_crisp * crisp2
                + impact
            )

    tail = int(SAMPLE_RATE * 0.015)
    for i in range(tail):
        out[n - 1 - i] *= i / tail

    return normalize_and_quantize_s8(out, peak_target=62.0)


def main():
    OUT_DATA.mkdir(parents=True, exist_ok=True)

    assets = [
        ("sfx_tread.bin", "preview_sfx_tread.wav", generate_tread_loop()),
        ("sfx_gear.bin", "preview_sfx_gear.wav", generate_gear_loop()),
        ("sfx_flip.bin", "preview_sfx_flip.wav", generate_flip_oneshot()),
    ]

    total_bytes = 0
    peaks = []
    for bin_name, wav_name, pcm in assets:
        bin_path = OUT_DATA / bin_name
        bin_path.write_bytes(pcm)
        save_wav_preview(OUT_PREVIEW_DIR / wav_name, pcm)
        total_bytes += len(pcm)
        dur_ms = int(round(len(pcm) * 1000 / SAMPLE_RATE))
        signed = [b - 256 if b >= 128 else b for b in pcm]
        pk = max(abs(x) for x in signed)
        peaks.append(pk)
        print(f"Wrote {bin_name}: {len(pcm)} bytes ({dur_ms} ms, peak=+/-{pk}/127)")

    sum_peaks = sum(peaks)
    print(f"Total audio sample bytes: {total_bytes} / 16384 (SPEAKER_MAX_SAMPLE_BYTES_TOTAL)")
    print(f"Worst-case 3-track peak sum: {sum_peaks} / 127 (guaranteed clip-free)")
    assert total_bytes <= 16384, "Total sample bytes exceed SPEAKER_MAX_SAMPLE_BYTES_TOTAL!"
    assert sum_peaks <= 127, "Combined worst-case peak exceeds s8 headroom!"


if __name__ == "__main__":
    main()
