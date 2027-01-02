/*
 *  Squeezelite for esp32 - synthesized notification tones
 *
 *  This software is released under the MIT License.
 *  https://opensource.org/licenses/MIT
 *
 */

#include <math.h>
#include <stdatomic.h>
#include "tone.h"

#define TWO_PI		6.2831853f
#define ATTACK_MS	12
#define RELEASE_MS	30

// a frequency of 0 is a silence and a duration of 0 is the end
typedef struct {
	uint16_t freq, ms;
} note_t;

/* The leading silence gives time to the DAC to unmute when clocks have just been started.
 * The trailing one pushes the last note out of the DMA buffers (140 ms at 44.1 kHz) before
 * the output can be stopped. */
static const note_t connected[] = { {0, 200}, {262, 110}, {330, 110}, {392, 260}, {0, 300}, {0, 0} };
static const note_t disconnected[] = { {0, 200}, {392, 110}, {330, 110}, {262, 260}, {0, 300}, {0, 0} };

static atomic_int requested;
static atomic_bool playing;
static atomic_int level = 7;

// only used by the output task
static const note_t *note;
static uint32_t position;
static float phase;

void tone_set_level(int percent) {
	level = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
}

void tone_play(tone_t tone) {
	if (level) requested = tone;
}

bool tone_active(void) {
	return requested != TONE_NONE || playing;
}

static int32_t saturate(int64_t value, int32_t max) {
	return value > max ? max : (value < -max - 1 ? -max - 1 : value);
}

void tone_mix(void *buf, size_t frames, unsigned sample_rate, int bytes_per_frame) {
	if (!frames || !sample_rate) return;

	if (!playing) {
		// set playing first so that tone_active() never sees a gap
		if (requested == TONE_NONE) return;
		playing = true;
		note = atomic_exchange(&requested, TONE_NONE) == TONE_CONNECTED ? connected : disconnected;
		position = 0;
		phase = 0;
	}

	const float gain = level / 100.0f;
	const uint32_t attack = sample_rate * ATTACK_MS / 1000, release = sample_rate * RELEASE_MS / 1000;

	for (size_t i = 0; i < frames; i++) {
		uint32_t length = sample_rate * note->ms / 1000;

		// the rate can change while playing, so position might be beyond length
		if (position >= length) {
			position = 0;
			phase = 0;
			if (!(++note)->ms) {
				playing = false;
				return;
			}
			length = sample_rate * note->ms / 1000;
		}

		if (note->freq) {
			float envelope = 1.0f - 0.6f * position / length;
			if (position < attack) envelope *= (float) position / attack;
			if (length - position < release) envelope *= (float) (length - position) / release;

			// some 2nd harmonic for a softer, bell-like sound
			float sample = gain * envelope * (0.9f * sinf(phase) + 0.1f * sinf(2 * phase));
			phase += TWO_PI * note->freq / sample_rate;
			if (phase >= TWO_PI) phase -= TWO_PI;

			if (bytes_per_frame == 4) {
				int16_t *out = (int16_t*) buf + 2 * i;
				int32_t value = sample * INT16_MAX;
				out[0] = saturate((int64_t) out[0] + value, INT16_MAX);
				out[1] = saturate((int64_t) out[1] + value, INT16_MAX);
			} else {
				int32_t *out = (int32_t*) buf + 2 * i;
				int64_t value = (double) sample * INT32_MAX;
				out[0] = saturate(out[0] + value, INT32_MAX);
				out[1] = saturate(out[1] + value, INT32_MAX);
			}
		}

		position++;
	}
}
