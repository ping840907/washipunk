#pragma once
#include <stdbool.h>
#include <stdint.h>

bool audio_init(void);
void audio_deinit(void);
void audio_stop(void);
void audio_sync_resources(bool tread_on, bool gear_on, bool flip_on);

// Play polyphonic mechanical sound effects synchronized to active animation durations.
// Any duration set to 0 omits that track from the mix; flip_clicks (1..3) triggers one
// crisp click per 90-degree quarter-turn; volume is 0..100.
void audio_play_anim(uint16_t tread_ms, uint16_t gear_ms, uint16_t flip_ms,
                     uint8_t flip_clicks, uint8_t volume);
