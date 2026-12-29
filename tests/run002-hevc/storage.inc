// SPDX-License-Identifier: MIT
// Minimal host type definitions for the pinned Intel method in check.sh.
// Enum numbers are local to this test. Only 4:2:0 and the named cases below
// are used. No approximations of the vendor arithmetic in this test.
namespace IntelSizes {
using n150_media::HevcStorage;
using MOS_STATUS=int;
enum { MOS_STATUS_SUCCESS=0,MOS_STATUS_INVALID_PARAMETER=-1,MHW_CACHELINE_SIZE=64 };
enum HCP_CHROMA_FORMAT_IDC {
	HCP_CHROMA_FORMAT_MONOCHROME,HCP_CHROMA_FORMAT_YUV420,
	HCP_CHROMA_FORMAT_YUV422,HCP_CHROMA_FORMAT_YUV444
};
enum MHW_VDBOX_HCP_INTERNAL_BUFFER_TYPE {
	MHW_VDBOX_HCP_INTERNAL_BUFFER_DBLK_LINE,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_DBLK_TILE_LINE,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_DBLK_TILE_COL,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_META_LINE,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_META_TILE_LINE,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_META_TILE_COL,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_SAO_LINE,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_SAO_TILE_LINE,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_SAO_TILE_COL,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_CURR_MV_TEMPORAL,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_MV_UP_RT_COL,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_INTRA_PRED_UP_RIGHT_COL,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_INTRA_PRED_LFT_RECON_COL,
	MHW_VDBOX_HCP_INTERNAL_BUFFER_HSAO_RS
};
struct Params {
	uint32_t dwPicWidth,dwPicHeight,dwCtbLog2SizeY,dwBufferSize;
	uint8_t ucMaxBitDepth,ucChromaFormat;
};
using PMHW_VDBOX_HCP_BUFFER_SIZE_PARAMS=Params*;
struct MhwVdboxHcpInterfaceG12 {
	static int GetHevcBufferSize(MHW_VDBOX_HCP_INTERNAL_BUFFER_TYPE,Params*);
};
#define MHW_FUNCTION_ENTER ((void)0)
#define MHW_MI_CHK_NULL(a) assert(a)
#define MOS_MAX(a,b) ((a)>(b) ? (a) : (b))
#define MOS_ROUNDUP_DIVIDE(a,b) (((a)+(b)-1)/(b))
#define MOS_ALIGN_CEIL(a,b) (MOS_ROUNDUP_DIVIDE(a,b)*(b))
#define MHW_ASSERTMESSAGE(a) assert(false)
#include "size-method.inc"
#undef MHW_FUNCTION_ENTER
#undef MHW_MI_CHK_NULL
#undef MOS_MAX
#undef MOS_ROUNDUP_DIVIDE
#undef MOS_ALIGN_CEIL
#undef MHW_ASSERTMESSAGE

static void checkStorage(const HevcStorage& s,unsigned w,unsigned h,unsigned depth,unsigned ctb)
{
	const uint32_t expected[]={s.deblock.line,s.deblock.tileLine,s.deblock.tileColumn,
		s.metadata.line,s.metadata.tileLine,s.metadata.tileColumn,
		s.sao.line,s.sao.tileLine,s.sao.tileColumn,s.mvBytes};
	for (unsigned i=0;i<10;++i) {
		Params p{w,h,ctb,0,uint8_t(depth),HCP_CHROMA_FORMAT_YUV420};
		const auto rc=MhwVdboxHcpInterfaceG12::GetHevcBufferSize(
			MHW_VDBOX_HCP_INTERNAL_BUFFER_TYPE(i),&p);
		assert(!rc && p.dwBufferSize==expected[i] && p.dwBufferSize);
	}
}
static void boundaries()
{
	HevcStorage plan{};
	const unsigned dimensions[]={8,16,24,32,40,64,72,136,1080,2160,4088,4096};
	for (auto w:dimensions) for (auto h:dimensions)
		for (unsigned d=8;d<=10;d+=2) for (unsigned c=4;c<=6;++c) {
			assert(HevcStorage::plan(w,h,d,c,plan));
			checkStorage(plan,w,h,d,c);
		}
	assert(!HevcStorage::plan(0,64,8,4,plan));
	assert(!HevcStorage::plan(64,65,8,4,plan));
	assert(!HevcStorage::plan(4104,64,10,5,plan));
	assert(!HevcStorage::plan(4096,4096,12,6,plan));
	assert(!HevcStorage::plan(64,64,8,3,plan));
	assert(!HevcStorage::plan(64,64,10,7,plan));
}
} // namespace IntelSizes
