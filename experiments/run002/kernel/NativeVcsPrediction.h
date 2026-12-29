// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_PREDICTION_H
#define RENKU_RUN002_NATIVE_VCS_PREDICTION_H
#include "NativeVcsEngine.h"
#include <new>
#ifdef __HAIKU__
#include <util/kernel_cpp.h>
#endif

namespace n150_media {

// Kernel-owned 128x80 AVC High IDR -> P -> P. A red stripe advances one
// quarter of the picture at a time. No external data or user pointers.
// See tests/run002-vcs-owner/sequence.py for the CPU decode and SPS/PPS.
class NativeVcsPrediction {
	using Q=AvcIdrQueue;
	using L=AvcLayout;
	static constexpr unsigned width=128,height=80;
	static constexpr uint8_t idr[]={
		0x65,0x88,0x84,0x09,0xff,0xfe,0xd4,0x69,0xf3,0x2c,0x85,0xee,0xa9,0x5f,0x1c,0xac,
		0xe5,0x6b,0x79,0x40,0xb3,0x51,0xa9,0x62,0xb2,0x07,0x18,0x93,0x98,0x25,0x9e,0xfd,
		0xc3,0x6b,0x95,0xbf,0xd0,0x0a,0xdc,0x84,0x2a,0xdc,0xe4,0x08,0x21,0xdd,0xfe,0xcd,
		0xee,0x6b,0xf8,0x10,0xa7,0x28,0x08,0x1a,0xd5,0x47
	};
	static constexpr uint8_t p1[]={
		0x41,0x9a,0x22,0x13,0xff,0xb5,0x87,0xf1,0x38,0xef,0xff,0xf1,0xfd,0x22,0x6c,0xf3,
		0x45,0x86,0x1d,0xca,0x65,0xfe,0x57,0x64,0x59,0x42,0xe2,0xf6,0xb8,0x26,0x31,0x79,
		0xe6,0xa2,0x6e,0x84,0x22,0xdc,0xf2,0x89,0xd0,0x03,0x19,0x83,0x21,0x60
	};
	static constexpr uint8_t p2[]={
		0x41,0x9a,0x42,0x13,0xff,0xf6,0x54,0x45,0x47,0x21,0x32,0x85,0xdb,0xa8,0xde,0x45,
		0xad,0xe4,0x53,0x85,0x0b,0x9b,0xe9,0xdf,0x45,0x96,0x58,0x1d,0xdb,0x25,0x81
	};
	uint8_t picture[672]{},iq[240]{},slice[3128]{},bits[sizeof(idr)]{},line[width]{};
	Q::Binding binding;
	Q queue;
	AvcMfx commands{};
	L layout{};
	VideoTag tag(unsigned at) const
	{
		return {binding.owner,binding.context,at+1,binding.targets[at%2]};
	}
	bool prepare(unsigned at)
	{
		const auto t=tag(at);
		const auto* nal=at==0 ? idr:at==1 ? p1:p2;
		const unsigned size=at==0 ? sizeof(idr):at==1 ? sizeof(p1):sizeof(p2);
		// Only the defined VA 1.22 fields consumed by the production parser.
		memset(picture,0,sizeof(picture));
		memset(slice,0,sizeof(slice));
		memset(iq,16,224);
		picture[0]=uint8_t(t.target);
		picture[4]=picture[636]=at;
		picture[12]=picture[16]=2*at;
		picture[612]=width/16-1;
		picture[614]=height/16-1;
		picture[618]=1;
		picture[620]=0x51; picture[621]=0x20; picture[622]=3;
		picture[628]=253;
		picture[630]=picture[631]=254;
		picture[632]=0x11; picture[633]=5;
		slice[0]=size;
		slice[12]=at ? 35:36;
		slice[16]=at ? 0:2;
		slice[21]=247;
		const auto refs=[&](uint8_t* p,unsigned count) {
			for (unsigned i=0;i<count;++i,p+=36) {
				if (at && !i) {
					p[0]=uint8_t(tag(at-1).target);
					p[4]=at-1;
					p[8]=8;
					p[12]=p[16]=2*(at-1);
				} else {
					memset(p,0xff,4);
					p[8]=1;
				}
			}
		};
		refs(picture+36,16);
		refs(slice+28,64);
		const renku_vld_part parts[]={{1,0,sizeof(picture)},{2,1,sizeof(iq)},
			{3,4,sizeof(slice)},{4,5,size}};
		renku_vld_control q{};
		auto& x=q.in;
		x.abi=RENKU_VLD_ABI;
		x.size=sizeof(q);
		x.op=RENKU_VLD_SUBMIT;
		x.profile=RENKU_AVC_HIGH;
		x.owner=t.owner;
		x.context=t.context;
		x.sequence=t.sequence;
		x.target=t.target;
		x.count=4;
		x.address=5;
		for (const auto& part:parts) x.bytes+=part.bytes;
		const auto read=[&](void* dst,uint64_t id,size_t length) {
			if (!dst || !id || id>5 || length!=(id==5 ? sizeof(parts):parts[id-1].bytes))
				return false;
			const void* data[]={picture,iq,slice,nal,parts};
			memcpy(dst,data[id-1],length);
			return true;
		};
		if (queue.stage(q,read)!=Q::Result::Staged) return false;
		const auto* f=queue.front();
		return f && f->bytes==size && f->count==1 && f->target==t.target
			&& f->reference==(at ? tag(at-1).target:0) && !memcmp(nal,bits,size)
			&& commands.encode(queue);
	}
	bool compare(VideoEngine& engine,uint64_t epoch,unsigned at,
		uint32_t& y,uint32_t& uv,const uint8_t*& base)
	{
		const auto t=tag(at);
		VideoView frame{};
		if (engine.view(epoch,t,frame)!=B_OK || !frame.tag.equals(t) || !frame.tileY
			|| !frame.base || (uintptr_t(frame.base)&4095)
			|| frame.bytes!=layout.bo[L::Output].bytes || frame.pitch!=layout.pitch
			|| frame.uv!=size_t(layout.pitch)*layout.uvRows
			|| uintptr_t(frame.base)>UINTPTR_MAX-frame.bytes) return false;
		base=frame.base;
		for (unsigned i=0;i<height*3/2;++i) {
			const bool chroma=i>=height;
			frame.unpackYTileLine(line,width,chroma ? i-height:i,chroma);
			for (unsigned x=0;x<width;++x) {
				const bool red=x/32==at;
				if (chroma) uv+=line[x]!=((x&1) ? (red ? 240:110):(red ? 90:240));
				else y+=line[x]!=(red ? 81:41);
			}
		}
		return !y && !uv && engine.generation(&gN150RenderService)==epoch;
	}
	status_t sequence(VideoEngine& engine,uint64_t epoch,uint32_t& done,uint32_t& y,uint32_t& uv)
	{
		const uint8_t* slots[2]{};
		for (unsigned at=0;at<3;++at) {
			const auto t=tag(at);
			if (!prepare(at)) return B_BAD_DATA;
			auto rc=engine.submit(epoch,*queue.front(),commands,bits);
			if (rc!=B_OK) return rc;
			VideoCompletion result{};
			rc=engine.wait(epoch,t,250000000,result);
			if (rc!=B_OK) return rc;
			if (!result.tag.equals(t)) return B_BAD_DATA;
			if (result.result==RENKU_VLD_PENDING) return B_BUSY;
			if (result.result!=RENKU_VLD_VISIBLE) return B_BAD_DATA;
			const uint8_t* base=nullptr;
			const unsigned slot=at%2;
			y=uv=0;
			if (!compare(engine,epoch,at,y,uv,base)
				|| (slots[slot] && slots[slot]!=base)) return B_BAD_DATA;
			slots[slot]=base;
			if (at && (!compare(engine,epoch,at-1,y,uv,base) || base!=slots[1-slot]
				|| base==slots[slot])) return B_BAD_DATA;
			VideoView old{};
			if (at==2 && engine.view(epoch,tag(0),old)!=B_BAD_VALUE) return B_BAD_DATA;
			if (!queue.discard(t.owner,t.context,t.sequence,t.target)) return B_BAD_DATA;
			++done;
		}
		return engine.generation(&gN150RenderService)==epoch ? B_OK:B_NOT_ALLOWED;
	}
public:
	explicit NativeVcsPrediction(uint32_t serial)
		: binding{(uint64_t(serial)<<32)|1,(uint64_t(serial)<<32)|2,0,
			width,height,2,{22,21},true}, queue(binding,bits,sizeof(bits)) {}
	status_t run(uint64_t epoch,uint32_t& done,uint32_t& y,uint32_t& uv)
	{
		auto& engine=gN150VideoEngine;
		if (engine.generation(&gN150RenderService)!=epoch || !engine.lowDelay
			|| !engine.lowDelay(epoch) || !layout.configure(width,height,true))
			return B_NOT_ALLOWED;
		auto rc=engine.bind(epoch,binding);
		if (rc==B_OK) rc=sequence(engine,epoch,done,y,uv);
		const auto release=engine.unbind(epoch,binding.owner,binding.context);
		return release==B_OK ? rc:release;
	}
};

inline status_t runVcsPrediction(uint64_t epoch,uint32_t serial,uint32_t& done,uint32_t& y,uint32_t& uv)
{
	done=0;
	y=uv=UINT32_MAX;
	if (!epoch || !serial || &done==&y || &done==&uv || &y==&uv) return B_BAD_VALUE;
	auto* series=new(std::nothrow) NativeVcsPrediction(serial);
	if (!series) return B_NO_MEMORY;
	const auto rc=series->run(epoch,done,y,uv);
	delete series;
	return rc;
}
}
#endif
