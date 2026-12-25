#include "audio.h"
#include <pebble.h>
#include <stdlib.h>
#include <string.h>

#if defined(PBL_SPEAKER) && defined(SPEAKER_MAX_TRACKS)
typedef struct {
    uint8_t *data;
    uint32_t size;
} PcmClip;

static PcmClip s_tread_clip;
static PcmClip s_gear_clip;
static PcmClip s_flip_clip;

static SpeakerSample s_tread_sample;
static SpeakerSample s_gear_sample;
static SpeakerSample s_flip_sample;

static SpeakerNote s_tread_notes[3];
static SpeakerNote s_gear_notes[3];
static SpeakerNote s_flip_notes[4];

static SpeakerTrack s_tracks[3];

static bool ensure_pcm_clip(uint32_t res_id, PcmClip *clip) {
    if (clip->data && clip->size > 0) return true;
    ResHandle rh = resource_get_handle(res_id);
    size_t sz = resource_size(rh);
    if (sz == 0) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Audio resource %lu is empty", (unsigned long)res_id);
        return false;
    }
    clip->data = malloc(sz);
    if (!clip->data) {
        APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to alloc %zu bytes for audio", sz);
        return false;
    }
    resource_load(rh, clip->data, sz);
    clip->size = (uint32_t)sz;
    return true;
}

static void unload_pcm_clip(PcmClip *clip) {
    free(clip->data);
    clip->data = NULL;
    clip->size = 0;
}
#endif

void audio_stop(void) {
#if defined(PBL_SPEAKER) && defined(SPEAKER_MAX_TRACKS)
    speaker_stop();
#endif
}

void audio_sync_resources(bool tread_on, bool gear_on, bool flip_on) {
#if defined(PBL_SPEAKER) && defined(SPEAKER_MAX_TRACKS)
    if (!tread_on && !gear_on && !flip_on) {
        speaker_stop();
    }
    if (tread_on) ensure_pcm_clip(RESOURCE_ID_SFX_TREAD, &s_tread_clip);
    else unload_pcm_clip(&s_tread_clip);

    if (gear_on) ensure_pcm_clip(RESOURCE_ID_SFX_GEAR, &s_gear_clip);
    else unload_pcm_clip(&s_gear_clip);

    if (flip_on) ensure_pcm_clip(RESOURCE_ID_SFX_FLIP, &s_flip_clip);
    else unload_pcm_clip(&s_flip_clip);
#else
    (void)tread_on;
    (void)gear_on;
    (void)flip_on;
#endif
}

void audio_deinit(void) {
    audio_stop();
#if defined(PBL_SPEAKER) && defined(SPEAKER_MAX_TRACKS)
    unload_pcm_clip(&s_tread_clip);
    unload_pcm_clip(&s_gear_clip);
    unload_pcm_clip(&s_flip_clip);
#endif
}

#if defined(PBL_SPEAKER) && defined(SPEAKER_MAX_TRACKS)
static uint32_t build_loop_envelope(SpeakerNote notes[3], uint16_t dur_ms,
                                    uint8_t vel_start, uint8_t vel_mid, uint8_t vel_end,
                                    uint8_t end_midi_note) {
    if (dur_ms > 10000) dur_ms = 10000;
    if (dur_ms < 120) {
        notes[0] = (SpeakerNote){
            .midi_note = 60,
            .waveform = SpeakerWaveformSine,
            .duration_ms = dur_ms,
            .velocity = vel_mid,
            .reserved = 0,
        };
        return 1;
    }

    uint16_t d_start = (uint16_t)((dur_ms * 20U) / 100U);
    uint16_t d_mid   = (uint16_t)((dur_ms * 60U) / 100U);
    uint16_t d_end   = (uint16_t)(dur_ms - d_start - d_mid);

    notes[0] = (SpeakerNote){
        .midi_note = 60,
        .waveform = SpeakerWaveformSine,
        .duration_ms = d_start,
        .velocity = vel_start,
        .reserved = 0,
    };
    notes[1] = (SpeakerNote){
        .midi_note = 60,
        .waveform = SpeakerWaveformSine,
        .duration_ms = d_mid,
        .velocity = vel_mid,
        .reserved = 0,
    };
    notes[2] = (SpeakerNote){
        .midi_note = end_midi_note,
        .waveform = SpeakerWaveformSine,
        .duration_ms = d_end,
        .velocity = vel_end,
        .reserved = 0,
    };
    return 3;
}
static uint8_t scale_vel(uint8_t base_vel, uint32_t active_tracks) {
    uint32_t pct = (active_tracks <= 1) ? 100U : ((active_tracks == 2) ? 88U : 78U);
    uint32_t v = (base_vel * pct + 50U) / 100U;
    if (v < 1U) v = 1U;
    if (v > 127U) v = 127U;
    return (uint8_t)v;
}
#endif

void audio_play_anim(uint16_t tread_ms, uint16_t gear_ms, uint16_t flip_ms,
                     uint8_t flip_clicks, uint8_t volume) {
#if defined(PBL_SPEAKER) && defined(SPEAKER_MAX_TRACKS)
    if (volume == 0 || speaker_is_muted()) {
        return;
    }
    if (volume > 100) {
        volume = 100;
    }

    bool use_tread = (tread_ms > 0 && s_tread_clip.data && s_tread_clip.size > 0);
    bool use_gear  = (gear_ms  > 0 && s_gear_clip.data  && s_gear_clip.size  > 0);
    bool use_flip  = (flip_ms  > 0 && s_flip_clip.data  && s_flip_clip.size  > 0);
    uint32_t active_tracks = (uint32_t)use_tread + (uint32_t)use_gear + (uint32_t)use_flip;
    if (active_tracks == 0) {
        return;
    }

    speaker_stop();

    uint32_t num_tracks = 0;

    if (use_tread) {
        s_tread_sample = (SpeakerSample){
            .data = s_tread_clip.data,
            .num_bytes = s_tread_clip.size,
            .format = SpeakerPcmFormat_8kHz_8bit,
            .base_midi_note = 60,
            .loop = true,
        };
        uint32_t n = build_loop_envelope(
            s_tread_notes, tread_ms,
            scale_vel(28, active_tracks),
            scale_vel(38, active_tracks),
            scale_vel(22, active_tracks),
            59);
        s_tracks[num_tracks++] = (SpeakerTrack){
            .notes = s_tread_notes,
            .num_notes = n,
            .sample = &s_tread_sample,
        };
    }

    if (use_gear) {
        s_gear_sample = (SpeakerSample){
            .data = s_gear_clip.data,
            .num_bytes = s_gear_clip.size,
            .format = SpeakerPcmFormat_16kHz_8bit,
            .base_midi_note = 60,
            .loop = true,
        };
        // Keep ethereal gear pitch strictly fixed (60) throughout the envelope
        uint32_t n = build_loop_envelope(
            s_gear_notes, gear_ms,
            scale_vel(58, active_tracks),
            scale_vel(74, active_tracks),
            scale_vel(42, active_tracks),
            60);
        s_tracks[num_tracks++] = (SpeakerTrack){
            .notes = s_gear_notes,
            .num_notes = n,
            .sample = &s_gear_sample,
        };
    }

    if (use_flip) {
        uint16_t clamped_flip = flip_ms > 10000 ? 10000 : flip_ms;
        uint32_t clicks = (flip_clicks < 1) ? 1U : ((flip_clicks > 3) ? 3U : (uint32_t)flip_clicks);
        // Keep pitch strictly identical (base MIDI 60, impact at 200ms) for 1, 2, and 3 clicks.
        uint8_t flip_note = 60;
        uint8_t vel = scale_vel(82, active_tracks);

        s_flip_sample = (SpeakerSample){
            .data = s_flip_clip.data,
            .num_bytes = s_flip_clip.size,
            .format = SpeakerPcmFormat_16kHz_8bit,
            .base_midi_note = 60,
            .loop = false,
        };

        // Prepend a silent retract lead-in rest so each click's 200ms impact lands
        // exactly when its 90-degree face locks in (450 / 790 / 1130 ms).
        uint16_t lead_ms = (clicks > 1U) ? 250 : 240;
        uint32_t note_idx = 0;
        if (clamped_flip > lead_ms + clicks * 80U) {
            s_flip_notes[note_idx++] = (SpeakerNote){
                .midi_note = flip_note,
                .waveform = SpeakerWaveformSine,
                .duration_ms = lead_ms,
                .velocity = 0,
                .reserved = 0,
            };
        } else {
            lead_ms = 0;
        }

        uint16_t rem_ms = (uint16_t)(clamped_flip - lead_ms);
        uint16_t per_click = (clicks > 1U && rem_ms > (clicks - 1U) * 340U + 260U)
            ? 340
            : (uint16_t)(rem_ms / clicks);
        if (per_click < 80) per_click = 80;
        for (uint32_t c = 0; c < clicks; c++) {
            uint16_t dur = (c == clicks - 1U && rem_ms > per_click * (clicks - 1U))
                ? (uint16_t)(rem_ms - per_click * (clicks - 1U))
                : per_click;
            s_flip_notes[note_idx++] = (SpeakerNote){
                .midi_note = flip_note,
                .waveform = SpeakerWaveformSine,
                .duration_ms = dur,
                .velocity = vel,
                .reserved = 0,
            };
        }
        s_tracks[num_tracks++] = (SpeakerTrack){
            .notes = s_flip_notes,
            .num_notes = note_idx,
            .sample = &s_flip_sample,
        };
    }

    if (num_tracks > 0) {
        speaker_play_tracks(s_tracks, num_tracks, volume);
    }
#else
    (void)tread_ms;
    (void)gear_ms;
    (void)flip_ms;
    (void)flip_clicks;
    (void)volume;
#endif
}
