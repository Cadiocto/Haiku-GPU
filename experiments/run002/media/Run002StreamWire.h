// SPDX-License-Identifier: MIT
// Serialized, local, x86-64 only. No FFmpeg structs, handles or addresses
// cross the two incompatible FFmpeg instances. One command per reply.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <poll.h>
#include <time.h>
#include <unistd.h>
extern "C" {
#include <libavcodec/avcodec.h>
}

namespace n150_stream {
constexpr uint32_t version=0x18415601;
// Only the app-local copy worker uses v3. Each Frame reply is followed
// by the two visible planes, then a retirement record after successful
// unmap. The original v1 and Direct v2 protocols remain unchanged.
constexpr uint32_t copyVersion=0x18415603;
struct CopyDone {
	uint64_t serial;
	uint32_t abi,bytes;
};
static_assert(sizeof(CopyDone)==16,"copy completion ABI");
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

// v1 reports a nonzero token scoped to this fixed pool. These tokens
// are never VA handles. VA surface 0 is legal, wire 0 means no surface.
// Map by index (not id+1) so that UINT32_MAX-1 cannot overflow the range.
inline bool validSurface(uint32_t token) { return token && token!=UINT32_MAX; }
inline uint32_t surfaceToken(uintptr_t id,const uint32_t* ids,int count)
{
	if (id>=UINT32_MAX || !ids || count<1 || count>64) return 0;
	uint32_t token=0;
	for (int i=0;i<count;++i) {
		if (ids[i]==UINT32_MAX) return 0;
		if (ids[i]!=id) continue;
		if (token) return 0; // ambiguous pool membership
		token=uint32_t(i)+1;
	}
	return token;
}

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
// Match NativeTileSession's bounds. A metadata pass alone grants no
// codec, fd or picture. The stream and VA pool must still match exactly.
inline bool vp9CopySize(unsigned w,unsigned h)
{
	return sizeOk(w,h) && w<=1920 && h<=1088 && !((w|h)&7);
}
// Copyback v1 transmits visible bytes only. For a packed plane the
// existing nonblocking pipe can transfer many rows per poll. A crop can
// leave an aligned stride behind: skip every padding byte in that case.
// Keep the original deadline, the Y/UV boundary and the wire size intact.
template<class Transfer>
inline bool transferPlane(uint8_t* data,int stride,unsigned pitch,unsigned rows,Transfer transfer)
{
	if (!data || !rows || rows>4096 || !pitch || pitch>8192
		|| stride<=0 || unsigned(stride)<pitch) return false;
	const size_t span=(rows-1)*size_t(stride)+pitch;
	if (span>PTRDIFF_MAX || span>UINTPTR_MAX-uintptr_t(data)) return false;
	if (unsigned(stride)==pitch) return transfer(data,span);
	for (unsigned y=0;y<rows;++y)
		if (!transfer(data+y*size_t(stride),pitch)) return false;
	return true;
}

// Local Media Kit metadata only. The reader has the stream profile
// before AVCodecDecoder opens a context, which may have no profile or
// sw_pix_fmt until after the first packet. Keep the four-byte codec tag
// and direct color metadata in the first 32 bytes intact.
struct FormatHint {
	uint32_t signature,codec;
	int32_t profile,pixel;
};
static_assert(sizeof(FormatHint)==16);
constexpr uint32_t formatVersion=0x18414601;
template<size_t N>
inline void rememberFormat(unsigned char (&data)[N],const AVCodecParameters& p)
{
	static_assert(N>=32+sizeof(FormatHint));
	const FormatHint format{formatVersion,uint32_t(p.codec_id),p.profile,p.format};
	memcpy(data+32,&format,sizeof(format));
}

// This is only a negative preflight. Unknown parameters stay on the
// requested route and must still pass the worker's actual VA probe.
inline bool candidate(AVCodecID codec,int profile,int pixel)
{
	const bool unknown=profile==AV_PROFILE_UNKNOWN;
	const bool eight=pixel==AV_PIX_FMT_NONE || pixel==AV_PIX_FMT_YUV420P;
	const bool ten=pixel==AV_PIX_FMT_NONE || pixel==AV_PIX_FMT_YUV420P10LE;
	switch (codec) {
		case AV_CODEC_ID_H264:
			return eight && (unknown || profile==AV_PROFILE_H264_CONSTRAINED_BASELINE
				|| profile==AV_PROFILE_H264_MAIN || profile==AV_PROFILE_H264_HIGH);
		case AV_CODEC_ID_HEVC:
			return (eight && (unknown || profile==AV_PROFILE_HEVC_MAIN))
				|| (ten && (unknown || profile==AV_PROFILE_HEVC_MAIN_10));
		case AV_CODEC_ID_VP9:
			return (eight && (unknown || profile==AV_PROFILE_VP9_0))
				|| (ten && (unknown || profile==AV_PROFILE_VP9_2));
		case AV_CODEC_ID_AV1:
			return (eight || ten) && (unknown || profile==AV_PROFILE_AV1_MAIN);
		default: return false;
	}
}
template<size_t N>
inline bool candidate(const AVCodecContext& context,bool tagged,const unsigned char (&data)[N])
{
	static_assert(N>=32+sizeof(FormatHint));
	if (!sizeOk(context.width,context.height)
		|| !candidate(context.codec_id,context.profile,context.pix_fmt)) return false;
	if (!tagged) return true;
	FormatHint format{};
	memcpy(&format,data+32,sizeof(format));
	return format.signature!=formatVersion || format.codec!=uint32_t(context.codec_id)
		|| candidate(context.codec_id,format.profile,format.pixel);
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
