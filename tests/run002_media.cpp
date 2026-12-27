// SPDX-License-Identifier: MIT
#include "../experiments/run002/media/Run002CpuFrame.h"
#include "../experiments/run002/media/Run002CopySurface.h"
#include "run002_yuv_reference.h"
#include <assert.h>
#include <stdio.h>

static int allocs, unrefs;
static bool failTransfer, failCopy, wrongDimensions;
static unsigned defect;
static int format = AV_PIX_FMT_NV12;
static uint8_t surface;
alignas(16) static uint8_t plane[3][64], shared[192];
static AVBufferRef refs[3];
extern "C" AVFrame* av_frame_alloc() { ++allocs; return new AVFrame{}; }
extern "C" void av_frame_unref(AVFrame* f) { ++unrefs; *f = {}; }
extern "C" void av_frame_move_ref(AVFrame* to, AVFrame* from) { *to = *from; *from = {}; }
extern "C" void av_frame_free(AVFrame** f) { delete *f; *f = nullptr; --allocs; }
extern "C" AVBufferRef* av_frame_get_plane_buffer(AVFrame* f, int p) { return f->buf[p]; }
extern "C" int av_frame_copy_props(AVFrame* to, const AVFrame* from)
{
	if (failCopy) return AVERROR(ENOMEM);
	to->pts = from->pts;
	to->best_effort_timestamp = from->best_effort_timestamp;
	return 0;
}
extern "C" int av_hwframe_transfer_data(AVFrame* to, const AVFrame* from, int flags)
{
	assert(from->hw_frames_ctx && flags == 0);
	if (failTransfer) return AVERROR(EIO);
	to->format = format;
	to->width = from->width + wrongDimensions;
	to->height = from->height;
	for (unsigned p = 0; p < 3; p++) {
		refs[p] = {plane[p], sizeof(plane[p])};
		to->data[p] = plane[p];
		to->linesize[p] = 16;
		to->buf[p] = &refs[p];
	}
	if (defect == 1) to->data[1] = nullptr;
	if (defect == 2) to->linesize[1] = 5; // odd width needs six UV bytes
	if (defect == 3) refs[1].size = 21; // second UV row needs one more byte
	if (defect == 4) to->linesize[0] = -16;
	if (defect == 5) to->data[2] = nullptr;
	if (defect == 6) { // in-bounds alias: a UV interval must not cover luma rows
		to->data[1] = plane[0] + 8;
		to->buf[1] = &refs[0];
	}
	if (defect == 7) { // typical FFmpeg contiguous allocation, but disjoint planes
		refs[0] = {shared,sizeof(shared)};
		to->buf[1] = to->buf[2] = &refs[0];
		to->data[0] = shared;
		to->data[1] = shared+64;
		to->data[2] = shared+128;
	}
	if (defect == 8) { // address overflow even when reported allocation length is enough
		refs[0] = {reinterpret_cast<uint8_t*>(UINTPTR_MAX-15),64};
		to->data[0] = refs[0].data;
	}
	if (defect == 9) to->data[1] += 1; // unaligned 10-bit component
	if (defect == 10) to->linesize[0] = 15; // unaligned 10-bit rows
	return 0;
}
extern "C" const AVPixFmtDescriptor* av_pix_fmt_desc_get(AVPixelFormat fmt)
{
	static const AVPixFmtDescriptor sw{0}, hw{AV_PIX_FMT_FLAG_HWACCEL};
	if (fmt == AV_PIX_FMT_VAAPI) return &hw;
	return fmt >= AV_PIX_FMT_NV12 && fmt <= AV_PIX_FMT_RGB24 ? &sw : nullptr;
}
static void checkPlanar(AVFrame& frame)
{
	using namespace n150_media;
	const bool ten=frame.format==AV_PIX_FMT_YUV420P10LE;
	const size_t component=ten ? 2 : 1;
	uint8_t backing[96],ref[54]{};
	memset(backing,0xcc,sizeof(backing));
	const LinearStorage dst{backing,sizeof(backing),{96,4,48,5,3,12,16,ten}};
	for (unsigned p=0;p<3;++p) memset(frame.data[p],0,64);
	auto broken=frame;
	AVBufferRef alias{backing,sizeof(backing)};
	broken.buf[2]=&alias;
	broken.data[2]=backing+64;
	assert(Run002CpuPlanes(&broken) && !copyCpuSurface(&broken,dst));
	broken=frame;
	broken.format=AV_PIX_FMT_YUVJ420P;
	assert(!copyCpuSurface(&broken,dst));
	auto* u=frame.data[1]+16+2*component;
	auto* v=frame.data[2]+16+2*component;
	if (ten) {
		v[1]=4;
		assert(!copyCpuSurface(&frame,dst));
		v[1]=3;
		ref[53]=3;
	}
	for (auto b:backing) assert(b==0xcc);
	ref[20*component]=u[0]=0x23;
	ref[26*component]=v[0]=0x95;
	assert(copyCpuSurface(&frame,dst));
	assert(backing[0]==0xcc && backing[14]==0xcc && backing[47]==0xcc && backing[76]==0xcc);
	assert(backing[64+4*component]==(ten ? 0xc0 : 0x23));
	assert(backing[64+5*component]==(ten ? 0x40 : 0x95));
	if (ten) assert(backing[73]==8 && backing[75]==0xe5);
	SurfaceQueue<1> queue;
	SurfaceQueue<1>::Ticket ticket;
	LinearStorage slot{};
	const LinearStorage inputs[]{dst};
	assert(queue.configure(inputs) && queue.begin(11,ticket,slot));
	assert(copyCpuSurface(&frame,slot));
	assert(queue.complete(ticket,ref,27*component)==SurfaceQueue<1>::Completion::Ready);
	queue.seek();
	assert(queue.close());
}

static void checkStaging(AVFrame& frame)
{
	using namespace n150_media;
	using Queue=SurfaceQueue<1>;
	const bool p010=frame.format==AV_PIX_FMT_P010LE;
	const size_t component=p010 ? 2 : 1;
	alignas(16) uint8_t backing[96],reference[54]{};
	memset(backing,0xcc,sizeof(backing));
	const LinearStorage pool[]{{backing,sizeof(backing),{96,4,48,5,3,12,16,p010}}};
	Queue queue;
	Queue::Ticket ticket;
	LinearStorage slot{};
	assert(queue.configure(pool) && queue.begin(33,ticket,slot));
	auto invalid=slot;
	invalid.layout.p010=!p010;
	assert(!copyCpuSurface(&frame,invalid));
	invalid.layout.p010=p010;
	invalid.layout.width=4;
	assert(!copyCpuSurface(&frame,invalid));
	assert(!copyCpuSurface(nullptr,slot));
	auto broken=frame;
	broken.linesize[1]=1;
	assert(!copyCpuSurface(&broken,slot));
	broken=frame;
	broken.hw_frames_ctx=&surface;
	assert(!copyCpuSurface(&broken,slot));
	AVBufferRef alias{backing,sizeof(backing)};
	broken=frame;
	broken.buf[1]=&alias;
	broken.data[1]=backing+16;
	assert(Run002CpuPlanes(&broken) && !copyCpuSurface(&broken,slot));
	for (auto b:backing) assert(b==0xcc);

	// Independently pin the last odd chroma pair, including the P010 LSB.
	for (int p=0;p<2;++p)
		memset(frame.data[p],0,64);
	frame.data[1][16+5*component]=p010 ? 0x40 : 0x81;
	reference[26*component]=p010 ? 1 : 0x81;
	assert(copyCpuSurface(&frame,slot));
	assert(backing[0]==0xcc && backing[14]==0xcc && backing[47]==0xcc && backing[76]==0xcc);
	// The decoder may reuse its planes immediately after this synchronous copy.
	frame.data[1][16+5*component]=0;
	assert(queue.complete(ticket,reference,27*component)==Queue::Completion::Ready);
	Queue::Frame result{};
	int64_t wait=0;
	assert(queue.poll(33,50,false,wait,result)==Queue::Event::Display);
	assert(result.base==backing && result.base[64+5*component]==(p010 ? 0x40 : 0x81));
	assert(queue.release(result.ticket) && queue.idle());

	// Exercise playback with no planar input to the adapter. A separate
	// test oracle verifies both channels of the last odd chroma pair.
	using Player=CpuPlayback<1>;
	using E=Player::Event;
	using P=Player::Push;
	Player player;
	uint8_t bits[2][80]{};
	const Player::Bitmap front{bits[0],80,24},back{bits[1],80,24};
	int64_t clock=100;
	int step=0;
	auto now=[&] { const auto out=clock; clock+=step; return out; };
	unsigned swaps=0;
	bool accept=true;
	auto swap=[&](Player::Bitmap bitmap,int64_t pts) {
		assert(pts==(swaps ? 0 : 100));
		assert(bitmap.bits==bits[swaps]);
		if (!accept) return false;
		++swaps;
		return true;
	};
	auto show=[&](Player::Bitmap bitmap) {
		return player.present(bitmap,now,50,false,wait,swap);
	};
	assert(player.configure(pool,SdrMatrix::Limited709));
	assert(player.push(200,nullptr)==P::Invalid);
	frame.data[1][16+5*component]=p010 ? 0x40 : 0x81;
	assert(player.push(100,&frame)==P::Accepted);
	frame.data[1][16+5*component]=0;
	assert(player.push(100,&frame)==P::Full);
	assert(show({backing,sizeof(backing),24})==E::Invalid);
	assert(show({bits[0],67,24})==E::Invalid);
	player.pause(true);
	assert(show(front)==E::Paused);
	player.pause(false);
	step=-1;
	assert(show(front)==E::Wait && wait==1 && !swaps);
	// Both values are inside [PTS, PTS+50). A rollback during conversion
	// still invalidates the sample and the frame must remain retryable.
	clock=110;
	step=-5;
	assert(show(front)==E::Invalid && !wait && !swaps);
	step=0;
	clock=100;
	accept=false;
	assert(show(front)==E::Invalid && !swaps);
	accept=true;
	assert(show(front)==E::Display && swaps==1);
	checkBgra(reference,p010,true,5,3,front.bits,front.pitch);
	assert(player.push(101,&frame)==P::Accepted);
	player.seek();
	assert(show(back)==E::Empty && player.push(0,&frame)==P::Accepted);
	clock=0;
	assert(show(front)==E::Invalid && show({bits[0]+1,79,24})==E::Invalid);
	step=50;
	assert(show(back)==E::Late && swaps==1);
	assert(show(back)==E::Empty && player.push(0,&frame)==P::Accepted);
	clock=step=0;
	assert(show(back)==E::Display && swaps==2);
	assert(!player.close([](Player::Bitmap) { return false; }));
	assert(show(back)==E::Invalid && !player.configure(pool,SdrMatrix::Limited601));
	assert(player.close([&](Player::Bitmap live) { return live.bits==bits[1]; }));
	assert(player.push(0,&frame)==P::Invalid);

	// Change orientation on a spare bitmap. Invalid sizes and turns must
	// fail before polling (even a late frame must stay available for retry).
	using R=VideoRotation;
	assert(player.configure(pool,SdrMatrix::Limited709));
	frame.data[1][16+5*component]=p010 ? 0x40 : 0x81;
	assert(player.push(200,&frame)==P::Accepted);
	frame.data[1][16+5*component]=0;
	memset(bits,0x55,sizeof(bits));
	clock=250;
	swaps=0;
	assert(show({bits[0],75,16,R::Right})==E::Invalid);
	assert(show({bits[0],80,24,R(45)})==E::Invalid);
	for (auto b:bits[0]) assert(b==0x55);
	const Player::Bitmap portrait{bits[0],80,16,R::Right};
	unsigned attempts=0;
	auto rotate=[&](Player::Bitmap bitmap,int64_t pts) {
		assert(bitmap.rotation==R::Right && bitmap.bits==bits[0] && pts==200);
		checkBgra(reference,p010,true,5,3,bitmap.bits,bitmap.pitch,90);
		return ++attempts==2;
	};
	clock=200;
	assert(player.present(portrait,now,50,false,wait,rotate)==E::Invalid);
	assert(player.present(portrait,now,50,false,wait,rotate)==E::Display);
	player.seek();
	assert(player.push(0,&frame)==P::Accepted);
	assert(show(front)==E::Invalid); // same front, different intended orientation
	clock=0;
	step=50;
	assert(show({bits[1],80,16,R::Left})==E::Late && !swaps);
	assert(player.close([&](Player::Bitmap live) {
		return live.bits==bits[0] && live.rotation==R::Right && attempts==2;
	}));
}

int main()
{
	assert(Run002EnsureCpuFrame(nullptr) == AVERROR(EINVAL));
	AVFrame a{AV_PIX_FMT_NV12, 5, 3, nullptr, {&surface}, 37, 39, {}, {}};
	assert(Run002EnsureCpuFrame(&a) == 0 && allocs == 0 && unrefs == 0);
	a.format = AV_PIX_FMT_VAAPI;
	assert(Run002EnsureCpuFrame(&a) == AVERROR(EINVAL));
	a.hw_frames_ctx = &surface;
	const auto reject = [&a](int code) {
		assert(Run002EnsureCpuFrame(&a) == code && !allocs && !unrefs);
		assert(a.format == AV_PIX_FMT_VAAPI && a.hw_frames_ctx == &surface
			&& a.data[0] == &surface && a.pts == 37 && a.best_effort_timestamp == 39);
	};
	failTransfer = true; reject(AVERROR(EIO)); failTransfer = false;
	wrongDimensions = true; reject(AVERROR(EINVAL)); wrongDimensions = false;
	failCopy = true; reject(AVERROR(ENOMEM)); failCopy = false;
	for (defect = 1; defect <= 4; ++defect) reject(AVERROR(EINVAL));
	format = AV_PIX_FMT_YUV420P10LE; defect = 5; reject(AVERROR(EINVAL)); defect = 0;
	format = AV_PIX_FMT_NV12; defect=6; reject(AVERROR(EINVAL));
	defect=8; reject(AVERROR(EINVAL));
	format=AV_PIX_FMT_P010LE; defect=9; reject(AVERROR(EINVAL));
	defect=10; reject(AVERROR(EINVAL)); defect=0;
	format = AV_PIX_FMT_RGB24; reject(AVERROR(EINVAL));
	format = AV_PIX_FMT_P010LE;
	assert(Run002EnsureCpuFrame(&a, AV_PIX_FMT_NV12) == AVERROR(EINVAL));
	assert(a.hw_frames_ctx == &surface && a.pts == 37 && !unrefs);
	const int supported[] = {AV_PIX_FMT_NV12, AV_PIX_FMT_P010LE, AV_PIX_FMT_YUV420P10LE,
		AV_PIX_FMT_YUV420P, AV_PIX_FMT_YUVJ420P};
	for (int fmt : supported) {
		AVFrame b = a;
		format = fmt; unrefs = 0;
		assert(Run002EnsureCpuFrame(&b) == 0 && !allocs && unrefs == 1);
		if (fmt==AV_PIX_FMT_P010LE || fmt==AV_PIX_FMT_NV12) checkStaging(b);
		if (fmt==AV_PIX_FMT_YUV420P || fmt==AV_PIX_FMT_YUV420P10LE) checkPlanar(b);
		assert(b.format == fmt && !b.hw_frames_ctx && b.data[1] == plane[1]
			&& b.pts == 37 && b.best_effort_timestamp == 39);
	}
	format=AV_PIX_FMT_P010LE; defect=7; unrefs=0;
	assert(Run002EnsureCpuFrame(&a)==0 && !allocs && unrefs==1
		&& a.data[0]==shared && a.data[1]==shared+64);
	puts("PASS: planar and semiplanar AVFrame copyback, BGRA playback, clock resample, failed swap, seek and detach (OS mocks)");
}
