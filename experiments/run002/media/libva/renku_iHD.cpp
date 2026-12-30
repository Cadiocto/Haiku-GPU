// SPDX-License-Identifier: MIT
// Serialized VLD transport for the private FFmpeg worker and libva 2.22.
// One fixed decoder pool per display. No DRM handles or command submission
// by the caller. A BCS-only render fd cannot initialize this DSO.
#include <va/va_backend.h>
#include "va_renku.h"
#include "RenderMediaVld.h"
#include "Run002VldTiles.h"
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <new>
#include <sys/ioctl.h>
#include <unistd.h> // RenkuOS declares the C++ ioctl wrapper here.

namespace {
using C=VADriverContextP;
constexpr int invalid=VA_STATUS_ERROR_INVALID_PARAMETER;
constexpr int failed=VA_STATUS_ERROR_OPERATION_FAILED;
constexpr unsigned nv=VA_RT_FORMAT_YUV420, p10=VA_RT_FORMAT_YUV420_10;
constexpr unsigned maxTargets=RENKU_VLD_MAX_TARGETS, maxParts=RENKU_VLD_MAX_PARTS;

struct Mode {
	VAProfile profile;
	unsigned bit,codec,format,picture,slice;
};
constexpr Mode modes[]={
#define MODE(p,b,c,f,pp,sp) {VAProfile##p,RENKU_##b,RENKU_N150_CODEC_##c,f,sizeof(pp),sizeof(VASliceParameterBuffer##sp)}
	MODE(H264ConstrainedBaseline,AVC_BASE,H264,nv,VAPictureParameterBufferH264,H264),
	MODE(H264Main,AVC_MAIN,H264,nv,VAPictureParameterBufferH264,H264),
	MODE(H264High,AVC_HIGH,H264,nv,VAPictureParameterBufferH264,H264),
	MODE(H264High,AVC_HIGH_IP,H264,nv,VAPictureParameterBufferH264,H264),
	MODE(HEVCMain,HEVC_MAIN,HEVC,nv,VAPictureParameterBufferHEVC,HEVC),
	MODE(HEVCMain10,HEVC_MAIN10,HEVC,p10,VAPictureParameterBufferHEVC,HEVC),
	MODE(VP9Profile0,VP9_0,VP9,nv,VADecPictureParameterBufferVP9,VP9),
	MODE(VP9Profile2,VP9_2,VP9,p10,VADecPictureParameterBufferVP9,VP9),
	MODE(AV1Profile0,AV1_MAIN,AV1,nv,VADecPictureParameterBufferAV1,AV1),
	MODE(AV1Profile0,AV1_MAIN10,AV1,p10,VADecPictureParameterBufferAV1,AV1)
#undef MODE
};
unsigned fourcc(unsigned format) { return format==nv ? VA_FOURCC_NV12 : VA_FOURCC_P010; }

static_assert(maxTargets<=64,"one bit per source in a fixed VA context");
struct Target {
	unsigned id,width,height,format;
	uint64_t seq,sources;
	bool bound,visible;
};
struct Buffer {
	unsigned id,type,bytes;
	void* data;
	bool queued,shared;
};
struct Driver {
	int fd;
	renku_vld_reply limits;
	uint64_t context,lastContext,serial;
	bool lost,hcp,hcpHasOlderRef;
	unsigned last,config,contextId,active,count,bytes,format,lastAv1Data;
	VAProfile profile;
	const Mode* mode;
	Target surfaces[maxTargets];
	Buffer buffers[maxParts];
	renku_vld_part parts[maxParts];
	n150_tiles::Av1Parts av1;
	VAImage image;
	void* pixels;
	bool mapped,valid;

	unsigned formats(VAProfile p) const
	{
		unsigned mask=0;
		for (auto& m:modes)
			if ((m.profile==p || p==VAProfileNone) && (limits.profiles&m.bit)) mask|=m.format;
		return mask;
	}
	bool geometry(unsigned w,unsigned h) const
	{
		return w>=16 && h>=16 && w<=limits.max_width && h<=limits.max_height;
	}
	Target* target(unsigned id)
	{
		for (auto& s:surfaces) if (id && s.id==id) return &s;
		return nullptr;
	}
	Buffer* buffer(unsigned id)
	{
		for (auto& b:buffers) if (id && b.id==id) return &b;
		return nullptr;
	}
	void release(Buffer& b)
	{
		auto saved=b;
		b={};
		if (saved.shared) {
			for (const auto& live:buffers) if (live.data==saved.data) return;
		}
		free(saved.data);
		bytes-=saved.bytes;
	}
	// The driver issues strictly increasing handles and never recycles them.
	unsigned next() { return last<VA_INVALID_ID-1 ? ++last : 0; }

	void lose()
	{
		// No more SUBMITs on this channel. FFmpeg still calls vaEndPicture
		// and destroys its VA buffers after a failed vaRenderPicture. Drop
		// the local pending list so those handles are no longer pinned.
		lost=true;
		active=count=0;
	}

	bool call(unsigned op,renku_vld_control& q)
	{
		auto& in=q.in;
		in.abi=RENKU_VLD_ABI;
		in.size=sizeof(q);
		in.op=op;
		in.owner=limits.owner;
		in.context=context;
		const auto before=in;
		const auto& out=q.out;
		if (lost) return false;
		const int rc=ioctl(fd,RENKU_N150_MEDIA_VLD,&q,sizeof(q));
		if (rc!=0
			|| memcmp(&in,&before,sizeof(in)) || !out.owner
			|| (op!=RENKU_VLD_LIMITS && out.owner!=in.owner)
			|| (op==RENKU_VLD_BIND ? out.context<=lastContext : out.context!=context)
			|| out.sequence!=in.sequence || out.target!=in.target
			|| (op!=RENKU_VLD_LIMITS && (out.profiles || out.max_width || out.max_height))
			|| out.bytes!=(op==RENKU_VLD_READ ? in.bytes : 0)
			|| (op==RENKU_VLD_WAIT ? (out.result!=RENKU_VLD_PENDING
				&& out.result!=RENKU_VLD_VISIBLE && out.result!=RENKU_VLD_RETIRED_ERROR)
				: out.result!=RENKU_VLD_OK)) {
			const int saved=errno;
			const char* stage=op==RENKU_VLD_LIMITS ? "LIMITS":op==RENKU_VLD_BIND ? "BIND":
				op==RENKU_VLD_SUBMIT ? "SUBMIT":op==RENKU_VLD_WAIT ? "WAIT":
				op==RENKU_VLD_READ ? "READ":"UNBIND";
			fprintf(stderr,"N150_VLD_FAILURE stage=%s reason=%s rc=%d errno=%d seq=%llu target=%u\n",
				stage,rc ? "ioctl":"reply",rc,rc ? saved:0,(unsigned long long)before.sequence,
				unsigned(before.target));
			errno=saved;
			// A lost submit acknowledgement must never cause a replay.
			// Only the kernel owns the bound memory and final fd teardown.
			lose();
			return false;
		}
		return true;
	}

	VAStatus wait(unsigned id,uint64_t timeout)
	{
		auto* s=target(id);
		if (!s || !s->bound || !s->seq || active==id) return VA_STATUS_ERROR_INVALID_SURFACE;
		if (lost) return failed;
		if (s->visible) return VA_STATUS_SUCCESS;
		renku_vld_control q{};
		q.in.sequence=s->seq;
		q.in.target=id;
		q.in.timeout_ns=timeout;
		if (!call(RENKU_VLD_WAIT,q)) return failed;
		if (q.out.result!=RENKU_VLD_VISIBLE) {
			if (timeout || q.out.result==RENKU_VLD_RETIRED_ERROR)
				fprintf(stderr,"N150_VLD_FAILURE stage=WAIT reason=%s seq=%llu target=%u timeout_ns=%llu\n",
					q.out.result==RENKU_VLD_PENDING ? "pending":"decode",
					(unsigned long long)s->seq,id,(unsigned long long)timeout);
			if (q.out.result==RENKU_VLD_PENDING) return VA_STATUS_ERROR_TIMEDOUT;
			lose();
			return VA_STATUS_ERROR_DECODING_ERROR;
		}
		s->visible=true;
		s->sources=0; // the decoder no longer reads its reference pictures
		return VA_STATUS_SUCCESS;
	}
	// NativeTileFile accepts one in-flight job for the entire pool.
	// A hidden VP9/AV1 reconstruction gets no output AVFrame and thus
	// no vaSyncSurface2 from the worker. Complete it before the next
	// submission or a show_existing_frame READ of a prior resident slot.
	// Do not mark the hidden image as displayed or copy its pixels.
	VAStatus retireTiles()
	{
		if (mode && (mode->codec==RENKU_N150_CODEC_AV1 || mode->codec==RENKU_N150_CODEC_VP9))
			for (const auto& s:surfaces) if (s.seq && !s.visible) {
				const auto rc=wait(s.id,250000000);
				if (rc!=VA_STATUS_SUCCESS) return rc;
			}
		return VA_STATUS_SUCCESS;
	}
	bool unbind(bool releaseHandles=false)
	{
		if (!context) return !lost;
		renku_vld_control q{};
		// After a transport loss the file still owns device retirement.
		// Discard only local VA handles. No second BIND or UNBIND may
		// reach the kernel and vaTerminate must still report the loss.
		const bool tiled=mode && (mode->codec==RENKU_N150_CODEC_VP9
			|| mode->codec==RENKU_N150_CODEC_AV1);
		const bool abandon=lost && (hcp || tiled || (mode && mode->bit==RENKU_AVC_HIGH_IP));
		if (!abandon && !call(RENKU_VLD_UNBIND,q)) return false;
		context=0;
		contextId=0;
		active=count=0;
		mode=nullptr;
		for (auto& s:surfaces) {
			s.bound=s.visible=false;
			s.seq=s.sources=0;
		}
		return !abandon || releaseHandles;
	}
};
Driver& get(C ctx) { return *static_cast<Driver*>(ctx->pDriverData); }

VAStatus createSurfaces(C c,unsigned format,unsigned w,unsigned h,VASurfaceID* ids,unsigned n,
	VASurfaceAttrib* attrs,unsigned num)
{
	auto& d=get(c);
	if (!ids || !n || n>maxTargets || !d.geometry(w,h) || (num && !attrs)
		|| (format!=nv && format!=p10) || !(d.formats(VAProfileNone)&format)
		|| d.lost || d.context || d.last>=VA_INVALID_ID-n) return invalid;
	for (unsigned i=0;i<num;++i) {
		const auto& a=attrs[i];
		if (a.value.type!=VAGenericValueTypeInteger
			|| !((a.type==VASurfaceAttribPixelFormat && unsigned(a.value.value.i)==fourcc(format))
			|| (a.type==VASurfaceAttribMemoryType && a.value.value.i==VA_SURFACE_ATTRIB_MEM_TYPE_VA)))
			return VA_STATUS_ERROR_ATTR_NOT_SUPPORTED;
	}
	unsigned available=0;
	for (auto& s:d.surfaces) available+=!s.id;
	if (available<n) return VA_STATUS_ERROR_MAX_NUM_EXCEEDED;
	for (auto& s:d.surfaces) if (!s.id) {
		s={d.next(),w,h,format,0,0,false,false};
		*ids++=s.id;
		if (!--n) break;
	}
	return VA_STATUS_SUCCESS;
}

VAStatus bind(C c,VAConfigID id,int width,int height,int flags,VASurfaceID* ids,int n,VAContextID* out)
{
	auto& d=get(c);
	if (!id || id!=d.config || d.context || !out || !ids || n<=0 || unsigned(n)>maxTargets
		|| (flags&~VA_PROGRESSIVE) || !d.geometry(width,height) || d.lost) return invalid;
	for (int i=0;i<n;++i) {
		auto* s=d.target(ids[i]);
		if (!s || s->width!=unsigned(width) || s->height!=unsigned(height)
			|| s->format!=d.target(ids[0])->format || !(s->format&d.format)) return invalid;
		for (int j=0;j<i;++j) if (ids[i]==ids[j]) return invalid;
	}
	const Mode* choice=nullptr;
	for (auto& m:modes)
		if (m.profile==d.profile && m.format==d.target(ids[0])->format
			&& (m.bit&d.limits.profiles)) choice=&m;
	if (!choice) return VA_STATUS_ERROR_UNSUPPORTED_PROFILE;
	if (d.hcp && (d.lastContext || n<3 || n>20 || ((width|height)&7))) return invalid;
	if (choice->bit==RENKU_AVC_HIGH_IP
		&& (n<2 || n>20 || width>1920 || height>1088 || ((width|height)&15))) return invalid;
	renku_vld_control q{};
	q.in.profile=choice->bit;
	q.in.width=width;
	q.in.height=height;
	q.in.address=uintptr_t(ids);
	q.in.count=n;
	q.in.bytes=n*sizeof(*ids);
	const unsigned ticket=d.next();
	if (!ticket || !d.call(RENKU_VLD_BIND,q)) return failed;
	d.mode=choice;
	// MediaSession assigns an increasing context on each successful
	// bind. Its AvcIdrQueue starts at sequence 1 in that new context.
	d.context=d.lastContext=q.out.context;
	d.serial=0;
	for (int i=0;i<n;++i) d.target(ids[i])->bound=true;
	*out=d.contextId=ticket;
	return VA_STATUS_SUCCESS;
}

VAStatus createBuffer(C c,VAContextID id,VABufferType type,unsigned size,unsigned n,
	void* data,VABufferID* out)
{
	auto& d=get(c);
	if (!d.context || d.contextId!=id || d.lost || !out || !size || !n || !data
		|| n>RENKU_VLD_MAX_BYTES/size) return invalid;
	const auto& m=*d.mode;
	if (n!=1 && !(m.codec==RENKU_N150_CODEC_AV1 && type==VASliceParameterBufferType
		&& n<=n150_tiles::maxTiles)) return invalid;
	if (!((type==VAPictureParameterBufferType && size==m.picture)
		|| (type==VAIQMatrixBufferType && ((m.codec==RENKU_N150_CODEC_H264
			&& size==sizeof(VAIQMatrixBufferH264)) || (m.codec==RENKU_N150_CODEC_HEVC
			&& size==sizeof(VAIQMatrixBufferHEVC))))
		|| (type==VASliceParameterBufferType && size==m.slice)
		|| type==VASliceDataBufferType)) return VA_STATUS_ERROR_UNSUPPORTED_BUFFERTYPE;
	size*=n;
	// FFmpeg 6.1 supplies the same AV1 tile-group bytes once per tile.
	// Keep distinct VA handles and share only byte-identical private
	// copies. Never retain a pointer into the caller's packet.
	const bool av1Data=m.codec==RENKU_N150_CODEC_AV1 && type==VASliceDataBufferType;
	Buffer* copy=av1Data ? d.buffer(d.lastAv1Data):nullptr;
	if (copy && (copy->bytes!=size || memcmp(copy->data,data,size))) copy=nullptr;
	if (!copy && size>RENKU_VLD_MAX_BYTES-d.bytes) return invalid;
	for (auto& b:d.buffers) if (!b.id) {
		const unsigned handle=d.next();
		if (!handle) return VA_STATUS_ERROR_ALLOCATION_FAILED;
		void* p=copy ? copy->data:malloc(size);
		if (!p) return VA_STATUS_ERROR_ALLOCATION_FAILED;
		if (copy) copy->shared=true;
		else {
			memcpy(p,data,size);
			d.bytes+=size;
		}
		b={handle,unsigned(type),size,p,false,copy!=nullptr};
		if (av1Data) d.lastAv1Data=handle;
		*out=handle;
		return VA_STATUS_SUCCESS;
	}
	return VA_STATUS_ERROR_MAX_NUM_EXCEEDED;
}

VAStatus render(C c,VAContextID id,VABufferID* ids,int n)
{
	auto& d=get(c);
	if (!d.active || d.contextId!=id || d.lost) return invalid;
	if (!ids || n<=0 || unsigned(n)>maxParts-d.count) { d.lose(); return invalid; }
	for (int i=0;i<n;++i) {
		auto* b=d.buffer(ids[i]);
		if (!b || b->queued) { d.lose(); return VA_STATUS_ERROR_INVALID_BUFFER; }
		b->queued=true;
		d.parts[d.count++]={uintptr_t(b->data),b->type,b->bytes};
	}
	return VA_STATUS_SUCCESS;
}

// A reference must resolve to an earlier submission in this fixed
// context. Presentation order can differ from decode order, so a valid
// reference need not have been read back or displayed. Device dependency
// tracking and validation of the kernel snapshot remain the owner's job.
struct References {
	VASurfaceID slots[16]{};
	VASurfaceID latest=0;
	uint64_t sources=0;
	bool include(const Driver& d,VASurfaceID id)
	{
		for (unsigned i=0;i<maxTargets;++i) {
			const auto& t=d.surfaces[i];
			if (t.id==id && t.bound && t.seq && t.seq<=d.serial) {
				const auto bit=uint64_t(1)<<i;
				if (d.hcp && (!t.visible || d.serial-t.seq>1 || (sources&bit))) return false;
				if (d.mode->bit==RENKU_AVC_HIGH_IP && (!t.visible || t.seq!=d.serial))
					return false;
				if (t.seq==d.serial) latest=id;
				sources|=bit;
				return true;
			}
		}
		return false;
	}
	bool slice(unsigned codec,const void* bytes,bool ip) const
	{
		if (codec==RENKU_N150_CODEC_H264) {
			VASliceParameterBufferH264 s;
			memcpy(&s,bytes,sizeof(s));
			if (s.slice_type>9) return false;
			const unsigned kind=s.slice_type%5; // P, B, I, SP, SI
			if (ip && ((s.slice_type!=0 && s.slice_type!=2) || (kind==2)!=(sources==0)
				|| (kind==0 && s.num_ref_idx_l0_active_minus1))) return false;
			if (kind==2 || kind==4) return true;
			const auto list=[&](const VAPictureH264* refs,unsigned last) {
				if (last>=32) return false;
				for (unsigned i=0;i<=last;++i) {
					const auto& ref=refs[i];
					if (!ref.picture_id || (ref.flags&VA_PICTURE_H264_INVALID)) return false;
					bool found=false;
					for (auto slot:slots) if (slot==ref.picture_id) found=true;
					if (!found) return false;
				}
				return true;
			};
			return list(s.RefPicList0,s.num_ref_idx_l0_active_minus1)
				&& (kind!=1 || list(s.RefPicList1,s.num_ref_idx_l1_active_minus1));
		}
		if (codec==RENKU_N150_CODEC_HEVC) {
			VASliceParameterBufferHEVC s;
			memcpy(&s,bytes,sizeof(s));
			const auto kind=s.LongSliceFlags.fields.slice_type; // B, P, I
			if (ip && ((kind!=1 && kind!=2) || !s.LongSliceFlags.fields.LastSliceOfPic
				|| s.LongSliceFlags.fields.dependent_slice_segment_flag
				|| s.num_ref_idx_l0_active_minus1 || s.num_ref_idx_l1_active_minus1
				|| (kind==2)!=(sources==0)
				|| (kind==1 && (!latest || s.RefPicList[0][0]>=15
					|| slots[s.RefPicList[0][0]]!=latest)))) return false;
			if (kind==2) return true;
			const auto list=[&](unsigned which,unsigned last) {
				if (last>=15) return false;
				for (unsigned i=0;i<=last;++i) {
					const auto index=s.RefPicList[which][i];
					if (index>=15 || !slots[index]) return false;
				}
				return true;
			};
			return kind<2 && list(0,s.num_ref_idx_l0_active_minus1)
				&& (kind!=0 || list(1,s.num_ref_idx_l1_active_minus1));
		}
		return true;
	}
};

// Restrict this transport to one fixed-size progressive decode target.
// The kernel must repeat this check on its own copy and validate references.
bool picture(const Driver& d,unsigned id,const void* bytes,const Target& t,References& refs)
{
	switch (d.mode->codec) {
		case RENKU_N150_CODEC_H264: {
			VAPictureParameterBufferH264 p;
			memcpy(&p,bytes,sizeof(p));
			unsigned refsUsed=0;
			for (unsigned i=0;i<16;++i) {
				const auto& r=p.ReferenceFrames[i];
				if (r.flags&VA_PICTURE_H264_INVALID) continue;
				if (d.mode->bit==RENKU_AVC_HIGH_IP && (++refsUsed>1
					|| (r.flags&VA_PICTURE_H264_LONG_TERM_REFERENCE))) return false;
				if (!refs.include(d,r.picture_id)) return false;
				refs.slots[i]=r.picture_id;
			}
			return p.CurrPic.picture_id==id && !p.pic_fields.bits.field_pic_flag
				&& (p.picture_width_in_mbs_minus1+1u)*16==t.width
				&& (p.picture_height_in_mbs_minus1+1u)*16==t.height;
		}
		case RENKU_N150_CODEC_HEVC: {
			VAPictureParameterBufferHEVC p;
			memcpy(&p,bytes,sizeof(p));
			const auto& b=p.pic_fields.bits;
			const auto& a=p.slice_parsing_fields.bits;
			const unsigned depth=d.mode->format==p10 ? 2:0;
			if (p.bit_depth_luma_minus8!=depth || p.bit_depth_chroma_minus8!=depth
				|| b.chroma_format_idc!=1) return false;
			if (d.hcp && (b.tiles_enabled_flag || b.entropy_coding_sync_enabled_flag
				|| b.weighted_pred_flag || b.weighted_bipred_flag || a.long_term_ref_pics_present_flag
				|| a.IdrPicFlag!=a.IntraPicFlag || a.IdrPicFlag!=a.RapPicFlag
				|| (!d.serial && !a.IdrPicFlag))) return false;
			unsigned refsUsed=0;
			for (unsigned i=0;i<15;++i) {
				const auto& r=p.ReferenceFrames[i];
				if (r.flags&VA_PICTURE_HEVC_INVALID) continue;
				if (d.hcp && (++refsUsed>2 || r.flags!=VA_PICTURE_HEVC_RPS_ST_CURR_BEFORE)) return false;
				if (!refs.include(d,r.picture_id)) return false;
				refs.slots[i]=r.picture_id;
			}
			// HevcHcp::retire clears its older slot on every IDR. Sequence
			// distance alone cannot disambiguate a reference across that cut.
			if (d.hcp && refsUsed!=(a.IdrPicFlag ? 0u:1u+unsigned(d.hcpHasOlderRef)))
				return false;
			return p.CurrPic.picture_id==id && p.pic_width_in_luma_samples==t.width
				&& p.pic_height_in_luma_samples==t.height;
		}
		case RENKU_N150_CODEC_VP9: {
			VADecPictureParameterBufferVP9 p;
			memcpy(&p,bytes,sizeof(p));
			const auto& b=p.pic_fields.bits;
			if (b.frame_type && !b.intra_only
				&& (!refs.include(d,p.reference_frames[b.last_ref_frame])
					|| !refs.include(d,p.reference_frames[b.golden_ref_frame])
					|| !refs.include(d,p.reference_frames[b.alt_ref_frame]))) return false;
			return p.frame_width==t.width && p.frame_height==t.height;
		}
		case RENKU_N150_CODEC_AV1: {
			VADecPictureParameterBufferAV1 p;
			memcpy(&p,bytes,sizeof(p));
			if (p.pic_info_fields.bits.frame_type&1) { // inter or switch
				if (p.primary_ref_frame>7) return false;
				for (auto index:p.ref_frame_idx)
					if (index>=8 || !refs.include(d,p.ref_frame_map[index])) return false;
			}
			return p.current_frame==id && !p.anchor_frames_list && !p.anchor_frames_num
				&& !p.film_grain_info.film_grain_info_fields.bits.apply_grain
				&& p.frame_width_minus1+1u==t.width && p.frame_height_minus1+1u==t.height;
		}
	}
	return false;
}

VAStatus submit(C c,VAContextID id)
{
	auto& d=get(c);
	if (!d.active || d.contextId!=id || d.lost) return invalid;
	const auto target=d.active;
	unsigned count=d.count;
	d.active=d.count=0;
	const auto* parts=d.parts;
	References refs;
	if (!count || parts[0].type!=VAPictureParameterBufferType || d.serial==UINT64_MAX
		|| !picture(d,target,reinterpret_cast<void*>(parts[0].address),*d.target(target),refs)) return invalid;
	const bool avcIp=d.mode->bit==RENKU_AVC_HIGH_IP;
	// AvcIdrQueue::stage expects an IQ matrix and at most 32 slices.
	if (avcIp && (count<4 || count>2+2*32 || parts[1].type!=VAIQMatrixBufferType)) return invalid;
	if (d.hcp && (count!=3 || parts[1].type!=VASliceParameterBufferType
		|| parts[2].type!=VASliceDataBufferType || parts[2].bytes>1024*1024)) return invalid;
	if (d.mode->codec==RENKU_N150_CODEC_AV1) {
		if (!d.av1.unpack(parts,count,d.mode->format==p10,count)) return invalid;
		parts=d.av1.parts;
	} else if (d.mode->codec==RENKU_N150_CODEC_VP9) {
		if (count!=3 || parts[1].type!=VASliceParameterBufferType
			|| parts[2].type!=VASliceDataBufferType) return invalid;
		VADecPictureParameterBufferVP9 p;
		VASliceParameterBufferVP9 slice;
		memcpy(&p,reinterpret_cast<const void*>(parts[0].address),sizeof(p));
		memcpy(&slice,reinterpret_cast<const void*>(parts[1].address),sizeof(slice));
		if (slice.slice_data_offset || slice.slice_data_size!=parts[2].bytes
			|| !n150_tiles::vp9Tiles(p,d.mode->format==p10,
				reinterpret_cast<const uint8_t*>(parts[2].address),slice.slice_data_size)) return invalid;
	}
	unsigned i=(count>1 && parts[1].type==VAIQMatrixBufferType) ? 2 : 1;
	if (count<=i || (count-i)%2) return invalid;
	for (;i<count;i+=2) {
		if (parts[i].type!=VASliceParameterBufferType || parts[i+1].type!=VASliceDataBufferType
			|| !refs.slice(d.mode->codec,reinterpret_cast<void*>(parts[i].address),
				d.hcp || d.mode->bit==RENKU_AVC_HIGH_IP))
			return invalid;
		// Common VA 1.22 slice prefix for AVC, HEVC, VP9 and AV1.
		uint32_t header[3];
		memcpy(header,reinterpret_cast<void*>(parts[i].address),sizeof(header));
		if (!header[0] || header[1]>=parts[i+1].bytes
			|| header[0]>parts[i+1].bytes-header[1] || header[2]!=VA_SLICE_DATA_FLAG_ALL) return invalid;
	}
	renku_vld_control q{};
	q.in.target=target;
	q.in.profile=d.mode->bit;
	q.in.address=uintptr_t(parts);
	q.in.count=count;
	// Independent groups can contain identical bytes. Bound the full
	// kernel snapshot separately from the private allocation budget.
	const unsigned budget=avcIp ? 1024*1024:RENKU_VLD_MAX_BYTES;
	for (i=0;i<count;++i) {
		if (parts[i].bytes>budget-q.in.bytes) return invalid;
		q.in.bytes+=parts[i].bytes;
	}
	q.in.sequence=++d.serial;
	if (!d.call(RENKU_VLD_SUBMIT,q)) return failed;
	if (d.hcp) d.hcpHasOlderRef=refs.sources!=0;
	auto* s=d.target(target);
	s->seq=d.serial;
	// Conservatively pin the entire submitted AVC/HEVC reference set,
	// including references used by another slice of this picture.
	s->sources=refs.sources;
	s->visible=false;
	return VA_STATUS_SUCCESS;
}

VAStatus makeImage(C c,VAImageFormat* fmt,int w,int h,VAImage* output)
{
	auto& d=get(c);
	if (!fmt || !output || d.pixels || !d.mode || !d.geometry(w,h)
		|| fmt->fourcc!=fourcc(d.mode->format) || d.lost) return invalid;
	const unsigned pitch=((w+1)&~1)*(d.mode->format==nv ? 1 : 2);
	const unsigned bytes=pitch*(h+(h+1)/2);
	const unsigned id=d.next();
	void* p=id ? malloc(bytes) : nullptr;
	if (!p) return VA_STATUS_ERROR_ALLOCATION_FAILED;
	d.pixels=p;
	d.image={};
	d.image.image_id=d.image.buf=id;
	d.image.width=w;
	d.image.height=h;
	d.image.format=*fmt;
	d.image.data_size=bytes;
	d.image.num_planes=2;
	d.image.pitches[0]=d.image.pitches[1]=pitch;
	d.image.offsets[1]=pitch*h;
	*output=d.image;
	return VA_STATUS_SUCCESS;
}

VAStatus readImage(C c,VASurfaceID target,int x,int y,unsigned w,unsigned h,VAImageID image)
{
	auto& d=get(c);
	auto* s=d.target(target);
	if (!d.mapped) d.valid=false;
	if (d.lost || !d.pixels || d.mapped || !s || !s->bound || !s->visible || d.active==target
		|| (d.hcp && s->seq!=d.serial) || x || y || d.image.image_id!=image || w!=s->width || h!=s->height
		|| d.image.width!=w || d.image.height!=h) return invalid;
	const auto rc=d.retireTiles();
	if (rc!=VA_STATUS_SUCCESS) return rc;
	renku_vld_control q{};
	q.in.target=target;
	q.in.sequence=s->seq;
	q.in.address=uintptr_t(d.pixels);
	q.in.bytes=d.image.data_size;
	d.valid=d.call(RENKU_VLD_READ,q);
	return d.valid ? VA_STATUS_SUCCESS : failed;
}

template<class... Args> VAStatus unsupported(Args...) { return VA_STATUS_ERROR_UNIMPLEMENTED; }

void install(VADriverVTable& v)
{
	v.vaTerminate=[](C c) {
		auto& d=get(c);
		const bool ok=d.unbind();
		for (auto& b:d.buffers) if (b.id) d.release(b);
		free(d.pixels);
		delete &d;
		c->pDriverData=nullptr;
		return ok ? VA_STATUS_SUCCESS : failed;
	};
	v.vaQueryConfigProfiles=[](C c,VAProfile* list,int* n) {
		if (!list || !n) return invalid;
		*n=0;
		for (auto& m:modes) if ((get(c).limits.profiles&m.bit)
			&& (!*n || list[*n-1]!=m.profile)) list[(*n)++]=m.profile;
		return VA_STATUS_SUCCESS;
	};
	v.vaQueryConfigEntrypoints=[](C c,VAProfile p,VAEntrypoint* list,int* n) {
		if (!list || !n || p==VAProfileNone || !get(c).formats(p)) return invalid;
		*n=1;
		*list=VAEntrypointVLD;
		return VA_STATUS_SUCCESS;
	};
	v.vaGetConfigAttributes=[](C c,VAProfile p,VAEntrypoint e,VAConfigAttrib* a,int n) {
		if (!a || n<=0 || p==VAProfileNone || e!=VAEntrypointVLD || !get(c).formats(p)) return invalid;
		for (int i=0;i<n;++i)
			a[i].value=a[i].type==VAConfigAttribRTFormat ? get(c).formats(p) : VA_ATTRIB_NOT_SUPPORTED;
		return VA_STATUS_SUCCESS;
	};
	v.vaCreateConfig=[](C c,VAProfile p,VAEntrypoint e,VAConfigAttrib* a,int n,VAConfigID* out) {
		auto& d=get(c);
		const unsigned formats=d.formats(p);
		if (d.lost || d.config || !out || p==VAProfileNone || !formats || e!=VAEntrypointVLD
			|| (n && (n!=1 || !a || a->type!=VAConfigAttribRTFormat
				|| !a->value || (a->value&~formats)))) return invalid;
		d.profile=p;
		d.format=n ? a->value : formats;
		*out=d.config=d.next();
		return *out ? VA_STATUS_SUCCESS : failed;
	};
	v.vaQueryConfigAttributes=[](C c,VAConfigID id,VAProfile* p,VAEntrypoint* e,VAConfigAttrib* a,int* n) {
		auto& d=get(c);
		if (!id || id!=d.config || !p || !e || !a || !n) return invalid;
		*p=d.profile;
		*e=VAEntrypointVLD;
		*n=1;
		*a={VAConfigAttribRTFormat,d.format};
		return VA_STATUS_SUCCESS;
	};
	v.vaDestroyConfig=[](C c,VAConfigID id) {
		auto& d=get(c);
		if (!id || d.config!=id || d.context) return invalid;
		d.config=0;
		return VA_STATUS_SUCCESS;
	};
	v.vaQuerySurfaceAttributes=[](C c,VAConfigID id,VASurfaceAttrib* a,unsigned* n) {
		auto& d=get(c);
		if (!id || id!=d.config || !n) return invalid;
		unsigned count=5+!!(d.format&nv)+!!(d.format&p10);
		if (!a) { *n=count; return VA_STATUS_SUCCESS; }
		if (*n<count) { *n=count; return VA_STATUS_ERROR_MAX_NUM_EXCEEDED; }
		*n=0;
		auto put=[&](VASurfaceAttribType type,int value,bool set=false) {
			auto& x=a[(*n)++];
			x={};
			x.type=type;
			x.flags=VA_SURFACE_ATTRIB_GETTABLE|(set ? VA_SURFACE_ATTRIB_SETTABLE : 0);
			x.value.type=VAGenericValueTypeInteger;
			x.value.value.i=value;
		};
		if (d.format&nv) put(VASurfaceAttribPixelFormat,VA_FOURCC_NV12,true);
		if (d.format&p10) put(VASurfaceAttribPixelFormat,VA_FOURCC_P010,true);
		put(VASurfaceAttribMemoryType,VA_SURFACE_ATTRIB_MEM_TYPE_VA,true);
		put(VASurfaceAttribMinWidth,16);
		put(VASurfaceAttribMinHeight,16);
		put(VASurfaceAttribMaxWidth,d.limits.max_width);
		put(VASurfaceAttribMaxHeight,d.limits.max_height);
		return VA_STATUS_SUCCESS;
	};
	v.vaCreateSurfaces=[](C c,int w,int h,int fmt,int n,VASurfaceID* ids) {
		return createSurfaces(c,fmt,w,h,ids,n,nullptr,0);
	};
	v.vaCreateSurfaces2=createSurfaces;
	v.vaDestroySurfaces=[](C c,VASurfaceID* ids,int n) {
		auto& d=get(c);
		if (!ids || n<=0 || unsigned(n)>maxTargets) return invalid;
		for (int i=0;i<n;++i) {
			if (!d.target(ids[i]) || d.target(ids[i])->bound) return invalid;
			for (int j=0;j<i;++j) if (ids[j]==ids[i]) return invalid;
		}
		for (int i=0;i<n;++i) *d.target(ids[i])={};
		return VA_STATUS_SUCCESS;
	};
	v.vaCreateContext=bind;
	v.vaDestroyContext=[](C c,VAContextID id) {
		auto& d=get(c);
		if (!d.context || d.contextId!=id || d.pixels || d.bytes) return invalid;
		return d.unbind(true) ? VA_STATUS_SUCCESS : failed;
	};
	v.vaCreateBuffer=createBuffer;
	v.vaDestroyBuffer=[](C c,VABufferID id) {
		auto& d=get(c);
		auto* b=d.buffer(id);
		if (!b || (d.active && b->queued)) return invalid;
		d.release(*b);
		return VA_STATUS_SUCCESS;
	};
	v.vaBeginPicture=[](C c,VAContextID id,VASurfaceID target) {
		auto& d=get(c);
		auto* s=d.target(target);
		if (d.lost || !d.context || d.contextId!=id || d.active || !s || !s->bound) return invalid;
		const auto rc=d.retireTiles();
		if (rc!=VA_STATUS_SUCCESS) return rc;
		// The HCP ring exposes only the latest retired output. Do not
		// replace it while the client owes a WAIT on another VA target.
		if (d.hcp) for (const auto& pending:d.surfaces)
			if (pending.seq && !pending.visible) return VA_STATUS_ERROR_SURFACE_BUSY;
		// MediaSession has one private AVC job across the whole pool.
		// Reusing the same destination or choosing another cannot bypass
		// the pending job. Wait once before changing any target. FFmpeg
		// treats a rejected SUBMIT as fatal, and an ambiguous acknowledgement
		// must never be replayed. Keep the general-mode zero-time poll below.
		if (d.mode->bit==RENKU_AVC_HIGH_IP) for (const auto& pending:d.surfaces) {
			if (!pending.seq || pending.visible) continue;
			const auto status=d.wait(pending.id,250000000);
			if (status!=VA_STATUS_SUCCESS) return status;
		}
		if (s->seq && !s->visible) {
			const auto status=d.wait(target,0);
			if (status!=VA_STATUS_SUCCESS) return status;
		}
		// Visibility of this target retires its producer, not subsequent
		// P/B pictures still reading it. Poll only those consumers. A
		// timeout leaves the old image, sequence and all pending pins intact.
		const auto bit=uint64_t(1)<<(s-d.surfaces);
		for (const auto& consumer:d.surfaces) {
			if (!(consumer.sources&bit)) continue;
			const auto status=d.wait(consumer.id,0);
			if (status!=VA_STATUS_SUCCESS) return status;
		}
		s->seq=0;
		s->visible=false;
		d.active=target;
		return VA_STATUS_SUCCESS;
	};
	v.vaRenderPicture=render;
	v.vaEndPicture=submit;
	v.vaSyncSurface2=[](C c,VASurfaceID id,uint64_t timeout) { return get(c).wait(id,timeout); };
	v.vaSyncSurface=[](C c,VASurfaceID id) { return get(c).wait(id,VA_TIMEOUT_INFINITE); };
	v.vaQuerySurfaceStatus=[](C c,VASurfaceID id,VASurfaceStatus* status) {
		if (!status) return invalid;
		auto result=get(c).wait(id,0);
		if (result!=VA_STATUS_SUCCESS && result!=VA_STATUS_ERROR_TIMEDOUT) return result;
		*status=result==VA_STATUS_SUCCESS ? VASurfaceReady : VASurfaceRendering;
		return VA_STATUS_SUCCESS;
	};
	v.vaQueryImageFormats=[](C c,VAImageFormat* list,int* n) {
		if (!list || !n) return invalid;
		*n=0;
		constexpr unsigned formats[]={nv,p10};
		for (unsigned format:formats) {
			if (!(get(c).formats(VAProfileNone)&format)) continue;
			auto& x=list[(*n)++];
			x={};
			x.fourcc=fourcc(format);
			x.byte_order=VA_LSB_FIRST;
			x.bits_per_pixel=format==nv ? 12 : 24;
		}
		return VA_STATUS_SUCCESS;
	};
	v.vaCreateImage=makeImage;
	v.vaGetImage=readImage;
	v.vaMapBuffer=[](C c,VABufferID id,void** data) {
		auto& d=get(c);
		if (!data || d.lost || !d.valid || d.mapped || !d.pixels || d.image.buf!=id) return invalid;
		*data=d.pixels;
		d.mapped=true;
		return VA_STATUS_SUCCESS;
	};
	v.vaUnmapBuffer=[](C c,VABufferID id) {
		auto& d=get(c);
		if (!d.mapped || d.image.buf!=id) return invalid;
		d.mapped=false;
		return VA_STATUS_SUCCESS;
	};
	v.vaDestroyImage=[](C c,VAImageID id) {
		auto& d=get(c);
		if (!d.pixels || d.mapped || d.image.image_id!=id) return invalid;
		free(d.pixels);
		d.pixels=nullptr;
		d.valid=false;
		return VA_STATUS_SUCCESS;
	};
	v.vaBufferSetNumElements=unsupported;
	v.vaDeriveImage=unsupported;
	v.vaSetImagePalette=unsupported;
	v.vaPutImage=unsupported;
	v.vaPutSurface=unsupported;
	v.vaQuerySubpictureFormats=unsupported;
	v.vaCreateSubpicture=unsupported;
	v.vaDestroySubpicture=unsupported;
	v.vaSetSubpictureImage=unsupported;
	v.vaSetSubpictureChromakey=unsupported;
	v.vaSetSubpictureGlobalAlpha=unsupported;
	v.vaAssociateSubpicture=unsupported;
	v.vaDeassociateSubpicture=unsupported;
	v.vaQueryDisplayAttributes=unsupported;
	v.vaGetDisplayAttributes=unsupported;
	v.vaSetDisplayAttributes=unsupported;
}
}

extern "C" VAStatus __vaDriverInit_1_22(VADriverContextP ctx)
{
	if (!ctx || !ctx->vtable || ctx->pDriverData || !ctx->native_dpy
		|| ctx->display_type!=VA_DISPLAY_RENKU_N150) return VA_STATUS_ERROR_INVALID_DISPLAY;
	const auto& t=*static_cast<renku_va_transport*>(ctx->native_dpy);
	renku_n150_media_caps caps{};
	caps.version=RENKU_N150_MEDIA_VERSION;
	caps.size=sizeof(caps);
	if (t.fd<0 || ioctl(t.fd,RENKU_N150_MEDIA_QUERY,&caps,sizeof(caps))!=0
		|| memcmp(&caps,&t.caps,sizeof(caps)) || caps.version!=RENKU_N150_MEDIA_VERSION
		|| caps.size!=sizeof(caps) || caps.pci_identity!=0x46d48086
		|| caps.pci_subsystem!=0x80391e50 || caps.revision || caps.reserved
		|| caps.capabilities!=(RENKU_N150_MEDIA_CONTEXTS|RENKU_N150_MEDIA_GPU_VM
			|RENKU_N150_MEDIA_RETIREMENT|RENKU_N150_MEDIA_DECODE) || !caps.codecs)
		return VA_STATUS_ERROR_INVALID_DISPLAY;
	auto* d=new(std::nothrow) Driver{};
	if (!d) return VA_STATUS_ERROR_ALLOCATION_FAILED;
	d->fd=t.fd;
	renku_vld_control q{};
	const bool ok=d->call(RENKU_VLD_LIMITS,q);
	d->limits=q.out;
	const bool ip=caps.codecs==RENKU_N150_CODEC_AVC_IP_ONLY;
	d->hcp=caps.codecs==RENKU_N150_CODEC_HCP_IP_ONLY;
	unsigned codecs=0,profiles=0;
	// Only the explicitly scoped IP frontend may negotiate the private
	// profile. Keep the original wire bit all the way through SUBMIT.
	if (ip) {
		profiles=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
		codecs=RENKU_N150_CODEC_AVC_IP_ONLY;
		if (d->limits.max_width>1920) d->limits.max_width=1920;
		if (d->limits.max_height>1088) d->limits.max_height=1088;
	} else if (d->hcp) {
		profiles=q.out.profiles&(RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10);
		if (profiles && q.out.max_width<=3840 && q.out.max_height<=2160
			&& !((q.out.max_width|q.out.max_height)&7)) codecs=RENKU_N150_CODEC_HCP_IP_ONLY;
	} else for (auto& m:modes) if (m.bit!=RENKU_AVC_HIGH_IP && (m.bit&q.out.profiles)) {
		codecs|=m.codec;
		profiles|=m.bit;
	}
	if (!ok || codecs!=caps.codecs || profiles!=q.out.profiles
		|| !d->geometry(16,16) || q.out.max_width>8192 || q.out.max_height>8192) {
		delete d;
		return VA_STATUS_ERROR_INVALID_DISPLAY;
	}
	ctx->pDriverData=d;
	ctx->str_vendor=d->hcp ? "RenkuOS N150 HCP Main/Main10 IP subset"
		:ip ? "RenkuOS N150 AVC High IP subset":"RenkuOS N150 native VLD";
	ctx->max_profiles=8;
	ctx->max_entrypoints=ctx->max_attributes=ctx->max_subpic_formats=1;
	ctx->max_image_formats=2;
	install(*ctx->vtable);
	return VA_STATUS_SUCCESS;
}
