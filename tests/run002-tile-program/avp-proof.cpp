// SPDX-License-Identifier: MIT
// Two independent table initializers, both copied unmodified to a temporary
// directory from pinned upstream blobs by avp-reference.py. No GPU access.
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <cstring>
#include "NativeVcsContext.h"
#include "Gen12AvpTable.h"
#include "Gen12TileResources.h"
#include "mhw_vdbox_avp_hwcmd_g12_X.h"
using namespace n150_tiles;
namespace ref {
#include "avp-values.inc"
}
namespace intel {
#define DECODE_CHK_NULL(a) assert(a)
#define DECODE_CHK_STATUS(a) assert(!(a))
#define MOS_STATUS_SUCCESS 0
#define MOS_SecureMemcpy(d,n,s,k) do { assert((n)==(k)); memcpy(d,s,k); } while (0)
#include "avp-intel.inc"
}
namespace mesa {
#define UNREACHABLE(x) assert(false)
#define ARRAY_SIZE(x) (sizeof(x)/sizeof((x)[0]))
enum Platform { GEN12_INTEGRATED, INTEL_PLATFORM_DG1, DG2, MTL, INTEL_PLATFORM_CHV, INTEL_PLATFORM_HSW };
struct Info { unsigned ver; Platform platform; };
static bool intel_device_info_is_mtl_or_arl(const Info* i) { return i->platform==MTL; }
static bool intel_device_info_is_dg2(const Info* i) { return i->platform==DG2; }
struct isl_device {
	const Info* info;
	struct {
		unsigned external,internal,protected_mask,uncached,blitter_dst,blitter_src,l1_hdc_l3_llc;
	} mocs;
};
#include "avp-mesa.inc"
static unsigned uncached(Platform platform)
{
	Info i{12,platform};
	isl_device dev{&i,{}};
	isl_device_setup_mocs(&dev);
	return dev.mocs.uncached;
}
}

static void tables()
{
	static_assert(ref::tableSize==mesa::av1_cdf_max_num_bytes && ref::tableSize==sizeof(Av1Table));
	constexpr unsigned count=sizeof(Av1Table)/sizeof(uint16_t);
	static_assert(sizeof(ref::groups)==sizeof(Gen12AvpTable::group));
	assert(!memcmp(ref::groups,Gen12AvpTable::group,sizeof(ref::groups)));
	unsigned active=0,zeros=0;
	for (unsigned i=0;i<4;++i) {
		Av1Table a,b;
		memset(&a,255,sizeof(a));
		memset(&b,255,sizeof(b));
		assert(!intel::defaults(a.entries,i));
		mesa::init_all_av1_entry(b.entries,i);
		assert(!memcmp(&a,&b,sizeof(a)));
		for (unsigned k=0;k<count;++k) {
			const auto v=a.entries[k];
			const bool used=v!=65535;
			assert(used==(k%32<Gen12AvpTable::used[k/32]));
			active+=used;
			zeros+=v==0;
			if (i!=0) continue;
			// A single arbitrary corrupt active lane must block promotion.
			a.entries[k]=0xff01;
			assert(Gen12AvpTable::valid(a)!=used);
			a.entries[k]=v;
		}
		// In-range but reversed probabilities and explicit endpoints
		// must not survive the import. The first group is a 4-way CDF.
		const auto first=a.entries[0];
		a.entries[0]=1;
		assert(a.entries[1]>1 && !Gen12AvpTable::normalize(a));
		for (auto bad:{0u,32768u}) {
			a.entries[0]=bad;
			assert(!Gen12AvpTable::normalize(a));
		}
		a.entries[0]=first;
		assert(Gen12AvpTable::normalize(a));
		for (unsigned k=0;k<count;++k)
			assert(a.entries[k]==(b.entries[k]==65535 ? 0:b.entries[k]));
	}
	printf("PASS AVP CDF Intel=Mesa initializers=4 size=%u active=%u padding=%u zeros=%u VCS=NOT_RUN\n",
		ref::tableSize,active/4,count-active/4,zeros);
}
static void status()
{
	using namespace n150_media;
	using C=VcsContext;
	alignas(4096) static uint32_t mem[VcsGlobals::pages*1024];
	const VcsGlobals g{mem,0x800000,0x2100000};
	assert(g.valid() && ref::vd0==C::vd0 && ref::cabac==C::vd0+C::cabac
		&& ref::decode==C::vd0+C::decode);
	assert(C::build(g,0x100000,0x201000,7,true));
	const auto* s=g.ring()+24;
	assert(s[0]==ref::store && s[1]+ref::vd0==ref::cabac && s[2]==g.hwsp()+C::errors);
	assert(s[4]==ref::store && s[5]+ref::vd0==ref::decode && s[6]==g.hwsp()+C::conceal);
	alignas(4096) static uint32_t previous[sizeof(mem)/4];
	memcpy(previous,mem,sizeof(mem));
	assert(!C::build(g,0x100000,0x201000,8,false,true));
	assert(!memcmp(previous,mem,sizeof(mem)));
	const bool ok=C::build(g,0x100000,0x201000,8,true,true);
#ifdef N150_TILE_OWNER_TEST
	assert(ok && C::avpModel);
	using A=C::AvpSample;
	static_assert(C::vd0+C::av1Status==ref::status && C::vd0+C::av1UnitDone==ref::unitDone);
	static_assert(ref::common!=ref::status && ref::common!=ref::unitDone);
	static_assert(C::av1BitstreamBound==1 && C::av1MotionOverflow==2);
	static_assert(C::av1PipeActive==0x80000000 && C::av1ActiveUnits==ref::active);
	static_assert(C::avpSample(0,0)==A::Quiet && C::avpSample(3,ref::active)==A::Error);
	static_assert(C::avpSample(C::poison,0)==A::Invalid && C::avpSample(0,C::poison)==A::Invalid);
	assert(C::hcpImage(g,0x100000,8,true) && !C::hcpImage(g,0x100000,8));
	for (unsigned j:{0u,4u}) {
		assert(s[j]==ref::store && s[j+1]+ref::vd0==(j ? ref::unitDone:ref::status) && !s[j+3]);
		const unsigned hwsp=j ? C::conceal:C::errors;
		assert(s[j+2]==g.hwsp()+hwsp && g.cpu[1024+hwsp/4]==C::poison);
		// Substitution by the other register, the generic command,
		// another VDBOX, or either HCP offset must fail before LOAD.
		for (auto addr:{j ? ref::status:ref::unitDone,ref::common,ref::status+0x4000,
			ref::cabac,ref::decode}) {
			const auto orig=s[j+1];
			g.ring()[25+j]=addr-ref::vd0;
			assert(!C::hcpImage(g,0x100000,8,true));
			g.ring()[25+j]=orig;
		}
		for (auto field:{0u,2u,3u}) {
			g.ring()[24+j+field]^=field==2 ? 12:1;
			assert(!C::hcpImage(g,0x100000,8,true));
			g.ring()[24+j+field]^=field==2 ? 12:1;
		}
	}
	assert(C::hcpImage(g,0x100000,8,true));
	for (unsigned bit=0;bit<32;++bit) {
		const auto one=1u<<bit;
		assert(C::avpSample(one,0)==(bit<2 ? A::Error:bit==31 ? A::Busy:A::Invalid));
		assert(C::avpSample(0,one)==(bit>=9 && bit<=17 ? A::Busy:A::Invalid));
	}
	for (unsigned pipe=0;pipe<8;++pipe)
		for (unsigned units=0;units<512;++units) {
			const uint32_t state=(pipe&3)|((pipe>>2)<<31);
			const auto expected=(pipe&3) ? A::Error:pipe || units ? A::Busy:A::Quiet;
			assert(C::avpSample(state,units<<9)==expected);
		}
	puts("PASS AVP TGL STATUS=1c2b04 UNIT_DONE=1c2b00 fields=4096 bits=64 ring_rejects=16 host-only VCS=NOT_RUN");
#else
	assert(!ok && !C::avpModel && !C::ringImage(g,0x201000,8,true,false,true));
	static_assert(!C::av1Status && !C::av1UnitDone);
	assert(C::hcpImage(g,0x100000,7) && !memcmp(previous,mem,sizeof(mem)));
	puts("PASS AVP native rejected before context write, AVC/HEVC status preserved VCS=NOT_RUN");
#endif
}

using R=Gen12TileResources;
using L=n150_media::AvcLayout;
using G=mhw_vdbox_avp_g12_X;
static void fields(const R& plan,const Gen12TilePackets& p,bool write)
{
	const unsigned uc=mesa::uncached(mesa::GEN12_INTEGRATED);
	for (auto other:{mesa::INTEL_PLATFORM_DG1,mesa::DG2,mesa::MTL}) assert(uc!=mesa::uncached(other));
	assert(!(uc&1) && p.indirect[3]==uc);
	{
		G::AVP_PIPE_MODE_SELECT_CMD cmd;
		struct Mode { unsigned MultiEngineMode,PipeWorkMode,bTileBasedReplayMode,ucPhaseIndicator; };
		Mode m{},*paramsG12=&m;
#include "avp-mode.inc"
		assert(!memcmp(p.mode+1,&cmd,sizeof(cmd)) && !cmd.DW1.PicStatusErrorReportEnable
			&& !cmd.DW3.PicStatusErrorReportId);
		cmd.DW1.PicStatusErrorReportEnable=1;
		cmd.DW3.PicStatusErrorReportId=0xfedcba98;
		assert(cmd.DW1.Value==(p.mode[2]|8u) && cmd.DW3.Value==0xfedcba98);
	}
	G::AVP_PIPE_BUF_ADDR_STATE_CMD cmd;
	struct Resource { uint32_t va; bool write; };
	Resource in{plan.spans[plan.entropy].va,false},out{plan.spans[plan.entropy+1].va,true};
	assert(plan.count>=2);
	const auto& report=plan.spans[plan.count-2];
	const auto& stream=plan.spans[plan.count-1];
	assert(report.id==L::Output && stream.id==L::Output && report.write && stream.write
		&& report.bytes==R::page && stream.bytes==R::page && report.va!=stream.va
		&& report.offset+report.bytes<=stream.offset);
	Resource status{report.va,true},blocks{stream.va,true};
	struct Params {
		Resource *m_cdfTableInitializationBuffer,*m_cdfTableBwdAdaptationBuffer;
		Resource *m_decodedFrameStatusErrorBuffer,*m_decodedBlockDataStreamoutBuffer;
	};
	Params storage{&in,write ? &out:nullptr,&status,&blocks},*params=&storage;
	struct Request {
		Resource* presResource;
		unsigned dwOffset;
		uint32_t* pdwCmd;
		unsigned dwLocationInCmd;
		bool bIsWritable;
	} resourceParams{};
	struct Settings { struct { unsigned Index; } Gen12; };
	const Settings m_cacheabilitySettings[]={{{uc>>1}}};
	enum { MOS_CODEC_RESOURCE_USAGE_SURFACE_UNCACHED };
	const int m_osInterface=0,cmdBuffer=0;
	unsigned first=plan.entropy,calls=0;
	const auto AddResourceToCmd=[&](int,int,Request* rq) {
		assert(!rq->dwOffset && rq->presResource->write==rq->bIsWritable);
		assert(reinterpret_cast<unsigned char*>(rq->pdwCmd)
			==reinterpret_cast<unsigned char*>(&cmd)+4*rq->dwLocationInCmd);
		assert(first+calls<plan.count);
		const auto& span=plan.spans[first+calls++];
		assert(span.va==rq->presResource->va && span.write==rq->bIsWritable);
		rq->pdwCmd[0]=rq->presResource->va;
		return 0;
	};
#define MHW_MI_CHK_STATUS(rc) assert((rc)==0)
#include "avp-address.inc"
	assert(calls==1+unsigned(write));
	const auto* expected=reinterpret_cast<unsigned char*>(&cmd)+4*ref::first;
	assert(!memcmp(plan.pipe+ref::first,expected,4*(1+ref::last-ref::first)));
	assert(plan.segments==plan.entropy+calls+1);
	first=plan.count-2;
	calls=0;
#include "avp-report.inc"
	assert(calls==2);
	const auto* bytes=reinterpret_cast<unsigned char*>(&cmd)+4*ref::report;
	assert(!memcmp(plan.pipe+ref::report,bytes,4*(ref::stream+3-ref::report)));
}
static void resources()
{
	R::Pool pool{};
	for (unsigned i=0;i<L::Count;++i)
		pool.object[i]={nullptr,0x4000000ull*(i+1),32u<<20,i>=L::Output};
	pool.object[L::Tables].bytes=3*64*4096;
	pool.object[L::Stamp].bytes=4096;
	const unsigned refs[7]{};
	for (unsigned mode=0;mode<5;++mode) {
		Gen12TilePackets p{};
		p.state.pictureWords=51;
		p.tiles.used=2*9;
		p.tiles.words[4]=mode==2 ? 0:1u<<31;
		p.tiles.words[13]=mode==0 ? 1u<<31:mode==3 ? 1u<<30:0;
		if (mode==4) p.tiles.used=maxTiles*9+9;
		p.layout(640,384,true,false,640);
		R plan{};
		assert(plan.layout(pool,0,0,refs,p,true,false,640,384,1)==(mode<2));
		if (mode>=2) continue;
		assert(plan.updateTile==(mode ? 1u:Av1Cdf::noUpdate));
		fields(plan,p,mode==1);
	}
	puts("PASS AVP Intel/Mesa report=disabled ID=0 slots=176,179 payload=unknown VCS=NOT_RUN");
	printf("PASS AVP Gen12 CDF addresses, permissions and MOCS encoded=%u ISL Gen12 iGPU, negative=3 VCS=NOT_RUN\n",
		mesa::uncached(mesa::GEN12_INTEGRATED));
}
int main()
{
	tables();
	status();
	resources();
}
