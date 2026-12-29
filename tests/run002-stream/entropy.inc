// SPDX-License-Identifier: MIT
// Real VA descriptors, modelled backward-adaptation writes. The tests
// deliberately use distinguishable bytes instead of claiming HW output.
#include "Gen12Entropy.h"
#ifdef RUN002_MESA_TABLES
void setupDefaults(Gen12Defaults&);
#endif
namespace entropy {
static Gen12Defaults defaults;
static unsigned starts,carried,writes;
static void init()
{
#ifdef RUN002_MESA_TABLES
	setupDefaults(defaults);
#else
	for (unsigned i=0;i<4;++i) memset(&defaults.cdf[i],i+1,sizeof(Av1Table));
	memset(&defaults.inter,1,sizeof(Vp9Table));
	defaults.key=defaults.inter;
	memset(defaults.key.bytes+Vp9Table::inter,2,Vp9Table::seg-Vp9Table::inter);
	memset(defaults.inter.bytes+Vp9Table::seg,255,10);
	memset(defaults.key.bytes+Vp9Table::seg,255,10);
	printf("ANV tables not supplied, synthetic context fixtures only\n");
#endif
}
static constexpr uint64_t epoch=UINT64_C(0x600000002);
static DecodeTicket ticket(const renku_vld_request& r)
{
	return {r.owner,r.context,epoch,r.sequence,r.target};
}
static void av1Controls(Picture p,const Tile* t,unsigned bytes)
{
	static Av1Cdf c(7,8,epoch,ten,defaults);
	Gen12TileBatch b{};
	DecodeTicket x{7,8,epoch,0,1};
	p.current_frame=x.target;
	p.primary_ref_frame=7;
	p.pic_info_fields.bits.disable_cdf_update=1;
	p.pic_info_fields.bits.disable_frame_end_update_cdf=1;
	const unsigned q[]={20,21,60,61,120,121};
	const unsigned index[]={0,1,1,2,2,3};
	for (unsigned i=0;i<6;++i) {
		++x.sequence;
		p.base_qindex=q[i];
		assert(b.avp(p,ten,t,4,bytes));
		assert(c.begin(x,p,0,b) && !memcmp(c.input(),&defaults.cdf[index[i]],sizeof(Av1Table)));
		assert(c.updateTile()==Av1Cdf::noUpdate && c.retire(x,true,true,c.updateTile(),nullptr));
	}
	// The first inter inherits its primary CDF unchanged, then the
	// original primary's surface is recycled. The next frame must still
	// read the private inherited copy from target 2.
	p.pic_info_fields.bits.frame_type=1;
	p.pic_info_fields.bits.error_resilient_mode=0;
	p.primary_ref_frame=0;
	p.ref_frame_idx[0]=6;
	p.ref_frame_map[6]=1;
	p.base_qindex=0;
	p.current_frame=x.target=2;
	++x.sequence;
	assert(!c.begin(x,p,5,b) && c.begin(x,p,6,b));
	assert(c.retire(x,true,true,Av1Cdf::noUpdate,nullptr));
	p.current_frame=x.target=1;
	p.primary_ref_frame=7;
	++x.sequence;
	assert(c.begin(x,p,0,b) && c.retire(x,true,true,Av1Cdf::noUpdate,nullptr));
	p.current_frame=x.target=3;
	++x.sequence;
	p.primary_ref_frame=0;
	p.ref_frame_map[6]=2;
	assert(c.begin(x,p,7,b) && !memcmp(c.input(),&defaults.cdf[3],sizeof(Av1Table)));
	assert(c.retire(x,true,false,Av1Cdf::noUpdate,nullptr));
	++x.sequence;
	assert(!c.begin(x,p,7,b));
}
static void avp(const renku_vld_request& r,const Picture& p,const Tile* tiles,
	unsigned bytes,Gen12TileBatch& b)
{
	const auto x=ticket(r);
	static Av1Cdf c(x.owner,x.context,epoch,ten,defaults);
	static Av1Table expected[6];
	static uint32_t ids[6];
	if (!starts) av1Controls(p,tiles,bytes);
	uint64_t seq=0;
	const unsigned q=p.base_qindex;
	const Av1Table* source=&defaults.cdf[(q>20)+(q>60)+(q>120)];
	if (p.primary_ref_frame!=7) {
		const auto id=p.ref_frame_map[p.ref_frame_idx[p.primary_ref_frame]];
		for (unsigned i=0;i<starts;++i) if (ids[i]==id) seq=i+1;
		assert(seq);
		source=&expected[seq-1];
		++carried;
	}
	assert(!c.begin(x,p,seq+1,b));
	auto stale=x;
	--stale.epoch;
	assert(!c.begin(stale,p,seq,b));
	b.words[4]^=1u<<31;
	assert(!c.begin(x,p,seq,b));
	b.words[4]^=1u<<31;
	assert(c.begin(x,p,seq,b) && !c.begin(x,p,seq,b));
	assert(c.input() && !memcmp(c.input(),source,sizeof(*source)));
	const unsigned update=p.pic_info_fields.bits.disable_frame_end_update_cdf
		? Av1Cdf::noUpdate:p.context_update_tile_id;
	assert(update==c.updateTile() && starts<6);
	ids[starts]=x.target;
	auto& after=expected[starts++];
	after=*source;
	if (update!=Av1Cdf::noUpdate) {
		after.entries[17]^=x.sequence;
		++writes;
	}
	const Av1Table* result=update==Av1Cdf::noUpdate ? nullptr:&after;
	assert(!c.retire(stale,true,true,update,result));
	assert(!c.retire(x,false,true,update,result));
	assert(!c.retire(x,true,true,update^1,result));
	assert(c.retire(x,true,true,update,result) && !c.input());
	assert(!c.retire(x,true,true,update,result));
}
static void vp9Controls(VADecPictureParameterBufferVP9 p,VASliceParameterBufferVP9 s,
	unsigned size,const uint8_t* frame)
{
	static Vp9Probabilities c(7,8,epoch,ten,defaults);
	Gen12TileBatch b{};
	DecodeTicket x{7,8,epoch,1,1};
	auto& f=p.pic_fields.bits;
	f.segmentation_enabled=f.segmentation_update_map=f.segmentation_temporal_update=0;
	f.error_resilient_mode=0;
	f.refresh_frame_context=1;
	assert(b.hcp(p,ten,size,s,frame) && c.begin(x,p,b));
	Vp9Table tmp=*c.input();
	tmp.bytes[0]=42;
	tmp.bytes[1667]=97;
	assert(c.retire(x,true,true,&tmp));
	f.frame_type=1;
	f.intra_only=0;
	f.reset_frame_context=0;
	f.segmentation_enabled=f.segmentation_update_map=f.segmentation_temporal_update=1;
	memset(p.mb_segment_tree_probs,91,7);
	memset(p.segment_pred_probs,52,3);
	for (auto& a:s.seg_param) a=s.seg_param[0];
	assert(b.hcp(p,ten,size,s,frame));
	for (unsigned i=0;i<8;++i) {
		++x.sequence;
		f.frame_context_idx=i%4;
		f.refresh_frame_context=i<4;
		assert(c.begin(x,p,b));
		const auto* z=c.input()->bytes;
		if (i>=4) assert(z[0]==i-4+11);
		else if (!i) assert(z[0]==42 && z[1667]==defaults.inter.bytes[1667]);
		else assert(z[0]==defaults.inter.bytes[0]);
		assert(z[2010]==91 && z[2019]==52);
		tmp=*c.input();
		tmp.bytes[0]=i+11;
		assert(c.retire(x,true,true,i<4 ? &tmp:nullptr));
		f.segmentation_update_map=f.segmentation_temporal_update=0;
	}
	++x.sequence;
	f.frame_context_idx=0;
	f.intra_only=1;
	f.reset_frame_context=2;
	assert(!c.begin(x,p,b));
	f.reset_frame_context=3;
	assert(c.begin(x,p,b) && c.retire(x,true,false,nullptr));
	++x.sequence;
	f.intra_only=0;
	assert(!c.begin(x,p,b));
}
static void hcp(const renku_vld_request& r,const VADecPictureParameterBufferVP9& p,
	const VASliceParameterBufferVP9& s,unsigned size,const uint8_t* frame,const Gen12TileBatch& b)
{
	const auto x=ticket(r);
	static Vp9Probabilities c(x.owner,x.context,epoch,ten,defaults);
	static Vp9Table expected[4];
	static bool adapted[4];
	if (!starts) {
		vp9Controls(p,s,size,frame);
		for (auto& a:expected) a=defaults.inter;
	}
	auto stale=x;
	++stale.context;
	assert(!c.begin(stale,p,b) && c.begin(x,p,b) && !c.begin(x,p,b));
	const auto& f=p.pic_fields.bits;
	const unsigned i=f.frame_context_idx;
	const auto& source=!f.frame_type ? defaults.key:expected[i];
	assert(!memcmp(c.input()->bytes,source.bytes,Vp9Table::seg));
	if (adapted[i]) ++carried;
	auto tmp=*c.input();
	tmp.bytes[0]^=x.sequence;
	tmp.bytes[Vp9Table::inter]^=31;
	const auto* result=f.refresh_frame_context ? &tmp:nullptr;
	assert(!c.retire(stale,true,true,result) && !c.retire(x,false,true,result));
	assert(!c.retire(x,true,true,result ? nullptr:&tmp));
	assert(c.retire(x,true,true,result) && !c.input());
	assert(!c.retire(x,true,true,result));
	if (result) {
		memcpy(expected[i].bytes,tmp.bytes,f.frame_type ? Vp9Table::seg:Vp9Table::inter);
		adapted[i]=true;
		++writes;
	}
	++starts;
}
}
