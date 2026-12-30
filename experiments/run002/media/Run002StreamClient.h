// SPDX-License-Identifier: MIT
#pragma once
#define RENKU_N150_STREAM_CLIENT 1
#include "Run002StreamWire.h"
#include <sys/socket.h>
#include <sys/wait.h>
#include <spawn.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

namespace n150_stream {
// Media Kit owns this object, in the same serialized lifetime as its decoder.
// Switching to software midstream would lose the DPB. Propagate a hard failure.
class Client {
public:
	Client()=default;
	Client(const Client&)=delete;
	Client& operator=(const Client&)=delete;
	~Client() { stop(); }

	bool active() const { return child>0; }
	bool selected() const { return active() || seekFailed; }
	bool launch(const AVCodecContext& context)
	{
		const auto bit=codecBit(context.codec_id);
		if (active() || !bit || !sizeOk(context.width,context.height)
			|| context.extradata_size<0 || unsigned(context.extradata_size)>limit
			|| (context.extradata_size && !context.extradata)
			|| context.pkt_timebase.num!=1 || context.pkt_timebase.den!=1000000
			|| getuid()!=geteuid() || getgid()!=getegid()) return false;
		int pair[2];
		if (socketpair(AF_UNIX,SOCK_STREAM|SOCK_CLOEXEC,0,pair)) return false;
		bool ok=false;
		posix_spawn_file_actions_t actions;
		if (pair[1]!=STDIN_FILENO && !posix_spawn_file_actions_init(&actions)) {
			// Only the socket on stdin carries the private protocol.
			// Do not inherit loader overrides from the Media Kit client.
#ifdef N150_TEST_STREAM_PROGRAM
			char path[]=N150_TEST_STREAM_PROGRAM;
#else
			char path[]="/boot/system/data/n150-va/n150-va-link-check";
#endif
			char option[]="--decode";
			char* args[]={path,option,nullptr};
			char* env[]={nullptr};
			pid_t pid=-1;
			ok=!posix_spawn_file_actions_addclose(&actions,pair[0])
				&& !posix_spawn_file_actions_adddup2(&actions,pair[1],STDIN_FILENO)
				&& !posix_spawn_file_actions_addclose(&actions,pair[1])
				&& !posix_spawn(&pid,path,&actions,nullptr,args,env) && pid>0;
			posix_spawn_file_actions_destroy(&actions);
			if (ok) child=pid;
		}
		close(pair[1]);
		if (!ok) { close(pair[0]); return false; }
		// In VP9, transfer and primaries can be container-only. The v1
		// wire reports the bitstream values. Keep explicit track defaults
		// across the seek/reopen, without inventing unknown colorimetry.
		matrix=context.colorspace;
		range=context.color_range;
		primaries=context.color_primaries;
		transfer=context.color_trc;
		chroma=context.chroma_sample_location;
		fd=pair[0];
		serial=0;
		received=0;
		bytes=0;
		broken=false;
		const int flags=fcntl(fd,F_GETFL);
		Request q{};
		q.op=Open;
		q.codec=bit;
		q.width=context.width;
		q.height=context.height;
		q.bytes=context.extradata_size;
		if (flags<0 || fcntl(fd,F_SETFL,flags|O_NONBLOCK)
			|| exchange(q,context.extradata,nullptr)!=0) {
			broken=true;
			stop();
			return false;
		}
		return true;
	}
	int sendPacket(const AVPacket* packet)
	{
		Request q{};
		q.op=packet ? Send : Drain;
		if (packet) {
			if (packet->size<=0 || unsigned(packet->size)>limit || !packet->data
				|| (packet->flags&AV_PKT_FLAG_CORRUPT) || packet->side_data_elems)
				return fail();
			q.bytes=packet->size;
			q.pts=packet->pts;
			q.dts=packet->dts;
			q.duration=packet->duration;
			q.key=!!(packet->flags&AV_PKT_FLAG_KEY);
		}
		return exchange(q,packet ? packet->data : nullptr,nullptr);
	}
	int receive(AVFrame* out)
	{
		if (!out) return fail();
		av_frame_unref(out);
		Request q{};
		q.op=Receive;
		return exchange(q,nullptr,out);
	}
	// A seek can trigger a new get_format. The old VA pool must be
	// unbound and all its references gone before negotiating another.
	bool seek(const AVCodecContext& context)
	{
		seekFailed=!(stop() && launch(context));
		return !seekFailed;
	}
	uint64_t frames() const { return received; }
	uint64_t downloaded() const { return bytes; }
	bool stop()
	{
		seekFailed=false;
		if (!active()) return true;
		Request q{};
		q.op=Close;
		bool ok=!broken && exchange(q,nullptr,nullptr)==0;
		close(fd);
		fd=-1;
		int status=0;
		pid_t rc=0;
		for (unsigned i=0;i<200;++i) {
			rc=waitpid(child,&status,WNOHANG);
			// Interrupted polls do not prove that the child was reaped.
			// Preserve the timeout path even after the last interrupted poll.
			if (rc<0 && errno==EINTR) rc=0;
			if (rc!=0) break;
			usleep(5000);
		}
		if (!rc) {
			ok=false;
			kill(child,SIGKILL);
			do { rc=waitpid(child,&status,0); } while (rc<0 && errno==EINTR);
		}
		ok=ok && rc==child && WIFEXITED(status) && WEXITSTATUS(status)==0;
		child=-1;
		fprintf(stderr,"N150_MEDIAKIT source=private-va frames=%llu ram_bytes=%llu close=%s\n",
			(unsigned long long)received,(unsigned long long)bytes,ok ? "OK" : "FAIL");
		return ok;
	}
private:
	int fail() { broken=true; return AVERROR(EIO); }
	int exchange(Request& q,const void* data,AVFrame* out)
	{
		if (!active() || broken || serial==UINT64_MAX) return fail();
		q.abi=version;
		q.serial=++serial;
		Pipe socket(fd);
		auto emit=[](int f,const void* p,size_t n) { return send(f,p,n,MSG_NOSIGNAL); };
		Reply r{};
		if (!socket.start() || !socket.transmit(&q,sizeof(q),emit)
			|| !socket.transmit(data,q.bytes,emit) || !socket.receive(&r,sizeof(r))
			|| r.abi!=version || r.serial!=serial) return fail();
		if (r.status!=Frame) {
			if (r.bytes || r.surface) return fail();
			if (r.status==Success && !out) return 0;
			if (q.op==Receive || q.op==Send || q.op==Drain) {
				if (r.status==Again) return AVERROR(EAGAIN);
				if (r.status==End) return AVERROR_EOF;
			}
			return fail();
		}
		if (!out || !sizeOk(r.width,r.height) || r.stamp<0 || !validSurface(r.surface)
			|| (r.depth!=8 && r.depth!=10) || r.range>=AVCOL_RANGE_NB
			|| r.matrix>=AVCOL_SPC_NB || r.primaries>=AVCOL_PRI_NB
			|| r.trc>=AVCOL_TRC_NB || r.chroma>=AVCHROMA_LOC_NB)
			return fail();
		const unsigned pitch=r.width*(r.depth==10 ? 2 : 1);
		if (r.bytes!=pitch*r.height*3/2) return fail();
		out->format=r.depth==10 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12;
		out->width=int(r.width);
		out->height=int(r.height);
		if (av_frame_get_buffer(out,32)<0) return fail();
		for (unsigned i=0;i<2;++i) {
			auto readPlane=[&](uint8_t* data,size_t n) { return socket.receive(data,n); };
			if (!transferPlane(out->data[i],out->linesize[i],pitch,r.height>>i,readPlane)) {
				av_frame_unref(out);
				return fail();
			}
		}
		out->best_effort_timestamp=out->pts=r.stamp;
		out->colorspace=r.matrix==AVCOL_SPC_UNSPECIFIED ? matrix:AVColorSpace(r.matrix);
		out->color_range=r.range==AVCOL_RANGE_UNSPECIFIED ? range:AVColorRange(r.range);
		out->color_primaries=r.primaries==AVCOL_PRI_UNSPECIFIED ? primaries:AVColorPrimaries(r.primaries);
		out->color_trc=r.trc==AVCOL_TRC_UNSPECIFIED ? transfer:AVColorTransferCharacteristic(r.trc);
		out->chroma_location=r.chroma==AVCHROMA_LOC_UNSPECIFIED ? chroma:AVChromaLocation(r.chroma);
		++received;
		bytes+=r.bytes;
		return 0;
	}
	AVColorSpace matrix=AVCOL_SPC_UNSPECIFIED;
	AVColorRange range=AVCOL_RANGE_UNSPECIFIED;
	AVColorPrimaries primaries=AVCOL_PRI_UNSPECIFIED;
	AVColorTransferCharacteristic transfer=AVCOL_TRC_UNSPECIFIED;
	AVChromaLocation chroma=AVCHROMA_LOC_UNSPECIFIED;
	int fd=-1;
	pid_t child=-1;
	bool broken=false,seekFailed=false;
	uint64_t serial=0,received=0,bytes=0;
};
}
