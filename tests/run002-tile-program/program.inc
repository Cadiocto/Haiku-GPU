// SPDX-License-Identifier: MIT
#include "Gen12TileProgram.h"
#include "commands.inc"
namespace program {
static unsigned checked,negative,bsdBytes;
static void segments(Picture p)
{
	Gen12TilePicture out;
	auto& s=p.seg_info;
	s={};
	auto& flags=s.segment_info_fields.bits;
	flags.enabled=flags.update_map=flags.update_data=1;
	p.qmatrix_fields.bits.using_qmatrix=1;
	p.qmatrix_fields.bits.qm_y=5;
	p.qmatrix_fields.bits.qm_u=8;
	p.qmatrix_fields.bits.qm_v=13;
	p.base_qindex=57;
	p.y_dc_delta_q=p.u_dc_delta_q=p.u_ac_delta_q=p.v_dc_delta_q=p.v_ac_delta_q=0;
	s.feature_mask[5]=255;
	int16_t features[]={-255,-63,63,-7,11,7,1,1};
	memcpy(s.feature_data[5],features,sizeof(features));
	assert(out.avp(p) && out.segmentCount==8);
	oracle::segments(out,p);
	assert((out.picture[4]&0x207f)==0x205b);
	flags.temporal_update=1;
	assert(!out.avp(p) && !out.pictureWords && !out.segmentCount);
	flags.temporal_update=0;
	for (unsigned i=0;i<8;++i) {
		s.feature_data[5][i]=i==0 ? -256:i<5 ? 64:i==5 ? -1:2;
		assert(!out.avp(p));
		s.feature_data[5][i]=features[i];
	}
}
static void inspectFrame(const renku_vld_request& request)
{
	auto& driver=*TransportDriver::endpoint;
	const auto t=entropy::ticket(request);
	static Av1Cdf cdf(t.owner,t.context,t.epoch,ten,entropy::defaults);
	static Vp9Probabilities probs(t.owner,t.context,t.epoch,ten,entropy::defaults);
	uint32_t ids[64]{};
	for (unsigned i=0;i<driver.allocated;++i) ids[i]=driver.targets[i].id;
	static Gen12TileProgram build(t.owner,t.context,t.epoch,request.profile,w,h,ids,driver.allocated,
		av1 ? &cdf:nullptr,av1 ? nullptr:&probs);
	alignas(4096) static uint8_t input[1024*1024+4096];
	static FILE* reference=fopen("reference.bin","rb");
	assert(reference);
	uint32_t meta[8];
	assert(fread(meta,sizeof(meta),1,reference)==1);
	const unsigned bytes=meta[0],start=meta[1],firstPartition=meta[2];
	assert(bytes && bytes<sizeof(input));
	std::vector<uint8_t> expected(bytes);
	assert(fread(expected.data(),1,bytes,reference)==bytes);
	auto* part=reinterpret_cast<renku_vld_part*>(request.address);
	unsigned fault=UINT32_MAX,calls=0,overwritten=0;
	bool checkPayload=false;
	auto copy=[&](void* dst,uint64_t src,unsigned n) {
		if (checkPayload && uintptr_t(dst)-uintptr_t(input)<sizeof(input)) {
			assert(dst==input+overwritten && n && n<=bytes-overwritten);
			for (unsigned i=0;i<n;++i) assert(input[overwritten+i]==0xcd);
			overwritten+=n;
		}
		memcpy(dst,reinterpret_cast<const void*>(src),n);
		return ++calls!=fault;
	};
	const unsigned capacity=Gen12TilePackets::allocation(bytes);
	assert(capacity<=sizeof(input));
	// Separate binding, same captured bytes. A failed, idle completion
	// cannot establish any subsequent inter-frame reference.
	static Av1Cdf lostCdf(t.owner,t.context,t.epoch,ten,entropy::defaults);
	static Vp9Probabilities lostProbs(t.owner,t.context,t.epoch,ten,entropy::defaults);
	static Gen12TileProgram lost(t.owner,t.context,t.epoch,request.profile,w,h,ids,driver.allocated,
		av1 ? &lostCdf:nullptr,av1 ? nullptr:&lostProbs);
	if (!submits) {
		assert(lost.stage(t,request,input,capacity,copy));
		assert(!lost.retire(t,false,false,Av1Cdf::noUpdate,nullptr,nullptr));
		assert(lost.plan() && !memcmp(input,expected.data(),bytes));
		assert(lost.retire(t,true,false,Av1Cdf::noUpdate,nullptr,nullptr));
		assert(!lost.input() && !lost.plan());
	} else if (submits==1) {
		assert(!lost.stage(t,request,input,capacity,copy));
		assert(!lost.input() && !lost.plan());
	}
	auto reject=[&](DecodeTicket ticket,renku_vld_request q,unsigned cap) {
		calls=0;
		assert(!build.stage(ticket,q,input,cap,copy) && !build.input() && !build.plan());
		++negative;
	};
	assert(submits==checked);
	auto stale=t;
	--stale.epoch;
	reject(stale,request,capacity);
	reject(t,request,capacity-1);
	auto q=request;
	++q.bytes;
	reject(t,q,sizeof(input));
	q=request;
	q.address=UINT64_MAX-8;
	reject(t,q,capacity);
	q=request;
	q.profile=RENKU_AVC_HIGH;
	reject(t,q,capacity);
	for (fault=1;fault<=2*request.count;++fault) {
		memset(input,0xcd,capacity);
		reject(t,request,capacity);
		assert(calls==fault);
		for (unsigned i=0;i<capacity;++i) assert(!input[i]);
	}
	fault=UINT32_MAX;
	const auto old=part[2];
	part[2].address=(UINT64_C(1)<<47)-1;
	reject(t,request,capacity);
	part[2]=old;
	part[2].type=VAPictureParameterBufferType;
	reject(t,request,capacity);
	part[2]=old;
	Picture av{};
	VADecPictureParameterBufferVP9 vp{};
	const auto picture=part[0].address;
	if (av1) {
		memcpy(&av,reinterpret_cast<const void*>(picture),sizeof(av));
		Picture bad=av;
		part[0].address=uintptr_t(&bad);
		bad.anchor_frames_list=reinterpret_cast<VASurfaceID*>(uintptr_t(1024));
		reject(t,request,capacity);
		bad=av;
		bad.current_frame=VA_INVALID_ID;
		reject(t,request,capacity);
		bad=av;
		bad.frame_width_minus1+=8;
		reject(t,request,capacity);
		if (submits) {
			bad=av;
			bad.ref_frame_idx[6]=8;
			reject(t,request,capacity);
			bad=av;
			bad.ref_frame_map[bad.ref_frame_idx[2]]=t.target;
			reject(t,request,capacity);
		} else segments(av);
	} else {
		memcpy(&vp,reinterpret_cast<const void*>(picture),sizeof(vp));
		auto* raw=reinterpret_cast<uint8_t*>(old.address);
		raw[0]^=8;
		reject(t,request,capacity);
		raw[0]^=8;
		if (!submits) {
			raw[5]^=1;
			reject(t,request,capacity);
			raw[5]^=1;
		}
		const auto end=vp.frame_header_length_in_bytes;
		// An odd trailing byte leaves only the zero-padding case.
		const auto tail=raw[end-1];
		raw[end-1]=(vp.first_partition_size&255)==255 ? 1:255;
		reject(t,request,capacity);
		raw[end-1]=tail;
		auto bad=vp;
		part[0].address=uintptr_t(&bad);
		bad.frame_height-=8;
		reject(t,request,capacity);
		if (submits) {
			bad=vp;
			bad.reference_frames[vp.pic_fields.bits.last_ref_frame]=t.target;
			reject(t,request,capacity);
			bad=vp;
			bad.reference_frames[vp.pic_fields.bits.golden_ref_frame]=VA_INVALID_ID;
			reject(t,request,capacity);
		}
	}
	part[0].address=picture;
	calls=0;
	memset(input,0xcd,capacity);
	checkPayload=true;
	assert(build.stage(t,request,input,capacity,copy) && calls==2*request.count);
	assert(overwritten==bytes);
	checkPayload=false;
	assert(build.plan() && build.input()==input);
	assert(!build.stage(t,request,input,capacity,copy));
	const auto& out=*build.plan();
	assert(out.packed==bytes && out.mapped==capacity && !memcmp(input,expected.data(),bytes));
	for (unsigned i=bytes;i<capacity;++i) assert(!input[i]);
	// The caller can reuse VA memory immediately after the synchronous
	// snapshot. Neither a changed compressed byte nor a moved descriptor
	// is allowed to affect the private indirect data or command words.
	auto* src=reinterpret_cast<uint8_t*>(old.address);
	src[0]^=1;
	part[2].address=0;
	assert(!memcmp(build.input(),expected.data(),bytes));
	part[2]=old;
	src[0]^=1;
	oracle::common(out);
	unsigned update=Av1Cdf::noUpdate;
	Av1Table avOut{},*avResult=nullptr;
	Vp9Table vpOut{},*vpResult=nullptr;
	if (av1) {
		assert(meta[3]==groupSize && !start && !firstPartition);
		oracle::avp(out,av);
		const auto before=comparisons;
		unsigned cursor=0;
		for (unsigned i=0;i<4;++i) {
			const auto* cmd=out.tiles.words+9*i;
			checkAv1Words(av,original,cmd,i,cursor);
			assert(cmd[7]==meta[4+i] && cmd[8]==cursor);
			assert(!memcmp(input+cmd[8],expected.data()+cursor,cmd[7]));
			cursor+=meta[4+i];
		}
		assert(cursor==bytes);
		oracle::words+=comparisons-before;
		comparisons=before;
		filters::check(out.tiles.filter,av,false);
		assert(cdf.input());
		update=cdf.updateTile();
		if (update!=Av1Cdf::noUpdate) {
			avOut=*cdf.input();
			avOut.entries[13]^=t.sequence;
			avResult=&avOut;
		}
		assert(!build.retire(t,true,true,update^1,avResult,nullptr));
	} else {
		oracle::vp9(out,vp,start,firstPartition);
		auto* s=reinterpret_cast<const VASliceParameterBufferVP9*>(part[1].address);
		filters::check(out.tiles.filter,*s,vp.pic_fields.bits.segmentation_enabled ? 8:1,false);
		assert(probs.input());
		if (vp.pic_fields.bits.refresh_frame_context) {
			vpOut=*probs.input();
			vpOut.bytes[14]^=t.sequence;
			vpResult=&vpOut;
		}
		assert(!build.retire(t,true,true,update,&avOut,vpResult));
		assert(start+firstPartition+12+meta[4]+meta[5]+meta[6]+meta[7]==bytes);
	}
	bsdBytes+=bytes-start;
	assert(!build.retire(stale,true,true,update,avResult,vpResult));
	assert(!build.retire(t,false,true,update,avResult,vpResult) && build.plan());
	assert(build.retire(t,true,true,update,avResult,vpResult));
	assert(!build.retire(t,true,true,update,avResult,vpResult) && !build.plan() && !build.input());
	for (unsigned i=0;i<capacity;++i) assert(!input[i]);
	reject(t,request,capacity);
	if (++checked==6) {
		assert(fgetc(reference)==EOF && !fclose(reference));
		printf("PASS private %s %u-bit group=%u frames=%u BSD_bytes=%u intel_words=%u rejected=%u entropy_writeback=MODEL VCS=NOT_RUN\n",
			av1 ? "av1":"vp9",ten ? 10:8,meta[3],checked,bsdBytes,oracle::words,negative);
	}
	inspect(request);
}
}
