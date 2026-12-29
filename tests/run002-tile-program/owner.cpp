// SPDX-License-Identifier: MIT
// Use the original area/VT-d/STOP fixture in a separate translation unit.
#define main vcsOwnerOtherTests
#include "../run002-vcs-owner/main.cpp"
#undef main
#include "NativeTileSession.h"
#include "mhw_vdbox_avp_hwcmd_g12_X.h"
#include "mhw_vdbox_hcp_hwcmd_g12_X.h"
namespace intel {
#include "intel-sizes.inc"
}
namespace n150_copy {
static uint64_t blankSync=0,pixelSync=0;
bool syncActualPixels(void*,size_t);
bool syncPinnedFrame(void* p,size_t pages)
{
	const auto offset=uintptr_t(p)-uintptr_t(areas[L::DummyMv].cpu);
	if (offset<areas[L::DummyMv].bytes) blankSync+=pages*4096;
	else {
		const auto off=uintptr_t(p)-uintptr_t(areas[L::Output].cpu);
		assert(off<areas[L::Output].bytes && pages*4096<=areas[L::Output].bytes-off);
		pixelSync+=pages*4096;
	}
	return syncActualPixels(p,pages);
}
}
namespace n150_tiles {
using D=NativeTileDesktop;
using R=Gen12TileResources;
static NativeVtdImage vtd;
static VtdAw walk;
static bool revoked;
static unsigned words,checked,frames,profile;
static VtdMapPlan saved;

static bool approve(void* cookie,uint64_t e,unsigned p,unsigned index,unsigned pat)
{
	return cookie==&storage && e==epoch && p==profile && index==3 && pat==2 && !revoked;
}
static void begin()
{
	pool::enabled=true;
	AddressRestrictions a{reserved,2,kVaLimit};
	NativeVcsBacking::Domain d{&storage,epoch,0x400000,walk,{a,a},&prior,boot,preparing,online,ready};
	assert(preserveIdentity(maps,{0x100000,4096}));
	assert(appendVtdPrivate(maps,boot.start,0x600000));
	assert(appendVtdPrivate(maps,boot.start+4096,0x601000,VtdAccess::Read));
	NativeVcsBacking::Pool budget{};
	assert(NativeVcsBacking::desktopPlan(true,budget));
	assert(storage.extend(d,maps,2,budget)==B_OK && storage.hasHcpPool());
	saved=maps;
	assert(vtd.prepare(maps.maps,maps.count,39,2,d.root,&prior,walk,reserved,2)==B_OK);
	active=evicted=true;
	assert(gN150VideoEngine.info.ops(B_MODULE_INIT)==B_OK);
	initGate();
	bootBytes=sizeof(n150_vcs_grant);
}
static unsigned rounded(unsigned n) { return ((n+4095)/4096)*4096; }
static void sizes(const R& plan,bool av1,bool ten,unsigned width,unsigned height,bool big)
{
	using namespace intel;
	const unsigned side=big ? 128:64;
	const unsigned x=(width+side-1)/side,y=(height+side-1)/side;
	if (av1) {
		Params p{x,y,x,unsigned(ten),unsigned(big),4,2,1,0};
		for (unsigned i=0;i<35;++i) {
			assert(av1Size(MhwVdboxAvpInternalBufferType(i),&p)==0);
			const auto at=i==0 ? plan.segments:i==1 ? 2:plan.segments+i-1;
			assert(at<plan.count && plan.spans[at].bytes==rounded(p.m_bufferSize));
		}
	} else {
		HParams p{ten ? 10u:8u,x,y,0,0};
		for (unsigned i=0;i<=10;++i) {
			assert(vp9Size(HType(i),&p)==0);
			const auto at=i==10 ? plan.segments:i>=8 ? 2:plan.segments+1+i;
			assert(at<plan.count && plan.spans[at].bytes==rounded(p.dwBufferSize));
		}
	}
}

// Resolve the actual PPGTT through the original 3/4-level VT-d root,
// independently of the driver's image() constructor and verifier.
static void walkAll(const R& r,const AvcMemory& memory)
{
	const auto& v=areas[L::Count+1];
	physical_entry first{};
	assert(get_memory_map(v.cpu,4096,&first,1)==B_OK);
	auto sl=[&](uint64_t entry) {
		const auto at=(entry&~UINT64_C(4095))-first.address;
		assert((entry&1) && at<v.bytes);
		return reinterpret_cast<const uint64_t*>(v.cpu+at);
	};
	const auto* root=reinterpret_cast<const uint64_t*>(v.cpu+v.bytes-8192);
	auto* pdp=sl(sl(root[0])[32]);
	if (walk==VtdAw::Four) pdp=sl(pdp[0]);
	auto lookup=[&](unsigned id,unsigned off) {
		const auto& a=memory.object[id];
		const uint64_t iova=a.iova+off;
		const auto* pd=sl(pdp[iova>>30]);
		const auto vtdLeaf=sl(pd[(iova>>21)&511])[(iova>>12)&511];
		physical_entry m{};
		assert(get_memory_map(a.cpu+off,4096,&m,1)==B_OK);
		assert(vtdLeaf==m.address+(id>=L::Output ? 3:1));
		return iova;
	};
	const auto& table=memory.object[L::Tables];
	auto read=[&](uint64_t base,unsigned index) {
		const auto offset=(base&~UINT64_C(4095))-table.iova;
		assert(offset<table.bytes && lookup(L::Tables,offset)==table.iova+offset);
		return reinterpret_cast<const uint64_t*>(table.cpu+offset)[index];
	};
	auto leaf=[&](uint64_t va) {
		uint64_t current=r.root;
		for (unsigned level:{39u,30u,21u}) {
			current=read(current,(va>>level)&511);
			assert((current&4095)==3);
		}
		return read(current,(va>>12)&511);
	};
	const auto scratch=r.root+6*4096+17;
	assert(r.batchOffset && leaf(R::batchVa-4096)==scratch && leaf(R::stampVa+4096)==scratch);
	for (unsigned off=0;off<R::batchBytes;off+=4096) {
		assert(leaf(R::batchVa+off)==lookup(L::DummyMv,r.batchOffset+off)+17);
		++checked;
	}
	assert(leaf(R::stampVa)==lookup(L::Stamp,0)+19);
	++checked;
	assert(leaf(0)==scratch && leaf(1ull<<39)==scratch && leaf(1ull<<30)==scratch);
	for (unsigned i=0;i<r.count;++i) {
		const auto& s=r.spans[i];
		assert(leaf(s.va-4096)==scratch && leaf(s.va+s.bytes)==scratch);
		for (unsigned off=0;off<s.bytes;off+=4096) {
			const auto iova=lookup(s.id,s.offset+off);
			assert(leaf(s.va+off)==iova+(s.write ? 19:17)); // PAT2
			++checked;
		}
	}
}
static void checkPipe(const R& r,bool av1,const uint32_t (&y)[8],const uint32_t (&mv)[8])
{
	const auto va=[&](unsigned idx) { assert(idx<r.count); return r.spans[idx].va; };
	auto mocs=[](auto& c){ c.DW0.BaseAddressIndexToMemoryObjectControlStateMocsTables=3; };
	if (av1) {
		mhw_vdbox_avp_g12_X::AVP_PIPE_BUF_ADDR_STATE_CMD c;
		c.DecodedOutputFrameBufferAddress.DW0_1.BaseAddress=va(1)>>12;
		mocs(c.DecodedOutputFrameBufferAddressAttributes);
		for (unsigned i=0;i<8;++i) {
			c.ReferenceFrameBufferBaseAddressRefaddr07[i].DW0_1.BaseAddress=y[i]>>6;
			c.CollocatedMotionVectorTemporalBufferBaseAddressTmvaddr07[i].DW0_1.BaseAddress=mv[i]>>6;
		}
		mocs(c.ReferenceFrameBufferBaseAddressAttributes);
		mocs(c.CollocatedMotionVectorTemporalBufferBaseAddressAttributes);
#define AVP(name,index) c.name##Address.DW0_1.BaseAddress=va(index)>>6; mocs(c.name##AddressAttributes)
		AVP(CurrentFrameMotionVectorWriteBuffer,2);
		AVP(CdfTablesInitializationBuffer,r.entropy);
		if (r.updateTile!=Av1Cdf::noUpdate) {
			AVP(CdfTablesBackwardAdaptationBuffer,r.entropy+1);
		}
		AVP(Av1SegmentIdReadBuffer,r.segments-1);
		AVP(Av1SegmentIdWriteBuffer,r.segments);
		unsigned at=r.segments;
		AVP(BitstreamDecoderEncoderLineRowstoreReadWriteBuffer,++at);
		AVP(BitstreamDecoderEncoderTileLineRowstoreReadWriteBuffer,++at);
		AVP(IntraPredictionLineRowstoreReadWriteBuffer,++at);
		AVP(IntraPredictionTileLineRowstoreReadWriteBuffer,++at);
		AVP(SpatialMotionVectorLineReadWriteBuffer,++at);
		c.SpatialMotionVectorCodingTileLineReadWriteBufferAddress.DW0_1.BaseAddress=va(++at)>>6;
        mocs(c.SpatialMotionVectorTileLineReadWriteBufferAddressAttributes);
		AVP(LoopRestorationMetaTileColumnReadWriteBuffer,++at);
		AVP(LoopRestorationFilterTileReadWriteLineYBuffer,++at);
		AVP(LoopRestorationFilterTileReadWriteLineUBuffer,++at);
		AVP(LoopRestorationFilterTileReadWriteLineVBuffer,++at);
		AVP(DeblockerFilterLineReadWriteYBuffer,++at);
		AVP(DeblockerFilterLineReadWriteUBuffer,++at);
		AVP(DeblockerFilterLineReadWriteVBuffer,++at);
		AVP(DeblockerFilterTileLineReadWriteYBuffer,++at);
		AVP(DeblockerFilterTileLineReadWriteVBuffer,++at);
		AVP(DeblockerFilterTileLineReadWriteUBuffer,++at);
		AVP(DeblockerFilterTileColumnReadWriteYBuffer,++at);
		AVP(DeblockerFilterTileColumnReadWriteUBuffer,++at);
		AVP(DeblockerFilterTileColumnReadWriteVBuffer,++at);
		AVP(CdefFilterLineReadWriteBuffer,++at);
		AVP(CdefFilterTileLineReadWriteBuffer,++at);
		AVP(CdefFilterTileColumnReadWriteBuffer,++at);
		AVP(CdefFilterMetaTileLineReadWriteBuffer,++at);
		AVP(CdefFilterMetaTileColumnReadWriteBuffer,++at);
		AVP(CdefFilterTopLeftCornerReadWriteBuffer,++at);
		AVP(SuperResTileColumnReadWriteYBuffer,++at);
		AVP(SuperResTileColumnReadWriteUBuffer,++at);
		AVP(SuperResTileColumnReadWriteVBuffer,++at);
		AVP(LoopRestorationFilterTileColumnReadWriteYBuffer,++at);
		AVP(LoopRestorationFilterTileColumnReadWriteUBuffer,++at);
		AVP(LoopRestorationFilterTileColumnReadWriteVBuffer,++at);
		AVP(DecodedFrameStatusErrorBufferBase,++at);
		AVP(DecodedBlockDataStreamoutBuffer,++at);
#undef AVP
		assert(at+1==r.count && r.words==c.dwSize && !memcmp(r.pipe,&c,sizeof(c)));
	} else {
		mhw_vdbox_hcp_g12_X::HCP_PIPE_BUF_ADDR_STATE_CMD c;
		c.DecodedPicture.DW0_1.Graphicsaddress4712=va(1)>>12;
		mocs(c.DecodedPictureMemoryAddressAttributes);
		for (unsigned i=0;i<8;++i) {
			c.ReferencePictureBaseAddressRefaddr07[i].DW0_1.Graphicsaddress476=y[i]>>6;
			c.CollocatedMotionVectorTemporalBuffer07[i].DW0_1.Graphicsaddress476=mv[i]>>6;
		}
		mocs(c.ReferencePictureBaseAddressMemoryAddressAttributes);
		mocs(c.CollocatedMotionVectorTemporalBuffer07MemoryAddressAttributes);
#define HCP(name,index) c.name.DW0_1.Graphicsaddress476=va(index)>>6; mocs(c.name##MemoryAddressAttributes)
		HCP(CurrentMotionVectorTemporalBuffer,2);
		HCP(Vp9ProbabilityBufferReadWrite,r.entropy);
		c.DW86_87.Vp9SegmentIdBufferReadWrite=va(r.segments);
		mocs(c.Vp9SegmentIdBufferReadWriteMemoryAddressAttributes);
		unsigned at=r.segments;
		HCP(DeblockingFilterLineBuffer,++at);
		HCP(DeblockingFilterTileLineBuffer,++at);
		HCP(DeblockingFilterTileColumnBuffer,++at);
		HCP(MetadataLineBuffer,++at);
		HCP(MetadataTileLineBuffer,++at);
		HCP(MetadataTileColumnBuffer,++at);
		HCP(Vp9HvdLineRowstoreBufferReadWrite,++at);
		HCP(Vp9HvdTileRowstoreBufferReadWrite,++at);
#undef HCP
		assert(at+1==r.count && r.words==c.dwSize && !memcmp(r.pipe,&c,sizeof(c)));
	}
	words+=r.words;
}
struct TileOwnerFixture {
#include "jobs.inc"
#include "file-owner.inc"
	static void verify(D& d,const DecodeTicket& t,bool av1,bool ten)
	{
		auto& r=d.plan;
		assert(d.verify(t) && storage.acceptsRoot(epoch,r.root));
		assert(!storage.verifyHcp(epoch,r.root,t.sequence,4096));
		assert(!storage.acceptsRoot(epoch,r.root+4096));
		auto* p=d.parser.plan();
		assert(p && p->packed && d.parser.input()==areas[L::Nal].cpu);
		const auto& pt=d.pool.object[L::Tables];
		assert(r.root==pt.iova+(t.sequence-1)%3*(pt.bytes/3));
		walkAll(r,d.pool);
		sizes(r,av1,ten,N150_TILE_WIDTH,N150_TILE_HEIGHT,av1 && (p->state.picture[2]&(1<<7)));
		auto& data=r.spans[r.entropy];
		auto* bytes=areas[data.id].cpu+data.offset;
		if (av1) assert(!data.write && !memcmp(bytes,d.cdf->input(),sizeof(Av1Table)));
		else assert(data.write && !memcmp(bytes,d.prob->input(),sizeof(Vp9Table)));
		uint32_t y[8],mv[8];
		const auto find=[&](unsigned id,unsigned off,uint64_t serial) {
			for (unsigned i=0;i<r.count;++i) {
				const auto& s=r.spans[i];
				if (s.id!=id || s.offset!=off) continue;
				assert(!s.write && areas[id].cpu[off]==serial);
				pool::changed=areas[id].cpu+off+s.bytes-4096;
				assert(!d.verify(t));
				pool::changed=nullptr;
				return s.va;
			}
			abort();
		};
		for (unsigned i=0;i<8;++i) {
			y[i]=r.spans[3].va;
			mv[i]=r.spans[4].va;
			const unsigned k=av1 ? i-1:i;
			if (k<p->state.refs) {
				const auto& ref=p->state.ref[k];
				unsigned j=0;
				while (j<R::slots && d.resident[j].target!=ref.target) ++j;
				assert(j<R::slots && j!=r.slot && d.resident[j].sequence==ref.sequence);
				y[i]=find(L::Output,j*r.spans[1].bytes,ref.sequence);
				if (av1) mv[i]=find(L::Mv,j*r.spans[2].bytes,ref.sequence);
				d.resident[j].sequence++;
				assert(!d.verify(t));
				d.resident[j].sequence--;
			}
		}
		if (!av1 && t.sequence>=3)
			mv[0]=find(L::Mv,((t.sequence-1)&1)*r.spans[2].bytes,t.sequence-1);
		checkPipe(r,av1,y,mv);
		auto* table=reinterpret_cast<uint64_t*>(pt.cpu+(r.root-pt.iova));
		const auto va=r.spans[1].va;
		const unsigned leaf=512*(6+(va>>21))+((va>>12)&511);
		for (auto index:{0u,3u*512,6u*512,leaf-1,leaf,r.tables*512-1}) {
			table[index]^=2;
			assert(!d.verify(t));
			table[index]^=2;
		}
		assert(d.verify(t));
		auto& mocs=r.pipe[av1 ? 20:3];
		assert(mocs==6);
		mocs^=2;
		assert(!d.verify(t));
		mocs^=2;
		d.pool.pat^=1;
		assert(!d.verify(t));
		d.pool.pat^=1;
		assert(d.verify(t));
		regs[0x9c/4]^=0x100;
		assert(!d.verify(t));
		regs[0x9c/4]^=0x100;
		assert(!d.lost && d.verify(t));
		revoked=true;
		assert(!d.verify(t));
		revoked=false;
		auto stale=t;
		--stale.sequence;
		assert(!d.verify(stale) && d.verify(t));
		if (frames==0) {
			// Exercise all bit-depth/SB rows and the maximum 7 distinct
			// references at 1080p with the same immutable desktop budget.
			for (unsigned bits:{8,10}) for (unsigned sb:{64,128}) {
				if (!av1 && sb==128) continue;
				auto geometry=*p;
				geometry.state.refs=av1 ? 7:3;
				geometry.state.picture[2]=sb==128 ? 128:0;
				geometry.layout(1920,1088,av1,bits==10,p->packed);
				const unsigned refs[]={0,1,2,3,4,5,6};
				R model{};
				assert(model.layout(d.pool,1,8,refs,geometry,av1,bits==10,1920,1088,2));
				sizes(model,av1,bits==10,1920,1088,sb==128);
				assert(!model.layout(d.pool,1,0,refs,geometry,av1,bits==10,1920,1088,2));
				geometry.layout(3840,2160,av1,bits==10,p->packed);
				assert(!model.layout(d.pool,1,8,refs,geometry,av1,bits==10,3840,2160,2));
			}
		}

	}
};
}
void tileOwner(const renku_vld_request& request,const n150_tiles::Gen12Defaults& defaults,
	const uint32_t* ids,unsigned n)
{
	using namespace n150_tiles;
	const bool av1=request.profile==RENKU_AV1_MAIN || request.profile==RENKU_AV1_MAIN10;
	const bool ten=request.profile==RENKU_AV1_MAIN10 || request.profile==RENKU_VP9_2;
	const uint64_t owner=9ull<<32,context=owner|1;
	profile=request.profile;
	walk=ten ? VtdAw::Four:VtdAw::Three;
	D::Binding b{owner,context,epoch,profile,N150_TILE_WIDTH,N150_TILE_HEIGHT,n,{}};
	assert(n<=64 && n>=2);
	memcpy(b.targets,ids,n*4);
	static Av1Cdf c(owner,context,epoch,ten,defaults);
	static Vp9Probabilities v(owner,context,epoch,ten,defaults);
	static D d(b,{&storage,approve,2},av1 ? &c:nullptr,av1 ? nullptr:&v);
	static NativeTileQueue jobs(d);
	if (frames && TileOwnerFixture::faultMode) return;
	if (!frames) {
		if (const auto* f=getenv("N150_TILE_FAULT")) TileOwnerFixture::faultMode=unsigned(atoi(f));
		begin();
		auto lease=TileOwnerFixture::makeLease();
		lease.prediction=true;
		revoked=true;
		assert(jobs.start(storage,lease)==B_NOT_ALLOWED && !references);
		revoked=false;
		assert(jobs.start(storage,lease)==B_OK && references==1);
		assert(storage.hcp() && !storage.predicting());
		assert(!gN150VideoEngine.generation(&gN150RenderService));
	}
	auto q=request;
	q.owner=owner;
	q.context=context;
	DecodeTicket t{owner,context,epoch,q.sequence,q.target};
	auto copy=[](void* dst,uint64_t from,unsigned bytes) {
		memcpy(dst,reinterpret_cast<const void*>(from),bytes);
		return true;
	};
	// Synthetic VA control on the first frame only. Keep the FFmpeg
	// request unchanged for the independent IVF/payload comparisons.
	renku_vld_part local[9]{};
	VADecPictureParameterBufferAV1 noUpdate{};
	if (!frames && getenv("N150_TILE_SKIP_CDF")) {
		assert(av1 && q.count==9);
		memcpy(local,reinterpret_cast<const void*>(q.address),sizeof(local));
		assert(local[0].bytes==sizeof(noUpdate));
		memcpy(&noUpdate,reinterpret_cast<const void*>(local[0].address),sizeof(noUpdate));
		noUpdate.pic_info_fields.bits.disable_frame_end_update_cdf=1;
		local[0].address=uintptr_t(&noUpdate);
		q.address=uintptr_t(local);
		TileOwnerFixture::skipFirst=true;
	}
	assert(d.stage(t,q,copy) && !d.stage(t,q,copy));
	TileOwnerFixture::verify(d,t,av1,ten);
	if (!frames && !TileOwnerFixture::faultMode) TileOwnerFixture::bounds(d,q,av1,ten);
	TileOwnerFixture::run(jobs,t);
	assert(model.issued && !model.attached && !gates::vcs::grant.ticket.serial);
	if (++frames==6 || TileOwnerFixture::faultMode) {
		regs[0x9c/4]^=0x100;
		assert(jobs.close()==B_BUSY && !storage.releasable());
		regs[0x9c/4]^=0x100;
		assert(jobs.close()==B_OK && jobs.close()==B_OK && !references && storage.releasable());
		assert(!memcmp(&saved,&maps,sizeof(maps)) && model.issued && !model.attached);
		assert(gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
		active=false;
		assert(vtd.discard()==B_OK);
		dropped=true;
		assert(storage.discard()==B_OK);
		for (const auto& a:areas) assert(!a.cpu);
		if (TileOwnerFixture::skipFirst) {
			assert(TileOwnerFixture::checkedSkip);
			puts("PASS disabled CDF writer unmapped, initial table retained synthetic=1 VCS=NOT_RUN");
		}
		printf("PASS jobs %s %u-bit words=%u model_loads=%u carried=%u fault=%u VCS=NOT_RUN\n",
			av1 ? "av1":"vp9",ten ? 10:8,TileOwnerFixture::jobWords,TileOwnerFixture::loads,
			TileOwnerFixture::writebacks,TileOwnerFixture::faultMode);
		printf("PASS owner %s %u-bit VT-d=%u roots=0/1/2/0/1/2 pages=%u intel_pipe_words=%u STOP=verified MOCS3=model LOAD=model VCS=NOT_RUN\n",
			av1 ? "av1":"vp9",ten ? 10:8,ten ? 4:3,checked,words);
	}
}

int tileFileDispatch(renku_vld_control& q,const n150_tiles::Gen12Defaults& defaults)
{
	return n150_tiles::TileOwnerFixture::fileDispatch(q,defaults);
}
