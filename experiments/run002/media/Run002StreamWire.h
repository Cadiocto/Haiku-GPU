// SPDX-License-Identifier: MIT
// Serialized, local, x86-64 only. No FFmpeg structs, handles or addresses
// cross the two incompatible FFmpeg instances. One command per reply.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <errno.h>
#include <poll.h>
#include <time.h>
#include <unistd.h>
extern "C" {
#include <libavcodec/avcodec.h>
}

namespace n150_stream {
constexpr uint32_t version=0x18415601;
constexpr uint32_t limit=16u<<20;
enum Op : uint32_t { Open=1, Send, Receive, Drain, Close };
enum Status : uint32_t { Success=1, Again, End, Failed, Frame };
struct Request {
	uint32_t abi,op;
	uint64_t serial;
	int64_t pts,dts,duration;
	uint32_t codec,width,height,bytes,key,reserved;
};
struct Reply {
	uint32_t abi,status;
	uint64_t serial;
	int64_t stamp;
	uint32_t width,height,depth,bytes;
	uint32_t matrix,range,primaries,trc,chroma,surface;
};
static_assert(sizeof(Request)==64 && sizeof(Reply)==64,"stream ABI");

inline unsigned codecBit(AVCodecID id)
{
	switch (id) {
		case AV_CODEC_ID_H264: return 1;
		case AV_CODEC_ID_HEVC: return 2;
		case AV_CODEC_ID_VP9: return 4;
		case AV_CODEC_ID_AV1: return 8;
		default: return 0;
	}
}
inline bool sizeOk(unsigned w,unsigned h)
{
	return w>=16 && h>=16 && w<=4096 && h<=4096 && !(w%2 || h%2);
}
inline int64_t millis()
{
	timespec t{};
	if (clock_gettime(CLOCK_MONOTONIC,&t)) return -1;
	return int64_t(t.tv_sec)*1000+t.tv_nsec/1000000;
}

// Nonblocking fd. Use one deadline for all fragments of a request or
// reply, including both image planes. A dead worker cannot stall Media Kit.
class Pipe {
public:
	explicit Pipe(int fd) : fFd(fd) {}
	bool start(unsigned ms=4000)
	{
		const auto t=millis();
		fEnd=t+ms;
		return t>=0;
	}
	template<class Sender>
	bool transmit(const void* data,size_t n,Sender sendBytes) const
	{
		auto* p=static_cast<const uint8_t*>(data);
		while (n) {
			if (!ready(POLLOUT)) return false;
			const auto r=sendBytes(fFd,p,n);
			if (r<0 && (errno==EAGAIN || errno==EINTR || errno==EWOULDBLOCK)) continue;
			if (r<=0) return false;
			p+=r;
			n-=r;
		}
		return true;
	}
	bool receive(void* data,size_t n) const
	{
		auto* p=static_cast<uint8_t*>(data);
		while (n) {
			if (!ready(POLLIN)) return false;
			const auto r=read(fFd,p,n);
			if (r<0 && (errno==EAGAIN || errno==EINTR || errno==EWOULDBLOCK)) continue;
			if (r<=0) return false;
			p+=r;
			n-=r;
		}
		return true;
	}
private:
	bool ready(short flags) const
	{
		for (;;) {
			auto now=millis();
			if (now<0 || now>=fEnd) return false;
			pollfd p{fFd,flags,0};
			int status=poll(&p,1,int(fEnd-now));
			if (status<0 && errno==EINTR) continue;
			return status>0 && (p.revents&flags);
		}
	}
	int fFd;
	int64_t fEnd=0;
};
}
