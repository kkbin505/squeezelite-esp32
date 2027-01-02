/*
 *  ALAC decoder wrapper, same interface as the prebuilt libalac.a
 *
 *  This software is released under the MIT License.
 *  https://opensource.org/licenses/MIT
 *
 */

#include <new>
#include "ALACDecoder.h"
#include "ALACBitUtilities.h"
#include "alac_wrapper.h"

struct alac_codec_s {
	ALACDecoder decoder;
	uint32_t max_input;
};

extern "C" struct alac_codec_s *alac_create_decoder(int magic_cookie_size, unsigned char *magic_cookie,
								unsigned char *sample_size, unsigned *sample_rate,
								unsigned char *channels, unsigned int *block_size) {
	auto codec = new (std::nothrow) alac_codec_s;
	if (!codec) return nullptr;

	if (codec->decoder.Init(magic_cookie, magic_cookie_size) != 0) {
		delete codec;
		return nullptr;
	}

	const auto &config = codec->decoder.mConfig;
	*sample_size = config.bitDepth;
	*sample_rate = config.sampleRate;
	*channels = config.numChannels;
	*block_size = config.frameLength * config.numChannels * ((config.bitDepth + 7) / 8);

	// callers do not give the packet's length, an uncompressed frame is the largest (+ headers)
	codec->max_input = *block_size + 64;

	return codec;
}

extern "C" void alac_delete_decoder(struct alac_codec_s *codec) {
	delete codec;
}

extern "C" bool alac_to_pcm(struct alac_codec_s *codec, unsigned char *input,
				 unsigned char *output, char channels, unsigned *out_frames) {
	BitBuffer bits;
	uint32_t frames = 0;

	BitBufferInit(&bits, input, codec->max_input);
	int32_t status = codec->decoder.Decode(&bits, output, codec->decoder.mConfig.frameLength, channels, &frames);
	*out_frames = status == 0 ? frames : 0;

	return status == 0;
}
