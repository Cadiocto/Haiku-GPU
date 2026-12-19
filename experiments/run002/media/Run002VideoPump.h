// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VIDEO_PUMP_H
#define RENKU_RUN002_VIDEO_PUMP_H
#include <errno.h>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/error.h>
}

// Translates FFmpeg's real send/receive contract into one Media Kit pull.
// Callers serialize all codec, packet and demux access and reset drain on seek.
enum class Run002PumpResult { Frame, End, NoProgress, CodecError, OutOfMemory, SourceError };
enum class Run002Chunk { Packet, End, Error };
struct Run002VideoPump {
	bool draining=false;
	template<class Receive,class Load,class Send,class Accept>
	Run002PumpResult Pull(Receive receive,Load load,Send send,Accept accept)
	{
		bool rejectedWithoutOutput=false;
		for (unsigned i=0;i<512;++i) {
			const auto r=receive();
			if (r==0) return Run002PumpResult::Frame;
			if (r==AVERROR_EOF) return Run002PumpResult::End;
			if (r==AVERROR(ENOMEM)) return Run002PumpResult::OutOfMemory;
			// A damaged decoded packet may be discarded, not delivered.
			// Any unrecoverable error exits with no published output.
			if (r!=AVERROR(EAGAIN) && r!=AVERROR_INVALIDDATA)
				return Run002PumpResult::CodecError;
			if (rejectedWithoutOutput || draining) return Run002PumpResult::NoProgress;
			const auto next=load();
			if (next==Run002Chunk::Error) return Run002PumpResult::SourceError;
			const bool end=next==Run002Chunk::End;
			const auto sent=send(end);
			if (sent==AVERROR(EAGAIN)) {
				// FFmpeg did not consume this packet. Retry receive once;
				// if it also cannot progress, return without losing input.
				rejectedWithoutOutput=true;
				continue;
			}
			if (sent==AVERROR_EOF) return Run002PumpResult::End;
			if (sent==AVERROR(ENOMEM)) return Run002PumpResult::OutOfMemory;
			if (sent<0 && (end || sent!=AVERROR_INVALIDDATA))
				return Run002PumpResult::CodecError;
			if (end) draining=true;
			else accept(); // success or an explicit discard of corrupt input
		}
		return Run002PumpResult::NoProgress;
	}
};
#endif
