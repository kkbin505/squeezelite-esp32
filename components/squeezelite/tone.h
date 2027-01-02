/*
 *  Squeezelite for esp32 - synthesized notification tones
 *
 *  This software is released under the MIT License.
 *  https://opensource.org/licenses/MIT
 *
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum { TONE_NONE, TONE_CONNECTED, TONE_DISCONNECTED } tone_t;

/// @brief set the level in % of full scale, 0 disables tones
void tone_set_level(int percent);

/// @brief request a tone, can be called from any task. It starts when the current one, if any, has ended
void tone_play(tone_t tone);

/// @brief true when a tone is being played or is requested
bool tone_active(void);

/// @brief mix the tone in interleaved stereo samples. Only the output task shall call this
/// @param bytes_per_frame 4 for 16 bits samples and 8 for 32 bits samples
void tone_mix(void *buf, size_t frames, unsigned sample_rate, int bytes_per_frame);
