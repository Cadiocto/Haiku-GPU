// SPDX-License-Identifier: MIT
// Link check for the private worker, never registered or installed.
#include "../media/Run002VaDecoder.h"

using namespace n150_media;

extern "C" bool n150_va_attach(VaDecoder* gate, AVCodecContext* codec, uint32_t mask)
{
	return gate && codec && gate->attach(*codec,mask);
}

extern "C" bool n150_va_frame(VaDecoder* gate, VaPlayback<3>* playback, const AVFrame* frame)
{
	return gate && playback && frame && gate->submit(*playback,*frame);
}
