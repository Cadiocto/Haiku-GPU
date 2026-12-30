// SPDX-License-Identifier: MIT
#include "Run002VaDecoder.h"
#include "Run002AvcDpb.h"
#include "Run002AvcPrediction.h"
#ifdef N150_AVC_MFX_REFERENCE
#include "mhw_vdbox_mfx_hwcmd_g12_X.h"
using Mfx=mhw_vdbox_mfx_g12_X;
#endif
#include "Run002TimeWindow.h"
#include "N150DirectProtocol.h"
#include <va/va_backend.h>
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

constexpr unsigned w=1920,h=1088;
#include "driver.inc"

using Dpb=n150_media::AvcDpb;
#ifdef N150_AVC_MFX_REFERENCE
#include "intel-stores.h"
#endif
#include "stores.h"
struct Capture:Driver {
	StoreTest bound;
#ifdef N150_AVC_MFX_REFERENCE
	intel_stores::CodechalDecodeAvc intel;
#endif
	Dpb& dpb;
	Dpb::Plan plan;
	using Prediction=n150_media::AvcPrediction;
	Prediction::Owner writes[64]{};
	unsigned mfxLists=0,stalePredictions=0,dummyLists=0;
	unsigned retainedAfterOutput=0,presentationOnly=0,ended=0,staleReuse=0,
		checkedReferences=0,lifetimeRejected=0,idrDiscard=0;
	// Independent ordered-decode reference. Preserve the previous
	// picture's still-valid stores first, then assign the lowest free
	// index to each newly appearing reference in current VA order.
	unsigned prior[16]{},moves=0,changedLists=0;
	void assign(unsigned count,unsigned (&stores)[16])
	{
		unsigned current[16]{};
		for (unsigned i=0;i<count;++i) {
			const auto sn=surface(p.ReferenceFrames[i].picture_id).tag;
			assert(sn && sn<packet);
			stores[i]=16;
			for (unsigned j=0;j<16;++j) if (prior[j]==sn) {
				assert(!current[j] && stores[i]==16);
				stores[i]=j;
				current[j]=sn;
			}
		}
		for (unsigned i=0;i<count;++i) {
			if (stores[i]==16) {
				unsigned j=0;
				while (j<16 && current[j]) ++j;
				assert(j<16);
				stores[i]=j;
				current[j]=surface(p.ReferenceFrames[i].picture_id).tag;
			}
			moves+=stores[i]!=i;
		}
		memcpy(prior,current,sizeof(prior));
	}

	void prediction()
	{
		auto source=[&](VASurfaceID id,Prediction::Owner& owner) {
			if (!id || id>allocated || !surface(id).tag) return false;
			owner=writes[id];
			return surface(id).tag==owner.serial;
		};
		Prediction value{};
		assert(Prediction::prepare(dpb,epoch,packet,active,source,value));
		assert(value.listCount==(key ? 0u:s.slice_type==0 ? 1u:2u));
		assert(value.sourceCount==(key ? 0u:dpb.references()));
		assert(value.recordCount==(key ? 1u:value.listCount));
		if (key) {
			assert(!value.used && value.lists[0].words[0]==0x71040008);
			for (unsigned i=1;i<10;++i) assert(!value.lists[0].words[i]);
#ifdef N150_AVC_MFX_REFERENCE
			Mfx::MFX_AVC_REF_IDX_STATE_CMD dummy;
			assert(!memcmp(value.lists[0].words,&dummy,sizeof(dummy)));
#endif
			++dummyLists;
		}
		unsigned stores[16]{};
		assign(value.sourceCount,stores);
#ifdef N150_AVC_MFX_REFERENCE
		intel.check(p,value.sourceCount,stores);
#endif
		bound.check(dpb,epoch,packet,allocated,p,value.sourceCount,stores,plan.target.store);
		for (unsigned i=0;i<value.sourceCount;++i) {
			const auto& ref=p.ReferenceFrames[i];
			assert(ref.picture_id==value.sources[i].surface
				&& value.poc[stores[i]*2]==uint32_t(ref.TopFieldOrderCnt)
				&& value.poc[stores[i]*2+1]==uint32_t(ref.BottomFieldOrderCnt));
			const auto& live=surface(ref.picture_id);
			Dpb::Retention use{};
			assert(dpb.retention(epoch,live.tag,ref.picture_id,use) && use.reference && !use.writer
				&& use.presentation==(live.read!=live.tag));
			++checkedReferences;
		}
		assert(value.poc[32]==uint32_t(p.CurrPic.TopFieldOrderCnt)
			&& value.poc[33]==uint32_t(p.CurrPic.BottomFieldOrderCnt));
		for (unsigned i=0;i<value.listCount;++i) {
			const auto& ref=i ? s.RefPicList1[0]:s.RefPicList0[0];
			unsigned slot=0;
			while (slot<value.sourceCount && p.ReferenceFrames[slot].picture_id!=ref.picture_id) ++slot;
			assert(slot<value.sourceCount);
			changedLists+=slot!=stores[slot];
			slot=stores[slot];
			const auto* words=value.lists[i].words;
			assert(words[0]==0x71040008 && words[1]==i && (words[2]&0xff)==2*slot);
#ifdef N150_AVC_MFX_REFERENCE
			Mfx::MFX_AVC_REF_IDX_STATE_CMD expected;
			expected.DW1.RefpiclistSelect=i;
			auto* bytes=reinterpret_cast<unsigned char*>(expected.ReferenceListEntry);
			memset(bytes,0x80,sizeof(expected.ReferenceListEntry));
			bytes[0]=uint8_t(2*slot);
			static_assert(sizeof(expected)==sizeof(value.lists[0]));
			assert(!memcmp(words,&expected,sizeof(expected)));
#endif
			++mfxLists;
		}
#ifdef N150_AVC_MFX_REFERENCE
		if (s.slice_type==1) {
			Mfx::MFX_AVC_SLICE_STATE_CMD slice;
			slice.DW2.Value=slice.DW3.Value=0;
			slice.DW2.NumberOfReferencePicturesInInterPredictionList0=1+s.num_ref_idx_l0_active_minus1;
			slice.DW2.NumberOfReferencePicturesInInterPredictionList1=1+s.num_ref_idx_l1_active_minus1;
			slice.DW2.Log2WeightDenomLuma=slice.DW2.Log2WeightDenomChroma=5;
			slice.DW3.DirectPredictionType=s.direct_spatial_mv_pred_flag;
			slice.DW3.WeightedPredictionIndicator=p.pic_fields.bits.weighted_bipred_idc;
			assert(value.counts==slice.DW2.Value && value.prediction==slice.DW3.Value);
		}
#endif
		// Invalidate each entry individually, including unselected DPB
		// slots that the current picture will discard via MMCO.
		for (unsigned i=0;i<value.sourceCount;++i) for (unsigned fault=0;fault<7;++fault) {
			Prediction rejected=value;
			const auto id=value.sources[i].surface;
			auto altered=[&](VASurfaceID v,Prediction::Owner& record) {
				if (!source(v,record)) return false;
				if (id!=v) return true;
				if (!fault) return false;
				if (fault==1) --record.epoch;
				if (fault==2) --record.serial;
				if (fault==3) record.surface=active;
				if (fault==4) record.poc^=1;
				if (fault==5) record.visible=false;
				if (fault==6) record.vectors=false;
				return true;
			};
			assert(!Prediction::prepare(dpb,epoch,packet,active,altered,rejected));
			assert(!rejected.sourceCount && !rejected.listCount && !rejected.lists[0].words[0]);
			++stalePredictions;
		}
	}
	uint64_t epoch=1;
	unsigned packet=0,parts=0;
	int64_t pts=0,dts=0;
	bool key=false;
	unsigned idr=0,b=0,bref=0,modifications=0,removals=0,wraps=0,missing=0;

	decltype(va.vaCreateBuffer) make;
	decltype(va.vaEndPicture) submit;
	VAPictureParameterBufferH264 p{};
	VASliceParameterBufferH264 s{};
	std::vector<uint8_t> bytes;
	explicit Capture(Dpb& dpb): Driver(VAProfileH264High,false),dpb(dpb)
	{
		make=va.vaCreateBuffer;
		submit=va.vaEndPicture;
		va.vaCreateBuffer=[](VADriverContextP d,VAContextID id,VABufferType type,
			unsigned size,unsigned n,void* data,VABufferID* out) {
			auto& capture=static_cast<Capture&>(get(d));
			assert(n==1 && size && data);
			static constexpr VABufferType sequence[]={VAPictureParameterBufferType,VAIQMatrixBufferType,
				VASliceParameterBufferType,VASliceDataBufferType};
			assert(capture.parts<4 && type==sequence[capture.parts++]);
			if(type==VAPictureParameterBufferType){
				assert(size==sizeof(capture.p)); memcpy(&capture.p,data,size);
			}else if(type==VASliceParameterBufferType){
				assert(size==sizeof(capture.s)); memcpy(&capture.s,data,size);
			}else if(type==VASliceDataBufferType){
				auto* ptr=(uint8_t*)data;
				capture.bytes.assign(ptr,ptr+size);
			}else assert(type==VAIQMatrixBufferType);
			return capture.make(d,id,type,size,n,data,out);
		};
		va.vaEndPicture=[](VADriverContextP d,VAContextID id){
			auto& capture=static_cast<Capture&>(get(d));
			assert(capture.parts==4);
			capture.parts=0;
			capture.visit();
			const auto target=capture.active;
			const auto status=capture.submit(d,id);
			assert(status==VA_STATUS_SUCCESS);
			capture.commit(target);
			return status;
		};
	}
	unsigned rejected=0,highWater=0,asymmetric=0;
	int64_t priorDts=INT64_MIN;
	VASurfaceID lastTarget=0;

	void controls()
	{
		auto reject=[&](auto& picture,auto& slice,const uint8_t* nal,
			unsigned size,int64_t presentation,int64_t decode) {
			Dpb::Plan bad{};
			assert(!dpb.prepare(epoch,packet,presentation,decode,key,picture,slice,nal,size,bad));
			assert(!bad.target.serial);
			++rejected;
		};
		auto change=[&](auto& field,auto value) {
			const auto old=field;
			assert(old!=value);
			field=value;
			reject(p,s,bytes.data(),bytes.size(),pts,dts);
			field=old;
		};
		if (packet==1) {
			Dpb strict;
			assert(!strict.start(0,4,2,0) && !strict.start(1,17,2,0)
				&& !strict.start(1,1,2,0) && strict.start(epoch,4,2,0));
			assert(!strict.prepare(epoch,packet,pts,INT64_MIN,key,p,s,bytes.data(),bytes.size(),plan));
			assert(!dpb.prepare(epoch+1,packet,pts,dts,key,p,s,bytes.data(),bytes.size(),plan));
			assert(!dpb.prepare(epoch,packet+1,pts,dts,key,p,s,bytes.data(),bytes.size(),plan));
			assert(!dpb.prepare(epoch,packet,pts,dts,false,p,s,bytes.data(),bytes.size(),plan));
			change(p.num_ref_frames,3u);
			change(p.CurrPic.flags,0u);
			change(s.first_mb_in_slice,1u);
			change(s.slice_data_bit_offset,unsigned(s.slice_data_bit_offset+1));
			change(bytes[0],bytes[0]^0x60);
			auto shortSlice=s;
			shortSlice.slice_data_size=3;
			reject(p,shortSlice,bytes.data(),3,pts,dts);
			reject(p,s,bytes.data(),bytes.size(),-1,dts);
		}
		if (packet==3) {
			// Both alternatives are live and in the DPB. ID membership
			// alone cannot catch an incorrect prediction list.
			auto swap0=s;
			swap0.RefPicList0[0]=s.RefPicList1[0];
			reject(p,swap0,bytes.data(),bytes.size(),pts,dts);
			auto swap1=s;
			swap1.RefPicList1[0]=s.RefPicList0[0];
			reject(p,swap1,bytes.data(),bytes.size(),pts,dts);
			change(s.RefPicList1[0].TopFieldOrderCnt,s.RefPicList1[0].TopFieldOrderCnt+2);
			change(s.RefPicList0[0].frame_idx,9u);
			change(s.RefPicList1[0].flags,unsigned(VA_PICTURE_H264_LONG_TERM_REFERENCE));
			change(p.ReferenceFrames[1].picture_id,p.ReferenceFrames[0].picture_id);
			change(p.CurrPic.picture_id,p.ReferenceFrames[0].picture_id);
			change(p.frame_num,15u);
			change(p.CurrPic.TopFieldOrderCnt,p.CurrPic.TopFieldOrderCnt+4);
			reject(p,s,bytes.data(),bytes.size(),pts,INT64_MIN);
			reject(p,s,bytes.data(),bytes.size(),pts,pts+1);
		}
		if (packet==4) {
			reject(p,s,bytes.data(),bytes.size(),pts,priorDts);
			change(bytes[0],bytes[0]^0x40); // promote non-reference B
		}
		if (packet==5) {
			// P explicitly jumps over the most recent B reference.
			// A pending non-reference B is absent from ReferenceFrames
			// but must remain reserved until presentation.
			change(p.CurrPic.picture_id,lastTarget);
			auto wrong=s;
			wrong.RefPicList0[0]=p.ReferenceFrames[0];
			reject(p,wrong,bytes.data(),bytes.size(),pts,dts);
		}
		if (packet==6) {
			// This particular NAL's first MMCO starts at bit 30 (trace_headers).
			// Change op 1 (010) to long-term op 2 (011).
			assert((bytes[3]&3)==1 && !(bytes[4]&128));
			change(bytes[4],bytes[4]^128);
		}
	}

	void visit()
	{
		assert(packet==issued+1 && active==p.CurrPic.picture_id);
		assert(bytes.size() && bytes.size()==s.slice_data_size);
		if (epoch==1) controls();
		if (writes[active].serial) {
			Dpb::Retention previous{};
			assert(dpb.retention(epoch,writes[active].serial,active,previous)
				&& !previous.writer && !previous.presentation && (key || !previous.reference));
			idrDiscard+=previous.reference;
		}
		if (!dpb.prepare(epoch,packet,pts,dts,key,p,s,bytes.data(),bytes.size(),plan)) {
			fprintf(stderr,"REJECTED epoch=%lu packet=%u PTS=%ld DTS=%ld kind=%u refs=%u queued=%u\n",
				epoch,packet,pts,dts,s.slice_type,dpb.references(),dpb.queued());
			abort();
		}
		assert(plan.target.surface==active && plan.epoch==epoch);
		Dpb::Retention write{};
		assert(dpb.retention(epoch,packet,active,write) && write.writer
			&& !write.reference && !write.presentation);
		auto rejectUse=[&](uint64_t gen,uint64_t serial,VASurfaceID id) {
			Dpb::Retention empty{true,true,true};
			assert(!dpb.retention(gen,serial,id,empty) && !empty.held());
			++lifetimeRejected;
		};
		rejectUse(epoch-1,packet,active);
		rejectUse(epoch,packet+1,active);
		rejectUse(epoch,packet,VA_INVALID_ID);
		if (writes[active].serial) {
			rejectUse(epoch,writes[active].serial,active);
			++staleReuse;
		}
		assert((plan.kind==2)==key && (plan.l0.serial!=0)==!key && (plan.l1.serial!=0)==(plan.kind==1));
		if (plan.l0.serial) assert(plan.l0Index<4 && p.ReferenceFrames[plan.l0Index].picture_id==plan.l0.surface);
		else assert(plan.l0Index==16);
		if (plan.l1.serial) {
			assert(plan.l1Index<4 && p.ReferenceFrames[plan.l1Index].picture_id==plan.l1.surface);
			assert(plan.implicit && plan.weight0+plan.weight1==64);
			assert(plan.weight0==(plan.reference?43u:32u));
			asymmetric+=plan.weight0!=plan.weight1;
		} else assert(plan.l1Index==16 && !plan.implicit && !plan.weight0 && !plan.weight1);
		for (auto ref:{plan.l0,plan.l1}) {
			if (!ref.serial) continue;
			assert(ref.serial<packet && surface(ref.surface).tag==ref.serial);
		}
		prediction();
		if (packet==3) {
			Dpb lost=dpb;
			assert(!lost.finish(epoch,packet,active,false) && !lost.drain(epoch));
			Dpb::Retention unknown{true,true,true};
			assert(!lost.retention(epoch,packet,active,unknown) && !unknown.held());
			assert(!lost.retention(epoch,plan.l0.serial,plan.l0.surface,unknown));
			Dpb::Plan ignored;
			assert(!lost.prepare(epoch,packet,pts,dts,key,p,s,bytes.data(),bytes.size(),ignored));
			assert(!lost.start(epoch,4,2,0) && lost.start(epoch+1,4,2,0));
			assert(!lost.queued() && !lost.references());
			assert(!dpb.finish(epoch+1,packet,active,true)
				&& !dpb.finish(epoch,packet,active+1,true)
				&& !dpb.finish(epoch,packet-1,active,true)
				&& !dpb.start(epoch+1,4,2,0) && !dpb.drain(epoch));
		}
		// In this harness a successful mock VA end is the only signal.
		// A real backend must check a VD0 completion and status first.
	}
	void commit(VASurfaceID target)
	{
		assert(dpb.finish(epoch,packet,target,true) && !dpb.finish(epoch,packet,target,true));
		Dpb::Retention use{};
		assert(dpb.retention(epoch,packet,target,use) && !use.writer && use.presentation
			&& use.reference==plan.reference);
		presentationOnly+=!use.reference;
		if (writes[target].serial)
			assert(!dpb.retention(epoch,writes[target].serial,target,use) && !use.held());
		bound.commit(dpb,epoch,packet,target,plan.reference);
		writes[target]={epoch,packet,target,plan.target.poc,plan.reference,plan.reference};
		Dpb::DependencySet old{};
		assert(!dpb.dependencies(epoch,packet,target,old) && !old.count);
		highWater=std::max(highWater,dpb.references());
		if (packet==1) assert(dpb.output(epoch,packet,target,pts)==Dpb::Output::Invalid);
		idr+=key;
		b+=plan.kind==1;
		bref+=plan.kind==1 && plan.reference;
		modifications+=plan.modified;
		removals+=plan.removed;
		wraps+=!key && plan.reference && !plan.target.number;
		missing+=dts==INT64_MIN;
		priorDts=dts;
		lastTarget=target;
	}
};

static int64_t stamp(unsigned i) { return ((int64_t(i)*1000+15)/30)*1000; }

int main(int argc,char** argv)
{
	assert(argc==2);
	Dpb queue;
	unsigned freed=0,allocated=0,labels=0;
	AVFormatContext* file=nullptr;
	assert(!avformat_open_input(&file,argv[1],nullptr,nullptr));
	assert(avformat_find_stream_info(file,nullptr)>=0 && file->nb_streams==2);
	const auto& stream=*file->streams[0];
	const auto& p=*stream.codecpar;
	assert(p.codec_id==AV_CODEC_ID_H264 && p.profile==AV_PROFILE_H264_HIGH && p.width==1920 && p.height==1080);
	assert(p.video_delay==2 && !n150_direct::ipMetadata(p));
	auto* impl=avcodec_find_decoder_by_name("h264");
	AVFrame* frame=av_frame_alloc();
	AVFrame* pixels=av_frame_alloc();
	AVPacket* packet=av_packet_alloc();
	assert(packet && frame && pixels);
	auto play=[&](uint64_t epoch,unsigned cut,unsigned stop) {
		const unsigned begin=cut/30*30;
		if (epoch>1) {
			assert(!av_seek_frame(file,0,stamp(cut)/1000,AVSEEK_FLAG_BACKWARD));
		}
		// get_format is single-use. A seek retires the whole VA worker
		// and obtains a fresh gate and pool, including recycled IDs.
		auto driver=std::make_unique<Capture>(queue);
		driver->epoch=epoch;
		auto* ctx=avcodec_alloc_context3(impl);
		auto* cpu=avcodec_alloc_context3(impl);
		for (auto* codec:{ctx,cpu}) {
			assert(codec && impl && !avcodec_parameters_to_context(codec,&p));
			codec->pkt_timebase={1,1000000};
			codec->thread_count=1;
			codec->err_recognition=AV_EF_EXPLODE|AV_EF_CAREFUL;
		}
		ctx->hw_device_ctx=av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_VAAPI);
		assert(ctx->hw_device_ctx);
		auto* api=reinterpret_cast<AVHWDeviceContext*>(ctx->hw_device_ctx->data);
		static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&driver->display;
		assert(!av_hwdevice_ctx_init(ctx->hw_device_ctx));
		// Try the shipping IP filter against this stream first. It must
		// refuse the format before creating a configuration or a target.
		auto* ip=avcodec_alloc_context3(impl);
		assert(ip && !avcodec_parameters_to_context(ip,&p));
		ip->thread_count=1;
		ip->hw_device_ctx=av_buffer_ref(ctx->hw_device_ctx);
		ip->coded_width=w;
		ip->coded_height=h;
		ip->sw_pix_fmt=AV_PIX_FMT_YUV420P;
		ip->refs=1;
		n150_media::VaDecoder restricted;
		const AVPixelFormat choices[]={AV_PIX_FMT_VAAPI,AV_PIX_FMT_NONE};
		assert(ip->has_b_frames==2 && restricted.attach(*ip,RENKU_N150_CODEC_AVC_IP_ONLY));
		assert(ip->get_format(ip,choices)==AV_PIX_FMT_NONE && !driver->probes && !driver->allocated);
		avcodec_free_context(&ip);

		n150_media::VaDecoder gate;
		assert(gate.attach(*ctx,RENKU_N150_CODEC_H264));
		assert(!avcodec_open2(ctx,impl,nullptr) && !avcodec_open2(cpu,impl,nullptr));
		assert(queue.start(epoch,4,2,stamp(cut),true) && !queue.queued() && !queue.references());
		unsigned input=0,output=begin,tail=0;
		while(output<stop || stop==1950) {
			const int result=av_read_frame(file,packet);
			assert(!result || result==AVERROR_EOF);
			if (!result) {
				if (packet->stream_index) { av_packet_unref(packet);continue; }
				n150_media::TimeWindow time;
				assert(n150_media::packetTime(packet->pts,packet->dts,packet->duration,
					stream.start_time,stream.time_base.num,stream.time_base.den,time,packet->dts,packet->duration));
				packet->pts=time.dueUs;
				driver->packet=++input;
				driver->pts=packet->pts;
				driver->dts=packet->dts;
				driver->key=bool(packet->flags&AV_PKT_FLAG_KEY);
				if (input==1) assert(driver->key && driver->pts==stamp(begin));
			} else assert(queue.drain(epoch) && !queue.drain(epoch) && !queue.complete(epoch));
			if (int err=avcodec_send_packet(ctx,result?nullptr:packet)) {
				fprintf(stderr,"VA send failed epoch %lu input %u err %d issued %u probed %u\n",epoch,input,err,driver->issued,driver->probes);
				abort();
			}
			assert(!avcodec_send_packet(cpu,result?nullptr:packet));
			av_packet_unref(packet);
			int rc;
			while (!(rc=avcodec_receive_frame(ctx,frame))) {
				int64_t due;
				assert(gate.owns(*frame,due) && due==stamp(output));
				assert(!avcodec_receive_frame(cpu,pixels) && pixels->pts==due && !pixels->hw_frames_ctx
					&& pixels->format==AV_PIX_FMT_YUV420P && pixels->pict_type==frame->pict_type
					&& !pixels->decode_error_flags && !(pixels->flags&AV_FRAME_FLAG_CORRUPT));
				// Decode the fixture's pixel label from the independent CPU output.
				const auto* row=pixels->data[0]+48*pixels->linesize[0];
				for (int bit=0;bit<12;++bit) {
					const auto y=row[48+bit*96];
					assert((output&(1<<bit)) ? y>192:y<64);
				}
				const auto id=VASurfaceID(reinterpret_cast<uintptr_t>(frame->data[3]));
				auto& slot=driver->surface(id);
				assert(slot.tag && slot.read!=slot.tag);
				const auto sn=slot.tag;
				assert(queue.output(epoch-1,sn,id,due)==Dpb::Output::Invalid
					&& queue.output(epoch,sn+1,id,due)==Dpb::Output::Invalid
					&& queue.output(epoch,sn,id+1,due)==Dpb::Output::Invalid
					&& queue.output(epoch,sn,id,due+1)==Dpb::Output::Invalid);
				Dpb::Retention before{},after{};
				assert(queue.retention(epoch,sn,id,before) && before.presentation && !before.writer);
				assert(queue.output(epoch,sn,id,due)==(output<cut?Dpb::Output::Preroll:Dpb::Output::Ready));
				assert(queue.output(epoch,sn,id,due)==Dpb::Output::Invalid);
				assert(queue.retention(epoch,sn,id,after) && !after.presentation && !after.writer
					&& after.reference==before.reference);
				driver->retainedAfterOutput+=after.reference;
				driver->ended+=!after.held();
				slot.read=slot.tag;
				tail+=result==AVERROR_EOF;
				++output;
				++labels;
				av_frame_unref(frame);
				av_frame_unref(pixels);
			}
			assert(rc==(result?AVERROR_EOF:AVERROR(EAGAIN)) && avcodec_receive_frame(cpu,pixels)==rc);
			if (result) break;
		}
		assert(output==stop && input==driver->issued);
		if (stop==1950) assert(tail==2 && queue.complete(epoch));
		else assert(!tail && !queue.complete(epoch) && queue.queued()==2);
		printf("AVC_DPB_EPOCH epoch=%lu idr=%u cut=%u stop=%u preroll=%u tail=%u pending=%u\n",
			epoch,begin,cut,stop,cut-begin,tail,queue.queued());
		avcodec_free_context(&cpu);
		avcodec_free_context(&ctx);
		assert(driver->allocated && driver->freed==driver->allocated && !driver->context
			&& !driver->configs && !driver->reads && !driver->waits);
		freed+=driver->freed;
		allocated+=driver->allocated;
		printf("AVC_REFERENCES epoch=%lu L0_L1=%u stale_refused=%u MFX_FIELDS=%s GPU=NOT_RUN\n",
			epoch,driver->mfxLists,driver->stalePredictions,
#ifdef N150_AVC_MFX_REFERENCE
			"INTEL_GEN12 allocator=INTEL_ORDERED"
#else
			"LOCAL allocator=MODEL"
#endif
		);
		const auto& bound=driver->bound;
		assert(driver->dummyLists==driver->idr && bound.checked==3*input+2*(driver->stalePredictions/7)
			&& bound.rejected==9*bound.checked && bound.reused==driver->reuse);
		printf("AVC_STORES epoch=%lu dummy_idr=%u slots_differ=%u lists_differ=%u overlaps=%u unused=%u "
			"reused=%u objects=%u refused=%u addresses=NONE GPU=NOT_RUN\n",
			epoch,driver->dummyLists,driver->moves,driver->changedLists,bound.sharedSlot,bound.spare,
			bound.reused,bound.checked,bound.rejected);
		assert(bound.verified==input && bound.retiredRefused==input
			&& bound.descriptorRefused==210*input);
		printf("AVC_PREPUBLICATION epoch=%lu verified=%u modified_refused=%u retired_refused=%u GPU=NOT_RUN\n",
			epoch,bound.verified,bound.descriptorRefused,bound.retiredRefused);
		assert(driver->retainedAfterOutput+driver->ended==output-begin
			&& driver->checkedReferences==driver->stalePredictions/7
			&& driver->presentationOnly>0 && driver->retainedAfterOutput>0
			&& driver->lifetimeRejected==3*input+driver->staleReuse
			&& driver->staleReuse==bound.reused);
		printf("AVC_LIFETIME epoch=%lu presentation_only=%u retained_after_output=%u "
			"ended_after_output=%u refs=%u stale_reuse=%u idr_discard=%u refused=%u GPU=NOT_RUN\n",
			epoch,driver->presentationOnly,driver->retainedAfterOutput,driver->ended,
			driver->checkedReferences,driver->staleReuse,driver->idrDiscard,driver->lifetimeRejected);
		if (epoch!=1) return;
		assert(driver->moves==3900 && driver->changedLists==1950 && bound.sharedSlot==520
			&& bound.checked==17810 && bound.rejected==160290 && bound.spare==25220 && bound.reused);
		assert(driver->mfxLists==650+2*1235 && driver->stalePredictions>1950*7);
		assert(driver->idr==65 && driver->issued==1950 && driver->b==1235 && driver->bref==585
			&& driver->modifications==585 && driver->removals==1105 && driver->wraps==65
			&& driver->missing==2 && driver->highWater==4 && driver->asymmetric==585
			&& driver->rejected==23);
		printf("AVC_DPB_FULL va_pictures=%u idr=%u B=%u reference_B=%u modified=%u mmco1=%u "
			"frame_num_wraps=%u missing_initial_DTS=%u dpb_peak=%u asymmetric=%u rejected=%u\n",
			driver->issued,driver->idr,driver->b,driver->bref,driver->modifications,
			driver->removals,driver->wraps,driver->missing,driver->highWater,driver->asymmetric,driver->rejected);
	};
	play(1,0,1950);
	play(2,127,148);
	play(3,5,21);
	play(4,1939,1950);
	av_frame_free(&pixels);
	av_frame_free(&frame);
	av_packet_free(&packet);
	avformat_close_input(&file);
	assert(labels==2029);
	printf("AVC_DPB=PASS libavcodec=%u labels_CPU=%u VA=MODEL surfaces=%u/%u "
		"high_ip=REFUSED GPU=NOT_RUN scanout=UNMEASURED\n",
		avcodec_version()>>16,labels,freed,allocated);
}
