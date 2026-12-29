// SPDX-License-Identifier: MIT
// Capture real VA objects immediately before renku_iHD copies them. Check
// the provider's synchronous SUBMIT against these untouched FFmpeg bytes.
#include "Run002StreamWorker.h"
#include "Gen12TileBatch.h"
#include <va/va_backend.h>
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>
#ifdef RUN002_INTEL_TILE_COMPARE
#include "mhw_vdbox_avp_hwcmd_g12_X.h"
#include "mhw_vdbox_hcp_hwcmd_g12_X.h"
#endif
constexpr unsigned w=640,h=384;
#include "run002_va_transport.inc"
using namespace n150_tiles;
using Tile=VASliceParameterBufferAV1;
using Picture=VADecPictureParameterBufferAV1;

static bool av1,ten;
static unsigned submits=0,comparisons=0,totalBytes=0,grouped=0,repeated=0;
static Tile original[4];
static unsigned nparams=0,pendingParams=0,groupSize=0;
static std::vector<uint8_t> payload[4];
static decltype(VADriverVTable::vaCreateBuffer) createOriginal;

extern "C" int __wrap_av_hwdevice_ctx_create(AVBufferRef** out,AVHWDeviceType type,
	const char* name,AVDictionary*,int)
{
	assert(type==AV_HWDEVICE_TYPE_VAAPI && !strcmp(name,"/dev/misc/n150_render"));
	*out=av_hwdevice_ctx_alloc(type);
	assert(*out);
	auto* api=reinterpret_cast<AVHWDeviceContext*>((*out)->data);
	static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&TransportDriver::endpoint->display;
	return av_hwdevice_ctx_init(*out);
}

static VAStatus capture(VADriverContextP d,VAContextID c,VABufferType type,unsigned size,
	unsigned count,void* data,VABufferID* id)
{
	if (type==VAPictureParameterBufferType) {
		assert(!pendingParams);
		nparams=0;
	}
	if (type==VASliceParameterBufferType && av1) {
		assert(!pendingParams && size==sizeof(Tile) && (count==1 || count==2 || count==4)
			&& count<=4-nparams);
		pendingParams=count;
		assert(createOriginal(d,c,type,size,UINT32_MAX,data,id)==VA_STATUS_ERROR_INVALID_PARAMETER);
		memcpy(original+nparams,data,count*size);
		nparams+=count;
		if (count>1) ++grouped;
		else ++repeated;
	}
	if (type==VASliceDataBufferType) {
		auto* source=static_cast<uint8_t*>(data);
		assert(count==1 && size);
		if (av1) {
			assert(pendingParams && pendingParams<=nparams);
			for (unsigned i=nparams-pendingParams;i<nparams;++i) {
				const auto& t=original[i];
				if (!i) groupSize=last(t)+1;
				assert((groupSize==2 || groupSize==4) && first(t)==i/groupSize*groupSize
					&& last(t)==first(t)+groupSize-1 && t.slice_data_offset<size
					&& t.slice_data_size<=size-t.slice_data_offset);
				payload[i].assign(source,source+size);
			}
			pendingParams=0;
		} else payload[0].assign(source,source+size);
	}
	return createOriginal(d,c,type,size,count,data,id);
}

static void checkAv1Words(const Picture& p,const Tile* t,const uint32_t* cmd,unsigned i,
	unsigned offset)
{
	const unsigned sb=p.seq_info_fields.fields.use_128x128_superblock ? 128:64;
	const unsigned width=(w+sb-1)/sb,height=(h+sb-1)/sb;
	const unsigned x=(i%2)*(width+1)/2,y=(i/2)*(height+1)/2;
	const unsigned dx=i%2 ? width-x:(width+1)/2;
	const unsigned dy=i/2 ? height-y:(height+1)/2;
	assert(cmd[0]==0x71950004 && cmd[1]==i+((i%groupSize)<<12)+((i/groupSize)<<24) && cmd[2]==x+(y<<16));
	assert(cmd[3]==dx-1+((dy-1)<<16) && cmd[5]==0x401001);
	assert(cmd[6]==0x71a00001 && cmd[7]==t[i].slice_data_size && cmd[8]==offset);
#ifdef RUN002_INTEL_TILE_COMPARE
	using Avp=mhw_vdbox_avp_g12_X;
	Avp::AVP_TILE_CODING_CMD oracle;
	oracle.DW1.FrameTileId=i;
	oracle.DW1.TgTileNum=i%groupSize;
	oracle.DW1.TileGroupId=i/groupSize;
	oracle.DW2.TileColumnPositionInSbUnit=x;
	oracle.DW2.TileRowPositionInSbUnit=y;
	oracle.DW3.TileWidthInSuperblockUnitMinus1=dx-1;
	oracle.DW3.TileHeightInSuperblockUnitMinus1=dy-1;
	oracle.DW4.IslasttileofcolumnFlag=i>=2;
	oracle.DW4.IslasttileofrowFlag=i%2;
	oracle.DW4.IsstarttileoftilegroupFlag=i%groupSize==0;
	oracle.DW4.IsendtileoftilegroupFlag=i%groupSize==groupSize-1;
	oracle.DW4.IslasttileofframeFlag=i==3;
	oracle.DW4.DisableCdfUpdateFlag=p.pic_info_fields.bits.disable_cdf_update;
	oracle.DW4.DisableFrameContextUpdateFlag=p.pic_info_fields.bits.disable_frame_end_update_cdf
		|| i!=p.context_update_tile_id;
	oracle.DW5.NumberOfActiveBePipes=1;
	oracle.DW5.NumOfTileColumnsMinus1InAFrame=1;
	oracle.DW5.NumOfTileRowsMinus1InAFrame=1;
	Avp::AVP_BSD_OBJECT_CMD bsd;
	bsd.DW1.TileIndirectBsdDataLength=t[i].slice_data_size;
	bsd.DW2.TileIndirectDataStartAddress=offset;
	static_assert(sizeof(oracle)==24 && sizeof(bsd)==12);
	assert(!memcmp(cmd,&oracle,sizeof(oracle)) && !memcmp(cmd+6,&bsd,sizeof(bsd)));
	comparisons+=9;
#endif
}

static void replay(const Picture& p,const Tile* expected)
{
	// Replay both FFmpeg layouts, including independent full-size copies
	// of each group in the 6.1 case, against exactly the same compressed tiles.
	for (unsigned n:{1u,groupSize}) {
		Tile t[4];
		memcpy(t,original,sizeof(t));
		renku_vld_part parts[9]={{uintptr_t(&p),VAPictureParameterBufferType,sizeof(p)}};
		unsigned count=1,result=0;
		for (unsigned i=0;i<4;i+=n) {
			parts[count++]={uintptr_t(&t[i]),VASliceParameterBufferType,unsigned(sizeof(Tile)*n)};
			parts[count++]={uintptr_t(payload[i].data()),VASliceDataBufferType,unsigned(payload[i].size())};
		}
		Av1Parts normalized;
		auto accepted=[&] { return normalized.unpack(parts,count,ten,result); };
		assert(accepted() && result==9 && !memcmp(normalized.parameters,expected,sizeof(t)));
		assert(!normalized.unpack(parts,count,!ten,result));
		if (n==1) {
			payload[2][0]^=1;
			assert(!accepted());
			payload[2][0]^=1;
			assert(!normalized.unpack(parts,count-2,ten,result));
		}
		auto reject=[&](auto& field,auto bad) {
			const auto old=field;
			field=bad;
			assert(!accepted());
			field=old;
		};
		reject(t[2].tile_row,0);
		reject(t[2].tile_column,1);
		reject(t[1].slice_data_offset,t[0].slice_data_offset);
		reject(t[0].slice_data_offset,UINT32_MAX);
		reject(t[2].slice_data_size,UINT32_MAX);
		reject(t[3].slice_data_size,0);
		reject(t[0].slice_data_flag,VA_SLICE_DATA_FLAG_BEGIN);
		reject(parts[1].bytes,0);
		reject(parts[2].type,VASliceParameterBufferType);
		assert(accepted());
	}
}

#include "filters.inc"
#include "entropy.inc"

static void inspect(const renku_vld_request& request)
{
	const auto* parts=reinterpret_cast<const renku_vld_part*>(request.address);
	Gen12TileBatch out;
	if (av1) {
		assert(request.count==9 && nparams==4);
		Picture p;
		memcpy(&p,reinterpret_cast<const void*>(parts[0].address),sizeof(p));
		assert(p.tile_cols==2 && p.tile_rows==2 && p.pic_info_fields.bits.uniform_tile_spacing_flag);
		Tile tiles[4];
		unsigned bytes=0;
		for (unsigned i=0;i<4;++i) {
			const auto& param=parts[1+2*i];
			const auto& data=parts[2+2*i];
			assert(param.bytes==sizeof(Tile));
			memcpy(&tiles[i],reinterpret_cast<const void*>(param.address),sizeof(Tile));
			assert(!tiles[i].slice_data_offset && original[i].slice_data_size==data.bytes);
			assert(!memcmp(reinterpret_cast<const void*>(data.address),
				payload[i].data()+original[i].slice_data_offset,data.bytes));
			bytes+=data.bytes;
		}
		assert(request.bytes==sizeof(p)+sizeof(tiles)+bytes);
		replay(p,tiles);
		assert(out.avp(p,ten,tiles,4,bytes) && out.used==36);
		unsigned offset=0;
		for (unsigned i=0;i<4;++i) {
			checkAv1Words(p,tiles,out.words+9*i,i,offset);
			offset+=tiles[i].slice_data_size;
		}
		assert(offset==bytes);
		entropy::avp(request,p,tiles,bytes,out);
		filters::avp(out,p,tiles,bytes);
		assert(!out.avp(p,ten,tiles,4,bytes+1) && !out.used);
		assert(!out.avp(p,ten,tiles,4,bytes-1) && !out.used);
		assert(!out.avp(p,ten,tiles,3,bytes) && !out.used);
		p.context_update_tile_id=4;
		assert(!out.avp(p,ten,tiles,4,bytes));
		p.context_update_tile_id=0;
		p.pic_info_fields.bits.uniform_tile_spacing_flag=0;
		p.width_in_sbs_minus_1[0]=UINT16_MAX;
		assert(!out.avp(p,ten,tiles,4,bytes));
		p.width_in_sbs_minus_1[0]=p.height_in_sbs_minus_1[0]=0;
		assert(out.avp(p,ten,tiles,4,bytes) && out.words[9+2]==1 && out.words[18+2]==65536);
		p.profile=1;
		assert(!out.avp(p,ten,tiles,4,bytes));
		totalBytes+=bytes;
	} else {
		assert(request.count==3 && parts[2].bytes==payload[0].size());
		assert(!memcmp(reinterpret_cast<const void*>(parts[2].address),
			payload[0].data(),parts[2].bytes));
		VADecPictureParameterBufferVP9 p;
		memcpy(&p,reinterpret_cast<const void*>(parts[0].address),sizeof(p));
		assert(p.log2_tile_columns==1 && p.log2_tile_rows==1);
		const auto size=parts[2].bytes;
		VASliceParameterBufferVP9 slice;
		assert(parts[1].bytes==sizeof(slice));
		memcpy(&slice,reinterpret_cast<const void*>(parts[1].address),sizeof(slice));
		const auto* frame=reinterpret_cast<const uint8_t*>(parts[2].address);
		assert(out.hcp(p,ten,size,slice,frame) && out.used==3 && out.words[0]==0x73a00001);
		assert(out.words[1]+out.words[2]==size && out.words[2]==p.frame_header_length_in_bytes);
#ifdef RUN002_INTEL_TILE_COMPARE
		mhw_vdbox_hcp_g12_X::HCP_BSD_OBJECT_CMD bsd;
		bsd.DW1.IndirectBsdDataLength=size-p.frame_header_length_in_bytes;
		bsd.DW2.IndirectDataStartAddress=p.frame_header_length_in_bytes;
		static_assert(sizeof(bsd)==12);
		assert(!memcmp(out.words,&bsd,sizeof(bsd)));
		comparisons+=3;
#endif
		entropy::hcp(request,p,slice,size,frame,out);
		filters::hcp(out,p,slice,frame,size);
		assert(!out.hcp(p,!ten,size,slice,frame) && !out.used);
		assert(!out.hcp(p,ten,p.frame_header_length_in_bytes+p.first_partition_size,slice,frame));
		p.log2_tile_columns=2;
		assert(!out.hcp(p,ten,size,slice,frame));
		p.log2_tile_columns=255;
		assert(!out.hcp(p,ten,size,slice,frame));
		p.log2_tile_columns=1;
		p.first_partition_size=0;
		assert(!out.hcp(p,ten,size,slice,frame));
		totalBytes+=size;
	}
	++submits;
}

// Four separate handles for the same FFmpeg 6.1 group must not exhaust
// the 16 MiB budget. Conversely four full, independent groups cannot be
// smuggled through using the same backing. Destruction is out of order.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
static void pressure()
{
	TransportDriver driver(VAProfileAV1Profile0,false);
	auto& v=driver.va;
	auto* c=&driver.driver;
	VAConfigID config=0;
	VASurfaceID id=0;
	VAContextID ctx=0;
	assert(!v.vaCreateConfig(c,VAProfileAV1Profile0,VAEntrypointVLD,nullptr,0,&config));
	assert(!v.vaCreateSurfaces(c,w,h,VA_RT_FORMAT_YUV420,1,&id));
	assert(!v.vaCreateContext(c,config,w,h,VA_PROGRESSIVE,&id,1,&ctx));
	Picture p{};
	p.current_frame=id;
	p.frame_width_minus1=w-1;
	p.frame_height_minus1=h-1;
	p.seq_info_fields.fields.subsampling_x=p.seq_info_fields.fields.subsampling_y=1;
	p.pic_info_fields.bits.uniform_tile_spacing_flag=1;
	p.tile_cols=p.tile_rows=2;
	constexpr unsigned length=RENKU_VLD_MAX_BYTES/4;
	std::vector<uint8_t> data(length,0x55);
	driver.inspect=[](const renku_vld_request& in) {
		assert(in.sequence==1 && in.count==9 && in.bytes==length+sizeof(Picture)+4*sizeof(Tile));
		const auto* parts=reinterpret_cast<const renku_vld_part*>(in.address);
		for (unsigned i=0;i<4;++i) {
			const auto& raw=parts[2+2*i];
			const auto* bytes=reinterpret_cast<const uint8_t*>(raw.address);
			assert(raw.bytes==length/4 && bytes[0]==0x55 && bytes[raw.bytes-1]==0x55);
		}
	};
	for (bool split:{true,false}) {
		VABufferID b[9]{},donor=0;
		assert(!v.vaCreateBuffer(c,ctx,VAPictureParameterBufferType,sizeof(p),1,&p,&b[0]));
		assert(!v.vaCreateBuffer(c,ctx,VASliceDataBufferType,length,1,data.data(),&donor));
		for (unsigned i=0;i<4;++i) {
			Tile t{};
			t.tile_row=i/2;
			t.tile_column=i%2;
			t.tg_start=split ? i:0;
			t.tg_end=split ? i:3;
			t.slice_data_offset=split ? 0:i*(length/4);
			t.slice_data_size=split ? length:length/4;
			assert(!v.vaCreateBuffer(c,ctx,VASliceParameterBufferType,sizeof(t),1,&t,&b[1+i*2]));
			assert(!v.vaCreateBuffer(c,ctx,VASliceDataBufferType,length,1,data.data(),&b[2+i*2]));
		}
		assert(!v.vaDestroyBuffer(c,donor));
		data.front()=data.back()=0x44;
		assert(!v.vaBeginPicture(c,ctx,id) && !v.vaRenderPicture(c,ctx,b,9));
		assert(v.vaEndPicture(c,ctx)==(split ? VA_STATUS_ERROR_INVALID_PARAMETER:VA_STATUS_SUCCESS));
		assert(driver.issued==unsigned(!split));
		for (unsigned i:{2,4,0,5,7,8,1,3,6}) assert(!v.vaDestroyBuffer(c,b[i]));
		data.front()=data.back()=0x55;
	}
	assert(!v.vaDestroyContext(c,ctx));
	assert(!v.vaDestroySurfaces(c,&id,1));
	assert(!v.vaDestroyConfig(c,config));
	puts("PASS AV1 repeated group 4 MiB one snapshot, 16 MiB expansion refused, next sequence=1");
}
#pragma GCC diagnostic pop

struct Consumer {
	TransportDriver& driver;
	bool offer(VADisplay d,const AVFrame& frame,int64_t stamp)
	{
		auto& slot=driver.surface(VASurfaceID(uintptr_t(frame.data[3])));
		return d==&driver.display && stamp>=0 && slot.visible==slot.tag && slot.read!=slot.tag;
	}
	bool retired(const AVFrame& frame)
	{
		auto& slot=driver.surface(VASurfaceID(uintptr_t(frame.data[3])));
		slot.read=slot.tag;
		return true;
	}
};

int main(int argc,char** argv)
{
	assert(argc==4);
	av1=!strcmp(argv[2],"av1");
	ten=!strcmp(argv[3],"10");
	assert(av1 || !strcmp(argv[2],"vp9"));
	entropy::init();
	if (av1 && !ten) { transportControls(); pressure(); }
	TransportDriver driver(av1 ? VAProfileAV1Profile0:ten ? VAProfileVP9Profile2:VAProfileVP9Profile0,ten);
	createOriginal=driver.va.vaCreateBuffer;
	driver.va.vaCreateBuffer=capture;
	driver.inspect=inspect;
	AVFormatContext* file=nullptr;
	assert(!avformat_open_input(&file,argv[1],nullptr,nullptr));
	assert(!avformat_find_stream_info(file,nullptr) && file->nb_streams==1);
	auto* stream=file->streams[0];
	auto* codec=avcodec_alloc_context3(avcodec_find_decoder_by_name(argv[2]));
	assert(codec && !avcodec_parameters_to_context(codec,stream->codecpar));
	codec->pkt_timebase={1,1000000};
	auto* packet=av_packet_alloc();
	n150_stream::Decoder decoder;
	assert(!decoder.openSurfaces(*codec));
	Consumer consumer{driver};
	unsigned received=0;
	for (;;) {
		const int rc=decoder.receiveSurface(consumer);
		if (rc==AVERROR_EOF) break;
		if (rc==AVERROR(EAGAIN)) {
			const int read=av_read_frame(file,packet);
			assert(read==0 || read==AVERROR_EOF);
			if (!read) av_packet_rescale_ts(packet,stream->time_base,codec->pkt_timebase);
			assert(!decoder.sendSurfacePacket(read ? nullptr:packet));
			av_packet_unref(packet);
			continue;
		}
		assert(!rc && decoder.retireSurface(consumer));
		++received;
	}
	assert(received==6 && submits==received && driver.issued==received && driver.waits==received);
	assert(!driver.reads && decoder.closeSurfaces() && !driver.context && driver.freed==driver.allocated);
	if (av1) assert(grouped*groupSize+repeated==received*4);
#ifdef RUN002_INTEL_TILE_COMPARE
	assert(comparisons==received*(av1 ? 36:3));
#endif
	assert(entropy::starts==received);
	printf("ENTROPY %s %s-bit frames=%u carried=%u model_writes=%u GPU=NOT_RUN\n",
		argv[2],argv[3],entropy::starts,entropy::carried,entropy::writes);
	printf("FILTER %s %s-bit intel_words=%u synthetic_words=%u refused=%u GPU=NOT_RUN\n",
		argv[2],argv[3],filters::words,filters::synthetic,filters::refused);
	printf("PASS Gen12 %s %s-bit 2x2 frames=%u group_tiles=%u grouped=%u individual=%u bytes=%u intel_words=%u VCS=NOT_RUN\n",
		argv[2],argv[3],received,groupSize,grouped,repeated,totalBytes,comparisons);
	av_packet_free(&packet);
	avcodec_free_context(&codec);
	avformat_close_input(&file);
}
