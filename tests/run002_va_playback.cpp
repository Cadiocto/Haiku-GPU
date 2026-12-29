// SPDX-License-Identifier: MIT
// Real FFmpeg n6.1.5 VA frame pools, copyback and staged libva 2.22 dispatch.
// Only the driver vtable is a fixture. No bitstream, device or hardware decode.
#include "../experiments/run002/media/Run002VaProfile.h"
#include "../experiments/run002/media/Run002VaPlayback.h"
#include <va/va_backend.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

using namespace n150_media;
using Player=VaPlayback<1>;
using R=Player::Result;
using E=Player::Event;
using T=Player::Transfer;

// Coded size 16x8, visible 5x3, deliberately padded transfers.
struct Fixture {
	VADisplayContext display{};
	VADriverContext driver{};
	VADriverVTable api{};
	uint8_t pixels[64*12]{};
	bool ten=false, acquired=false, image=false, mapped=false;
	unsigned probes=0, syncs=0, reads=0, maps=0, unmaps=0, destroys=0;
	int fault=0;
	VAStatus status=VA_STATUS_ERROR_TIMEDOUT;
	AVFrame* changeDuringWait=nullptr;
	VAProfile profile=VAProfileNone;
	VASurfaceID id() const { return ten ? 73 : 0; }
	unsigned format() const { return ten ? VA_FOURCC_P010 : VA_FOURCC_NV12; }
	static Fixture& get(VADriverContextP ctx) { return *static_cast<Fixture*>(ctx->pDriverData); }

	explicit Fixture(bool p010) : ten(p010)
	{
		display.vadpy_magic=VA_DISPLAY_MAGIC;
		display.pDriverContext=&driver;
		driver.pDisplayContext=&display;
		driver.pDriverData=this;
		driver.vtable=&api;
		driver.max_image_formats=1;
		api.vaQueryImageFormats=[](VADriverContextP ctx,VAImageFormat* list,int* n) {
			*n=1;
			list[0]={};
			list[0].fourcc=get(ctx).format();
			return VA_STATUS_SUCCESS;
		};
		api.vaCreateSurfaces2=[](VADriverContextP ctx,unsigned fmt,unsigned w,unsigned h,
			VASurfaceID* ids,unsigned n,VASurfaceAttrib*,unsigned) {
			auto& f=get(ctx);
			assert(!f.acquired && w==16 && h==8 && n==1);
			assert(fmt==unsigned(f.ten ? VA_RT_FORMAT_YUV420_10 : VA_RT_FORMAT_YUV420));
			f.acquired=true;
			ids[0]=f.id();
			return VA_STATUS_SUCCESS;
		};
		api.vaDestroySurfaces=[](VADriverContextP ctx,VASurfaceID* ids,int n) {
			auto& f=get(ctx);
			assert(f.acquired && n==1 && ids[0]==f.id() && !f.mapped && !f.image);
			f.acquired=false;
			return VA_STATUS_SUCCESS;
		};
		api.vaDeriveImage=[](VADriverContextP,VASurfaceID,VAImage*) {
			return VA_STATUS_ERROR_UNIMPLEMENTED;
		};
		api.vaSyncSurface2=[](VADriverContextP ctx,VASurfaceID id,uint64_t timeout) {
			auto& f=get(ctx);
			assert(f.acquired && id==f.id() && timeout==0);
			++f.probes;
			if (f.changeDuringWait)
				f.changeDuringWait->data[3]=reinterpret_cast<uint8_t*>(123);
			return f.status;
		};
		api.vaSyncSurface=[](VADriverContextP ctx,VASurfaceID id) {
			auto& f=get(ctx);
			assert(f.acquired && id==f.id() && f.status==VA_STATUS_SUCCESS);
			++f.syncs;
			return f.fault==1 ? VA_STATUS_ERROR_OPERATION_FAILED : VA_STATUS_SUCCESS;
		};
		api.vaCreateImage=[](VADriverContextP ctx,VAImageFormat* fmt,int w,int h,VAImage* out) {
			auto& f=get(ctx);
			assert(!f.image && w==16 && h==8 && fmt->fourcc==f.format());
			if (f.fault==2) return VA_STATUS_ERROR_ALLOCATION_FAILED;
			f.image=true;
			*out={};
			out->image_id=97;
			out->buf=45;
			out->width=w;
			out->height=h;
			out->num_planes=2;
			out->pitches[0]=out->pitches[1]=64;
			out->offsets[1]=64*8;
			out->data_size=sizeof(f.pixels);
			out->format=*fmt;
			return VA_STATUS_SUCCESS;
		};
		api.vaGetImage=[](VADriverContextP ctx,VASurfaceID id,int x,int y,unsigned w,unsigned h,
			VAImageID image) {
			auto& f=get(ctx);
			assert(f.image && id==f.id() && image==97 && !x && !y && w==16 && h==8);
			++f.reads;
			if (f.fault==3) return VA_STATUS_ERROR_OPERATION_FAILED;
			std::memset(f.pixels,0xc3,sizeof(f.pixels));
			for (unsigned row=0;row<12;++row) for (unsigned col=0;col<16;++col) {
				const int level=row>=8 ? 128 : ((col+2*row)%3 ? 235 : 16);
				auto* sample=f.pixels+row*64+col*(f.ten ? 2 : 1);
				if (f.ten) { sample[0]=0; sample[1]=level; }
				else sample[0]=level;
			}
			return VA_STATUS_SUCCESS;
		};
		api.vaMapBuffer=[](VADriverContextP ctx,VABufferID buf,void** out) {
			auto& f=get(ctx);
			assert(!f.mapped && f.image && buf==45);
			if (f.fault==4) return VA_STATUS_ERROR_OPERATION_FAILED;
			++f.maps;
			f.mapped=true;
			*out=f.pixels;
			return VA_STATUS_SUCCESS;
		};
		api.vaUnmapBuffer=[](VADriverContextP ctx,VABufferID buf) {
			auto& f=get(ctx);
			assert(f.mapped && buf==45);
			f.mapped=false;
			++f.unmaps;
			return VA_STATUS_SUCCESS;
		};
		api.vaDestroyImage=[](VADriverContextP ctx,VAImageID id) {
			auto& f=get(ctx);
			assert(f.image && !f.mapped && id==97);
			f.image=false;
			++f.destroys;
			return VA_STATUS_SUCCESS;
		};
	}
};

static void run(bool ten)
{
	Fixture f(ten);
	auto* dev=av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_VAAPI);
	assert(dev);
	auto* device=reinterpret_cast<AVHWDeviceContext*>(dev->data);
	static_cast<AVVAAPIDeviceContext*>(device->hwctx)->display=&f.display;
	assert(av_hwdevice_ctx_init(dev)==0);
	auto* pool=av_hwframe_ctx_alloc(dev);
	assert(pool);
	auto* ctx=reinterpret_cast<AVHWFramesContext*>(pool->data);
	ctx->format=AV_PIX_FMT_VAAPI;
	ctx->sw_format=ten ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12;
	ctx->width=16;
	ctx->height=8;
	ctx->initial_pool_size=1;
	assert(av_hwframe_ctx_init(pool)==0 && f.acquired);
	auto* src=av_frame_alloc();
	auto* held=av_frame_alloc();
	assert(src && held);
	auto acquire=[&] {
		assert(!src->buf[0] && av_hwframe_get_buffer(pool,src,0)==0);
		src->width=5;
		src->height=3;
		src->color_range=AVCOL_RANGE_MPEG;
		src->color_trc=AVCOL_TRC_BT709;
		src->colorspace=ten ? AVCOL_SPC_SMPTE170M : AVCOL_SPC_BT709;
	};
	acquire();
	uint8_t storage[80], bitmap[80];
	std::memset(storage,0xa5,sizeof(storage));
	std::memset(bitmap,0xb6,sizeof(bitmap));
	LinearStorage slots[]={{storage,sizeof(storage),{80,0,48,5,3,16,16,ten}}};
	const auto matrix=ten ? SdrMatrix::Limited601 : SdrMatrix::Limited709;
	Player p(*held);
	assert(!p.configure(slots,matrix,nullptr));
	slots[0].layout.p010=!ten;
	assert(!p.configure(slots,matrix,pool));
	slots[0].layout.p010=ten;
	auto* va=static_cast<AVVAAPIFramesContext*>(ctx->hwctx);
	auto* endpoint=static_cast<AVVAAPIDeviceContext*>(device->hwctx);
	const auto nRefs=av_buffer_get_ref_count(pool);
	auto malformed=[&](auto& field,auto bad) {
		const auto good=field;
		field=bad;
		assert(!p.configure(slots,matrix,pool) && av_buffer_get_ref_count(pool)==nRefs);
		field=good;
	};
	malformed(va->surface_ids[0],VA_INVALID_SURFACE);
	malformed(va->nb_surfaces,0);
	malformed(ctx->device_ref,nullptr);
	malformed(ctx->device_ref->size,sizeof(AVHWDeviceContext)-1);
	// Two VA targets cannot share the same ID in a fixed decoder pool.
	auto* ids=va->surface_ids;
	VASurfaceID duplicate[]={f.id(),f.id()};
	va->surface_ids=duplicate;
	ctx->initial_pool_size=va->nb_surfaces=2;
	assert(!p.configure(slots,matrix,pool) && av_buffer_get_ref_count(pool)==nRefs);
	ctx->initial_pool_size=va->nb_surfaces=1;
	va->surface_ids=ids;
	assert(p.configure(slots,matrix,pool) && !p.configure(slots,matrix,pool));
	assert(!p.submit(-1,src) && !p.submit(0,nullptr));
	auto reject=[&](auto& field,auto bad) {
		const auto good=field;
		field=bad;
		assert(!p.submit(0,src) && !held->buf[0]);
		field=good;
	};
	reject(src->format,AV_PIX_FMT_NV12);
	reject(src->width,6);
	reject(src->crop_top,1);
	reject(src->color_range,AVCOL_RANGE_JPEG);
	reject(src->color_range,AVCOL_RANGE_UNSPECIFIED);
	reject(src->color_trc,AVCOL_TRC_SMPTE2084);
	reject(src->colorspace,AVCOL_SPC_BT2020_NCL);
	reject(src->decode_error_flags,1);
	reject(src->flags,AV_FRAME_FLAG_INTERLACED);
	reject(src->flags,AV_FRAME_FLAG_CORRUPT);
	reject(src->flags,AV_FRAME_FLAG_DISCARD);
	reject(src->hw_frames_ctx,dev);
	reject(src->hw_frames_ctx->size,sizeof(AVHWFramesContext)-1);
	reject(ctx->device_ref,nullptr);
	reject(ctx->device_ref->size,sizeof(AVHWDeviceContext)-1);
	reject(ctx->width,32);
	reject(ctx->height,16);
	reject(ctx->format,AV_PIX_FMT_NV12);
	reject(ctx->sw_format,ten ? AV_PIX_FMT_NV12 : AV_PIX_FMT_P010LE);
	reject(va->nb_surfaces,2);
	reject(va->surface_ids,nullptr);
	reject(va->surface_ids,&duplicate[0]);
	Fixture foreign(ten);
	reject(endpoint->display,&foreign.display);
	const auto saved=src->data[3];
	src->buf[0]->data=src->data[3]=reinterpret_cast<uint8_t*>(123);
	reject(va->surface_ids[0],123);
	src->buf[0]->data=src->data[3]=saved;
	reject(src->data[3],reinterpret_cast<uint8_t*>(123));
	auto* original=src->data[3];
	for (uintptr_t invalid:{uintptr_t(123),uintptr_t(VA_INVALID_ID),uintptr_t(1)<<35}) {
		src->buf[0]->data=src->data[3]=reinterpret_cast<uint8_t*>(invalid);
		assert(!p.submit(0,src));
	}
	src->buf[0]->data=src->data[3]=original;
	assert(f.probes==0 && p.advance()==R::Empty);
	auto detach=[](Player::Bitmap) { return true; };
	auto enqueue=[&](int64_t pts) {
		if (!src->buf[0]) acquire();
		assert(p.submit(pts,src) && !p.submit(pts,src));
		assert(p.lastSync()==VA_STATUS_ERROR_INVALID_SURFACE);
		assert(av_buffer_get_ref_count(src->buf[0])==2);
		av_frame_unref(src);
		assert(held->hw_frames_ctx && av_buffer_get_ref_count(held->buf[0])==1);
	};
	enqueue(20);
	assert(p.advance()==R::Pending && p.lastSync()==VA_STATUS_ERROR_TIMEDOUT);
	// A seek during a lost display binding cannot release a still-busy
	// surface or schedule download on another display with the same ID.
	const auto waits=f.probes;
	// The allocation remains pinned through malformed slot metadata, even
	// if the slot temporarily appears empty or already downloaded.
	auto changed=[&](auto& member,auto replacement) {
		const auto good=member;
		member=replacement;
		assert(p.advance()==R::SyncError && p.lastSync()==VA_STATUS_ERROR_INVALID_SURFACE);
		p.seek();
		assert(!p.close(detach) && f.probes==waits && !f.reads);
		member=good;
	};
	changed(held->hw_frames_ctx,nullptr);
	changed(held->buf[0],nullptr);
	AVBufferRef* other=av_buffer_alloc(1);
	assert(other);
	changed(held->buf[0]->buffer,other->buffer);
	av_buffer_unref(&other);
	changed(held->data[3],reinterpret_cast<uint8_t*>(123));
	held->buf[0]->data=reinterpret_cast<uint8_t*>(123);
	changed(held->data[3],held->buf[0]->data);
	held->buf[0]->data=held->data[3];
	changed(held->width,6);
	endpoint->display=&foreign.display;
	assert(p.advance()==R::SyncError && p.lastSync()==VA_STATUS_ERROR_INVALID_SURFACE);
	p.seek();
	assert(!p.close(detach) && held->hw_frames_ctx && f.probes==waits && !foreign.probes);
	endpoint->display=&f.display;
	va->surface_ids[0]=VA_INVALID_SURFACE;
	assert(p.advance()==R::SyncError && held->hw_frames_ctx && f.probes==waits);
	va->surface_ids[0]=f.id();
	assert(!p.close(detach) && p.advance()==R::Pending);
	p.seek();
	assert(p.advance()==R::Pending && f.syncs==0 && f.reads==0);
	f.status=VA_STATUS_SUCCESS;
	assert(p.advance()==R::Discarded && !held->buf[0] && !f.syncs);
	enqueue(0);
	f.changeDuringWait=held;
	assert(p.advance()==R::SyncError && !f.reads && !p.close(detach));
	f.changeDuringWait=nullptr;
	held->data[3]=held->buf[0]->data;
	assert(p.advance()==R::Discarded && !f.reads && !held->buf[0]);
	enqueue(0);
	f.status=VA_STATUS_ERROR_DECODING_ERROR;
	assert(p.advance()==R::SyncError && p.lastSync()==VA_STATUS_ERROR_DECODING_ERROR);
	assert(!p.close(detach) && held->hw_frames_ctx);
	f.status=VA_STATUS_SUCCESS;
	assert(p.advance()==R::Discarded && !f.reads);
	enqueue(1);
	const auto sync=f.api.vaSyncSurface2;
	f.api.vaSyncSurface2=nullptr;
	assert(p.advance()==R::SyncError && p.lastSync()==VA_STATUS_ERROR_UNIMPLEMENTED);
	f.api.vaSyncSurface2=sync;
	assert(p.advance()==R::Discarded && !f.syncs);

	// Each failing VA copyback path must leave the player queue untouched.
	for (f.fault=1;f.fault<=4;++f.fault) {
		enqueue(11);
		assert(p.advance()==R::CopyError && !f.mapped && !f.image && held->hw_frames_ctx);
		assert(!p.close(detach) && p.advance()==R::Discarded && !held->buf[0]);
	}
	f.fault=0;
	for (uint8_t v:storage) assert(v==0xa5);
	assert(f.maps==0 && f.destroys==2);
	enqueue(10);
	assert(p.advance()==R::Queued && f.maps==1 && f.unmaps==1);
	assert(p.lastTransfer()==T::Staged); // visible 5x3 differs from coded 16x8
	acquire();
	assert(!p.submit(9,src));
	enqueue(12);
	assert(p.advance()==R::Full && !held->hw_frames_ctx && held->buf[0]);
	const auto probes=f.probes;
	assert(p.advance()==R::Full && f.maps==2 && f.probes==probes);
	assert(!p.close(detach));
	int64_t wait=0;
	int calls=0;
	auto present=[&] {
		return p.present({bitmap,sizeof(bitmap),16,VideoRotation::Right},[] { return 10; },
			5000,false,wait,[&](Player::Bitmap b,int64_t pts) {
				assert(b.bits==bitmap && pts==10);
				++calls;
				return true;
			});
	};
	p.pause(true);
	assert(present()==E::Paused && !calls);
	p.pause(false);
	assert(present()==E::Display && calls==1);
	for (int y=0;y<3;++y) for (int x=0;x<5;++x) {
		const auto* pixel=bitmap+x*16+(2-y)*4;
		const int v=(x+2*y)%3 ? 255 : 0;
		assert(pixel[0]==v && pixel[1]==v && pixel[2]==v && pixel[3]==255);
	}
	for (int i=0;i<5;++i) for (int j=12;j<16;++j) assert(bitmap[16*i+j]==0xb6);
	assert(p.advance()==R::Queued && f.probes==probes && f.maps==2);
	enqueue(13);
	assert(p.advance()==R::Full && !held->hw_frames_ctx);
	p.seek();
	assert(!held->buf[0] && p.advance()==R::Empty);
	assert(!p.close([](Player::Bitmap) { return false; }));
	assert(p.close(detach));
	assert(p.configure(slots,matrix,pool) && p.close(detach));
	assert(f.maps==f.unmaps && f.destroys==5);
	// Recheck after a timeout even when no seek has been requested.
	assert(p.configure(slots,matrix,pool));
	enqueue(100);
	f.status=VA_STATUS_ERROR_TIMEDOUT;
	assert(p.advance()==R::Pending);
	const auto before=f.probes;
	f.status=VA_STATUS_SUCCESS;
	ctx->height=16;
	assert(p.advance()==R::SyncError && !p.close(detach) && f.probes==before);
	ctx->height=8;
	assert(p.advance()==R::Discarded && f.probes==before+1 && f.destroys==5);
	assert(p.close(detach));

	// Match the entire coded allocation in a queue slot with distinct
	// pitches, leading, interplane and trailing padding. No temporary
	// image-sized CPU allocation or second CPU copy should be necessary.
	alignas(16) uint8_t direct[640], rgb[16*8*4];
	std::memset(direct,0xa5,sizeof(direct));
	LinearStorage full[]={{direct,sizeof(direct),{624,16,368,16,8,40,64,ten}}};
	assert(p.configure(full,matrix,pool));
	auto next=[&](int64_t pts) {
		acquire();
		src->width=16;
		src->height=8;
		enqueue(pts);
		assert(p.lastTransfer()==T::None);
	};
	// A failed direct writer must not become visible, claim a reference
	// match, retry on a second transfer path or advance the PTS watermark.
	for (f.fault=1;f.fault<=4;++f.fault) {
		next(100-f.fault);
		const auto before=f.syncs;
		assert(p.advance()==R::CopyError && f.syncs==before+1 && held->hw_frames_ctx
			&& p.lastTransfer()==T::None && !f.mapped && !f.image);
		assert(!p.close(detach) && p.advance()==R::Discarded && !held->buf[0]);
	}
	f.fault=0;
	next(30);
	f.status=VA_STATUS_ERROR_TIMEDOUT;
	assert(p.advance()==R::Pending && p.lastTransfer()==T::None);
	for (auto v:direct) assert(v==0xa5);
	f.status=VA_STATUS_SUCCESS;
	const auto maps=f.maps;
	assert(p.advance()==R::Queued && f.maps==maps+1 && p.lastTransfer()==T::Direct);
	assert(!held->buf[0] && !held->hw_frames_ctx && !f.image && !f.mapped);
	uint8_t expected[sizeof(direct)];
	std::memset(expected,0xa5,sizeof(expected));
	for (unsigned y=0;y<12;++y)
		std::memcpy(expected+(y<8 ? 16+y*40 : 368+(y-8)*64),f.pixels+y*64,ten ? 32 : 16);
	assert(!std::memcmp(expected,direct,sizeof(direct)));
	next(31);
	assert(p.advance()==R::Full && p.lastTransfer()==T::Staged && !held->hw_frames_ctx);
	assert(p.advance()==R::Full && f.maps==maps+2 && !std::memcmp(expected,direct,sizeof(direct)));
	assert(p.present({rgb,sizeof(rgb),16*4},[] { return 30; },5000,false,wait,
		[](Player::Bitmap,int64_t stamp) { return stamp==30; })==E::Display);
	assert(p.advance()==R::Queued && f.maps==maps+2 && p.lastTransfer()==T::Staged);
	assert(p.close(detach));
	// Visible spans fit, full final pitch does not. Use staging and keep
	// the bytes beyond the owner's mapping untouched.
	full[0].mapped=full[0].layout.bytes=600;
	assert(p.configure(full,matrix,pool));
	next(1);
	assert(p.advance()==R::Queued && p.lastTransfer()==T::Staged);
	assert(!std::memcmp(expected,direct,sizeof(direct)) && p.close(detach));
	av_frame_free(&held);
	av_frame_free(&src);
	av_buffer_unref(&pool);
	av_buffer_unref(&dev);
	assert(!f.acquired && f.maps==f.unmaps && f.destroys==10);
	std::printf("PASS %s VA id=%u probes=%u maps=%u unmaps=%u images_destroyed=%u\n",
		ten ? "P010" : "NV12",f.id(),f.probes,f.maps,f.unmaps,f.destroys);
}

// Two live VA displays can legitimately assign the same ID. Switch streams
// while the old producer is busy and verify that no stale reference crosses.
static void switchStreams()
{
	Fixture first(false),second(false);
	auto source=[](Fixture& owner) {
		auto* dev=av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_VAAPI);
		assert(dev);
		auto* device=reinterpret_cast<AVHWDeviceContext*>(dev->data);
		static_cast<AVVAAPIDeviceContext*>(device->hwctx)->display=&owner.display;
		assert(av_hwdevice_ctx_init(dev)==0);
		auto* pool=av_hwframe_ctx_alloc(dev);
		av_buffer_unref(&dev);
		assert(pool);
		auto* frames=reinterpret_cast<AVHWFramesContext*>(pool->data);
		frames->format=AV_PIX_FMT_VAAPI;
		frames->sw_format=AV_PIX_FMT_NV12;
		frames->width=16;
		frames->height=8;
		frames->initial_pool_size=1;
		auto* src=av_frame_alloc();
		assert(src && av_hwframe_ctx_init(pool)==0 && av_hwframe_get_buffer(pool,src,0)==0);
		av_buffer_unref(&pool);
		src->color_range=AVCOL_RANGE_MPEG;
		src->color_trc=AVCOL_TRC_BT709;
		src->colorspace=AVCOL_SPC_BT709;
		return src;
	};
	auto* a=source(first);
	auto* b=source(second);
	auto* held=av_frame_alloc();
	assert(held && a->data[3]==b->data[3]);
	uint8_t storage[192]{};
	LinearStorage slots[]={{storage,sizeof(storage),{192,0,128,16,8,16,16,false}}};
	Player p(*held);
	const auto matrix=SdrMatrix::Limited709;
	auto detach=[](Player::Bitmap) { return true; };
	assert(p.configure(slots,matrix,a->hw_frames_ctx) && p.submit(50000,a));
	assert(p.advance()==R::Pending);
	p.seek();
	assert(!p.close(detach) && !p.configure(slots,matrix,b->hw_frames_ctx));
	first.status=VA_STATUS_SUCCESS;
	assert(p.advance()==R::Discarded && p.close(detach) && !first.reads);
	assert(p.configure(slots,matrix,b->hw_frames_ctx));
	assert(!p.submit(0,a) && p.submit(0,b));
	second.status=VA_STATUS_SUCCESS;
	assert(p.advance()==R::Queued && p.lastTransfer()==T::Direct);
	assert(first.probes==2 && !first.reads && second.probes==1 && second.reads==1);
	assert(p.close(detach));
	av_frame_free(&held);
	av_frame_free(&a);
	av_frame_free(&b);
	assert(!first.acquired && !second.acquired);
	std::puts("PASS two VA displays id=0 seek pending, old frame rejected, restart PTS=0");
}

static void profiles()
{
	struct Request { uint32_t mask; VAProfile profile; unsigned bits; };
	const Request cases[]={
		{RENKU_N150_CODEC_H264,VAProfileH264ConstrainedBaseline,8},
		{RENKU_N150_CODEC_H264,VAProfileH264Main,8},
		{RENKU_N150_CODEC_H264,VAProfileH264High,8},
		{RENKU_N150_CODEC_HEVC,VAProfileHEVCMain,8},
		{RENKU_N150_CODEC_HEVC,VAProfileHEVCMain10,10},
		{RENKU_N150_CODEC_VP9,VAProfileVP9Profile0,8},
		{RENKU_N150_CODEC_VP9,VAProfileVP9Profile2,10},
		{RENKU_N150_CODEC_AV1,VAProfileAV1Profile0,8},
		{RENKU_N150_CODEC_AV1,VAProfileAV1Profile0,10}
	};
	for (const auto& test:cases) {
		Fixture f(test.bits==10);
		f.api.vaGetConfigAttributes=[](VADriverContextP ctx,VAProfile profile,
			VAEntrypoint entry,VAConfigAttrib* attrs,int n) {
			auto& f=Fixture::get(ctx);
			assert(profile==f.profile && entry==VAEntrypointVLD && n==1);
			assert(attrs[0].type==VAConfigAttribRTFormat);
			++f.probes;
			if (f.fault==1) return VA_STATUS_ERROR_UNSUPPORTED_ENTRYPOINT;
			attrs[0].value=f.fault==2 ? VA_ATTRIB_NOT_SUPPORTED
				: (VA_RT_FORMAT_YUV420|VA_RT_FORMAT_YUV420_10);
			return VA_STATUS_SUCCESS;
		};
		f.api.vaCreateConfig=[](VADriverContextP ctx,VAProfile profile,
			VAEntrypoint entry,VAConfigAttrib* attrs,int n,VAConfigID* config) {
			auto& f=Fixture::get(ctx);
			assert(profile==f.profile && entry==VAEntrypointVLD && n==1);
			assert(!f.acquired && attrs[0].type==VAConfigAttribRTFormat);
			assert(attrs[0].value==unsigned(f.ten ? VA_RT_FORMAT_YUV420_10 : VA_RT_FORMAT_YUV420));
			if (f.fault==3) return VA_STATUS_ERROR_ALLOCATION_FAILED;
			*config=0;
			f.acquired=true;
			return VA_STATUS_SUCCESS;
		};
		f.api.vaQuerySurfaceAttributes=[](VADriverContextP ctx,VAConfigID config,
			VASurfaceAttrib* attrs,unsigned* n) {
			auto& f=Fixture::get(ctx);
			assert(f.acquired && config==0 && *n>=5);
			if (f.fault==4 || f.fault==12) return VA_STATUS_ERROR_OPERATION_FAILED;
			if (f.fault==5) { ++*n; return VA_STATUS_SUCCESS; }
			auto put=[&](unsigned i,VASurfaceAttribType type,int value) {
				attrs[i].type=type;
				attrs[i].value.type=VAGenericValueTypeInteger;
				attrs[i].value.value.i=value;
				attrs[i].flags=VA_SURFACE_ATTRIB_GETTABLE;
			};
			put(0,VASurfaceAttribPixelFormat,f.fault==6 ? VA_FOURCC_RGBA : f.format());
			if (f.fault!=7) attrs[0].flags|=VA_SURFACE_ATTRIB_SETTABLE;
			put(1,VASurfaceAttribMaxHeight,1200);
			put(2,VASurfaceAttribMinWidth,16);
			put(3,VASurfaceAttribMaxWidth,1920);
			put(4,VASurfaceAttribMinHeight,8);
			if (f.fault==8) attrs[3].value.type=VAGenericValueTypePointer;
			if (f.fault==9) attrs[4].type=VASurfaceAttribMinWidth;
			*n=f.fault==10 ? 4 : 5;
			return VA_STATUS_SUCCESS;
		};
		f.api.vaDestroyConfig=[](VADriverContextP ctx,VAConfigID config) {
			auto& f=Fixture::get(ctx);
			assert(f.acquired && config==0);
			if (f.fault==11 || f.fault==12) return VA_STATUS_ERROR_INVALID_CONFIG;
			f.acquired=false;
			++f.destroys;
			return VA_STATUS_SUCCESS;
		};
		f.profile=test.profile;
		auto* dpy=&f.display;
		assert(!probeVaDecode(dpy,15^test.mask,test.profile,test.bits,16,8).advertised());
		assert(!probeVaDecode(dpy,15,test.profile,12,16,8).advertised());
		assert(!probeVaDecode(dpy,15,VAProfileH264High,10,16,8).advertised());
		assert(!probeVaDecode(dpy,15,VAProfileVP9Profile3,10,16,8).advertised());
		assert(f.probes==0);
		auto query=[&](unsigned w,unsigned h) {
			return probeVaDecode(dpy,test.mask,test.profile,test.bits,w,h);
		};
		assert(query(16,8).advertised() && query(1920,1200).advertised());
		assert(!query(15,8).advertised() && !query(16,7).advertised());
		assert(!query(1921,1200).advertised() && !query(1920,1201).advertised());
		for (f.fault=1;f.fault<=10;++f.fault) {
			const auto r=query(16,8);
			assert(!r.advertised() && !f.acquired && r.retained==VA_INVALID_ID);
		}
		const auto r=query(16,8);
		assert(!r.advertised() && r.query==VA_STATUS_SUCCESS && r.retained==0 && f.acquired);
		f.fault=0;
		assert(vaDestroyConfig(dpy,r.retained)==VA_STATUS_SUCCESS && f.destroys==14);
		f.fault=12;
		const auto both=query(16,8);
		assert(!both.advertised() && both.query==VA_STATUS_ERROR_OPERATION_FAILED
			&& both.cleanup==VA_STATUS_ERROR_INVALID_CONFIG && both.retained==0 && f.acquired);
		f.fault=0;
		assert(vaDestroyConfig(dpy,both.retained)==VA_STATUS_SUCCESS && f.destroys==15);
	}
	std::puts("PASS 9 VLD profiles/depth combinations, codec masks, size bounds, 12 VA fault scenarios each");
}

int main()
{
	av_log_set_level(AV_LOG_QUIET); // injected transfer failures
	profiles();
	run(false);
	run(true);
	switchStreams();
	std::puts("PASS FFmpeg VAAPI + libva dispatch, synthetic driver, no device or hardware decode");
}
