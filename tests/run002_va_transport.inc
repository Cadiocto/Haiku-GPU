// SPDX-License-Identifier: MIT
// Only the ioctl boundary is substituted. The VLD vtable, FFmpeg packet
// generation, loader ABI and worker are the production implementations.
#include "va_renku.h"
#include "RenderMediaVld.h"
#include <cstdarg>
#include <cstdlib>
extern "C" VAStatus __vaDriverInit_1_22(VADriverContextP);
struct TransportDriver {
	VADisplayContext display{};
	VADriverContext driver{};
	VADriverVTable va{};
	renku_va_transport state{};
	bool ten,pending=false,context=false,allowDiscard=false,expectReplay=false;
	unsigned epoch=11,sequence=0,lastRead=0;
	unsigned codedWidth=w,codedHeight=h;
	unsigned allocated=0,freed=0,issued=0,reads=0,waits=0,reuse=0,sliceBytes=0;
	uint32_t profile;
	using Route=int (*)(TransportDriver&,renku_vld_control&);
	Route route;
	void (*fillRead)(uint8_t*,unsigned,unsigned)=nullptr;
	void (*inspect)(const renku_vld_request&)=nullptr;
	struct Surface { unsigned id,tag,read,visible=0; } targets[64]{};
	Surface& surface(unsigned id)
	{
		for (auto& s:targets) if (s.id && s.id==id) return s;
		abort();
	}
	static inline TransportDriver* endpoint;
	TransportDriver(VAProfile p,bool high,bool ip=false,bool hcp=false,Route control=nullptr) : ten(high),route(control)
	{
		assert(!endpoint);
		endpoint=this;
		display.vadpy_magic=VA_DISPLAY_MAGIC;
		display.pDriverContext=&driver;
		driver.pDisplayContext=&display;
		driver.vtable=&va;
		driver.native_dpy=&state;
		driver.display_type=VA_DISPLAY_RENKU_N150;
		state.fd=78;
		unsigned mask=0;
		switch (p) {
			case VAProfileH264High: profile=RENKU_AVC_HIGH; mask=1; break;
			case VAProfileHEVCMain: profile=RENKU_HEVC_MAIN; mask=2; break;
			case VAProfileHEVCMain10: profile=RENKU_HEVC_MAIN10; mask=2; break;
			case VAProfileVP9Profile0: profile=RENKU_VP9_0; mask=4; break;
			case VAProfileVP9Profile2: profile=RENKU_VP9_2; mask=4; break;
			case VAProfileAV1Profile0: profile=ten ? RENKU_AV1_MAIN10 : RENKU_AV1_MAIN; mask=8; break;
			default: abort();
		}
		if (ip) {
			assert(p==VAProfileH264High && !high);
			profile=RENKU_AVC_HIGH_IP;
			mask=RENKU_N150_CODEC_AVC_IP_ONLY;
		}
		if (hcp) {
			assert(!ip && p==(high ? VAProfileHEVCMain10:VAProfileHEVCMain));
			mask=RENKU_N150_CODEC_HCP_IP_ONLY;
		}
		state.caps={1,32,0x46d48086,0x80391e50,0,0,0,0};
		assert(__vaDriverInit_1_22(&driver)==VA_STATUS_ERROR_INVALID_DISPLAY && !driver.pDriverData);
		state.caps.capabilities=15;
		state.caps.codecs=mask==1 ? 2 : 1;
		assert(__vaDriverInit_1_22(&driver)==VA_STATUS_ERROR_INVALID_DISPLAY && !driver.pDriverData);
		state.caps.codecs=mask;
		assert(__vaDriverInit_1_22(&driver)==VA_STATUS_SUCCESS);
	}
	enum Fault { None, Late, LostSubmit, ShortRead, Failure, ReusedContext } fault=None;
	int transport(renku_vld_control& q)
	{
		auto& in=q.in;
		auto& out=q.out;
		assert(in.size==sizeof(q) && in.abi==RENKU_VLD_ABI && !in.reserved);
		if (route) return route(*this,q);
		assert(in.owner==(in.op==RENKU_VLD_LIMITS ? 0u : 7u));
		assert(in.context==(context ? epoch : 0u));
		out.owner=7;
		out.context=in.context;
		out.target=in.target;
		out.sequence=in.sequence;
		out.result=RENKU_VLD_OK;
		switch (in.op) {
			case RENKU_VLD_LIMITS:
				out.profiles=profile;
				if (profile==RENKU_AVC_HIGH_IP) out.profiles|=RENKU_AVC_HIGH_IDR;
				if (state.caps.codecs==RENKU_N150_CODEC_HCP_IP_ONLY) {
					out.max_width=3840;
					out.max_height=2160;
				} else out.max_width=out.max_height=4096;
				break;
			case RENKU_VLD_BIND: {
				assert(!context && in.width==codedWidth && in.height==codedHeight && in.count && in.count<=64
					&& in.bytes==in.count*4 && in.profile==profile);
				if (state.caps.codecs==RENKU_N150_CODEC_HCP_IP_ONLY) assert(in.count>=3 && in.count<=20);
				if (profile==RENKU_AVC_HIGH_IP) assert(in.count>=2 && in.count<=20);
				const auto* ids=reinterpret_cast<unsigned*>(in.address);
				for (unsigned i=0;i<in.count;++i) targets[i]={ids[i],0,0};
				allocated=in.count;
				context=true;
				sequence=0;
				out.context=fault==ReusedContext ? epoch:++epoch;
				break;
			}
			case RENKU_VLD_SUBMIT: {
				assert(context && in.profile==profile && in.sequence==sequence+1 && in.count>=3);
				auto& s=surface(in.target);
				// The window may release a synced, unpresented frame
				// without ever requesting a CPU read.
				assert(s.tag==s.read || (allowDiscard && s.tag==s.visible));
				reuse+=s.read!=0;
				auto* parts=reinterpret_cast<renku_vld_part*>(in.address);
				unsigned total=0;
				for (unsigned i=0;i<in.count;++i) {
					assert(parts[i].address && parts[i].bytes);
					total+=parts[i].bytes;
					if (parts[i].type==VASliceDataBufferType) sliceBytes+=parts[i].bytes;
				}
				assert(parts[0].type==VAPictureParameterBufferType && total==in.bytes);
				if (inspect) inspect(in);
				++issued;
				s.tag=++sequence;
				if (fault==LostSubmit) return -1;
				break;
			}
			case RENKU_VLD_WAIT:
				assert(context && surface(in.target).tag==in.sequence);
				++waits;
				out.result=pending ? RENKU_VLD_PENDING : RENKU_VLD_VISIBLE;
				if (fault==Late) --out.sequence;
				if (fault==Failure) out.result=RENKU_VLD_RETIRED_ERROR;
				if (out.sequence==in.sequence && out.result==RENKU_VLD_VISIBLE) {
					auto& s=surface(in.target);
					assert(s.visible!=s.tag);
					s.visible=s.tag;
				}
				break;
			case RENKU_VLD_READ: {
				auto& s=surface(in.target);
				assert(context && !pending && s.tag==in.sequence && s.visible==s.tag
					&& (s.read==s.tag)==expectReplay);
				lastRead=s.read=s.tag;
				auto* pixels=reinterpret_cast<uint8_t*>(in.address);
				const unsigned luma=codedWidth*codedHeight;
				assert(in.bytes==luma*3/2*(ten ? 2 : 1));
				if (fillRead) fillRead(pixels,luma,s.tag);
				else for (unsigned i=0;i<luma*3/2;++i) {
					uint8_t v=i>=luma ? 128 : ((i%codedWidth+3*(i/codedWidth)+s.tag)%17<8 ? 235 : 16);
					if (ten) { pixels[2*i]=0; pixels[2*i+1]=v; }
					else pixels[i]=v;
				}
				out.bytes=in.bytes-(fault==ShortRead);
				++reads;
				break;
			}
			case RENKU_VLD_UNBIND:
				assert(context);
				context=false;
				freed=allocated;
				break;
			default: abort();
		}
		return 0;
	}
	~TransportDriver()
	{
		assert(va.vaTerminate(&driver)==(fault==None ? VA_STATUS_SUCCESS : VA_STATUS_ERROR_OPERATION_FAILED));
		endpoint=nullptr;
	}
};
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	auto& d=*TransportDriver::endpoint;
	assert(fd==d.state.fd);
	va_list ap;
	va_start(ap,op);
	int status=0;
	if (op==RENKU_N150_MEDIA_QUERY) {
		auto* caps=va_arg(ap,renku_n150_media_caps*);
		assert(va_arg(ap,size_t)==sizeof(*caps));
		*caps=d.state.caps;
	} else {
		assert(op==RENKU_N150_MEDIA_VLD);
		auto* q=va_arg(ap,renku_vld_control*);
		assert(va_arg(ap,size_t)==sizeof(*q));
		status=d.transport(*q);
	}
	va_end(ap);
	return status;
}

// Feed full libva objects into the real transport. The only successful
// sequences start with a key picture, followed by P and optionally B.
// Empty slots, current output and a target from a prior bind must fail
// before SUBMIT. Decode references can precede the consumer's first WAIT.
static void referenceControls(VAProfile profile,TransportDriver::Fault loss=TransportDriver::None)
{
	TransportDriver d(profile,false);
	// The separate AVC controls always describe complete macroblocks.
	// VP9 and AV1 may use a visible 1080-row image in the same fixture.
	if (profile==VAProfileH264High) d.codedHeight=(d.codedHeight+15)&~15u;
	const unsigned h=d.codedHeight;
	auto* c=&d.driver;
	auto& v=d.va;
	VAConfigID config=0;
	VASurfaceID ids[64]{};
	VAContextID ctx=0;
	assert(!v.vaCreateConfig(c,profile,VAEntrypointVLD,nullptr,0,&config));
	assert(!v.vaCreateSurfaces(c,w,h,VA_RT_FORMAT_YUV420,64,ids));
	// Bind a noncontiguous subset and use the highest slot as the I picture.
	const auto first=ids[0];
	ids[0]=ids[63];
	ids[63]=first;
	auto bind=[&] {
		assert(!v.vaCreateContext(c,config,w,h,VA_PROGRESSIVE,ids,3,&ctx));
	};
	bind();
	auto send=[&](auto& picture,auto& slice,VASurfaceID output) {
		uint8_t bitstream[3]={0xab,0xcd,0xef};
		VABufferID b[3]{};
		slice.slice_data_size=sizeof(bitstream);
		assert(!v.vaCreateBuffer(c,ctx,VAPictureParameterBufferType,sizeof(picture),1,&picture,&b[0]));
		assert(!v.vaCreateBuffer(c,ctx,VASliceParameterBufferType,sizeof(slice),1,&slice,&b[1]));
		assert(!v.vaCreateBuffer(c,ctx,VASliceDataBufferType,sizeof(bitstream),1,bitstream,&b[2]));
		assert(!v.vaBeginPicture(c,ctx,output));
		assert(!v.vaRenderPicture(c,ctx,b,3));
		const auto rc=v.vaEndPicture(c,ctx);
		for (auto handle:b) assert(!v.vaDestroyBuffer(c,handle));
		return rc;
	};
	const auto attempt=[&](bool key,VASurfaceID ref,bool badList=false) {
		const VASurfaceID output=ids[key ? 0:1];
		if (profile==VAProfileH264High) {
			VAPictureParameterBufferH264 p{};
			p.CurrPic.picture_id=output;
			p.picture_width_in_mbs_minus1=w/16-1;
			p.picture_height_in_mbs_minus1=h/16-1;
			for (auto& r:p.ReferenceFrames) r.flags=VA_PICTURE_H264_INVALID;
			VASliceParameterBufferH264 s{};
			s.slice_type=key ? 2:0;
			if (!key) {
				p.ReferenceFrames[0].picture_id=ref;
				p.ReferenceFrames[0].flags=VA_PICTURE_H264_SHORT_TERM_REFERENCE;
				s.RefPicList0[0].picture_id=badList ? ids[2]:ref;
			}
			return send(p,s,output);
		}
		if (profile==VAProfileHEVCMain) {
			VAPictureParameterBufferHEVC p{};
			p.CurrPic.picture_id=output;
			p.pic_width_in_luma_samples=w;
			p.pic_height_in_luma_samples=h;
			p.pic_fields.bits.chroma_format_idc=1;
			for (auto& r:p.ReferenceFrames) r.flags=VA_PICTURE_HEVC_INVALID;
			VASliceParameterBufferHEVC s{};
			s.LongSliceFlags.fields.slice_type=key ? 2:1;
			if (key && !d.issued) {
				p.bit_depth_luma_minus8=2;
				assert(send(p,s,output)!=VA_STATUS_SUCCESS && !d.issued);
				p.bit_depth_luma_minus8=0;
				p.bit_depth_chroma_minus8=2;
				assert(send(p,s,output)!=VA_STATUS_SUCCESS && !d.issued);
				p.bit_depth_chroma_minus8=0;
				p.pic_fields.bits.chroma_format_idc=2;
				assert(send(p,s,output)!=VA_STATUS_SUCCESS && !d.issued);
				p.pic_fields.bits.chroma_format_idc=1;
			}
			if (!key) {
				p.ReferenceFrames[0].picture_id=ref;
				p.ReferenceFrames[0].flags=VA_PICTURE_HEVC_RPS_ST_CURR_BEFORE;
				s.RefPicList[0][0]=badList ? 15:0;
			}
			return send(p,s,output);
		}
		if (profile==VAProfileVP9Profile0) {
			VADecPictureParameterBufferVP9 p{};
			p.frame_width=w;
			p.frame_height=h;
			p.pic_fields.bits.frame_type=!key;
			p.pic_fields.bits.subsampling_x=p.pic_fields.bits.subsampling_y=1;
			p.bit_depth=8;
			p.frame_header_length_in_bytes=p.first_partition_size=1;
			p.pic_fields.bits.alt_ref_frame=badList ? 7:0;
			p.reference_frames[0]=ref;
			VASliceParameterBufferVP9 s{};
			return send(p,s,output);
		}
		assert(profile==VAProfileAV1Profile0);
		VADecPictureParameterBufferAV1 p{};
		p.current_frame=output;
		p.frame_width_minus1=w-1;
		p.frame_height_minus1=h-1;
		p.pic_info_fields.bits.frame_type=!key;
		p.seq_info_fields.fields.subsampling_x=p.seq_info_fields.fields.subsampling_y=1;
		p.tile_rows=p.tile_cols=1;
		p.ref_frame_map[0]=ref;
		p.ref_frame_idx[6]=badList ? 8:0;
		VASliceParameterBufferAV1 s{};
		return send(p,s,output);
	};
	assert(attempt(false,ids[0])!=VA_STATUS_SUCCESS && !d.issued);
	if (loss!=TransportDriver::None) {
		assert(profile==VAProfileVP9Profile0 || profile==VAProfileAV1Profile0);
		d.fault=loss;
		const auto rc=attempt(true,0);
		assert(d.issued==1 && (rc==VA_STATUS_SUCCESS)==(loss!=TransportDriver::LostSubmit));
		if (loss==TransportDriver::ShortRead) {
			assert(!v.vaSyncSurface(c,ids[0]));
			VAImageFormat fmt{};
			fmt.fourcc=VA_FOURCC_NV12;
			VAImage image{};
			assert(!v.vaCreateImage(c,&fmt,w,h,&image));
			assert(v.vaGetImage(c,ids[0],0,0,w,h,image.image_id)!=VA_STATUS_SUCCESS);
			void* data=nullptr;
			assert(v.vaMapBuffer(c,image.buf,&data)!=VA_STATUS_SUCCESS && !data);
			assert(!v.vaDestroyImage(c,image.image_id) && d.reads==1);
		} else if (loss!=TransportDriver::LostSubmit)
			assert(v.vaSyncSurface(c,ids[0])!=VA_STATUS_SUCCESS);
		// After a transport loss only fd close may retire device work.
		// Local cleanup must permit releasing VA handles and must not
		// send UNBIND, BIND, WAIT or a replacement SUBMIT.
		d.route=[](TransportDriver&,renku_vld_control&) -> int { std::abort(); };
		assert(v.vaBeginPicture(c,ctx,ids[1])!=VA_STATUS_SUCCESS);
		assert(!v.vaDestroyContext(c,ctx));
		assert(v.vaCreateContext(c,config,w,h,VA_PROGRESSIVE,ids,3,&ctx)!=VA_STATUS_SUCCESS);
		assert(!v.vaDestroySurfaces(c,ids,64) && !v.vaDestroyConfig(c,config));
		assert(d.issued==1 && d.context && d.allocated==3 && !d.freed);
		return; // destructor verifies that vaTerminate still reports loss
	}
	assert(attempt(true,0)==VA_STATUS_SUCCESS && d.issued==1);
	for (auto id:{ids[1],ids[2],ids[3],VASurfaceID(VA_INVALID_SURFACE)})
		assert(attempt(false,id)!=VA_STATUS_SUCCESS && d.issued==1);
	assert(attempt(false,ids[0],true)!=VA_STATUS_SUCCESS && d.issued==1);
	assert(attempt(false,ids[0])==VA_STATUS_SUCCESS && d.issued==2);
	const bool tile=profile==VAProfileVP9Profile0 || profile==VAProfileAV1Profile0;
	assert(d.waits==unsigned(tile) && !d.reads && !v.vaSyncSurface(c,ids[0]));
	// The I picture is complete, but P still consumes it. The original
	// sequence remains visible and the timeout only polls the consumer.
	auto busy=[&](unsigned index) {
		const auto waits=d.waits;
		d.pending=true;
		assert(v.vaBeginPicture(c,ctx,ids[index])==VA_STATUS_ERROR_TIMEDOUT);
		assert(!v.vaSyncSurface(c,ids[index]) && d.waits==waits+1);
		d.pending=false;
	};
	busy(0);
	// A display-only packet can name the earlier reconstruction
	// while a newer hidden picture has not yet been synchronized.
	if (tile) {
		VAImageFormat fmt{};
		fmt.fourcc=VA_FOURCC_NV12;
		VAImage image{};
		assert(!v.vaCreateImage(c,&fmt,w,h,&image));
		d.pending=true;
		const auto waits=d.waits;
		assert(v.vaGetImage(c,ids[0],0,0,w,h,image.image_id)==VA_STATUS_ERROR_TIMEDOUT);
		void* ptr=nullptr;
		assert(v.vaMapBuffer(c,image.buf,&ptr)!=VA_STATUS_SUCCESS && !ptr);
		assert(!d.reads && d.waits==waits+1 && d.issued==2);
		d.pending=false;
		assert(!v.vaGetImage(c,ids[0],0,0,w,h,image.image_id));
		assert(d.waits==waits+2 && d.reads==1 && d.lastRead==1);
		assert(!v.vaDestroyImage(c,image.image_id));
	}
	assert(!v.vaSyncSurface(c,ids[1]));
	const bool bidirectional=profile==VAProfileH264High || profile==VAProfileHEVCMain;
	if (bidirectional) {
		auto sendB=[&](bool badList) {
			if (profile==VAProfileH264High) {
				VAPictureParameterBufferH264 p{};
				p.CurrPic.picture_id=ids[2];
				p.picture_width_in_mbs_minus1=w/16-1;
				p.picture_height_in_mbs_minus1=h/16-1;
				for (auto& r:p.ReferenceFrames) r.flags=VA_PICTURE_H264_INVALID;
				for (unsigned i=0;i<2;++i) {
					p.ReferenceFrames[i].picture_id=ids[i];
					p.ReferenceFrames[i].flags=VA_PICTURE_H264_SHORT_TERM_REFERENCE;
				}
				VASliceParameterBufferH264 b{};
				b.slice_type=1;
				b.RefPicList0[0]=p.ReferenceFrames[0];
				b.RefPicList1[0]=p.ReferenceFrames[1];
				if (badList) b.RefPicList1[0].picture_id=ids[3];
				return send(p,b,ids[2]);
			}
			VAPictureParameterBufferHEVC p{};
			p.CurrPic.picture_id=ids[2];
			p.pic_width_in_luma_samples=w;
			p.pic_height_in_luma_samples=h;
			p.pic_fields.bits.chroma_format_idc=1;
			for (auto& r:p.ReferenceFrames) r.flags=VA_PICTURE_HEVC_INVALID;
			p.ReferenceFrames[0].picture_id=ids[0];
			p.ReferenceFrames[0].flags=VA_PICTURE_HEVC_RPS_ST_CURR_BEFORE;
			p.ReferenceFrames[1].picture_id=ids[1];
			p.ReferenceFrames[1].flags=VA_PICTURE_HEVC_RPS_ST_CURR_AFTER;
			VASliceParameterBufferHEVC b{};
			b.LongSliceFlags.fields.slice_type=0;
			b.RefPicList[0][0]=0;
			b.RefPicList[1][0]=badList ? 2:1;
			return send(p,b,ids[2]);
		};
		assert(sendB(true)!=VA_STATUS_SUCCESS && d.issued==2);
		assert(sendB(false)==VA_STATUS_SUCCESS && d.issued==3);
		busy(0);
		busy(1);
	}
	const unsigned waits=d.waits;
	// Read both parent pictures. Acknowledging a new key picture now
	// polls the one remaining B dependency and releases both parents.
	VAImageFormat fmt{};
	fmt.fourcc=VA_FOURCC_NV12;
	VAImage image{};
	assert(!v.vaCreateImage(c,&fmt,w,h,&image));
	for (unsigned i=unsigned(tile);i<2;++i)
		assert(!v.vaGetImage(c,ids[i],0,0,w,h,image.image_id));
	assert(!v.vaDestroyImage(c,image.image_id) && d.reads==2);
	assert(attempt(true,0)==VA_STATUS_SUCCESS);
	assert(attempt(false,ids[0])==VA_STATUS_SUCCESS);
	const unsigned issued=d.issued;
	assert(issued==4+unsigned(bidirectional) && d.reuse==2);
	assert(d.waits==waits+1 && !v.vaDestroyContext(c,ctx));
	bind();
	assert(attempt(false,ids[0])!=VA_STATUS_SUCCESS && d.issued==issued);
	assert(attempt(true,0)==VA_STATUS_SUCCESS && d.issued==issued+1 && d.sequence==1);
	assert(!v.vaDestroyContext(c,ctx));
	d.fault=TransportDriver::ReusedContext;
	assert(v.vaCreateContext(c,config,w,h,VA_PROGRESSIVE,ids,3,&ctx)!=VA_STATUS_SUCCESS);
	assert(d.issued==issued+1);
	assert(!v.vaDestroySurfaces(c,ids,64));
	assert(!v.vaDestroyConfig(c,config));
}

static void transportControls()
{
	for (auto p:{VAProfileH264High,VAProfileHEVCMain,VAProfileVP9Profile0,VAProfileAV1Profile0})
		referenceControls(p);
	puts("PASS renku_iHD DPB controls: 4 codecs, 22 submissions, 30 bad refs + 4 stale binds rejected, 8 blocked writes, P/B retired, VCS=NOT_RUN");
	using D=TransportDriver;
	for (auto profile:{VAProfileVP9Profile0,VAProfileAV1Profile0})
		for (auto fault:{D::LostSubmit,D::ShortRead,D::Late,D::Failure})
			referenceControls(profile,fault);
	puts("PASS VP9/AV1 VA cleanup after 8 transport losses, no replay, fd owns retirement VCS=NOT_RUN");
	for (auto fault:{D::None,D::Late,D::LostSubmit,D::ShortRead,D::Failure}) {
		D d(VAProfileH264High,false);
		d.codedHeight=(d.codedHeight+15)&~15u;
		const unsigned h=d.codedHeight;
		auto* c=&d.driver;
		auto& v=d.va;
		VAConfigID config=0;
		assert(v.vaCreateConfig(c,VAProfileVP9Profile0,VAEntrypointVLD,nullptr,0,&config)!=VA_STATUS_SUCCESS);
		assert(!v.vaCreateConfig(c,VAProfileH264High,VAEntrypointVLD,nullptr,0,&config));
		VASurfaceID id=0;
		assert(v.vaCreateSurfaces(c,w,h,VA_RT_FORMAT_YUV420_10,1,&id)!=VA_STATUS_SUCCESS);
		assert(!v.vaCreateSurfaces(c,w,h,VA_RT_FORMAT_YUV420,1,&id));
		VAContextID ctx=0;
		assert(v.vaCreateContext(c,config,w+1,h,VA_PROGRESSIVE,&id,1,&ctx)!=VA_STATUS_SUCCESS);
		assert(!v.vaCreateContext(c,config,w,h,VA_PROGRESSIVE,&id,1,&ctx));
		assert(ctx!=config && v.vaBeginPicture(c,config,id)!=VA_STATUS_SUCCESS);
		assert(v.vaDestroySurfaces(c,&id,1)!=VA_STATUS_SUCCESS);
		auto submit=[&](bool corrupt) {
			VAPictureParameterBufferH264 p{};
			p.CurrPic.picture_id=id;
			for (auto& r:p.ReferenceFrames) {
				r.picture_id=VA_INVALID_SURFACE;
				r.flags=VA_PICTURE_H264_INVALID;
			}
			p.picture_width_in_mbs_minus1=w/16-1;
			p.picture_height_in_mbs_minus1=h/16-1;
			VASliceParameterBufferH264 slice{};
			slice.slice_type=2;
			slice.slice_data_size=corrupt ? 2 : 1;
			uint8_t bitstream=0xab;
			VABufferID b[3]{};
			assert(!v.vaCreateBuffer(c,ctx,VAPictureParameterBufferType,sizeof(p),1,&p,&b[0]));
			assert(!v.vaCreateBuffer(c,ctx,VASliceParameterBufferType,sizeof(slice),1,&slice,&b[1]));
			assert(!v.vaCreateBuffer(c,ctx,VASliceDataBufferType,1,1,&bitstream,&b[2]));
			slice.slice_data_size=0;
			assert(!v.vaBeginPicture(c,ctx,id));
			assert(!v.vaRenderPicture(c,ctx,b,3));
			assert(v.vaDestroyBuffer(c,b[1])!=VA_STATUS_SUCCESS);
			auto rc=v.vaEndPicture(c,ctx);
			for (auto handle:b) assert(!v.vaDestroyBuffer(c,handle));
			return rc;
		};
		assert(submit(true)!=VA_STATUS_SUCCESS && !d.issued);
		d.fault=fault;
		const auto rc=submit(false);
		assert(d.issued==1 && ((rc==VA_STATUS_SUCCESS)==(fault!=D::LostSubmit)));
		if (fault==D::LostSubmit || fault==D::Late || fault==D::Failure) {
			assert(v.vaSyncSurface(c,id)!=VA_STATUS_SUCCESS);
			assert(v.vaBeginPicture(c,ctx,id)!=VA_STATUS_SUCCESS && d.issued==1);
			continue;
		}
		VAImageFormat fmt{};
		fmt.fourcc=VA_FOURCC_NV12;
		VAImage im{};
		assert(!v.vaCreateImage(c,&fmt,w,h,&im));
		assert(v.vaGetImage(c,id,0,0,w,h,im.image_id)!=VA_STATUS_SUCCESS);
		assert(!d.reads && !v.vaSyncSurface(c,id));
		const auto result=v.vaGetImage(c,id,0,0,w,h,im.image_id);
		assert((result==VA_STATUS_SUCCESS)==(fault==D::None));
		void* ptr=nullptr;
		if (fault==D::ShortRead) {
			assert(v.vaMapBuffer(c,im.buf,&ptr)!=VA_STATUS_SUCCESS && !ptr);
			continue;
		}
		assert(!v.vaMapBuffer(c,im.buf,&ptr) && ptr);
		assert(v.vaDestroyImage(c,im.image_id)!=VA_STATUS_SUCCESS);
		assert(!v.vaUnmapBuffer(c,im.buf));
		assert(!v.vaDestroyImage(c,im.image_id));
		assert(!v.vaDestroyContext(c,ctx));
		assert(!v.vaDestroySurfaces(c,&id,1));
		assert(!v.vaDestroyConfig(c,config));
	}
	puts("PASS renku_iHD controls: BCS-only, mask, geometry, target, oversized slice, busy, stale, lost submit, short read, retired error. VCS=NOT_RUN");
}
